# Lager ikonene som runde fliser med motiv i relieff, og produktbildene til butikken.
#   blender -b -P ikoner.py -- utmappe
import bpy, sys, math
from mathutils import Vector
ut = sys.argv[sys.argv.index("--") + 1]
bpy.ops.wm.read_factory_settings(use_empty=True)
S = bpy.context.scene; R = math.radians
def lin(h): return [((int(h[i:i + 2], 16) / 255) ** 2.2) for i in (0, 2, 4)] + [1]
def mat(h, ru=.35, glod=0, h2=None, metall=0):
    m = bpy.data.materials.new(h); m.use_nodes = True; nt = m.node_tree; b = nt.nodes["Principled BSDF"]; b.inputs["Base Color"].default_value = lin(h); b.inputs["Roughness"].default_value = ru; b.inputs["Metallic"].default_value = metall
    if h2:
        t = nt.nodes.new("ShaderNodeTexCoord"); s = nt.nodes.new("ShaderNodeSeparateXYZ"); r = nt.nodes.new("ShaderNodeValToRGB"); nt.links.new(t.outputs["Generated"], s.inputs[0]); nt.links.new(s.outputs[2], r.inputs[0]); r.color_ramp.elements[0].color = lin(h2); r.color_ramp.elements[1].color = lin(h); nt.links.new(r.outputs[0], b.inputs["Base Color"])
    if glod: b.inputs["Emission Color"].default_value = lin(h); b.inputs["Emission Strength"].default_value = glod
    return m
def kloss(x, z, b, h, m, y=0, d=.1, r=.04, rot=(0, 0, 0), seg=6):
    """Kloss med runde hjørner sett forfra"""
    v = []; n = 8; r = min(r, b / 2 - .001, h / 2 - .001)
    for cx, cz, a0 in ((1, 1, 0), (-1, 1, 90), (-1, -1, 180), (1, -1, 270)):
        for k in range(n + 1): a = R(a0 + 90 * k / n); v.append((cx * (b / 2 - r) + r * math.cos(a), cz * (h / 2 - r) + r * math.sin(a)))
    N = len(v); me = bpy.data.meshes.new("k"); me.from_pydata([(p[0], -d / 2, p[1]) for p in v] + [(p[0], d / 2, p[1]) for p in v], [], [tuple(range(N)), tuple(range(2 * N - 1, N - 1, -1))] + [(i, i + N, (i + 1) % N + N, (i + 1) % N) for i in range(N)])
    o = bpy.data.objects.new("k", me); o.location = (x, y, z); o.rotation_euler = rot; S.collection.objects.link(o); me.materials.append(m)
    q = o.modifiers.new("b", "BEVEL"); q.width = min(.025, d * .4); q.segments = 3; q.limit_method = "ANGLE"; q.angle_limit = R(50); return o
def flis(h, h2): kloss(0, 0, 2, 2, mat(h, .4, h2=h2), y=.12, d=.24, r=.46)
def megler():
    flis("20353b", "0e1a20")
    for x, z, h, l, c in ((-.52, -.22, .42, .74, "ff6b5e"), (-.17, -.02, .52, .86, "3ddc97"), (.18, .08, .34, .70, "ff6b5e"), (.53, .32, .60, .94, "3ddc97")):
        m = mat(c, .3, .25); kloss(x, z, .23, h, m, y=-.08, d=.14, r=.05); kloss(x, z, .05, l, m, y=-.04, d=.06, r=.02)
def nyheter():
    flis("f4f1ea", "d6d0c2"); k = mat("1b1e23"); g = mat("8d8a82")
    kloss(0, .52, 1.36, .26, k, y=-.04, d=.08, r=.03); kloss(-.36, -.16, .64, .72, mat("e4572e"), y=-.04, d=.08, r=.04)
    for i in range(4): kloss(.36, .14 - i * .2, .62, .09, g, y=-.03, d=.06, r=.03)
def epost():
    flis("4fa3ff", "1f5fd6"); w = mat("ffffff", .35); kloss(0, 0, 1.36, .94, w, y=-.04, d=.10, r=.10); g = mat("7fb2ee")
    for s in (-1, 1): kloss(s * .335, .17, .80, .07, g, y=-.10, d=.05, r=.03, rot=(0, s * R(33), 0))
def butikk():
    flis("ffb648", "ef7d1a"); w = mat("ffffff", .35); kloss(0, -.16, 1.06, .92, w, y=-.05, d=.14, r=.12)
    bpy.ops.mesh.primitive_torus_add(major_radius=.27, minor_radius=.055, location=(0, -.03, .30), rotation=(R(90), 0, 0), major_segments=48); bpy.context.object.data.materials.append(w)
    for s in (-1, 1): kloss(s * .27, .10, .10, .10, mat("ef7d1a"), y=-.14, d=.04, r=.05)
