"""Bygger rommet, skjermmaterialet og kartet i Unreal. Trygt å kjøre flere ganger: alt lages på nytt.

UnrealEditor-Cmd.exe Betagame.uproject -run=pythonscript -script="<full sti>/Verktoy/bygg_rom.py" -AllowCommandletRendering
eller inne i editoren: Tools > Execute Python Script
Legg til -BareKart for å bygge skjermmaterialet, kartet og lyset på nytt uten å hente modeller og lyder.
"""
from pathlib import Path
import unreal

ROT = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
KART = "/Game/Kart/Rommet"
eal = unreal.EditorAssetLibrary
verktoy = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary
BARE_KART = "-barekart" in unreal.SystemLibrary.get_command_line().lower()


def importer(fil, mappe):
    t = unreal.AssetImportTask()
    t.filename, t.destination_path = str(fil), mappe
    t.automated = t.replace_existing = t.save = True
    verktoy.import_asset_tasks([t])


# ---------------------------------------------------------------- modeller og lyder
if not BARE_KART:
    importer(ROT / "Verktoy/rom/rom.glb", "/Game/Rom")
    for w in sorted((ROT / "Verktoy/rom/lyder").glob("*.wav")):
        importer(w, "/Game/Lyder")

# ---------------------------------------------------------------- skjermmaterialet
CRT = """
float2 Str = float2(1024, 768);
float2 P = UV * Str;
// Skarpe punkter uten flimmer: bare kanten mellom to punkter glattes ut
float2 W = max(fwidth(P), 0.0001);
float2 S = floor(P - 0.5) + saturate((frac(P - 0.5) - 0.5) / W + 0.5) + 0.5;
float2 U = S / Str;
float2 K = (UV - 0.5) * 0.0005;
float3 C;
C.r = Texture2DSample(Bilde, BildeSampler, U + K).r;
C.g = Texture2DSample(Bilde, BildeSampler, U).g;
C.b = Texture2DSample(Bilde, BildeSampler, U - K).b;
// Fosforglød rundt lyse punkter
float3 G = 0;
for (int I = 0; I < 12; ++I)
{
    float A = I * 2.39996;
    G += Texture2DSample(Bilde, BildeSampler, UV + float2(cos(A), sin(A)) * (1.2 + I * 0.55) / Str).rgb;
}
C = C + G / 12 * 0.02;
// Motvirker filmkurven i Unreal, slik at teksten og fargene ser ut som de ble tegnet
C = clamp(C * 0.88, 0, 0.9);
C = (0.59 * C - 0.03 + sqrt(max(-1.0127 * C * C + 1.3702 * C + 0.0009, 0))) / (2 * (2.51 - 2.43 * C));
// Skannelinjer, svak rulling og mørkere hjørner
C *= 1 - 0.07 * (0.5 + 0.5 * cos(P.y * 6.28318 / 3));
C *= 1 + 0.018 * sin(UV.y * 5 - Tid * 1.7);
float2 D = abs(UV - 0.5) * 2;
C *= 1 - 0.22 * pow(max(D.x, D.y), 6) - 0.10 * dot(D, D) * 0.5;
// Avrundede hjørner
float2 Q = max(D * Str - (Str - 26), 0);
C *= saturate((26 - length(Q)) / 2 + 0.5);
return C * Lysstyrke;
"""
STI = "/Game/Materialer/M_Skjerm"


