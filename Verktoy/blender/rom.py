"""Bygger rommet på Solbakken og legger en pasient i senga. Lagrer en .blend som eksporter.py lager filene til Unreal fra.

python3 rom.py arvid|solveig|leif <mappen Microsoft-Rocketbox/Assets/Avatars> <arbeidsmappe>   (krever bpy 5.3)
Målene er i meter, og +Y er mot hodegavlen."""

import math, random, sys
from pathlib import Path
import bpy
import bmesh  # finnes først når bpy er lastet
from mathutils import Matrix, Quaternion, Vector, noise

random.seed(3)
ID, AVATARER, UT = sys.argv[1], Path(sys.argv[2]), Path(sys.argv[3])
ROT = Path(__file__).resolve().parents[1]
T = str(ROT / "teksturer") + "/"
# Alt som skiller pasientene: modellen, faste ansiktstrekk og hodestillingen (grader)
PASIENTER = {
    "arvid": dict(
        fil="Adults/Male_Adult_03/Export/Male_Adult_03_facial.fbx",
        trekk={"AK_06_CheekPuff": -0.45, "AU_41_LidDroop": 0.2, "AK_03_BrowInnerUp": 0.15, "AK_30_MouthFrownLeft": 0.2, "AK_31_MouthFrownRight": 0.2},
        nikk=13,
        snu=-10,
        tilt=4,
    ),
    "solveig": dict(
        fil="Professions/Business_Female_02/Export/Business_Female_02_facial.fbx",
        trekk={"AK_06_CheekPuff": -0.35, "AU_41_LidDroop": 0.3, "AK_30_MouthFrownLeft": 0.1, "AK_31_MouthFrownRight": 0.1},
        nikk=14,
        snu=-14,
        tilt=-4,
    ),
    "leif": dict(
        fil="Professions/Business_Male_07/Export/Business_Male_07_facial.fbx",
        trekk={"AU_41_LidDroop": 0.2, "AK_01_BrowDownLeft": 0.2, "AK_02_BrowDownRight": 0.2, "AK_30_MouthFrownLeft": 0.2, "AK_31_MouthFrownRight": 0.2},
        nikk=11,
        snu=-6,
        tilt=2,
    ),
}
VALG = PASIENTER[ID]
bpy.ops.wm.read_factory_settings(use_empty=True)
S = bpy.context.scene
C = S.collection
w = bpy.data.worlds.new("w")
S.world = w
w.use_nodes = True
w.node_tree.nodes["Background"].inputs[0].default_value = (0.62, 0.75, 1, 1)
w.node_tree.nodes["Background"].inputs[1].default_value = 0.25


def lin(h):
    c = [int(h[i : i + 2], 16) / 255 for i in (0, 2, 4)]
    return tuple((x / 12.92 if x <= 0.04045 else ((x + 0.055) / 1.055) ** 2.4) for x in c) + (1,)


M = {}


def mat(n, col="808080", r=0.5, m=0, tex=None, sc=(1, 1), bump=0, vev=None, emit=0, trans=0, coat=0, sss=0, alpha=1, fabric=0):
    if n in M:
        return M[n]
    x = bpy.data.materials.new(n)
    x.use_nodes = True
    N = x.node_tree.nodes
    L = x.node_tree.links
    b = N["Principled BSDF"]
    b.inputs["Base Color"].default_value = lin(col)
    b.inputs["Roughness"].default_value = r
    b.inputs["Metallic"].default_value = m
    b.inputs["Coat Weight"].default_value = coat
    b.inputs["Transmission Weight"].default_value = trans
    if fabric:
        b.inputs["Sheen Weight"].default_value = fabric
        b.inputs["Sheen Roughness"].default_value = 0.4
    if tex:
        t = N.new("ShaderNodeTexImage")
        t.image = bpy.data.images.load(T + tex, check_existing=True)
        u = N.new("ShaderNodeTexCoord")
        p = N.new("ShaderNodeMapping")
        p.inputs["Scale"].default_value = (*sc, 1)
        L.new(u.outputs["UV"], p.inputs[0])
        L.new(p.outputs[0], t.inputs[0])
        L.new(t.outputs[0], b.inputs["Base Color"])
        if emit:
            L.new(t.outputs[0], b.inputs["Emission Color"])
    elif emit:
        b.inputs["Emission Color"].default_value = lin(col)
    b.inputs["Emission Strength"].default_value = emit
    if vev:
        q = N.new("ShaderNodeTexImage")
        q.image = bpy.data.images.load(T + vev, check_existing=True)
        q.image.colorspace_settings.name = "Non-Color"
        u = N.new("ShaderNodeTexCoord")
        p = N.new("ShaderNodeMapping")
        p.inputs["Scale"].default_value = (*sc, 1)
        B = N.new("ShaderNodeNormalMap")
        B.inputs["Strength"].default_value = bump
        L.new(u.outputs["UV"], p.inputs[0])
        L.new(p.outputs[0], q.inputs[0])
        L.new(q.outputs[0], B.inputs["Color"])
        L.new(B.outputs[0], b.inputs["Normal"])
    x["uv"] = sc[0]
    M[n] = x
    return x


def uvbox(me, s=1):
    e = [max(v.co[i] for v in me.vertices) - min(v.co[i] for v in me.vertices) for i in range(3)]
    uv = me.uv_layers.new(name="UVMap") if not me.uv_layers else me.uv_layers[0]
    for p in me.polygons:
        n = p.normal
        a = max(range(3), key=lambda i: abs(n[i]))
        i, j = ((1, 2), (0, 2), (0, 1))[a]
        if e[i] > e[j]:
            i, j = j, i
        for li in p.loop_indices:
            v = me.vertices[me.loops[li].vertex_index].co
            uv.data[li].uv = (v[i] + e[0] * 3.3, v[j] + 0.9)


