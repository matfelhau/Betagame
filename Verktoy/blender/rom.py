# Bygger rommet rundt skjermen. Mål i meter. Skjermen står i origo og vender mot -Y.
#   blender -b -P rom.py -- teksturmappe ut.glb [skjermbilde.png forhåndsvisning.png [lent [strålepunkter prosent]]]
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
        if glod == "by_regn": nt.links.new(bilde(glod).outputs[0], b.inputs["Emission Color"])
        else: b.inputs["Emission Color"].default_value = lin(glod)
        b.inputs["Emission Strength"].default_value = styrke
    MAT[navn] = m; return m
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

BORD = -.300   # bordplaten under skjermens midtpunkt
SB, SH = .598, .336   # synlig glass; de samme tallene står i Skjerm.cpp
SVART, GRAA = mat("Svart", "0d0e11", .42), mat("Graa", "24262c", .45)
ALU = mat("Alu", "8d9198", .32, 1)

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
g = "Skjermkasse"
ringer(g, [ramme(SB - .001, SH - .001, .0012, .002), ramme(SB + .013, SH + .013, .0008, .007), ramme(SB + .015, SH + .015, .003, .008), ramme(SB + .015, SH + .015, .016, .008), ramme(SB - .02, SH - .02, .024, .02), ramme(SB - .16, SH - .10, .046, .05)], SVART)
kloss(g, 0, .001, -SH / 2 - .0125, SB + .015, .010, .012, GRAA, .003)
syl(g, .285, -.0045, -SH / 2 - .0125, .0014, .002, mat("Diode", "bcd0ff", glod="bcd0ff", styrke=5), rot=(R(90), 0, 0), n=16)
kloss(g, 0, .085, -.12, .062, .014, .36, ALU, .006); kloss(g, 0, .062, -.01, .09, .04, .09, SVART, .006)
kloss(g, 0, .070, BORD + .004, .25, .19, .008, ALU, .0035)
ark(g, -.235, -.0085, -.206, .054, .054, mat("Lapp1", ru=.9, tex="lapp1"), rot=(R(90 - 9), R(4), 0), bue=.004)
ark(g, .215, -.0085, -.205, .054, .054, mat("Lapp2", ru=.9, tex="lapp2"), rot=(R(90 - 9), R(-5), 0), bue=.004)
# Lyslisten oppå skjermen
syl(g, 0, -.012, SH / 2 + .022, .010, .44, SVART, rot=(0, R(90), 0), fas=.002); kloss(g, 0, .008, SH / 2 + .016, .055, .045, .018, SVART, .004)
kloss(g, 0, -.0165, SH / 2 + .0135, .42, .006, .0025, mat("Listelys", "ffd7a6", glod="ffd0a0", styrke=9), 0)

# ------------------------------------------------ bord, vegg og vindu
kloss("Bord", 0, -.02, BORD - .018, 2.1, .84, .036, TRE(), .005, uv=.9)
VY = .50
vegg = mat("Veggmaling", "2b3142", .82, tex_n="vegg_n", nstyrke=.35)
VX, VB, VZ, VH = .22, 1.50, .36, 1.00   # vindu: senter x, bredde, senter z, høyde
kloss("Vegg", (-2.5 + VX - VB / 2) / 2, VY + .05, .5, VX - VB / 2 + 2.5, .1, 3, vegg, 0, uv=.8)
kloss("Vegg", (2.5 + VX + VB / 2) / 2, VY + .05, .5, 2.5 - VX - VB / 2, .1, 3, vegg, 0, uv=.8)
kloss("Vegg", VX, VY + .05, (VZ - VH / 2 - 1) / 2, VB, .1, VZ - VH / 2 + 1, vegg, 0, uv=.8)
kloss("Vegg", VX, VY + .05, (VZ + VH / 2 + 2) / 2, VB, .1, 2 - VZ - VH / 2, vegg, 0, uv=.8)
for dx in (-.5, 0, .5): kloss("Vindu", VX + dx * VB, VY + .03, VZ, .030 if dx else .022, .05, VH + .03, SVART, .003)
for dz in (-1, 1): kloss("Vindu", VX, VY + .03, VZ + dz * VH / 2, VB + .03, .05, .030, SVART, .003)
kloss("Vindu", VX, VY - .03, VZ - VH / 2 - .012, VB + .10, .13, .022, mat("Karm", "15171d", .3), .004)
ark("Vindusrute", VX, VY + .055, VZ, VB, VH, mat("Rute", "000000", .3, glod="by_regn", styrke=1.5), rot=(R(90), 0, 0))

