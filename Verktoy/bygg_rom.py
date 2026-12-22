"""Bygger rommet, skjermmaterialet og kartet i Unreal. Trygt å kjøre flere ganger: alt lages på nytt.

UnrealEditor-Cmd.exe Betagame.uproject -run=pythonscript -script="<full sti>/Verktoy/bygg_rom.py" -AllowCommandletRendering
eller inne i editoren: Tools > Execute Python Script
Legg til -BareKart for å bygge skjermmaterialet, kartet og lyset på nytt uten å hente modeller og lyder.
"""
import json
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


# ---------------------------------------------------------------- modeller, bilder og lyder
# Navnene på modellene leses fra filen, så gamle modeller i prosjektet aldri havner i rommet
glb = (ROT / "Verktoy/rom/rom.glb").read_bytes()
MODELLER = {m["name"] for m in json.loads(glb[20:20 + int.from_bytes(glb[12:16], "little")])["meshes"]}
if not BARE_KART:
    importer(ROT / "Verktoy/rom/rom.glb", "/Game/Rom")
    importer(ROT / "Verktoy/rom/By.png", "/Game/Rom")
    for w in sorted((ROT / "Verktoy/rom/lyder").glob("*.wav")):
        importer(w, "/Game/Lyder")

# ---------------------------------------------------------------- materialene til skjermen og vinduet
SKJERM = """
// Fire prøver per punkt på skjermen til spilleren, så små bokstaver ikke flimrer
float2 Dx = ddx(UV), Dy = ddy(UV);
float3 C = 0;
C += Texture2DSampleLevel(Bilde, BildeSampler, UV + Dx * 0.125 + Dy * 0.375, 0).rgb;
C += Texture2DSampleLevel(Bilde, BildeSampler, UV - Dx * 0.125 - Dy * 0.375, 0).rgb;
C += Texture2DSampleLevel(Bilde, BildeSampler, UV + Dx * 0.375 - Dy * 0.125, 0).rgb;
C += Texture2DSampleLevel(Bilde, BildeSampler, UV - Dx * 0.375 + Dy * 0.125, 0).rgb;
C *= 0.25;
// Motvirker filmkurven i Unreal, slik at teksten og fargene ser ut som de ble tegnet
C = clamp(C * 0.9, 0, 0.9);
C = (0.59 * C - 0.03 + sqrt(max(-1.0127 * C * C + 1.3702 * C + 0.0009, 0))) / (2 * (2.51 - 2.43 * C));
return C * Lysstyrke;
"""
REGN = """
struct FRegn
{
    float3 Slump(float2 P)
    {
        float3 Q = frac(float3(P.xyx) * float3(0.1031, 0.1030, 0.0973));
        Q += dot(Q, Q.yxz + 33.33);
        return frac((Q.xxy + Q.yzz) * Q.zyx);
    }
    // xy er hvor mye dråpen bøyer bildet, z er hvor våt ruten er
    float3 Stille(float2 U, float Str, float T)
    {
        float2 G = U * Str, Id = floor(G);
        float3 H = Slump(Id + Str);
        float2 D = frac(G) - 0.5 - (H.xy - 0.5) * 0.6;
        float Liv = frac(H.z * 7 + T * (0.02 + 0.03 * H.x));
        float R = (0.10 + 0.24 * H.z * H.z) * smoothstep(0, 0.08, Liv) * smoothstep(1, 0.8, Liv) * step(0.35, H.y);
        float M = smoothstep(R, R * 0.7, length(D)) * step(0.02, R);
        return float3(-D / Str * M, M);
    }
    float3 Rennende(float2 U, float T)
    {
        float2 G = U * float2(13, 2.2);
        float Kol = floor(G.x);
        float3 Hk = Slump(float2(Kol, 7));
        G.y += Hk.x * 9;
        float2 Id = float2(Kol, floor(G.y));
        float3 H = Slump(Id);
        float Fase = frac(T * (0.05 + 0.07 * H.x) + H.y);
        float Yd = Fase + 0.06 * sin(Fase * 31.0);              // stopper litt opp og renner videre
        float2 F = frac(G);
        float Xd = 0.5 + (H.z - 0.5) * 0.5 + 0.06 * sin(F.y * 9 + H.x * 20);
        float2 D = float2((F.x - Xd) / 13, (F.y - Yd) / 2.2);
        float Paa = step(0.45, H.z) * smoothstep(0, 0.1, Fase) * smoothstep(1, 0.92, Fase);
        float M = smoothstep(0.012, 0.008, length(D * float2(1, 0.8))) * Paa;
        float Spor = smoothstep(0.006, 0.002, abs(D.x)) * step(F.y, Yd) * smoothstep(0, 0.6, F.y / max(Yd, 0.01)) * Paa * 0.6;
        return float3(-D * M * 1.5, max(M, Spor));
    }
};
FRegn R;
float2 U = UV * float2(1.5, 1);
float3 S = R.Stille(U, 26, Tid) + R.Stille(U + 3.7, 47, Tid) * float3(1, 1, 0.8);
float3 N = R.Rennende(U, Tid) + R.Rennende(U * 1.37 + 5.1, Tid * 1.2);
float2 Boy = (S.xy + N.xy) * float2(8, 11);
float Vaat = saturate(S.z + N.z);
// Resten av ruten har dugg, som dråpene visker bort
float3 Dugg = 0;
for (int I = 0; I < 8; ++I) Dugg += Texture2DSampleLevel(Bilde, BildeSampler, UV + float2(cos(I * 2.4), sin(I * 2.4) * 1.5) * (0.0015 + I * 0.0008), 0).rgb;
float3 Klar = Texture2DSampleLevel(Bilde, BildeSampler, saturate(UV + Boy), 0).rgb;
float3 C = lerp(Dugg / 8 * 0.85, Klar * 1.15, Vaat);
// Lysreklamen blafrer så vidt
return C * Lysstyrke * (0.985 + 0.015 * sin(Tid * 47) * sin(Tid * 3.1));
"""