def box(n, c, d, m, bev=0.006, rot=None, seg=3):
    x, y, z = [k / 2 for k in d]
    v = [(a * x, b * y, e * z) for a in (-1, 1) for b in (-1, 1) for e in (-1, 1)]
    f = [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)]
    me = bpy.data.meshes.new(n)
    me.from_pydata(v, [], f)
    uvbox(me)
    me.materials.append(m)
    o = bpy.data.objects.new(n, me)
    C.objects.link(o)
    o.location = c
    if rot:
        o.rotation_euler = rot
    if bev:
        b = o.modifiers.new("b", "BEVEL")
        b.width = min(bev, min(d) * 0.49)
        b.segments = seg
        b.harden_normals = True
        for p in me.polygons:
            p.use_smooth = True
    return o


def cyl(n, a, b, r, m, r2=None, seg=28, bev=0.002):
    a, b = Vector(a), Vector(b)
    h = (b - a).length
    bpy.ops.mesh.primitive_cone_add(vertices=seg, radius1=r, radius2=r if r2 is None else r2, depth=h, location=(a + b) / 2)
    o = bpy.context.object
    o.name = n
    o.rotation_mode = "QUATERNION"
    o.rotation_quaternion = (b - a).to_track_quat("Z", "Y")
    o.data.materials.append(m)
    for p in o.data.polygons:
        p.use_smooth = len(p.vertices) == 4
    if bev:
        q = o.modifiers.new("b", "BEVEL")
        q.width = min(bev, r * 0.4)
        q.segments = 2
        q.limit_method = "ANGLE"
        q.harden_normals = True
        for p in o.data.polygons:
            p.use_smooth = True
    return o


def tube(n, pts, r, m, cyclic=False, smooth=True):
    c = bpy.data.curves.new(n, "CURVE")
    c.dimensions = "3D"
    c.bevel_depth = r
    c.bevel_resolution = 5
    c.use_fill_caps = True
    s = c.splines.new("NURBS" if smooth else "POLY")
    s.points.add(len(pts) - 1)
    for p, q in zip(s.points, pts):
        p.co = (*q, 1)
    if smooth:
        s.order_u = 3
        s.use_endpoint_u = True
        s.resolution_u = 10
    s.use_cyclic_u = cyclic
    o = bpy.data.objects.new(n, c)
    C.objects.link(o)
    c.materials.append(m)
    return o


def lathe(n, prof, m, loc, seg=48):
    v = []
    f = []
    for i in range(seg):
        a = 2 * math.pi * i / seg
        for r, z in prof:
            v.append((r * math.cos(a), r * math.sin(a), z))
    k = len(prof)
    for i in range(seg):
        for j in range(k - 1):
            f.append((i * k + j, ((i + 1) % seg) * k + j, ((i + 1) % seg) * k + j + 1, i * k + j + 1))
    me = bpy.data.meshes.new(n)
    me.from_pydata(v, [], f)
    me.materials.append(m)
    for p in me.polygons:
        p.use_smooth = True
    o = bpy.data.objects.new(n, me)
    o.location = loc
    C.objects.link(o)
    return o


# materialer
vegg = mat("vegg", "e4ddcf", 0.85, bump=0.5, vev="puss_n.png", sc=(1.6, 1.6))
vegg2 = mat("vegg2", "a9b7ab", 0.8, bump=0.5, vev="puss_n.png", sc=(1.6, 1.6))
hvit = mat("hvit", "f1efea", 0.45)
tre = mat("tre", tex="tre.jpg", r=0.42, sc=(0.55, 0.55), coat=0.15)
gulv = mat("gulv", tex="gulv.jpg", r=0.36, sc=(0.55, 0.55), coat=0.12)
krom = mat("krom", "c9cdd0", 0.22, 1)
plast = mat("plast", "e9eaea", 0.38)
graa = mat("graa", "8c9498", 0.45)
mork = mat("mork", "23282b", 0.4)
lak = mat("lak", "fafaf7", 0.88, bump=0.6, vev="vev_n.png", sc=(5, 5), fabric=0.15)
dyne = mat("dyne", tex="dyne.jpg", r=0.92, vev="vev_n.png", bump=0.5, sc=(5, 5), fabric=0.2)
stol = mat("stol", "7a5b45", 0.93, bump=0.6, vev="vev_n.png", sc=(5, 5), fabric=0.4)
gard = mat("gard", "f7f3ea", 0.95, bump=0.6, vev="vev_n.png", sc=(5, 5))
gard2 = mat("gard2", "8fa197", 0.95, bump=0.6, vev="vev_n.png", sc=(5, 5), fabric=0.2)
glass = mat("glass", "e8f2f4", 0.03)
glass.node_tree.nodes["Principled BSDF"].inputs["Alpha"].default_value = 0.16
vann = mat("saft", "c8542a", 0.08)
vann.node_tree.nodes["Principled BSDF"].inputs["Alpha"].default_value = 0.78
# rom: x -2.1..2.1, y -2.7..1.9 (hodegavl mot +y), z 0..2.6. Vindu i venstre vegg.
X0, X1, Y0, Y1, H = -2.15, 2.0, -3.2, 1.75, 2.6
gu = box("gulv", (0, (Y0 + Y1) / 2, -0.05), (X1 - X0 + 0.4, Y1 - Y0 + 0.4, 0.1), gulv, 0)
box("tak", (0, (Y0 + Y1) / 2, H + 0.05), (X1 - X0 + 0.4, Y1 - Y0 + 0.4, 0.1), mat("tak", "f4f2ec", 0.9), 0)
box("bak1", ((X0 + X1) / 2, Y1 + 0.05, H / 2), (X1 - X0 + 0.2, 0.1, H), vegg, 0)
box("bakned", ((X0 + X1) / 2, Y1 - 0.004, 0.5), (X1 - X0, 0.012, 1.0), vegg2, 0)
box("hoyre", (X1 + 0.05, (Y0 + Y1) / 2, H / 2), (0.1, Y1 - Y0, H), vegg, 0)
box("hned", (X1 - 0.004, (Y0 + Y1) / 2, 0.5), (0.012, Y1 - Y0, 1.0), vegg2, 0)
wy0, wy1, wz0, wz1 = -1.35, 0.75, 0.82, 2.2
box("v1", (X0 - 0.1, (Y0 + wy0) / 2, H / 2), (0.2, wy0 - Y0, H), vegg, 0)
box("v2", (X0 - 0.1, (wy1 + Y1) / 2, H / 2), (0.2, Y1 - wy1, H), vegg, 0)
box("v3", (X0 - 0.1, (wy0 + wy1) / 2, wz0 / 2), (0.2, wy1 - wy0, wz0), vegg, 0)
box("v4", (X0 - 0.1, (wy0 + wy1) / 2, (wz1 + H) / 2), (0.2, wy1 - wy0, H - wz1), vegg, 0)
box("karm", (X0 + 0.05, (wy0 + wy1) / 2, wz0 - 0.015), (0.3, wy1 - wy0 + 0.14, 0.035), hvit, 0.008)
for y in (wy0 + 0.03, (wy0 + wy1) / 2, wy1 - 0.03):
    box("p", (X0 - 0.08, y, (wz0 + wz1) / 2), (0.066, 0.06, wz1 - wz0 - 0.12), hvit, 0.006)