# Bilde på veggen til venstre
kloss("Veggbilde", -.93, VY - .012, .42, .38, .022, .53, SVART, .003); ark("Veggbilde", -.93, VY - .0245, .42, .35, .50, mat("Trykk", ru=.7, tex="bilde"), rot=(R(90), 0, 0))

# ------------------------------------------------ matte, tastatur og mus
kloss("Matte", .04, -.235, BORD + .0015, .86, .34, .003, mat("Filt", "1b1e27", .95, tex_n="filt_n", nstyrke=.6), .001, uv=.06)
g = "Tastatur"; TY = -.255; TX = -.075
nett(g, [(TX + sx * .164, TY + sy * .066, BORD + z) for z, sx, sy in ((.003, -1, -1), (.003, 1, -1), (.003, 1, 1), (.003, -1, 1), (.019, -1, -1), (.019, 1, -1), (.030, 1, 1), (.030, -1, 1))], [(3, 2, 1, 0), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], GRAA, .004)
t1, t2, t3 = mat("Tast", "3b3f4b", .55), mat("TastMork", "20222a", .55), mat("TastBlaa", "7d90f0", .5)
hl = math.atan2(.011, .132)
def tast(x, r, b=1, m=None):
    """x og b er i tastebredder på 19 mm"""
    u = .0205; w = b * u - .0022; h = .0178; y = TY - .0525 + r * .0208; z = BORD + .0225 + (y - TY + .066) * math.tan(hl); v = []
    for zz, k, dy in ((0, 0, 0), (.0075, .0028, .0008)):
        for sx, sy in ((-1, -1), (1, -1), (1, 1), (-1, 1)): v.append((TX - .1538 + (x + b / 2) * u + sx * (w / 2 - k), y + dy + sy * (h / 2 - k), z + zz + sy * .0009))
    nett(g, v, [(3, 2, 1, 0), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], m or t1, .0014, seg=2)
for k in range(14): tast(k, 5, 1, t3 if k == 0 else t2 if 4 < k < 9 else t1)
for r, forst, sist in ((4, 1, 2), (3, 1.5, 1.5), (2, 1.75, 2.25), (1, 2.25, 1.75)):
    tast(0, r, forst, t2); x = forst; slutt = 15 - sist - (1 if r == 1 else 0) - (1 if r != 1 else 0)
    while x + 1 <= slutt + .01: tast(x, r); x += 1
    tast(x, r, 14 - x if r != 1 else 13 - x, t3 if r == 2 else t2)
    if r == 1: tast(13, r, 1, t2)
    tast(14, r, 1, t2)
for x, b in ((0, 1.25), (1.25, 1.25), (2.5, 1.25), (10, 1), (11, 1), (12, 1), (13, 1), (14, 1)): tast(x, 0, b, t2)
tast(3.75, 0, 6.25); tast(14, 5, 1, t2)
bpy.ops.mesh.primitive_uv_sphere_add(radius=1, segments=48, ring_count=24, location=(.215, -.25, BORD + .003)); o = bpy.context.object; o.scale = (.031, .058, .038)
for v in o.data.vertices:
    if v.co.z < 0: v.co.z = 0
    v.co.x = math.copysign(abs(v.co.x) ** .72, v.co.x); v.co.y = math.copysign(abs(v.co.y) ** .8, v.co.y)
inn(o, "Mus", GRAA, uv=.4)
syl("Mus", .215, -.284, BORD + .032, .0085, .006, SVART, rot=(0, R(90), 0), fas=.001); kloss("Mus", .215, -.262, BORD + .0385, .003, .012, .003, mat("Muselys", "8ea2ff", glod="8ea2ff", styrke=3), .001, rot=(R(-12), 0, 0))

# ------------------------------------------------ høyttalere og maskin
for sx in (-1, 1):
    x = sx * .405; rz = sx * -.20
    kloss("Hoyttaler", x, .06, BORD + .095, .105, .12, .19, SVART, .008, rot=(0, 0, rz))
    f = lambda dy, dz: (x + math.sin(rz) * dy, .06 - math.cos(rz) * dy, BORD + dz)
    for r, dz in ((.040, .066), (.017, .142)):
        syl("Hoyttaler", *f(.0605, dz), r, .004, GRAA, rot=(R(90), 0, rz), fas=.001); syl("Hoyttaler", *f(.063, dz), r * .84, .003, mat("Membran", "c9ccd6" if False else "17191f", .7), r2=r * .3, rot=(R(90), 0, rz))
        syl("Hoyttaler", *f(.064, dz), r * .28, .004, ALU, rot=(R(90), 0, rz), fas=.0015)