def lag_lysende(navn, hlsl, bilde, styrke):
    """Materiale som lyser av seg selv og får bildet sitt fra litt HLSL."""
    sti = f"/Game/Materialer/{navn}"
    if eal.does_asset_exist(sti):
        eal.delete_asset(sti)
    m = verktoy.create_asset(navn, "/Game/Materialer", unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("two_sided", True)
    m.set_editor_property("has_pixel_animation", True)  # viser et levende bilde
    # Uten lys og speiling: ellers speiler glasset sitt eget bilde, og gamle tall henger igjen som et slør over teksten
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)

    def node(klasse, x, y, **k):
        n = mel.create_material_expression(m, klasse, x, y)
        for a, b in k.items():
            n.set_editor_property(a, b)
        return n

    def inngang(n):
        i = unreal.CustomInput()
        i.set_editor_property("input_name", n)
        return i

    kode = node(unreal.MaterialExpressionCustom, -400, 0, code=hlsl, description=navn,
                output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3,
                inputs=[inngang(n) for n in ("Bilde", "UV", "Tid", "Lysstyrke")])
    mel.connect_material_expressions(node(unreal.MaterialExpressionTextureObjectParameter, -800, 0, parameter_name="Bilde", texture=unreal.load_asset(bilde)), "", kode, "Bilde")
    mel.connect_material_expressions(node(unreal.MaterialExpressionTextureCoordinate, -800, 200), "", kode, "UV")
    mel.connect_material_expressions(node(unreal.MaterialExpressionTime, -800, 300), "", kode, "Tid")
    mel.connect_material_expressions(node(unreal.MaterialExpressionScalarParameter, -800, 400, parameter_name="Lysstyrke", default_value=styrke), "", kode, "Lysstyrke")
    mel.connect_material_property(kode, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    # Bildet endrer seg uten at flaten flytter seg. Full respons hindrer at gamle tall henger igjen i kantutjevningen.
    mel.connect_material_expressions(node(unreal.MaterialExpressionConstant, -400, 650, r=1.0), "", node(unreal.MaterialExpressionTemporalResponsivenessOutput, -200, 650), "")
    mel.recompile_material(m)
    eal.save_asset(sti)
    return m


lag_lysende("M_Skjerm", SKJERM, "/Engine/EngineResources/DefaultTexture", 1.0)
vindusrute = lag_lysende("M_Vindu", REGN, "/Game/Rom/By", 0.8)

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
    if isinstance(a, unreal.StaticMesh) and a.get_name() in MODELLER:
        # spawn_actor_from_object gir None når skriptet kjøres uten editorvindu
        o = akt.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(0, 0, 0))
        o.static_mesh_component.set_static_mesh(a)
        o.set_actor_label(a.get_name())
        if a.get_name() == "SM_Vindusrute":
            o.static_mesh_component.set_material(0, vindusrute)
        if a.get_name() in ("SM_Vindusrute", "SM_Lampe"):
            o.static_mesh_component.set_cast_shadow(False)  # slipper lyset gjennom
        antall += 1
if antall != len(MODELLER):
    raise RuntimeError(f"Fant {antall} av {len(MODELLER)} modeller")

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


BORD = -0.300
for n, x in enumerate((-.14, 0, .14)):
    lys(unreal.SpotLight, f"Lyslist {n + 1}", (x, -.02, .178), (x, -.20, BORD), (1, .74, .48), intensity=7.0, outer_cone_angle=65.0, inner_cone_angle=25.0, source_radius=1.0, attenuation_radius=200.0)
lys(unreal.PointLight, "Lampekuppel", (-.80, .20, BORD + .112), (0, 0, 0), (1, .60, .30), intensity=16.0, source_radius=9.0, attenuation_radius=300.0)
lys(unreal.RectLight, "Rosa neon", (-.28, .52, .46), (-.4, -.5, BORD), (1, .22, .50), intensity=45.0, source_width=50.0, source_height=60.0, attenuation_radius=400.0)
lys(unreal.RectLight, "Blaa neon", (.67, .52, .46), (.6, -.5, BORD), (.25, .62, 1), intensity=50.0, source_width=50.0, source_height=60.0, attenuation_radius=400.0)
lys(unreal.RectLight, "Rommet bak", (-.4, -1.5, 1.4), (0, 0, -.1), (.62, .70, 1), intensity=18.0, source_width=120.0, source_height=120.0, attenuation_radius=500.0)

pp = akt.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0))
pp.set_actor_label("Bilde")
pp.set_editor_property("unbound", True)
i = pp.get_editor_property("settings")
for navn, verdi in dict(auto_exposure_method=unreal.AutoExposureMethod.AEM_MANUAL, auto_exposure_apply_physical_camera_exposure=False, auto_exposure_bias=0.0,
                        bloom_intensity=0.25, bloom_threshold=-1.0, vignette_intensity=0.35, film_grain_intensity=0.08,
                        lumen_scene_detail=2.0, lumen_final_gather_quality=2.0).items():
    i.set_editor_property("override_" + navn, True)
    i.set_editor_property(navn, verdi)
pp.set_editor_property("settings", i)

if not nivaa.save_current_level():
    raise RuntimeError("Klarte ikke å lagre kartet")
eal.save_directory("/Game", only_if_is_dirty=True, recursive=True)
unreal.log("BYGG_ROM FERDIG")