for z in (wz0 + 0.03, wz1 - 0.03):
    box("p", (X0 - 0.08, (wy0 + wy1) / 2, z), (0.07, wy1 - wy0, 0.06), hvit, 0.006)
# utsikt
me = bpy.data.meshes.new("ut")
me.from_pydata([(-6.5, -6, -1.2), (-6.5, 6, -1.2), (-6.5, 6, 5.2), (-6.5, -6, 5.2)], [], [(0, 1, 2, 3)])
uv = me.uv_layers.new()
for i, q in enumerate([(0, 0), (1, 0), (1, 1), (0, 1)]):
    uv.data[i].uv = q
me.materials.append(mat("ut", "000000", 1, tex="utsikt.jpg", emit=3.2))
o = bpy.data.objects.new("ut", me)
C.objects.link(o)
# gulvlist, gripelist, sengepanel
for c, d in [(((X0 + X1) / 2, Y1 - 0.02, 0.05), (X1 - X0, 0.03, 0.1)), ((X1 - 0.02, (Y0 + Y1) / 2, 0.05), (0.03, Y1 - Y0, 0.1))]:
    box("list", c, d, hvit, 0.006)
box("grep", ((X0 + X1) / 2, Y1 - 0.06, 1.0), (X1 - X0 - 0.1, 0.045, 0.13), tre, 0.02)
box("grep", (X1 - 0.06, (Y0 + Y1) / 2, 1.0), (0.045, Y1 - Y0 - 0.2, 0.13), tre, 0.02)


def foldgardin(n, x, y0, y1, z0, z1, m, amp, per):
    nn = 160
    v = []
    f = []
    for i in range(nn + 1):
        t = i / nn
        y = y0 + (y1 - y0) * t
        for j in range(13):
            s = j / 12
            v.append(
                (
                    x + amp * math.sin(t * (y1 - y0) / per * 2 * math.pi + 0.5 * math.sin(t * 9)) * (0.55 + 0.45 * s) + 0.006 * math.sin(t * 40 + s * 5),
                    y + 0.01 * math.sin(s * 6 + t * 20),
                    z1 + (z0 - z1) * s,
                )
            )
    for i in range(nn):
        for j in range(12):
            a = i * 13 + j
            f.append((a, a + 13, a + 14, a + 1))
    me = bpy.data.meshes.new(n)
    me.from_pydata(v, [], f)
    me.materials.append(m)
    for p in me.polygons:
        p.use_smooth = True
    o = bpy.data.objects.new(n, me)
    C.objects.link(o)
    return o


b = gard.node_tree.nodes["Principled BSDF"]
b.inputs["Alpha"].default_value = 0.55
foldgardin("g1", X0 + 0.10, wy0 - 0.05, wy0 + 0.42, 0.12, 2.36, gard, 0.03, 0.1)
foldgardin("g3", X0 + 0.15, wy1 - 0.12, wy1 + 0.34, 0.1, 2.38, gard2, 0.04, 0.115)
foldgardin("g4", X0 + 0.15, wy0 - 0.42, wy0 + 0.02, 0.1, 2.38, gard2, 0.04, 0.115)
cyl("stang", (X0 + 0.13, wy0 - 0.55, 2.41), (X0 + 0.13, wy1 + 0.5, 2.41), 0.013, krom)
# seng: midt x=0, hode ved y=1.6, fot ved y=-.45... lengde 2.05
BX = 0.10
hod = 1.52
fot = -0.56
Z = 0.60
knekk = 0.62
V = math.radians(44)
ramme = mat("ramme", "dfe2e2", 0.35)
box("ramme", (BX, (hod + fot) / 2, 0.36), (0.92, hod - fot, 0.09), ramme, 0.02)
for y in (fot + 0.12, hod - 0.15):
    for x in (-0.38, 0.38):
        cyl("hjul", (BX + x - 0.018, y, 0.065), (BX + x + 0.018, y, 0.065), 0.062, mork)
        box("ben", (BX + x, y, 0.2), (0.05, 0.05, 0.26), graa, 0.01)
    box("tverr", (BX, y, 0.27), (0.8, 0.06, 0.05), graa, 0.01)


def gavl(y, z0, z1):
    box("gavl", (BX, y, (z0 + z1) / 2), (0.96, 0.035, z1 - z0), tre, 0.014)
    tube(
        "gb",
        [(BX - 0.47, y, z0), (BX - 0.47, y, z1 + 0.03), (BX - 0.40, y, z1 + 0.055), (BX + 0.40, y, z1 + 0.055), (BX + 0.47, y, z1 + 0.03), (BX + 0.47, y, z0)],
        0.017,
        krom,
    )


