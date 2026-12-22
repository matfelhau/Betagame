# Bygger rommet rundt skjermen. Mål i meter. Skjermen står i origo og vender mot -Y.
#   blender -b -P rom.py -- teksturmappe ut.glb [skjermbilde.png forhåndsvisning.png [lent]]
import bpy, bmesh, sys, math, random
from mathutils import Vector, Matrix
A = sys.argv[sys.argv.index("--") + 1:]
TEX, UT = A[0], A[1]
bpy.ops.wm.read_factory_settings(use_empty=True)
S = bpy.context.scene
random.seed(2)
R = math.radians

# ------------------------------------------------ materialer
MAT = {}
def lin(h): return [((int(h[i:i + 2], 16) / 255) ** 2.2) for i in (0, 2, 4)] + [1]
def mat(navn, farge=None, ru=.5, metall=0, tex=None, tex_ru=None, tex_n=None, glod=None, styrke=1, nstyrke=1):
    if navn in MAT: return MAT[navn]
    m = bpy.data.materials.new(navn); m.use_nodes = True; nt = m.node_tree; b = nt.nodes["Principled BSDF"]
    if farge: b.inputs["Base Color"].default_value = lin(farge)
    b.inputs["Roughness"].default_value = ru; b.inputs["Metallic"].default_value = metall
    def bilde(f, data=False):
        n = nt.nodes.new("ShaderNodeTexImage"); n.image = bpy.data.images.load(f"{TEX}/{f}.png", check_existing=True)
        if data: n.image.colorspace_settings.name = "Non-Color"
        return n
    if tex: nt.links.new(bilde(tex).outputs[0], b.inputs["Base Color"])
    if tex_ru:
        s = nt.nodes.new("ShaderNodeSeparateColor"); nt.links.new(bilde(tex_ru, True).outputs[0], s.inputs[0]); nt.links.new(s.outputs[1], b.inputs["Roughness"])
    if tex_n:
        n = nt.nodes.new("ShaderNodeNormalMap"); n.inputs[0].default_value = nstyrke; nt.links.new(bilde(tex_n, True).outputs[0], n.inputs[1]); nt.links.new(n.outputs[0], b.inputs["Normal"])
    if glod:
        if glod in ("by",): nt.links.new(bilde(glod).outputs[0], b.inputs["Emission Color"])
        else: b.inputs["Emission Color"].default_value = lin(glod)
        b.inputs["Emission Strength"].default_value = styrke
    MAT[navn] = m; return m
PLAST = lambda: mat("Plast", ru=.46, tex="plast", tex_n="plast_n", nstyrke=.5)
MORK = lambda: mat("MorkPlast", "24221f", .5)
TRE = lambda: mat("Tre", tex="tre", tex_ru="tre_ru", tex_n="tre_n", nstyrke=.6)

# ------------------------------------------------ byggeklosser
GR = {}
def inn(o, gruppe, m, fas=0, seg=3, uv=0):
    if o.name not in S.collection.objects: S.collection.objects.link(o)
    if m: o.data.materials.clear(); o.data.materials.append(m)
    bpy.ops.object.select_all(action="DESELECT"); o.select_set(True); bpy.context.view_layer.objects.active = o
    if fas:
        q = o.modifiers.new("b", "BEVEL"); q.width = fas; q.segments = seg; q.limit_method = "ANGLE"; q.angle_limit = R(35)
    if fas: bpy.ops.object.modifier_apply(modifier="b")
    bpy.ops.object.transform_apply()
    for p in o.data.polygons: p.use_smooth = True
    o.data.use_auto_smooth = True; o.data.auto_smooth_angle = R(40)
    if uv: # kasseprojeksjon, uv = meter per tekstur
        l = o.data.uv_layers.active or o.data.uv_layers.new()
        for p in o.data.polygons:
            n = p.normal; a = max(range(3), key=lambda i: abs(n[i]))
            for li in p.loop_indices:
                c = o.data.vertices[o.data.loops[li].vertex_index].co
                l.data[li].uv = ((c.y, c.z) if a == 0 else (c.x, c.z) if a == 1 else (c.x, c.y)) ; l.data[li].uv = l.data[li].uv / uv
    GR.setdefault(gruppe, []).append(o); return o
