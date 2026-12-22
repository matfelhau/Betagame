"""Henter rommet og pasientene inn i Unreal, og lager materialene, lyset og kartet. Trygt å kjøre flere ganger: alt lages på nytt.

UnrealEditor-Cmd.exe Pasientspill.uproject -run=pythonscript -script="<full sti>/Verktoy/bygg_rom.py" -AllowCommandletRendering
Legg til -BareKart for å lage bare kartet og lyset på nytt."""
import json
from pathlib import Path
import unreal

ROT = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
VERKTOY = ROT / "Verktoy"
KART = "/Game/Kart/Rommet"
PASIENTER = {"arvid": ("kropp", "hode", "haar", "dyne"), "solveig": ("kropp", "hode", "haar", "briller", "dyne"), "leif": ("kropp", "hode", "dyne")}
eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
verktoy = unreal.AssetToolsHelpers.get_asset_tools()
BARE_KART = "-barekart" in unreal.SystemLibrary.get_command_line().lower()


def sett(objekt, **k):
    for a, b in k.items():
        objekt.set_editor_property(a, b)


def importer(fil, mappe, navn="", valg=None):
    t = unreal.AssetImportTask()
    sett(t, filename=str(fil), destination_path=mappe, destination_name=navn, automated=True, replace_existing=True, save=True)
    if valg:
        t.set_editor_property("options", valg)
    verktoy.import_asset_tasks([t])


# ---------------------------------------------------------------- teksturer
def tekstur(fil, mappe):
    """Normalkart og masker må ikke leses som farger."""
    navn = "T_" + Path(fil).stem
    importer(VERKTOY / "teksturer" / fil, mappe, navn)
    t = unreal.load_asset(f"{mappe}/{navn}")
    if navn.endswith("_n"):
        sett(t, compression_settings=unreal.TextureCompressionSettings.TC_NORMALMAP, srgb=False, flip_green_channel=True)
    elif navn.endswith("_hud"):
        sett(t, compression_settings=unreal.TextureCompressionSettings.TC_MASKS, srgb=False)
    eal.save_loaded_asset(t)
    return t


# ---------------------------------------------------------------- materialer til pasientene
def materiale(navn, mappe, farge, normal=None, hud=None, hudstyrke=0.0, ruhet=0.5, glans=0.4, maskert=False):
    """hud er en maske for hvor huden er, og hudstyrke er hvor mye lys som går inn i den."""
    sti = f"{mappe}/{navn}"
    if eal.does_asset_exist(sti):
        eal.delete_asset(sti)
    m = verktoy.create_asset(navn, mappe, unreal.Material, unreal.MaterialFactoryNew())
    P = unreal.MaterialProperty
    bilde = lambda t, y, type_: _bilde(m, t, y, type_)
    f = bilde(farge, 0, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    mel.connect_material_property(f, "RGB", P.MP_BASE_COLOR)
    if normal:
        mel.connect_material_property(bilde(normal, 300, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL), "RGB", P.MP_NORMAL)
    for verdi, y, p in ((ruhet, 600, P.MP_ROUGHNESS), (glans, 700, P.MP_SPECULAR)):
        k = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -300, y)
        k.set_editor_property("r", verdi)
        mel.connect_material_property(k, "", p)
    if maskert:
        sett(m, blend_mode=unreal.BlendMode.BLEND_MASKED, two_sided=True, opacity_mask_clip_value=0.33, dithered_lod_transition=False)
        mel.connect_material_property(f, "A", P.MP_OPACITY_MASK)
    if hudstyrke:
        sett(m, shading_model=unreal.MaterialShadingModel.MSM_SUBSURFACE_PROFILE, subsurface_profile=hudprofil())
        styrke = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -600, 900)
        styrke.set_editor_property("r", hudstyrke)
        if hud:
            gange = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -300, 900)
            mel.connect_material_expressions(bilde(hud, 1000, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS), "R", gange, "A")
            mel.connect_material_expressions(styrke, "", gange, "B")
            styrke = gange
        mel.connect_material_property(styrke, "", P.MP_OPACITY)
    sett(m, used_with_skeletal_mesh=True, used_with_morph_targets=True)
    mel.recompile_material(m)
    eal.save_asset(sti)
    return m


def _bilde(m, t, y, type_):
    n = mel.create_material_expression(m, unreal.MaterialExpressionTextureSample, -800, y)
    sett(n, texture=t, sampler_type=type_)
    return n