gavl(hod + 0.05, 0.45, 1.16)
gavl(fot - 0.05, 0.40, 0.86)
# madrass i to deler
mad = mat("mad", "eef0ef", 0.85, bump=0.6, vev="vev_n.png", sc=(5, 5))
box("mad1", (BX, (knekk + fot) / 2, Z - 0.075), (0.88, knekk - fot, 0.15), lak, 0.045, seg=6)
Lr = 0.98
cy, cz = knekk + Lr / 2 * math.cos(V), Z - 0.075 + Lr / 2 * math.sin(V)
box("mad2", (BX, cy + 0.03, cz - 0.005), (0.88, Lr, 0.15), lak, 0.045, rot=(V, 0, 0), seg=6)
# sengehest nede på siden mot høyre
for x in (0.475,):
    for z in (0.70, 0.84):
        tube("hest", [(BX + x, 0.95, z - 0.0), (BX + x, 0.05, z)], 0.013, krom)
    for y in (0.12, 0.5, 0.88):
        cyl("hs", (BX + x, y, 0.42), (BX + x, y, 0.84), 0.010, krom)
# nattbord til høyre for sengen
nx, ny = 1.02, 1.33
box("nb", (nx, ny, 0.40), (0.50, 0.44, 0.62), tre, 0.012)
for z in (0.28, 0.55):
    box("nbs", (nx, ny - 0.225, z), (0.46, 0.02, 0.24), mat("tre2", tex="tre.jpg", r=0.4, sc=(0.55, 0.55)), 0.008)
    cyl("kn", (nx - 0.07, ny - 0.25, z), (nx + 0.07, ny - 0.25, z), 0.006, krom)
box("nbt", (nx, ny, 0.725), (0.54, 0.48, 0.03), tre, 0.012)
for sx in (-0.2, 0.2):
    for sy in (-0.17, 0.17):
        cyl("nh", (nx + sx - 0.012, ny + sy, 0.03), (nx + sx + 0.012, ny + sy, 0.03), 0.03, mork)
# lampe, glass, mugge, klokke, briller, bilde
lathe(
    "lf",
    [(0, 0), (0.075, 0), (0.078, 0.008), (0.07, 0.018), (0.014, 0.03), (0.011, 0.06), (0.03, 0.10), (0.04, 0.14), (0.025, 0.19), (0.009, 0.22), (0.009, 0.27)],
    mat("ker", "6f8c86", 0.25, coat=0.6),
    (nx + 0.14, ny + 0.08, 0.74),
)
lathe("ls", [(0.12, 0.24), (0.085, 0.42), (0.083, 0.42), (0.118, 0.24)], mat("skj", "fbe6c2", 0.9, emit=2.6), (nx + 0.14, ny + 0.08, 0.74))
gl = [(0, 0.004), (0.027, 0.004), (0.034, 0.11), (0.0325, 0.11), (0.026, 0.009), (0, 0.009)]
lathe("gls", gl, glass, (nx - 0.13, ny - 0.12, 0.74))
lathe("sf", [(0, 0.0095), (0.0255, 0.0095), (0.0285, 0.05), (0, 0.05)], vann, (nx - 0.13, ny - 0.12, 0.74))
lathe(
    "mug",
    [(0, 0.005), (0.05, 0.005), (0.056, 0.05), (0.047, 0.16), (0.052, 0.20), (0.050, 0.20), (0.045, 0.16), (0.053, 0.05), (0.048, 0.01), (0, 0.01)],
    glass,
    (nx - 0.02, ny + 0.06, 0.74),
)
lathe("mv", [(0, 0.0105), (0.0475, 0.0105), (0.0525, 0.05), (0.0480, 0.12), (0, 0.12)], vann, (nx - 0.02, ny + 0.06, 0.74))
tube("mh", [(nx - 0.068, ny + 0.03, 0.90), (nx - 0.115, ny + 0.0, 0.89), (nx - 0.118, ny + 0.0, 0.82), (nx - 0.072, ny + 0.03, 0.79)], 0.006, glass)


def ramme_(n, c, sz, tex, rot, fr=0.022, pas=0.05, fm=None):
    e = bpy.data.objects.new("e", None)
    C.objects.link(e)
    e.location = c
    e.rotation_euler = rot
    a, b = sz
    L = [
        box(n, (0, 0, (b - fr) / 2), (a, 0.025, fr), fm or tre, 0.004),
        box(n, (0, 0, -(b - fr) / 2), (a, 0.025, fr), fm or tre, 0.004),
        box(n, ((a - fr) / 2, 0, 0), (fr, 0.024, b - 2 * fr), fm or tre, 0.004),
        box(n, (-(a - fr) / 2, 0, 0), (fr, 0.024, b - 2 * fr), fm or tre, 0.004),
        box(n, (0, 0.004, 0), (a - 0.01, 0.01, b - 0.01), mat("pp", "f6f3ec", 0.8), 0),
    ]
    x, z = (a / 2 - fr - pas), (b / 2 - fr - pas)
    me = bpy.data.meshes.new(n)
    me.from_pydata([(-x, -0.003, -z), (x, -0.003, -z), (x, -0.003, z), (-x, -0.003, z)], [], [(0, 1, 2, 3)])
    uv = me.uv_layers.new()
    for i, q in enumerate([(0, 0), (1, 0), (1, 1), (0, 1)]):
        uv.data[i].uv = q
    me.materials.append(mat("b_" + tex, "000000", 0.5, tex=tex))
    o = bpy.data.objects.new(n, me)
    C.objects.link(o)
    for q in L + [o]:
        q.parent = e