def kloss(g, x, y, z, a, b, c, m, fas=.004, rot=(0, 0, 0), uv=.4, seg=3):
    bpy.ops.mesh.primitive_cube_add(size=1, location=(x, y, z), rotation=rot); o = bpy.context.object; o.scale = (a, b, c); bpy.ops.object.transform_apply(location=False, rotation=False); return inn(o, g, m, fas, seg, uv)
def syl(g, x, y, z, r, d, m, r2=None, rot=(0, 0, 0), fas=0, n=48):
    bpy.ops.mesh.primitive_cone_add(radius1=r, radius2=r if r2 is None else r2, depth=d, location=(x, y, z), rotation=rot, vertices=n); return inn(bpy.context.object, g, m, fas, 3, .3)
def nett(g, v, f, m, fas=0, uv=.4, seg=3):
    me = bpy.data.meshes.new("n"); me.from_pydata(v, [], f); bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(me); bm.free()
    return inn(bpy.data.objects.new("n", me), g, m, fas, seg, uv)
def ark(g, x, y, z, b, h, m, rot=(0, 0, 0), bue=0):
    """Flate med ferdig UV, for papir, lapper og bilder"""
    n = 8; v = []; f = []
    for j in range(n + 1):
        for i in range(n + 1): u, w = i / n - .5, j / n - .5; v.append((u * b, w * h, bue * (.25 - w * w) * 4 if bue else 0))
    for j in range(n):
        for i in range(n): a = j * (n + 1) + i; f.append((a, a + 1, a + n + 2, a + n + 1))
    me = bpy.data.meshes.new("a"); me.from_pydata(v, [], f); l = me.uv_layers.new()
    for p in me.polygons:
        for li in p.loop_indices: k = me.loops[li].vertex_index; l.data[li].uv = ((k % (n + 1)) / n, (k // (n + 1)) / n)
    o = bpy.data.objects.new("a", me); o.location = (x, y, z); o.rotation_euler = rot; return inn(o, g, m)
def ror(g, pkt, r, m):
    c = bpy.data.curves.new("k", "CURVE"); c.dimensions = "3D"; c.bevel_depth = r; c.bevel_resolution = 4; s = c.splines.new("NURBS"); s.points.add(len(pkt) - 1); s.use_endpoint_u = True; s.order_u = 4
    for i, p in enumerate(pkt): s.points[i].co = (*p, 1)
    o = bpy.data.objects.new("k", c); S.collection.objects.link(o); bpy.ops.object.select_all(action="DESELECT"); o.select_set(True); bpy.context.view_layer.objects.active = o; bpy.ops.object.convert(target="MESH"); return inn(bpy.context.object, g, m)

BORD = -.235   # bordplaten under skjermens midtpunkt
SB, SH, BULE = .336, .252, .012   # synlig glass; de samme tallene står i Skjerm.cpp

# ------------------------------------------------ skjermen
def ramme(b, h, y, r=.014, n=6):
    v = []
    for cx, cz, a0 in ((1, 1, 0), (-1, 1, 90), (-1, -1, 180), (1, -1, 270)):
        for k in range(n + 1): a = R(a0 + 90 * k / n); v.append((cx * (b / 2 - r) + r * math.cos(a), y, cz * (h / 2 - r) + r * math.sin(a)))
    return v
def ringer(g, lag, m, lokk=True, uv=.4):
    n = len(lag[0]); v = [p for l in lag for p in l]; f = []
    for k in range(len(lag) - 1):
        for i in range(n): f.append((k * n + i, k * n + (i + 1) % n, (k + 1) * n + (i + 1) % n, (k + 1) * n + i))
    if lokk: f.append(tuple(range((len(lag) - 1) * n, len(lag) * n)))
    me = bpy.data.meshes.new("r"); me.from_pydata(v, [], f); bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(me); bm.free()
    return inn(bpy.data.objects.new("r", me), g, m, 0, 3, uv)
def flytt(l, dz): return [(x, y, z + dz) for x, y, z in l]
g = "Skjermkasse"
ytre = [flytt(ramme(.418, .362, y, r), -.018) for y, r in ((-.030, .020), (.045, .020))]
kant = [flytt(ramme(.410, .354, -.036, .018), -.018)]
# Fronten: fra ytterkant inn til glasset med en avrundet leppe
inner = [ramme(SB + .030, SH + .030, -.038, .024), ramme(SB + .022, SH + .022, -.036, .021), ramme(SB + .006, SH + .006, -.012, .015), ramme(SB - .002, SH - .002, .004, .012)]
bak = [flytt(ramme(.405, .345, .055, .020), -.018), flytt(ramme(.395, .335, .13, .03), -.018), flytt(ramme(.29, .25, .33, .05), -.02), flytt(ramme(.27, .23, .37, .05), -.02)]
ringer(g, inner[::-1] + kant + ytre + bak, PLAST())
ringer(g, [ramme(SB + .008, SH + .008, -.010, .015), ramme(SB - .004, SH - .004, .006, .012)], mat("Leppe", "14130f", .35), lokk=False)
for k in range(5): kloss(g, .118 + k * .0135, -.0372, -.176, .008, .004, .006, MORK(), .001)
kloss(g, .188, -.0378, -.176, .014, .006, .010, PLAST(), .002)
syl(g, .170, -.0385, -.168, .0022, .004, mat("Diode", "49f08a", glod="49f08a", styrke=12), rot=(R(90), 0, 0), n=16)
kloss(g, -.150, -.0372, -.176, .062, .003, .013, mat("Skilt", "3a4a58", .3, .6), .001)
cu = bpy.data.curves.new("t", "FONT"); cu.body = "FJORD 17s"; cu.size = .0095; cu.extrude = .0004; cu.align_x = cu.align_y = "CENTER"; o = bpy.data.objects.new("t", cu); o.location = (-.150, -.0392, -.176); o.rotation_euler = (R(90), 0, 0); S.collection.objects.link(o)
bpy.ops.object.select_all(action="DESELECT"); o.select_set(True); bpy.context.view_layer.objects.active = o; bpy.ops.object.convert(target="MESH"); inn(bpy.context.object, g, mat("Krom", "d8d4c8", .25, .8))
syl(g, 0, .13, BORD + .008, .135, .016, PLAST(), fas=.004); syl(g, 0, .13, BORD + .022, .07, .024, PLAST())
ark(g, .212, -.0395, .092, .052, .052, mat("Lapp1", ru=.9, tex="lapp1"), rot=(R(90 - 7), R(6), 0), bue=.003)
ark(g, -.190, -.0400, .150, .046, .046, mat("Lapp2", ru=.9, tex="lapp2"), rot=(R(90 - 7), R(-5), 0), bue=.003)

# ------------------------------------------------ bord, vegg og vindu
kloss("Bord", 0, .02, BORD - .02, 1.9, .86, .04, TRE(), .006, uv=.8)
kloss("Bord", 0, .40, BORD + .03, 1.9, .03, .06, TRE(), .004, uv=.8)
VY = .62
tap = mat("Tapet", ru=.85, tex="tapet", tex_n="tapet_n", nstyrke=.3)
VX, VB, VZ, VH = .80, .74, .33, .86   # vindu: senter x, bredde, senter z, høyde
kloss("Vegg", (-2.5 + VX - VB / 2) / 2, VY + .05, .5, VX - VB / 2 + 2.5, .1, 3, tap, 0, uv=.62)
kloss("Vegg", (2.5 + VX + VB / 2) / 2, VY + .05, .5, 2.5 - VX - VB / 2, .1, 3, tap, 0, uv=.62)
kloss("Vegg", VX, VY + .05, (VZ - VH / 2 - 1) / 2, VB, .1, VZ - VH / 2 + 1, tap, 0, uv=.62)
kloss("Vegg", VX, VY + .05, (VZ + VH / 2 + 2) / 2, VB, .1, 2 - VZ - VH / 2, tap, 0, uv=.62)
hv = mat("Karm", "cfc8b4", .5)
for dx in (-1, 1): kloss("Vindu", VX + dx * VB / 2, VY - .005, VZ, .06, .04, VH + .12, hv, .005)
for dz in (-1, 1): kloss("Vindu", VX, VY - .005, VZ + dz * VH / 2, VB + .12, .05, .06, hv, .005)
kloss("Vindu", VX, VY + .045, VZ, .028, .03, VH, hv, .003); kloss("Vindu", VX, VY + .045, VZ + .12, VB, .03, .024, hv, .003)
pers = mat("Persienne", "b9b09a", .45)
for k in range(17): kloss("Persienne", VX, VY + .005, VZ + VH / 2 - .035 - k * .026, VB - .05, .024, .0012, pers, 0, rot=(R(28), 0, 0))
ror("Persienne", [(VX - .30, VY - .012, VZ + .42), (VX - .30, VY - .012, VZ + .1), (VX - .302, VY - .012, VZ - .12)], .0016, pers)
ark("By", VX + .1, VY + .9, VZ + .1, 3.2, 2.4, mat("By", "000000", 1, glod="by", styrke=2.2), rot=(R(90), 0, 0))

# Oppslagstavle
kloss("Tavle", -.52, VY - .008, .47, .74, .016, .50, mat("Kork", "8a6238", .95), .002)
for x, z, a, b in ((-.52, .725, .78, .03), (-.52, .215, .78, .03)): kloss("Tavle", x, VY - .012, z, a, .028, b, TRE(), .004, uv=.5)
for x in (-.895, -.145): kloss("Tavle", x, VY - .012, .47, .03, .028, .50, TRE(), .004, uv=.5)
avis = mat("Avis", ru=.9, tex="avis")
ark("Tavle", -.70, VY - .019, .50, .21, .28, avis, rot=(R(90), R(-4), 0)); ark("Tavle", -.44, VY - .021, .55, .10, .10, MAT["Lapp1"], rot=(R(90), R(5), 0)); ark("Tavle", -.30, VY - .020, .43, .17, .23, avis, rot=(R(90), R(3), 0)); ark("Tavle", -.49, VY - .022, .37, .09, .09, MAT["Lapp2"], rot=(R(90), R(-6), 0))
for x, z, h in ((-.70, .63, "c8322b"), (-.44, .592, "2f6fb3"), (-.30, .535, "c8322b"), (-.49, .408, "e8b83a")): syl("Tavle", x, VY - .027, z, .006, .012, mat("Stift" + h, h, .3), rot=(R(90), 0, 0), n=20, fas=.002)
ror("Tavle", [(-.70, VY - .032, .63), (-.57, VY - .03, .60), (-.44, VY - .032, .592), (-.37, VY - .03, .55), (-.30, VY - .032, .535)], .0011, mat("Traad", "a02018", .8))

# ------------------------------------------------ tastatur og mus
g = "Tastatur"; TY = -.255
nett(g, [(-.225, TY - .078, BORD), (.225, TY - .078, BORD), (.225, TY + .078, BORD), (-.225, TY + .078, BORD), (-.225, TY - .078, BORD + .016), (.225, TY - .078, BORD + .016), (.225, TY + .078, BORD + .034), (-.225, TY + .078, BORD + .034)], [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], PLAST(), .005)
tk1, tk2 = mat("Tast", "d9d2bd", .55), mat("TastGraa", "a39d8c", .55)
def tast(x, r, b=.0165, m=None):
    y = TY - .052 + r * .0195 + (.008 if r == 5 else 0); z = BORD + .016 + (y - TY + .078) / .156 * .018 + .005
    h = .0165; t = .72
    v = [(sx * b / 2 * k, sy * h / 2 * k, zz) for zz, k in ((-.005, 1), (.006, t)) for sx, sy in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    o = nett(g, [(x + a, y + c, z + e) for a, c, e in v], [(3, 2, 1, 0), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], m or tk1, .0012, seg=2)
for r in range(1, 5):
    for k in range(13): tast(-.200 + (4 - r) * .0045 + k * .0192, r)
for x, b in ((-.198, .024), (-.170, .024), (.030, .024), (.060, .024)): tast(x, 0, b, tk2)
tast(-.072, 0, .150)
for k in range(12): tast(-.200 + k * .0205 + k // 4 * .006, 5, m=tk2 if 3 < k < 8 else tk1)
for k in range(3):
    tast(.092 + k * .0192, 3, m=tk2); tast(.092 + k * .0192, 4, m=tk2); tast(.092 + k * .0192, 0, m=tk2)
tast(.1112, 1, m=tk2)
for r in range(5):
    for k in range(4): tast(.158 + k * .0183, r, .0158, tk2 if k == 3 or r == 4 else tk1)
ror(g, [(.0, TY + .078, BORD + .02), (.01, TY + .12, BORD + .004), (.12, TY + .15, BORD + .004), (.24, TY + .22, BORD + .004), (.24, .2, BORD + .004)], .0026, PLAST())
kloss("Mus", .36, -.25, BORD + .002, .22, .19, .004, mat("Matte", "1d3a44", .95), .002)
bpy.ops.mesh.primitive_uv_sphere_add(radius=1, segments=48, ring_count=24, location=(.35, -.24, BORD + .004)); o = bpy.context.object; o.scale = (.030, .052, .034)
for v in o.data.vertices:
    if v.co.z < 0: v.co.z = 0
    v.co.x = math.copysign(abs(v.co.x) ** .7, v.co.x); v.co.y = math.copysign(abs(v.co.y) ** .8, v.co.y)
inn(o, "Mus", PLAST(), uv=.4)
kloss("Mus", .35, -.212, BORD + .0335, .0012, .05, .006, MORK(), 0, rot=(R(-14), 0, 0))
ror("Mus", [(.35, -.19, BORD + .012), (.35, -.14, BORD + .006), (.30, -.06, BORD + .006), (.27, .1, BORD + .006), (.2, .25, BORD + .006)], .0022, PLAST())

# ------------------------------------------------ maskinen
g = "Kabinett"; X = .50
kloss(g, X, .13, BORD + .205, .185, .40, .41, PLAST(), .006)
kloss(g, X, -.074, BORD + .205, .175, .012, .40, PLAST(), .005)
for z in (.355, .305): kloss(g, X, -.081, BORD + z, .150, .006, .043, PLAST(), .003)
kloss(g, X, -.0845, BORD + .367, .132, .003, .004, MORK(), .001); kloss(g, X + .055, -.0845, BORD + .345, .016, .004, .007, mat("TastGraa"), .001)
kloss(g, X, -.081, BORD + .255, .104, .006, .030, PLAST(), .002); kloss(g, X, -.0845, BORD + .258, .092, .003, .004, MORK(), 0); kloss(g, X + .036, -.0855, BORD + .247, .014, .005, .006, mat("TastGraa"), .001)
syl(g, X - .05, -.082, BORD + .185, .013, .010, mat("TastGraa"), rot=(R(90), 0, 0), fas=.002); kloss(g, X + .015, -.0805, BORD + .185, .05, .003, .022, MORK(), .001)
kloss(g, X + .015, -.083, BORD + .185, .038, .002, .013, mat("Siffer", "0a2a14", glod="38ff7a", styrke=1.2), 0)
for k in range(9): kloss(g, X, -.0805, BORD + .13 - k * .011, .13, .003, .004, MORK(), 0)
# Disketter og ringperm oppå
for k, h in enumerate(("27303a", "8c2f2a", "2a5a7a", "27303a", "c9a23a")): kloss("Smaating", X - .02 + random.uniform(-.004, .004), .06, BORD + .413 + k * .0036, .090, .094, .0033, mat("Disk" + h, h, .4), .0006, rot=(0, 0, R(random.uniform(-14, 12))))

# ------------------------------------------------ lampe
g = "Lampe"; lk = mat("Lampelakk", "1f5a4c", .28, .1); me_ = mat("Messing", "b08a3e", .28, 1); LX = -.47; LY = .08
syl(g, LX, LY, BORD + .009, .085, .018, me_, fas=.005); syl(g, LX, LY, BORD + .022, .030, .012, me_, r2=.012)
ror(g, [(LX, LY, BORD + .02), (LX, LY, BORD + .16), (LX, LY, BORD + .27), (LX + .0, LY - .01, BORD + .335), (LX + .0, LY - .05, BORD + .345), (LX, LY - .07, BORD + .33)], .0055, me_)
n = 20; prof = [(R(180 * k / n)) for k in range(n + 1)]; v = []; L_ = .145
for x in (-L_, -L_ * .97, L_ * .97, L_):
    s = .93 if abs(x) == L_ else 1
    for a in prof: v.append((LX + x, LY - .07 + math.cos(a) * .058 * s, BORD + .275 + math.sin(a) * .058 * s))
f = [(k * (n + 1) + i, k * (n + 1) + i + 1, (k + 1) * (n + 1) + i + 1, (k + 1) * (n + 1) + i) for k in range(3) for i in range(n)] + [tuple(range(n + 1)), tuple(range(3 * (n + 1), 4 * (n + 1)))]
o = nett(g, v, f, None); q = o.modifiers.new("s", "SOLIDIFY"); q.thickness = .003; bpy.context.view_layer.objects.active = o; bpy.ops.object.modifier_apply(modifier="s"); o.data.materials.append(lk)
for p in o.data.polygons: p.use_smooth = True
syl(g, LX, LY - .07, BORD + .290, .012, .20, mat("Paere", "ffe2b0", glod="ffc070", styrke=9), rot=(0, R(90), 0), fas=.004)
ror(g, [(LX + .05, LY - .07, BORD + .225), (LX + .05, LY - .07, BORD + .20), (LX + .052, LY - .07, BORD + .18)], .0009, me_); syl(g, LX + .052, LY - .07, BORD + .177, .003, .01, me_, n=16)

# ------------------------------------------------ kopp, telefon, papirer
def dreie(g, x, y, z, prof, m, n=56):
    v = [(x + r * math.cos(2 * math.pi * i / n), y + r * math.sin(2 * math.pi * i / n), z + h) for r, h in prof for i in range(n)]
    f = [(k * n + i, k * n + (i + 1) % n, (k + 1) * n + (i + 1) % n, (k + 1) * n + i) for k in range(len(prof) - 1) for i in range(n)]; return nett(g, v, f, m, uv=.2)
KX, KY = -.315, -.155
krus = mat("Krus", "c4452f", .18)
dreie("Smaating", KX, KY, BORD, [(.0005, .001), (.034, .001), (.038, .005), (.040, .02), (.040, .088), (.0395, .0905), (.038, .0905), (.0368, .088), (.036, .01), (.0005, .008)], krus)
syl("Smaating", KX, KY, BORD + .072, .0366, .001, mat("Kaffe", "1c0d06", .06))
ror("Smaating", [(KX - .036, KY - .008, BORD + .078), (KX - .066, KY - .016, BORD + .080), (KX - .072, KY - .018, BORD + .045), (KX - .060, KY - .014, BORD + .018), (KX - .036, KY - .008, BORD + .020)], .0055, krus)
for k in range(7): ark("Smaating", -.50 + random.uniform(-.008, .008), -.20 + random.uniform(-.008, .008), BORD + .001 + k * .0012, .21, .28, avis, rot=(0, 0, R(14 + random.uniform(-7, 7))))
syl("Smaating", -.425, -.23, BORD + .013, .004, .15, mat("Blyant", "e0a020", .4), rot=(R(90), 0, R(38)), n=6); syl("Smaating", -.379, -.171, BORD + .013, .004, .012, mat("Viskelaer", "d07a78", .8), rot=(R(90), 0, R(38)), n=12)
g = "Telefon"; X, Y = .70, -.17; tp = mat("Bakelitt", "15130f", .22)
nett(g, [(X - .085, Y - .10, BORD), (X + .085, Y - .10, BORD), (X + .085, Y + .10, BORD), (X - .085, Y + .10, BORD), (X - .075, Y - .092, BORD + .022), (X + .075, Y - .092, BORD + .022), (X + .066, Y + .085, BORD + .075), (X - .066, Y + .085, BORD + .075)], [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], tp, .010)
for r in range(4):
    for k in range(3): kloss(g, X - .030 + k * .030, Y - .062 + r * .026, BORD + .034 + r * .0078, .020, .016, .010, tk1, .002, rot=(R(16), 0, 0))
kloss(g, X, Y + .062, BORD + .096, .205, .036, .022, tp, .009)
for s in (-1, 1): syl(g, X + s * .083, Y + .062, BORD + .086, .027, .030, tp, fas=.006)

# Kaktus i vinduskarmen
dreie("Kaktus", .60, VY - .055, VZ - VH / 2 + .03, [(.0005, 0), (.030, 0), (.040, .06), (.044, .062), (.044, .07), (.036, .07), (.034, .06), (.0005, .058)], mat("Potte", "a8573a", .85))
kloss("Vindu", VX, VY - .05, VZ - VH / 2 + .022, VB + .16, .12, .022, hv, .005)
bpy.ops.mesh.primitive_uv_sphere_add(radius=1, segments=60, ring_count=24, location=(.60, VY - .055, VZ - VH / 2 + .135)); o = bpy.context.object; o.scale = (.032, .032, .052)
for v in o.data.vertices:
    a = math.atan2(v.co.y, v.co.x); k = 1 + .10 * math.cos(a * 12); v.co.x *= k; v.co.y *= k
inn(o, "Kaktus", mat("Kaktusgronn", "3f6b3a", .75))

# ------------------------------------------------ slå sammen og eksporter
for navn, l in GR.items():
    bpy.ops.object.select_all(action="DESELECT")
    for o in l: o.select_set(True)
    bpy.context.view_layer.objects.active = l[0]; bpy.ops.object.join(); l[0].name = l[0].data.name = "SM_" + navn
bpy.ops.object.select_all(action="SELECT")
bpy.ops.export_scene.gltf(filepath=UT, export_format="GLB", use_selection=True, export_apply=True, export_image_format="JPEG", export_jpeg_quality=90, export_yup=True)
print("TREKANTER", sum(len(p.vertices) - 2 for o in bpy.data.objects if o.type == "MESH" for p in o.data.polygons))
if len(A) < 4: sys.exit()

# ------------------------------------------------ forhåndsvisning med samme lys som i Unreal
n = 24; v = []; f = []
for j in range(n + 1):
    for i in range(n + 1): x, z = (i / n - .5) * SB, (j / n - .5) * SH; v.append((x, -BULE * (1 - (2 * x / SB) ** 2 * .5 - (2 * z / SH) ** 2 * .5), z))
for j in range(n):
    for i in range(n): a = j * (n + 1) + i; f.append((a, a + 1, a + n + 2, a + n + 1))
me = bpy.data.meshes.new("s"); me.from_pydata(v, [], f); l = me.uv_layers.new()
for p in me.polygons:
    p.use_smooth = True
    for li in p.loop_indices: k = me.loops[li].vertex_index; l.data[li].uv = ((k % (n + 1)) / n, (k // (n + 1)) / n)
o = bpy.data.objects.new("s", me); S.collection.objects.link(o)
m = bpy.data.materials.new("glass"); m.use_nodes = True; nt = m.node_tree; b = nt.nodes["Principled BSDF"]; b.inputs["Base Color"].default_value = (.004, .005, .005, 1); b.inputs["Roughness"].default_value = .12
t = nt.nodes.new("ShaderNodeTexImage"); t.image = bpy.data.images.load(A[2]); nt.links.new(t.outputs[0], b.inputs["Emission Color"]); b.inputs["Emission Strength"].default_value = 1.15; me.materials.append(m)
def lys(type_, pos, mot, w, farge, str_=.1, **k):
    d = bpy.data.lights.new("l", type_); d.energy = w; d.color = farge; o = bpy.data.objects.new("l", d); o.location = pos; o.rotation_euler = (Vector(mot) - Vector(pos)).to_track_quat("-Z", "Y").to_euler(); S.collection.objects.link(o)
    if type_ == "AREA": d.size = str_
    if type_ == "SPOT": d.spot_size = R(130); d.spot_blend = .6; d.shadow_soft_size = .03
lys("SPOT", (LX, LY - .07, BORD + .262), (LX, LY - .07, BORD), 9, (1, .66, .34))
lys("SPOT", (LX, LY - .07, BORD + .42), (LX, LY + .3, BORD + 1), 1.6, (1, .66, .34))
lys("AREA", (VX, VY + .3, VZ + .3), (-.1, -.3, BORD), 16, (.42, .50, 1), .7)
lys("AREA", (-.6, -1.4, 1.3), (0, 0, 0), 15, (1, .72, .50), 1.0)
W = bpy.data.worlds.new("w"); S.world = W; W.use_nodes = True; W.node_tree.nodes["Background"].inputs[0].default_value = (.10, .12, .22, 1); W.node_tree.nodes["Background"].inputs[1].default_value = .12
cam = bpy.data.objects.new("c", bpy.data.cameras.new("c")); S.collection.objects.link(cam); S.camera = cam; cam.data.clip_start = .01
if len(A) > 4: cam.location = (-.10, -1.12, .22); mot = Vector((-.03, 0, .035)); cam.data.angle = R(58)
else: cam.location = (0, -.70, .012); mot = Vector((0, 0, -.006)); cam.data.angle = R(44)
cam.rotation_euler = (mot - cam.location).to_track_quat("-Z", "Y").to_euler()
S.render.engine = "CYCLES"; S.cycles.samples = 80; S.cycles.sample_clamp_indirect = 1.5; S.cycles.sample_clamp_direct = 12; S.render.resolution_x, S.render.resolution_y = 1280, 720; S.view_settings.view_transform = "AgX"; S.view_settings.look = "AgX - Medium High Contrast"
S.cycles.max_bounces = 5
try: S.cycles.use_denoising = True; S.cycles.denoiser = "OPENIMAGEDENOISE"
except Exception: S.cycles.use_denoising = False
S.render.filepath = A[3]; bpy.ops.render.render(write_still=True)