def hudprofil():
    sti = "/Game/Pasienter/Hud"
    if eal.does_asset_exist(sti):
        return unreal.load_asset(sti)
    p = verktoy.create_asset("Hud", "/Game/Pasienter", unreal.SubsurfaceProfile, unreal.SubsurfaceProfileFactory())
    eal.save_asset(sti)
    return p


def hent_pasient(id_, deler):
    mappe = f"/Game/Pasienter/{id_}"
    T = {n: tekstur(f, mappe) for n, f in {"kropp": f"{id_}_kropp.jpg", "kropp_n": f"{id_}_kropp_n.png", "kropp_hud": f"{id_}_kropp_hud.png", "hode": f"{id_}_hode.jpg", "hode_n": f"{id_}_hode_n.png",
                                          "haar": f"{id_}_haar.png", "briller": f"{id_}_briller.png"}.items() if (VERKTOY / "teksturer" / f).exists()}
    felles = {n: tekstur(f, "/Game/Pasienter/Felles") for n, f in {"dyne": "dyne.jpg", "vev_n": "vev_n.png"}.items()}
    lag = {"kropp": lambda: materiale("M_kropp", mappe, T["kropp"], T["kropp_n"], T["kropp_hud"], 0.7, 0.8, 0.3),
           "hode": lambda: materiale("M_hode", mappe, T["hode"], T["hode_n"], None, 0.75, 0.47, 0.4),
           "haar": lambda: materiale("M_haar", mappe, T["haar"], ruhet=0.6, glans=0.3, maskert=True),
           "briller": lambda: materiale("M_briller", mappe, T["briller"], ruhet=0.25, glans=0.5, maskert=True),
           "dyne": lambda: materiale("M_dyne", mappe, felles["dyne"], felles["vev_n"], ruhet=0.92, glans=0.2)}
    M = {d: lag[d]() for d in deler}

    valg = unreal.FbxImportUI()
    sett(valg, import_mesh=True, import_as_skeletal=True, import_materials=False, import_textures=False, import_animations=False, create_physics_asset=False,
         automated_import_should_detect_type=False, mesh_type_to_import=unreal.FBXImportType.FBXIT_SKELETAL_MESH)
    sett(valg.skeletal_mesh_import_data, import_morph_targets=True, normal_import_method=unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    importer(VERKTOY / f"pasienter/SK_{id_}.fbx", mappe, f"SK_{id_}", valg)
    sk = unreal.load_asset(f"{mappe}/SK_{id_}")
    if not isinstance(sk, unreal.SkeletalMesh):
        raise RuntimeError(f"SK_{id_} ble ikke hentet inn som skeletal mesh")
    spor = list(sk.get_editor_property("materials"))
    for s in spor:
        navn = str(s.get_editor_property("imported_material_slot_name")).split(".")[0]
        s.set_editor_property("material_interface", M[navn])
    sk.set_editor_property("materials", spor)
    eal.save_loaded_asset(sk)
    morpher = [str(n) for n in sk.get_all_morph_target_names()] if hasattr(sk, "get_all_morph_target_names") else []
    unreal.log(f"PASIENT {id_}: {len(spor)} materialer, {len(morpher)} morpher, grenser {sk.get_bounds().box_extent}")


if not BARE_KART:
    importer(VERKTOY / "rom/rom.glb", "/Game/Rom")
    for i, d in PASIENTER.items():
        hent_pasient(i, d)

# ---------------------------------------------------------------- kartet
glb = (VERKTOY / "rom/rom.glb").read_bytes()
MODELLER = {m["name"] for m in json.loads(glb[20:20 + int.from_bytes(glb[12:16], "little")])["meshes"]}
nivaa = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
akt = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
if eal.does_asset_exist(KART):
    # Et kart som er lastet kan ikke slettes, så det tømmes i stedet
    nivaa.load_level(KART)
    akt.destroy_actors([a for a in akt.get_all_level_actors() if not isinstance(a, (unreal.WorldSettings, unreal.Brush))])
else:
    nivaa.new_level(KART)

funnet = set()
for sti in eal.list_assets("/Game/Rom", recursive=True):
    a = unreal.load_asset(sti)
    if isinstance(a, unreal.StaticMesh) and a.get_name() in MODELLER:
        o = akt.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(0, 0, 0))
        o.static_mesh_component.set_static_mesh(a)
        o.set_actor_label(a.get_name())
        if a.get_name() in ("SM_ut", "SM_glass", "SM_saft", "SM_gard", "SM_skj"):
            o.static_mesh_component.set_cast_shadow(False)  # slipper lyset gjennom
        funnet.add(a.get_name())