ramme_("m1", (1.22, Y1 - 0.03, 1.72), (0.66, 0.50), "maleri1.jpg", (0, 0, 0))
ramme_("m2", (-1.30, Y1 - 0.03, 1.70), (0.42, 0.54), "maleri2.jpg", (0, 0, 0))
ramme_("foto", (nx + 0.0, ny + 0.17, 0.845), (0.15, 0.19), "maleri2.jpg", (-0.2, 0, 0.25), fr=0.012, pas=0.012, fm=mat("messing", "b08d57", 0.3, 1))
box("bok", (nx - 0.0, ny - 0.15, 0.752), (0.13, 0.19, 0.022), mat("bok", "6b2f35", 0.6), 0.003, rot=(0, 0, 0.3))
# sengelampe og ringesnor
box("ltavle", (BX, Y1 - 0.035, 1.60), (0.95, 0.06, 0.10), plast, 0.012)
box("ltl", (BX, Y1 - 0.07, 1.57), (0.8, 0.02, 0.03), mat("ltl", "fff0d6", 0.5, emit=1.2), 0.004)
tube("snor", [(BX + 0.42, Y1 - 0.06, 1.56), (BX + 0.52, Y1 - 0.12, 1.2), (BX + 0.50, Y1 - 0.32, 1.12), (BX + 0.42, Y1 - 0.42, 1.08)], 0.004, mat("snor", "c9ccca", 0.5))
box("kall", (BX + 0.41, Y1 - 0.44, 1.07), (0.035, 0.075, 0.02), plast, 0.008, rot=(0.6, 0.2, 0.2))
cyl("kk", (BX + 0.41, Y1 - 0.452, 1.078), (BX + 0.412, Y1 - 0.458, 1.09), 0.009, mat("rod", "c23b33", 0.35))
# måleapparat på stativ, til venstre for sengen
mx, my = -0.86, 0.86
for i in range(5):
    a = 2 * math.pi * i / 5 + 0.3
    p = (mx + 0.24 * math.cos(a), my + 0.24 * math.sin(a), 0.07)
    tube("st", [(mx, my, 0.11), p], 0.014, graa, smooth=False)
    cyl("sth", (p[0] - 0.01, p[1], 0.03), (p[0] + 0.01, p[1], 0.03), 0.03, mork)
cyl("sts", (mx, my, 0.1), (mx, my, 1.14), 0.014, krom)


def sk(n, c, rotz):
    e = bpy.data.objects.new("skjerm", None)
    C.objects.link(e)
    e.location = c
    e.rotation_euler = (-0.12, 0, rotz)
    L = [box("sk1", (0, 0.03, 0), (0.30, 0.09, 0.24), plast, 0.022, seg=5), box("sk2", (-0.02, -0.017, 0.012), (0.222, 0.006, 0.172), mork, 0.006)]
    for i in range(4):
        L.append(box("kn", (0.118, -0.017, 0.06 - 0.035 * i), (0.026, 0.008, 0.022), mat("kn%d" % i, ["3f8f78", "8c9498", "8c9498", "c9903a"][i], 0.4), 0.004))
    me = bpy.data.meshes.new("sf")
    x, z = 0.103, 0.078
    me.from_pydata(
        [(-x - 0.02, -0.0212, -z + 0.012), (x - 0.02, -0.0212, -z + 0.012), (x - 0.02, -0.0212, z + 0.012), (-x - 0.02, -0.0212, z + 0.012)], [], [(0, 1, 2, 3)]
    )
    uv = me.uv_layers.new()
    for i, q in enumerate([(0, 0), (1, 0), (1, 1), (0, 1)]):
        uv.data[i].uv = q
    me.materials.append(mat("sf", "000000", 0.2, tex="maaler.png", emit=1.6))
    o = bpy.data.objects.new("sf", me)
    C.objects.link(o)
    for q in L + [o]:
        q.parent = e


sk("m", (mx, my - 0.02, 1.24), 0.42)
tube("kurvk", [(mx - 0.13, my - 0.12, 0.86), (mx + 0.13, my - 0.12, 0.86), (mx + 0.13, my + 0.02, 0.86), (mx - 0.13, my + 0.02, 0.86)], 0.005, krom, True, False)
tube("kurvk", [(mx - 0.12, my - 0.11, 0.76), (mx + 0.12, my - 0.11, 0.76), (mx + 0.12, my + 0.01, 0.76), (mx - 0.12, my + 0.01, 0.76)], 0.005, krom, True, False)
for i in range(9):
    x = mx - 0.12 + 0.03 * i
    tube("kv", [(x * 1.0, my - 0.12, 0.86), (x, my - 0.11, 0.76)], 0.0022, krom, smooth=False)
cyl("mans", (mx - 0.06, my - 0.06, 0.81), (mx + 0.07, my - 0.05, 0.81), 0.042, mat("mans", "2f4a63", 0.9, bump=0.6, vev="vev_n.png", sc=(5, 5)))
tube(
    "slange",
    [(mx + 0.12, my - 0.04, 1.18), (mx + 0.22, my - 0.10, 1.02), (mx + 0.20, my - 0.16, 0.84), (mx + 0.10, my - 0.13, 0.78), (mx + 0.06, my - 0.05, 0.82)],
    0.0055,
    mork,
)


# lenestol ved vinduet
def stol_(c, r):
    e = bpy.data.objects.new("stol", None)
    C.objects.link(e)
    e.location = c
    e.rotation_euler = (0, 0, r)
    L = [box("s", (0, 0, 0.40), (0.58, 0.56, 0.16), stol, 0.05, seg=6), box("s", (0, 0.27, 0.74), (0.58, 0.15, 0.66), stol, 0.06, rot=(-0.2, 0, 0), seg=6)]
    for x in (-0.33, 0.33):
        L += [box("s", (x, -0.02, 0.60), (0.055, 0.60, 0.035), tre, 0.015)]
        for y in (-0.26, 0.24):
            L += [cyl("sb", (x, y, 0), (x, y * 0.95, 0.59), 0.016, tre, 0.022)]
    for q in L:
        q.parent = e


stol_((-1.45, 1.05, 0), 0.95)
# plante i karmen
lathe("pt", [(0, 0), (0.05, 0), (0.068, 0.11), (0.062, 0.11), (0.05, 0.02), (0, 0.02)], mat("potte", "c8c2b4", 0.6), (X0 + 0.08, -0.25, wz0 + 0.003))
bl = mat("blad", "3f6b3d", 0.5, sss=0.1)
for i in range(26):
    a = random.random() * 6.28
    l = random.uniform(0.10, 0.24)
    t = random.uniform(0.2, 1.0)
    pts = []
    v = []
    f = []
    d = Vector((math.cos(a), math.sin(a), 0))
    s = Vector((-d.y, d.x, 0))
    for j in range(8):
        q = j / 7
        c = Vector((X0 + 0.08, -0.25, wz0 + 0.11)) + d * l * q * t + Vector((0, 0, l * (q - 0.55 * q * q * t)))
        ww = 0.017 * math.sin(math.pi * min(1, q * 0.93 + 0.05))
        v += [c - s * ww, c + Vector((0, 0, -0.004)), c + s * ww]
    for j in range(7):
        k = j * 3
        f += [(k, k + 1, k + 4, k + 3), (k + 1, k + 2, k + 5, k + 4)]
    me = bpy.data.meshes.new("bl")
    me.from_pydata(v, [], f)
    me.materials.append(bl)
    for p in me.polygons:
        p.use_smooth = True
    C.objects.link(bpy.data.objects.new("bl", me))