g = "Kabinett"; X = .74
kloss(g, X, .16, BORD + .22, .20, .42, .44, SVART, .006); kloss(g, X, -.053, BORD + .22, .184, .006, .424, GRAA, .004)
for k in range(3):
    z = BORD + .09 + k * .13; F = mat("Vifte", "8ea2ff", glod="7d92ff", styrke=2.2)
    bpy.ops.mesh.primitive_torus_add(major_radius=.052, minor_radius=.0022, major_segments=64, minor_segments=10, location=(X, -.0575, z), rotation=(R(90), 0, 0)); inn(bpy.context.object, g, F)
    syl(g, X, -.0575, z, .016, .006, SVART, rot=(R(90), 0, 0), fas=.001)
    for b in range(9): kloss(g, X + .032 * math.cos(b * .698), -.0568, z + .032 * math.sin(b * .698), .034, .002, .010, SVART, 0, rot=(0, -b * .698 + .5, 0))

# ------------------------------------------------ hodetelefoner på stativ, lampe, plante, kopp og telefon
g = "Hodetelefoner"; X, Y = -.60, -.02
syl(g, X, Y, BORD + .006, .062, .012, ALU, fas=.003); syl(g, X, Y, BORD + .13, .006, .25, ALU); kloss(g, X, Y, BORD + .258, .05, .034, .012, ALU, .005)
b_ = [(X + .078 * math.cos(R(a)), Y, BORD + .185 + .088 * math.sin(R(a))) for a in range(-10, 191, 10)]; ror(g, b_, .0062, SVART); ror(g, [(p[0], p[1], p[2] - .008) for p in b_[5:-5]], .010, mat("Pute", "2a2d36", .85))
for s in (-1, 1):
    syl(g, X + s * .080, Y, BORD + .145, .040, .026, SVART, rot=(0, R(90 + s * 5), 0), fas=.007); syl(g, X + s * .061, Y, BORD + .145, .039, .020, MAT["Pute"], rot=(0, R(90 + s * 5), 0), fas=.008)
    syl(g, X + s * .0945, Y, BORD + .145, .020, .002, ALU, rot=(0, R(90 + s * 5), 0))
g = "Lampe"; X, Y = -.80, .20
syl(g, X, Y, BORD + .012, .055, .024, TRE(), fas=.004)
bpy.ops.mesh.primitive_uv_sphere_add(radius=.095, segments=48, ring_count=32, location=(X, Y, BORD + .112)); inn(bpy.context.object, g, mat("Lampekuppel", "ffd9ae", .4, glod="ffb56b", styrke=1.8))
def dreie(g, x, y, z, prof, m, n=56):
    v = [(x + r * math.cos(2 * math.pi * i / n), y + r * math.sin(2 * math.pi * i / n), z + h) for r, h in prof for i in range(n)]
    f = [(k * n + i, k * n + (i + 1) % n, (k + 1) * n + (i + 1) % n, (k + 1) * n + i) for k in range(len(prof) - 1) for i in range(n)]; return nett(g, v, f, m, uv=.2)
g = "Plante"; X, Y = .53, .27
dreie(g, X, Y, BORD, [(.0005, .001), (.050, .001), (.056, .006), (.066, .115), (.064, .118), (.060, .116), (.058, .10), (.0005, .10)], mat("Potte", "c9c4bb", .6)); syl(g, X, Y, BORD + .099, .058, .004, mat("Jord", "140e0a", .95))
gr = mat("Blad", "2f6a48", .45); gr2 = mat("Blad2", "3f8058", .45)
for k in range(17): # sverdblader som bøyer seg utover
    a = k * 2.4; hh = random.uniform(.20, .42); ut = random.uniform(.03, .14) * (.4 + k / 17); r0 = .008 + .035 * (k / 17); v = []; n = 14
    for i in range(n + 1):
        t = i / n; rr = r0 + ut * t ** 2; w = .017 * (math.sin(math.pi * min(1, t * .86 + .14)) ** .7 + .02)
        for q, dyp in ((-1, 0), (0, .006), (1, 0)): v.append((X + math.cos(a) * (rr + dyp) - math.sin(a) * q * w, Y + math.sin(a) * (rr + dyp) + math.cos(a) * q * w, BORD + .10 + hh * (t - .22 * ut / .14 * t ** 3)))
    o = nett(g, v, [(i * 3 + q, i * 3 + q + 1, i * 3 + q + 4, i * 3 + q + 3) for i in range(n) for q in (0, 1)], None); q = o.modifiers.new("s", "SOLIDIFY"); q.thickness = .0012; bpy.context.view_layer.objects.active = o; bpy.ops.object.modifier_apply(modifier="s"); o.data.materials.append(gr if k % 3 else gr2)
    for p in o.data.polygons: p.use_smooth = True