def maskin():
    flis("2b323c", "14181e"); m = mat("9fe8ff", .3, .5)
    for x, z, r in ((-.27, .10, 28), (.27, .10, -28)): kloss(x * 1.2, z, .20, 1.02, m, y=-.06, d=.12, r=.08, rot=(0, R(r), 0))
    kloss(0, -.46, 1.24, .15, m, y=-.06, d=.12, r=.07)
def disk():
    flis("3ddc97", "169a63"); w = mat("ffffff"); kloss(-.22, -.14, .15, .52, w, y=-.06, d=.12, r=.07, rot=(0, R(-45), 0)); kloss(.16, .06, .15, .98, w, y=-.075, d=.12, r=.07, rot=(0, R(38), 0))
def fiber():
    m = mat("e9edf0", .3); k = mat("14181d"); kloss(0, .05, 1.5, 1.9, m, y=0, d=.5, r=.28); kloss(0, .05, 1.0, .05, k, y=-.26, d=.02, r=.02)
    for i in range(4): kloss(-.24 + i * .16, -.12, .07, .07, mat("3ddc97" if i else "8ea2ff", glod=4), y=-.26, d=.03, r=.034)
    for i, c in enumerate(("4fd8ff", "ff7ad1", "ffd166")): kloss(-.35 + i * .35, -1.1, .035, .5, mat(c, glod=3), y=.1, d=.035, r=.015)
def minne():
    for y, x, z in ((.35, .12, .16), (-.1, -.08, -.14)):
        kloss(x, z, 2.1, .74, mat("23272e", .3, metall=.7), y=y, d=.12, r=.06); kloss(x, z + .36, 2.02, .13, mat("7be0ff", glod=1.6), y=y, d=.09, r=.05); kloss(x, z - .42, 1.96, .10, mat("d8a93a", .3, metall=1), y=y, d=.05, r=.01)
        for i in range(3): kloss(x - .6 + i * .6, z - .03, .42, .05, mat("5a626e", .4), y=y - .065, d=.02, r=.02, rot=(0, R(-35), 0))
def kursvakt():
    kloss(0, 0, 1.06, 2.0, mat("0c0f13", .2), y=0, d=.16, r=.2); kloss(0, 0, .97, 1.9, mat("16222a", .3), y=-.075, d=.02, r=.16)
    kloss(0, .55, .82, .34, mat("f4f6f8", .4), y=-.12, d=.05, r=.08); kloss(-.27, .55, .18, .18, mat("ff6b5e", glod=.4), y=-.15, d=.03, r=.05); kloss(.12, .60, .46, .045, mat("30363d"), y=-.15, d=.01, r=.02); kloss(.06, .50, .34, .045, mat("8b939c"), y=-.15, d=.01, r=.02)
    for i, h in enumerate((.18, .30, .24, .42, .56, .74)): kloss(-.34 + i * .135, -.72 + h / 2, .085, h, mat("3ddc97", glod=.8), y=-.1, d=.04, r=.03)
cam = bpy.data.objects.new("c", bpy.data.cameras.new("c")); S.camera = cam; cam.data.type = "ORTHO"
S.render.engine = "CYCLES"; S.cycles.samples = 64; S.cycles.use_denoising = False; S.render.film_transparent = True; S.view_settings.view_transform = "Standard"
W = bpy.data.worlds.new("w"); S.world = W; W.use_nodes = True; W.node_tree.nodes["Background"].inputs[0].default_value = (.8, .86, 1, 1); W.node_tree.nodes["Background"].inputs[1].default_value = .55
for n, fn in dict(megler=megler, nyheter=nyheter, epost=epost, butikk=butikk, maskin=maskin, disk=disk, fiber=fiber, minne=minne, kursvakt=kursvakt).items():
    for o in list(bpy.data.objects):
        if o is not cam: bpy.data.objects.remove(o)
    if cam.name not in S.collection.objects: S.collection.objects.link(cam)
    fn(); vare = n in ("fiber", "minne", "kursvakt")
    pos = Vector((-5, -8, 4)) if vare else Vector((0, -10, 0)); cam.location = pos; cam.rotation_euler = (-pos).to_track_quat("-Z", "Y").to_euler(); cam.data.ortho_scale = 2.9 if vare else 2.04
    S.render.resolution_x = S.render.resolution_y = 260 if vare else 256
    l = bpy.data.objects.new("l", bpy.data.lights.new("l", "SUN")); S.collection.objects.link(l); l.data.energy = 2.6; l.data.angle = .3; l.rotation_euler = (R(42), R(-22), 0)
    S.render.filepath = f"{ut}/{n}.png"; bpy.ops.render.render(write_still=True)