# ---------------- pasienten
before = set(bpy.data.objects)
bpy.ops.import_scene.fbx(filepath=str(AVATARER / VALG["fil"]))
new = [o for o in bpy.data.objects if o not in before]
arm = [o for o in new if o.type == "ARMATURE"][0]
kr = [o for o in new if o.type == "MESH"][0]
kr.name = "Pasient"
bpy.context.view_layer.update()
if arm.animation_data:
    arm.animation_data_clear()


def pm(name, col, nor, alpha=False, hud=None, sss=0, r=0.5):
    x = bpy.data.materials.new(name)
    x.use_nodes = True
    N = x.node_tree.nodes
    L = x.node_tree.links
    b = N["Principled BSDF"]
    img = lambda f, nc=False: (
        lambda t: (setattr(t, "image", bpy.data.images.load(T + f, check_existing=True)), nc and setattr(t.image.colorspace_settings, "name", "Non-Color"), t)[-1]
    )(N.new("ShaderNodeTexImage"))
    t = img(col)
    L.new(t.outputs[0], b.inputs["Base Color"])
    b.inputs["Roughness"].default_value = r
    b.inputs["Specular IOR Level"].default_value = 0.4
    if alpha:
        L.new(t.outputs[1], b.inputs["Alpha"])
    nm = None
    if nor:
        n = img(nor, True)
        nm = N.new("ShaderNodeNormalMap")
        nm.inputs[0].default_value = 1.0
        L.new(n.outputs[0], nm.inputs[1])
        L.new(nm.outputs[0], b.inputs["Normal"])
    if sss:
        b.inputs["Subsurface Radius"].default_value = (1, 0.35, 0.2)
        b.inputs["Subsurface Scale"].default_value = 0.006
        if hud:
            h = img(hud, True)
            L.new(h.outputs[0], b.inputs["Subsurface Weight"])
        else:
            b.inputs["Subsurface Weight"].default_value = sss
    return x


for sl in kr.material_slots:
    n = sl.material.name
    sl.material = (
        pm("kropp", ID + "_kropp.jpg", ID + "_kropp_n.png", hud=ID + "_kropp_hud.png", sss=0.5, r=0.8)
        if "body" in n
        else (
            pm("hode", ID + "_hode.jpg", ID + "_hode_n.png", sss=0.35, r=0.47)
            if "head" in n
            else pm("briller", ID + "_briller.png", None, alpha=True, r=0.25) if "glass" in n else pm("haar", ID + "_haar.png", None, alpha=True, r=0.6)
        )
    )
K = kr.data.shape_keys.key_blocks


def key(n, v):
    if n in K:
        K[n].slider_min = -1
        K[n].value = v


for n, v in VALG["trekk"].items():
    key(n, v)
# positurer: sikt et bein i en retning i rommet
arm.rotation_mode = "XYZ"
W0 = arm.matrix_world.copy()
hofte = (W0 @ arm.pose.bones["Bip01 Pelvis"].matrix).translation.copy()
lean = math.pi / 2 - V - 0.05
arm.matrix_world = Matrix.Translation((BX, knekk - 0.14, Z + 0.135)) @ Matrix.Rotation(-lean, 4, "X") @ Matrix.Translation(-hofte) @ W0
bpy.context.view_layer.update()


def rot(b, q):
    p = arm.pose.bones["Bip01 " + b]
    m = arm.matrix_world @ p.matrix
    t = m.translation.copy()
    p.matrix = arm.matrix_world.inverted() @ (Matrix.Translation(t) @ q.to_matrix().to_4x4() @ Matrix.Translation(-t) @ m)
    bpy.context.view_layer.update()


def pos(b):
    return (arm.matrix_world @ arm.pose.bones["Bip01 " + b].matrix).translation.copy()


def aim(b, barn, maal):
    a = pos(barn) - pos(b)
    rot(b, a.rotation_difference(Vector(maal) - pos(b)))


def dreh(b, ax, g):
    rot(b, Quaternion(Vector(ax), math.radians(g)))


dreh("Spine1", (1, 0, 0), 6)
dreh("Spine2", (1, 0, 0), 7)
dreh("Neck", (1, 0, 0), 9)
dreh("Head", (1, 0, 0), VALG["nikk"])
dreh("Head", (0, 0, 1), VALG["snu"])
dreh("Head", (0, 1, 0), VALG["tilt"])
for s, sx in (("L", 1), ("R", -1)):
    h = pos(s + " Thigh")
    k = h + Vector((sx * 0.04, -0.42, 0.10))
    aim(s + " Thigh", s + " Calf", k)
    aim(s + " Calf", s + " Foot", pos(s + " Calf") + Vector((0, -0.42, -0.12)))
    dreh(s + " Foot", (1, 0, 0), 35)
bpy.context.view_layer.update()
print("hode", pos("Head"))
kr.modifiers.new("sub", "SUBSURF").render_levels = 1
kr.modifiers["sub"].levels = 1
for p in kr.data.polygons:
    p.use_smooth = True
