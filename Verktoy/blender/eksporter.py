"""Lager filene Unreal trenger fra .blend-filene til rom.py.

python3 eksporter.py rom <arbeidsmappe>/arvid.blend      gir Verktoy/rom/rom.glb og kameraer.json
python3 eksporter.py <pasient> <arbeidsmappe>/<pasient>.blend   gir Verktoy/pasienter/SK_<pasient>.fbx

Pasienten eksporteres med positur og dyne bakt inn, ett bein og ansiktet som morph targets."""
import json
import math
import sys
from pathlib import Path

import bpy
import bmesh  # finnes først når bpy er lastet
import numpy as np

HVA, KILDE = sys.argv[1], sys.argv[2]
ROT = Path(__file__).resolve().parents[1]
bpy.ops.wm.open_mainfile(filepath=KILDE)
scene = bpy.context.scene
PASIENTDELER = {"Pasient", "Dyne"}
MORPHER = ["AK_01_BrowDownLeft", "AK_02_BrowDownRight", "AK_03_BrowInnerUp", "AK_09_EyeBlinkLeft", "AK_10_EyeBlinkRight", "AK_25_JawOpen",
           "AK_30_MouthFrownLeft", "AK_31_MouthFrownRight", "AK_44_MouthSmileLeft", "AK_45_MouthSmileRight", "AU_25_LipsPart", "AU_41_LidDroop"]


def ferdig_mesh(o):
    """Meshen slik den ser ut med alle modifikatorer, i rommets koordinater."""
    g = bpy.context.evaluated_depsgraph_get()
    m = bpy.data.meshes.new_from_object(o.evaluated_get(g), preserve_all_data_layers=True, depsgraph=g)
    m.transform(o.matrix_world)
    if o.matrix_world.determinant() < 0:
        m.flip_normals()
    return m


def skaler_uv(m):
    """Gjentakelsen av teksturen legges i UV-kartet, så materialene i Unreal slipper å vite om den."""
    if not m.uv_layers:
        m.uv_layers.new(name="UVMap")
    skala = [(s.get("uv", 1.0) if s else 1.0) for s in m.materials] or [1.0]
    uv = m.uv_layers[0].data
    for p in m.polygons:
        k = skala[min(p.material_index, len(skala) - 1)]
        if k != 1.0:
            for i in p.loop_indices:
                uv[i].uv *= k


def rom():
    per_material = {}
    for o in list(scene.objects):
        if o.type not in ("MESH", "CURVE") or o.name in PASIENTDELER or o.hide_render:
            continue
        m = ferdig_mesh(o)
        skaler_uv(m)
        m.uv_layers[0].name = "UVMap"
        per_material.setdefault(m.materials[0].name.split(".")[0], []).append(m)
    for o in list(scene.objects):
        bpy.data.objects.remove(o)
    for navn, deler in per_material.items():
        samlet = bmesh.new()
        for m in deler:
            samlet.from_mesh(m)
        ny = bpy.data.meshes.new("SM_" + navn)
        samlet.to_mesh(ny)
        samlet.free()
        ny.materials.append(deler[0].materials[0])
        for p in ny.polygons:
            p.material_index = 0
        scene.collection.objects.link(bpy.data.objects.new("SM_" + navn, ny))
    for mat in bpy.data.materials:  # gjentakelsen ligger nå i UV-kartet
        if mat.node_tree:
            for n in [n for n in mat.node_tree.nodes if n.type == "MAPPING"]:
                mat.node_tree.nodes.remove(n)
    bpy.ops.export_scene.gltf(filepath=str(ROT / "rom/rom.glb"), export_format="GLB", export_yup=True, export_tangents=True, export_image_format="AUTO", export_animations=False)
    print(len(per_material), "modeller")


def kameraer():
    ut = {}
    for o in scene.objects:
        if o.type == "CAMERA":
            mot = o.matrix_world.to_quaternion() @ __import__("mathutils").Vector((0, 0, -1))
            ut[o.name] = {"sted": list(o.matrix_world.translation), "mot": list(o.matrix_world.translation + mot), "synsfelt": math.degrees(o.data.angle)}
    (ROT / "rom/kameraer.json").write_text(json.dumps(ut, indent=1))