def lag_skjermmateriale():
    if eal.does_asset_exist(STI):
        eal.delete_asset(STI)
    m = verktoy.create_asset("M_Skjerm", "/Game/Materialer", unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("two_sided", True)
    m.set_editor_property("has_pixel_animation", True)  # glasset viser et levende bilde
    # Uten lys og speiling: ellers speiler glasset sitt eget bilde, og gamle tall henger igjen som et slør over teksten
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)

    def node(klasse, x, y, **k):
        n = mel.create_material_expression(m, klasse, x, y)
        for a, b in k.items():
            n.set_editor_property(a, b)
        return n

    def inngang(navn):
        i = unreal.CustomInput()
        i.set_editor_property("input_name", navn)
        return i

    kode = node(unreal.MaterialExpressionCustom, -400, 0, code=CRT, description="CRT",
                output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3,
                inputs=[inngang(n) for n in ("Bilde", "UV", "Tid", "Lysstyrke")])
    tex = node(unreal.MaterialExpressionTextureObjectParameter, -800, 0, parameter_name="Bilde",
               texture=unreal.load_asset("/Engine/EngineResources/DefaultTexture"))
    mel.connect_material_expressions(tex, "", kode, "Bilde")
    mel.connect_material_expressions(node(unreal.MaterialExpressionTextureCoordinate, -800, 200), "", kode, "UV")
    mel.connect_material_expressions(node(unreal.MaterialExpressionTime, -800, 300), "", kode, "Tid")
    mel.connect_material_expressions(node(unreal.MaterialExpressionScalarParameter, -800, 400, parameter_name="Lysstyrke", default_value=1.0), "", kode, "Lysstyrke")
    mel.connect_material_property(kode, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    # Bildet endrer seg uten at glasset flytter seg. Full respons hindrer at gamle tall henger igjen i kantutjevningen.
    mel.connect_material_expressions(node(unreal.MaterialExpressionConstant, -400, 650, r=1.0), "", node(unreal.MaterialExpressionTemporalResponsivenessOutput, -200, 650), "")
    mel.recompile_material(m)
    eal.save_asset(STI)


lag_skjermmateriale()

# ---------------------------------------------------------------- kartet
nivaa = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
akt = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
if eal.does_asset_exist(KART):
    # Et kart som er lastet kan ikke slettes, så det tømmes i stedet
    nivaa.load_level(KART)
    akt.destroy_actors([a for a in akt.get_all_level_actors() if not isinstance(a, (unreal.WorldSettings, unreal.Brush))])
else:
    nivaa.new_level(KART)


def sett(objekt, **k):
    for a, b in k.items():
        objekt.set_editor_property(a, b)


antall = 0
for sti in eal.list_assets("/Game/Rom", recursive=True):
    a = unreal.load_asset(sti)
    if isinstance(a, unreal.StaticMesh):
        # spawn_actor_from_object gir None når skriptet kjøres uten editorvindu
        o = akt.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(0, 0, 0))
        o.static_mesh_component.set_static_mesh(a)
        o.set_actor_label(a.get_name())
        antall += 1
unreal.log(f"Rommet har {antall} modeller")

akt.spawn_actor_from_class(unreal.load_class(None, "/Script/Betagame.Skjerm"), unreal.Vector(0, 0, 0)).set_actor_label("Skjerm")


def se_mot(fra, til):
    return unreal.MathLibrary.find_look_at_rotation(fra, til)


def lys(klasse, navn, fra, til, farge, **k):
    """Punktene er de samme som i rom.py, men i centimeter og med Y snudd."""
    f, t = (unreal.Vector(p[0] * 100, -p[1] * 100, p[2] * 100) for p in (fra, til))
    o = akt.spawn_actor_from_class(klasse, f, se_mot(f, t))
    o.set_actor_label(navn)
    c = o.get_component_by_class(unreal.LightComponent)
    c.set_mobility(unreal.ComponentMobility.MOVABLE)
    c.set_light_color(unreal.LinearColor(*farge, 1))
    sett(c, intensity_units=unreal.LightUnits.LUMENS, **k)
    return c


BORD = -0.235
lys(unreal.SpotLight, "Lampe ned", (-.47, .01, BORD + .262), (-.47, .0101, BORD), (1, .62, .30), intensity=24.0, outer_cone_angle=66.0, inner_cone_angle=30.0, source_radius=3.0, attenuation_radius=300.0)
lys(unreal.SpotLight, "Lampe opp", (-.47, .01, BORD + .42), (-.47, .38, BORD + 1), (1, .62, .30), intensity=13.0, outer_cone_angle=66.0, inner_cone_angle=20.0, source_radius=3.0, attenuation_radius=300.0)
lys(unreal.RectLight, "Kveldslys fra vinduet", (.80, .92, .63), (-.1, -.3, BORD), (.42, .50, 1), intensity=85.0, source_width=70.0, source_height=80.0, attenuation_radius=500.0)
lys(unreal.RectLight, "Rommet bak", (-.6, -1.4, 1.3), (0, 0, 0), (1, .78, .62), intensity=15.0, source_width=100.0, source_height=100.0, attenuation_radius=500.0)

pp = akt.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0))
pp.set_actor_label("Bilde")
pp.set_editor_property("unbound", True)
i = pp.get_editor_property("settings")
for navn, verdi in dict(auto_exposure_method=unreal.AutoExposureMethod.AEM_MANUAL, auto_exposure_apply_physical_camera_exposure=False, auto_exposure_bias=0.0,
                        bloom_intensity=0.12, bloom_threshold=-1.0, vignette_intensity=0.35, film_grain_intensity=0.12,
                        lumen_scene_detail=2.0, lumen_final_gather_quality=2.0).items():
    i.set_editor_property("override_" + navn, True)
    i.set_editor_property(navn, verdi)
pp.set_editor_property("settings", i)

if not nivaa.save_current_level():
    raise RuntimeError("Klarte ikke å lagre kartet")
eal.save_directory("/Game", only_if_is_dirty=True, recursive=True)
unreal.log("BYGG_ROM FERDIG")