hodepos = pos("Head")
# ---------------- dyne og pute: tøysimulering
dg = bpy.context.evaluated_depsgraph_get()
ev = kr.evaluated_get(dg)
cm = bpy.data.meshes.new_from_object(ev)
cm.transform(kr.matrix_world)
bm = bmesh.new()
bm.from_mesh(cm)
vg = {g.index: g.name for g in kr.vertex_groups}
dl = bm.verts.layers.deform.active
arm_i = {
    i
    for i, n in vg.items()
    if any(k in n for k in ("UpperArm", "Forearm", "Hand", "Finger", "Head", "Eye", "Mouth", "Jaw", "Lip", "Cheek", "brow", "Nose", "Tongue", "Mass", "Can", "lip"))
}
bm.verts.ensure_lookup_table()
if dl:
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if sum(w for g, w in v[dl].items() if g in arm_i) > 0.45], context="VERTS")
cm2 = bpy.data.meshes.new("kol")
bm.to_mesh(cm2)
ko = bpy.data.objects.new("kol", cm2)
C.objects.link(ko)
kb = box("kolm", (BX, (knekk + fot) / 2 - 0.03, Z - 0.09), (0.90, knekk - fot + 0.12, 0.17), lak, 0.04)
kb2 = box("kolm2", (BX, cy + 0.03, cz - 0.02), (0.90, Lr, 0.15), lak, 0.04, rot=(V, 0, 0))
for o in (ko, kb, kb2):
    o.modifiers.new("c", "COLLISION")
    o.collision.thickness_outer = 0.012
    o.collision.cloth_friction = 40
    o.hide_render = True


def rutenett(n, x0, x1, y0, y1, z, nx_, ny_, m):
    v = [(x0 + (x1 - x0) * i / nx_, y0 + (y1 - y0) * j / ny_, z(x0 + (x1 - x0) * i / nx_, y0 + (y1 - y0) * j / ny_)) for j in range(ny_ + 1) for i in range(nx_ + 1)]
    f = [(j * (nx_ + 1) + i, j * (nx_ + 1) + i + 1, (j + 1) * (nx_ + 1) + i + 1, (j + 1) * (nx_ + 1) + i) for j in range(ny_) for i in range(nx_)]
    me = bpy.data.meshes.new(n)
    me.from_pydata(v, [], f)
    uv = me.uv_layers.new()
    for p in me.polygons:
        for li in p.loop_indices:
            q = v[me.loops[li].vertex_index]
            uv.data[li].uv = ((q[0] - x0) * 0.9, (q[1] - y0) * 0.9)
        p.use_smooth = True
    me.materials.append(m)
    o = bpy.data.objects.new(n, me)
    C.objects.link(o)
    return o


topp = 0.66
dy = rutenett(
    "Dyne",
    BX - 0.72,
    BX + 0.72,
    fot + 0.0,
    topp,
    lambda x, y: Z + 0.30 + max(0, (y - 0.18)) * 0.70 + 0.004 * math.sin(x * 23 + y * 9) + 0.003 * math.sin(y * 31),
    72,
    58,
    dyne,
)
cl = dy.modifiers.new("cl", "CLOTH")
s = cl.settings
s.quality = 4
s.mass = 0.45
s.tension_stiffness = 12
s.compression_stiffness = 12
s.shear_stiffness = 6
s.bending_stiffness = 1.2
s.air_damping = 2
cl.collision_settings.distance_min = 0.012
cl.collision_settings.use_self_collision = False
cl.collision_settings.self_distance_min = 0.012
cl.collision_settings.collision_quality = 2
nf = 40
S.frame_end = nf
cl.point_cache.frame_end = nf
for f in range(1, nf + 1):
    S.frame_set(f)
dg = bpy.context.evaluated_depsgraph_get()
fm = bpy.data.meshes.new_from_object(dy.evaluated_get(dg))
dy.modifiers.clear()
dy.data = fm


def ik(s, maal, pol):
    A = pos(s + " UpperArm")
    l1 = (pos(s + " Forearm") - A).length
    l2 = (pos(s + " Hand") - pos(s + " Forearm")).length
    d = maal - A
    D = min(d.length, (l1 + l2) * 0.995)
    d.normalize()
    x = (l1 * l1 - l2 * l2 + D * D) / (2 * D)
    h = math.sqrt(max(0, l1 * l1 - x * x))
    p = pol - d * pol.dot(d)
    p.normalize()
    E = A + d * x + p * h
    aim(s + " UpperArm", s + " Forearm", E)
    aim(s + " Forearm", s + " Hand", maal)


dyv = [dy.matrix_world @ v.co for v in dy.data.vertices]


def hoyde(x, y, r=0.05):
    return max([v.z for v in dyv if (v.x - x) ** 2 + (v.y - y) ** 2 < r * r] or [Z + 0.2])


for s, (x, y, fr) in {"R": (BX - 0.13, 0.40, (0.16, -0.13)), "L": (BX + 0.15, 0.36, (-0.16, -0.12))}.items():
    h = hoyde(x, y) + 0.062
    ik(s, Vector((x, y, h)), Vector((0.55 if s == "L" else -0.55, 0.25, -1)))
    fx, fy = x + fr[0], y + fr[1]
    f = Vector((fx, fy, hoyde(fx, fy) + 0.055 + (0.03 if s == "L" and 0 else 0)))
    print(s, h, f, pos(s + " Forearm"))
    aim(s + " Hand", s + " Finger2", pos(s + " Hand") + (f - pos(s + " Hand")).normalized() * 0.1)
    ax = (pos(s + " Finger2") - pos(s + " Hand")).normalized()
    side = pos(s + " Finger1") - pos(s + " Finger4")
    side -= ax * side.dot(ax)
    want = Vector((-1 if s == "L" else 1, -0.35, 0.25))
    want = want - ax * want.dot(ax)
    ang = side.angle(want)
    sg = 1 if side.cross(want).dot(ax) > 0 else -1
    rot(s + " Hand", Quaternion(ax, sg * ang))
    ax2 = (pos(s + " Finger4") - pos(s + " Finger1")).normalized() * (1 if s == "L" else -1)
    for f_ in range(1, 5):
        for j, g in (("", 8 + 3 * f_), ("1", 18), ("2", 12)):
            rot(f"{s} Finger{f_}{j}", Quaternion(ax2, math.radians(g)))
bpy.context.view_layer.update()
so = dy.modifiers.new("so", "SOLIDIFY")
so.thickness = 0.034
so.offset = 1
so.use_rim = True
su = dy.modifiers.new("su", "SUBSURF")
su.levels = su.render_levels = 2
tx = bpy.data.textures.new("dt", "CLOUDS")
tx.noise_scale = 0.16
di = dy.modifiers.new("d", "DISPLACE")
di.texture = tx
di.strength = 0.018
di.mid_level = 0.5