def pasient():
    kropp, dyne = scene.objects["Pasient"], scene.objects["Dyne"]
    nokler = kropp.data.shape_keys.key_blocks
    ansikt = MORPHER + [k.name for k in nokler if k.name.startswith("AA_VI_") and not k.name.startswith("AA_VI_00")]

    def punkter(o):
        bpy.context.view_layer.update()
        m = ferdig_mesh(o)
        a = np.empty(len(m.vertices) * 3, np.float32)
        m.vertices.foreach_get("co", a)
        return a.reshape(-1, 3), m

    grunn, m1 = punkter(kropp)
    forskjell = {}
    for navn in ansikt:
        k = nokler[navn]
        for_, k.slider_max = k.value, 2
        k.value = for_ + 1
        forskjell[navn] = punkter(kropp)[0] - grunn
        k.value = for_
    duk, m2 = punkter(dyne)
    skaler_uv(m2)
    for m in (m1, m2):
        m.uv_layers[0].name = "UVMap"
    hode = np.array(scene["hode"])

    # Brystet og magen løfter seg når pasienten puster inn. Posituren er halvt sittende.
    alle = np.vstack([grunn, duk])
    bryst = hode + np.array([0, -.17, -.36])
    vekt = np.exp(-(((alle - bryst) / np.array([.17, .20, .17])) ** 2).sum(1))
    pust = vekt[:, None] * np.array([0, -.0055, .0065])

    for m in (m1, m2):
        m.shape_keys is None or m.shape_keys
    a, b = (bpy.data.objects.new(n, m) for n, m in (("SK_" + HVA, m1), ("dyne_del", m2)))
    for o in list(scene.objects):
        if o not in (a, b):
            bpy.data.objects.remove(o)
    for o in (a, b):
        scene.collection.objects.link(o)
        o.vertex_groups.clear()
        o.select_set(True)
    bpy.context.view_layer.objects.active = a
    bpy.ops.object.join()
    m = a.data
    assert len(m.vertices) == len(alle)

    # Unreal regner i centimeter
    m.vertices.foreach_set("co", (alle * 100).astype(np.float32).ravel())
    a.shape_key_add(name="Basis")
    for navn, d in [*forskjell.items(), ("Pust", pust)]:
        k = a.shape_key_add(name=navn)
        full = alle.copy()
        full[:len(d)] += d
        k.data.foreach_set("co", (full * 100).astype(np.float32).ravel())
    scene.unit_settings.scale_length = 0.01
    skjelett = bpy.data.armatures.new("Skjelett")
    s = bpy.data.objects.new("Skjelett", skjelett)
    scene.collection.objects.link(s)
    bpy.context.view_layer.objects.active = s
    bpy.ops.object.mode_set(mode="EDIT")
    e = skjelett.edit_bones.new("rot")
    e.head, e.tail = (0, 0, 0), (0, 0, 20)
    bpy.ops.object.mode_set(mode="OBJECT")
    a.vertex_groups.new(name="rot").add(range(len(m.vertices)), 1.0, "REPLACE")
    a.parent = s
    a.modifiers.new("Skjelett", "ARMATURE").object = s
    for o in (a, s):
        o.select_set(True)
    bpy.ops.export_scene.fbx(filepath=str(ROT / f"pasienter/SK_{HVA}.fbx"), use_selection=True, object_types={"ARMATURE", "MESH"}, add_leaf_bones=False,
                             bake_anim=False, mesh_smooth_type="FACE", use_tspace=False, path_mode="STRIP", embed_textures=False)
    print(HVA, len(m.vertices), "punkter", len(m.polygons), "flater", [x.name for x in m.materials], len(m.shape_keys.key_blocks) - 1, "morpher", alle.min(0), alle.max(0))


if HVA == "rom":
    kameraer()
    rom()
else:
    pasient()