if funnet != MODELLER:
    raise RuntimeError(f"Mangler modellene {sorted(MODELLER - funnet)}")


def punkt(p):
    """Fra meter i Blender til centimeter i Unreal, der Y er snudd."""
    return unreal.Vector(p[0] * 100, -p[1] * 100, p[2] * 100)


def sett_ut(klasse, navn, fra, til):
    o = akt.spawn_actor_from_class(klasse, punkt(fra), unreal.MathLibrary.find_look_at_rotation(punkt(fra), punkt(til)))
    o.set_actor_label(navn)
    return o


def lys(klasse, navn, fra, til, farge, **k):
    c = sett_ut(klasse, navn, fra, til).get_component_by_class(unreal.LightComponent)
    c.set_mobility(unreal.ComponentMobility.MOVABLE)
    c.set_light_color(unreal.LinearColor(*farge, 1))
    sett(c, **k)


LM = unreal.LightUnits.LUMENS
# Styrkene passer til fast eksponering, og er de første tallene å skru på hvis bildet er for lyst eller mørkt
lys(unreal.RectLight, "Vindu", (-2.5, -.3, 1.65), (.1, .4, .9), (1, .94, .86), intensity_units=LM, intensity=260.0, source_width=190.0, source_height=130.0, attenuation_radius=900.0)
lys(unreal.RectLight, "Tak", (.1, -1.5, 2.5), (.1, -.3, .8), (1, .93, .84), intensity_units=LM, intensity=45.0, source_width=160.0, source_height=120.0, attenuation_radius=700.0)
lys(unreal.PointLight, "Lampe", (1.16, 1.41, 1.08), (0, 0, 0), (1, .72, .42), intensity_units=LM, intensity=16.0, source_radius=5.0, attenuation_radius=350.0)
lys(unreal.DirectionalLight, "Sol", (-4, -1.7, 4), (-3, -1.28, 3.58), (1, .86, .68), intensity=3.0, light_source_angle=1.2)
# Himmellys med en fast, blålig farge, så skyggene ikke blir svarte
him = akt.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 200))
him.set_actor_label("Himmel")
hc = him.get_component_by_class(unreal.SkyLightComponent)
hc.set_mobility(unreal.ComponentMobility.MOVABLE)
sett(hc, source_type=unreal.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP, cubemap=unreal.load_asset("/Engine/EngineResources/GrayTextureCube"), intensity=0.25, light_color=unreal.Color(255, 235, 215, 255), lower_hemisphere_is_black=False)

for navn, k in json.loads((VERKTOY / "rom/kameraer.json").read_text()).items():
    o = sett_ut(unreal.CameraActor, navn, k["sted"], k["mot"])
    sett(o.camera_component, field_of_view=k["synsfelt"], constrain_aspect_ratio=False)
    o.set_editor_property("tags", [navn])
plass = akt.spawn_actor_from_class(unreal.TargetPoint, unreal.Vector(0, 0, 0))
plass.set_actor_label("Pasient")
plass.set_editor_property("tags", ["pasient"])

pp = akt.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0))
pp.set_actor_label("Bilde")
pp.set_editor_property("unbound", True)
i = pp.get_editor_property("settings")
for navn, verdi in dict(auto_exposure_method=unreal.AutoExposureMethod.AEM_MANUAL, auto_exposure_apply_physical_camera_exposure=False, auto_exposure_bias=0.0,
                        bloom_intensity=0.2, vignette_intensity=0.25, lumen_scene_detail=2.0, lumen_final_gather_quality=2.0, lumen_reflection_quality=2.0).items():
    i.set_editor_property("override_" + navn, True)
    i.set_editor_property(navn, verdi)
pp.set_editor_property("settings", i)

if not nivaa.save_current_level():
    raise RuntimeError("Klarte ikke å lagre kartet")
eal.save_directory("/Game", only_if_is_dirty=True, recursive=True)
unreal.log("BYGG_ROM FERDIG")