# brettet kant på dynen (lys)
# pute: superellipsoide med bulk etter hodet
def pute(n, c, d, rx, m, dent):
    bpy.ops.mesh.primitive_cube_add(size=2)
    o = bpy.context.object
    o.name = n
    me = o.data
    bm = bmesh.new()
    bm.from_mesh(me)
    bmesh.ops.subdivide_edges(bm, edges=bm.edges[:], cuts=30, use_grid_fill=True)
    for v in bm.verts:
        x, y, z = v.co
        e = (1 - abs(x) ** 2.2) * (1 - abs(y) ** 2.2)
        t = max(0, e) ** 0.62
        nz = noise.noise(Vector((x * 2.2, y * 2.2, z))) * 0.10 + noise.noise(Vector((x * 6, y * 6, z * 2))) * 0.05 * (1.2 - e)
        zz = z * (t * (0.95) + 0.03) + nz * t
        if z > 0:
            zz -= dent * math.exp(-((x - 0.0) ** 2 / 0.10 + (y + 0.05) ** 2 / 0.22))
        cr = 1 - 0.05 * (1 - abs(y) ** 2) * abs(x) ** 6
        v.co = Vector((x * cr * d[0] / 2, y * (1 - 0.06 * (1 - x * x) * abs(y) ** 6) * d[1] / 2, zz * d[2] / 2))
    bm.to_mesh(me)
    bm.free()
    me.materials.append(m)
    for p in me.polygons:
        p.use_smooth = True
    o.location = c
    o.rotation_euler = (rx, 0, 0)
    q = o.modifiers.new("s", "SUBSURF")
    q.levels = q.render_levels = 1
    return o


n_ = Vector((0, -math.sin(V), math.cos(V)))
l_ = Vector((0, math.cos(V), math.sin(V)))
hb = hodepos + Vector((0, 0.12, 0.06))
pb = Vector((BX, knekk + 0.03, Z)) + l_ * 0.70 + n_ * 0.075
pute("Pute1", pb, (0.70, 0.48, 0.30), V, lak, 0.35)
pute("Pute2", pb + n_ * 0.11 + l_ * 0.04, (0.66, 0.44, 0.27), V + 0.10, lak, 0.60)


# ---------------- lys
def area(n, loc, maal, sx, sy, e, col):
    l = bpy.data.lights.new(n, "AREA")
    l.shape = "RECTANGLE"
    l.size = sx
    l.size_y = sy
    l.energy = e
    l.color = col
    o = bpy.data.objects.new(n, l)
    o.location = loc
    o.rotation_euler = (Vector(maal) - Vector(loc)).to_track_quat("-Z", "Y").to_euler()
    C.objects.link(o)
    o.visible_camera = False
    return o


area("vindu", (X0 - 0.35, -0.3, 1.65), (BX, 0.4, 0.9), 1.9, 1.3, 120, (1, 0.94, 0.86))
area("tak", (0.1, -1.5, 2.5), (0.1, -0.3, 0.8), 1.6, 1.2, 22, (1, 0.93, 0.84))
p = bpy.data.lights.new("lp", "POINT")
p.energy = 7
p.color = (1, 0.72, 0.42)
p.shadow_soft_size = 0.05
o = bpy.data.objects.new("lp", p)
o.location = (nx + 0.14, ny + 0.08, 1.08)
C.objects.link(o)
sun = bpy.data.lights.new("sol", "SUN")
sun.energy = 2.6
sun.angle = 0.02
sun.color = (1, 0.86, 0.68)
o = bpy.data.objects.new("sol", sun)
o.rotation_euler = Vector((1, 0.42, -0.42)).to_track_quat("-Z", "Y").to_euler()
C.objects.link(o)
bpy.data.objects["ut"].visible_shadow = False
# ---------------- kamera
hodem = hodepos + Vector((0, -0.05, 0.08))
cams = {
    "rom": ((1.45, -2.35, 1.62), (-0.42, 0.62, 0.86), 25),
    "samtale": ((-0.30, -0.60, 1.42), tuple(hodem + Vector((0.27, 0, -0.17))), 40),
    "hode": (tuple(hodem + Vector((-0.28, -0.95, 0.10))), tuple(hodem), 75),
}
S.render.engine = "CYCLES"
S.cycles.use_denoising = True
S.cycles.use_adaptive_sampling = True
S.cycles.adaptive_threshold = 0.03
S.cycles.max_bounces = 7
S.cycles.transparent_max_bounces = 12
S.cycles.caustics_reflective = False
S.cycles.caustics_refractive = False
S.view_settings.view_transform = "AgX"
S.view_settings.look = "AgX - Medium High Contrast"
S.view_settings.exposure = 0.05
S.render.resolution_x = 1920
S.render.resolution_y = 1080
S["hode"] = list(hodem)
for n, (l, t, f) in cams.items():
    c = bpy.data.cameras.new(n)
    c.lens = f
    c.clip_start = 0.02
    o = bpy.data.objects.new("kam_" + n, c)
    o.location = l
    o.rotation_euler = (Vector(t) - Vector(l)).to_track_quat("-Z", "Y").to_euler()
    C.objects.link(o)
    c.dof.use_dof = True
    c.dof.focus_distance = (hodem - Vector(l)).length
    c.dof.aperture_fstop = 5.6 if n == "rom" else 3.2

if ID == "leif":  # slipset hører ikke hjemme på et sykehjem
    bm = bmesh.new()
    bm.from_mesh(kr.data)
    u = bm.loops.layers.uv.active
    bmesh.ops.delete(
        bm,
        geom=[f for f in bm.faces if "kropp" in kr.material_slots[f.material_index].material.name and all(0.34 < l[u].uv.x < 0.66 and l[u].uv.y < 0.17 for l in f.loops)],
        context="FACES",
    )
    bm.to_mesh(kr.data)
    bm.free()
bpy.ops.wm.save_as_mainfile(filepath=str(UT / f"{ID}.blend"))