KX, KY = -.375, -.19
krus = mat("Krus", "e9e4da", .28)
dreie("Smaating", KX, KY, BORD, [(.0005, .001), (.034, .001), (.038, .005), (.040, .02), (.040, .088), (.0395, .0905), (.038, .0905), (.0368, .088), (.036, .01), (.0005, .008)], krus)
syl("Smaating", KX, KY, BORD + .072, .0366, .001, mat("Kaffe", "1c0d06", .06))
ror("Smaating", [(KX - .036, KY - .008, BORD + .078), (KX - .066, KY - .016, BORD + .080), (KX - .072, KY - .018, BORD + .045), (KX - .060, KY - .014, BORD + .018), (KX - .036, KY - .008, BORD + .020)], .0055, krus)
kloss("Smaating", .40, -.20, BORD + .0045, .073, .150, .008, SVART, .0038, rot=(0, 0, R(-12))); kloss("Smaating", .40, -.20, BORD + .0087, .068, .145, .0006, mat("Telefonglass", "050609", .06), 0, rot=(0, 0, R(-12)))
kloss("Smaating", -.56, -.24, BORD + .008, .15, .21, .015, mat("Notatbok", "4a2030", .7), .003, rot=(0, 0, R(12))); syl("Smaating", -.545, -.235, BORD + .0195, .0042, .14, ALU, rot=(R(90), 0, R(-22)), n=20, fas=.001)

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
ark("Glass", 0, 0, 0, SB, SH, None, rot=(R(90), 0, 0)); o = GR["Glass"][0]
m = bpy.data.materials.new("glass"); m.use_nodes = True; nt = m.node_tree; b = nt.nodes["Principled BSDF"]; b.inputs["Base Color"].default_value = (.004, .005, .005, 1); b.inputs["Roughness"].default_value = .25
t = nt.nodes.new("ShaderNodeTexImage"); t.image = bpy.data.images.load(A[2]); nt.links.new(t.outputs[0], b.inputs["Emission Color"]); b.inputs["Emission Strength"].default_value = 1.7; o.data.materials.append(m)
def lys(type_, pos, mot, w, farge, str_=.1, **k):
    d = bpy.data.lights.new("l", type_); d.energy = w; d.color = farge; o = bpy.data.objects.new("l", d); o.location = pos; o.rotation_euler = (Vector(mot) - Vector(pos)).to_track_quat("-Z", "Y").to_euler(); S.collection.objects.link(o)
    if type_ == "AREA": d.size = str_
    if type_ == "SPOT": d.spot_size = R(130); d.spot_blend = .6; d.shadow_soft_size = .006
    o.visible_camera = False
for x in (-.14, 0, .14): lys("SPOT", (x, -.02, SH / 2 + .010), (x, -.20, BORD), 2.4, (1, .74, .48))
lys("POINT", (-.80, .20, BORD + .112), (0, 0, 0), 5, (1, .60, .30)); bpy.data.objects["SM_Lampe"].visible_shadow = False
lys("AREA", (VX - .5, VY + .02, VZ + .1), (-.4, -.5, BORD), 9, (1, .22, .50), .5)
lys("AREA", (VX + .45, VY + .02, VZ + .1), (.6, -.5, BORD), 10, (.25, .62, 1), .5)
lys("AREA", (-.4, -1.5, 1.4), (0, 0, -.1), 16, (.62, .70, 1), 1.2)
W = bpy.data.worlds.new("w"); S.world = W; W.use_nodes = True; W.node_tree.nodes["Background"].inputs[0].default_value = (.10, .13, .26, 1); W.node_tree.nodes["Background"].inputs[1].default_value = .2
cam = bpy.data.objects.new("c", bpy.data.cameras.new("c")); S.collection.objects.link(cam); S.camera = cam; cam.data.clip_start = .01
if len(A) > 4: cam.location = (-.14, -1.34, .24); mot = Vector((.0, 0, .03)); cam.data.angle = R(62)
else: cam.location = (0, -.96, .015); mot = Vector((0, 0, -.006)); cam.data.angle = R(44)
cam.rotation_euler = (mot - cam.location).to_track_quat("-Z", "Y").to_euler()
S.render.engine = "CYCLES"; S.cycles.samples = int(A[5]) if len(A) > 5 else 80; S.cycles.sample_clamp_indirect = 1.5; S.cycles.sample_clamp_direct = 12; S.render.resolution_x, S.render.resolution_y = 1600, 900; S.render.resolution_percentage = int(A[6]) if len(A) > 6 else 80; S.view_settings.view_transform = "AgX"; S.view_settings.look = "AgX - Medium High Contrast"
S.cycles.max_bounces = 5
try: S.cycles.use_denoising = True; S.cycles.denoiser = "OPENIMAGEDENOISE"
except Exception: S.cycles.use_denoising = False
S.render.filepath = A[3]; bpy.ops.render.render(write_still=True)
