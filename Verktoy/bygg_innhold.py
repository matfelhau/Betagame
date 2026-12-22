"""Lager materialene og det tomme kartet i Unreal. Trygt å kjøre flere ganger.

UnrealEditor-Cmd.exe Kasinospill.uproject -run=pythonscript -script="<full sti>/Verktoy/bygg_innhold.py" -AllowCommandletRendering -unattended
"""
import unreal

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
verktoy = unreal.AssetToolsHelpers.get_asset_tools()
P = unreal.MaterialProperty
KART = "/Game/Kart/Kasino"

# Art deco-vifter i teppet. Én rute i spillet er 120 enheter.
TEPPE = """
float2 U = Sted.xy / 60.0;
float R = 0.71;
for (int I = 2; I >= -1; --I)
{
    // Rad I ligger oppå radene bak seg, som skjell
    float K = floor(U.x * 2) + I;
    float Skyv = frac(K * 0.5);
    float D = length(U - float2(K * 0.5, round(U.y - Skyv) + Skyv));
    if (D < 0.71) R = D;
}
float Ring = smoothstep(0.035, 0.012, abs(R - 0.66)) + 0.7 * smoothstep(0.03, 0.01, abs(R - 0.44)) + 0.5 * smoothstep(0.03, 0.01, abs(R - 0.22));
float3 Bunn = lerp(float3(0.085, 0.006, 0.018), float3(0.040, 0.004, 0.012), saturate(R / 0.7));
float2 Rute = abs(frac(Sted.xy / 120.0) - 0.5);
float Kant = smoothstep(0.02, 0.008, min(Rute.x, Rute.y));
return lerp(Bunn, float3(0.42, 0.20, 0.05), saturate(Ring * 0.30 + Kant * 0.30));
"""


def nytt(navn):
    sti = f"/Game/Materialer/{navn}"
    if eal.does_asset_exist(sti):
        eal.delete_asset(sti)
    return verktoy.create_asset(navn, "/Game/Materialer", unreal.Material, unreal.MaterialFactoryNew())


def node(m, klasse, x, y, **k):
    n = mel.create_material_expression(m, klasse, x, y)
    for a, b in k.items():
        n.set_editor_property(a, b)
    return n


def ferdig(m):
    mel.recompile_material(m)
    eal.save_loaded_asset(m)


# ---------------------------------------------------------------- alt som ikke er teppe
m = nytt("M_Kasino")
farge = node(m, unreal.MaterialExpressionVectorParameter, -800, 0, parameter_name="Farge", default_value=unreal.LinearColor(0.5, 0.5, 0.5, 1))
ru = node(m, unreal.MaterialExpressionScalarParameter, -800, 250, parameter_name="Ruhet", default_value=0.5)
metall = node(m, unreal.MaterialExpressionScalarParameter, -800, 350, parameter_name="Metall", default_value=0.0)
lys = node(m, unreal.MaterialExpressionScalarParameter, -800, 450, parameter_name="Lys", default_value=0.0)
gange = node(m, unreal.MaterialExpressionMultiply, -400, 400)
mel.connect_material_expressions(farge, "", gange, "A")
mel.connect_material_expressions(lys, "", gange, "B")
mel.connect_material_property(farge, "", P.MP_BASE_COLOR)
mel.connect_material_property(ru, "", P.MP_ROUGHNESS)
mel.connect_material_property(metall, "", P.MP_METALLIC)
mel.connect_material_property(gange, "", P.MP_EMISSIVE_COLOR)
ferdig(m)

# ---------------------------------------------------------------- teppet
m = nytt("M_Teppe")
inn = unreal.CustomInput()
inn.set_editor_property("input_name", "Sted")
kode = node(m, unreal.MaterialExpressionCustom, -400, 0, code=TEPPE, description="Teppe", output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3, inputs=[inn])
mel.connect_material_expressions(node(m, unreal.MaterialExpressionWorldPosition, -800, 0), "", kode, "Sted")
mel.connect_material_property(kode, "", P.MP_BASE_COLOR)
mel.connect_material_property(node(m, unreal.MaterialExpressionConstant, -400, 300, r=0.85), "", P.MP_ROUGHNESS)
ferdig(m)

# ---------------------------------------------------------------- kartet er tomt, spillet bygger lokalet selv
nivaa = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
if not eal.does_asset_exist(KART):
    nivaa.new_level(KART)
    nivaa.save_current_level()
unreal.log("INNHOLD FERDIG")
