# Lager skrivebordsbakgrunnen (fjord i skumring).  blender -b -P bakgrunn.py -- ut.png
import bpy, sys, math
from mathutils import noise, Vector
ut = sys.argv[sys.argv.index("--") + 1]
bpy.ops.wm.read_factory_settings(use_empty=True)
S = bpy.context.scene

def mat(navn, farge, ru=0.9, metall=0.0, glod=None, styrke=0):
    m = bpy.data.materials.new(navn); m.use_nodes = True
    b = m.node_tree.nodes["Principled BSDF"]
    b.inputs["Base Color"].default_value = (*farge, 1); b.inputs["Roughness"].default_value = ru
    b.inputs["Metallic"].default_value = metall
    if glod: b.inputs["Emission Color"].default_value = (*glod, 1); b.inputs["Emission Strength"].default_value = styrke
    return m

# Terreng: fjord i midten, høye fjell på sidene og i bunnen
N, B, L = 420, 60.0, 90.0
v, f = [], []
for j in range(N):
    for i in range(N):
        x = (i / (N - 1) - .5) * B; y = j / (N - 1) * L
        midt = 3.0 * math.sin(y * .075) + 1.5 * math.sin(y * .19 + 1)
        d = abs(x - midt)
        vegg = max(0, d - 3.2 - y * .02) / 8
        p = Vector((x * .13, y * .11, 3.7))
        r = noise.ridged_multi_fractal(p, 1.0, 2.1, 6, 1.0, 2.0)
        z = -0.6 + min(vegg, 1.5) ** .8 * (2.2 + 3.4 * r)
        z += max(0, (y - 62) / 14) * (1.5 + 2.2 * r) * (1 if d < 9 else .5)
        z += .10 * noise.fractal(Vector((x * 1.7, y * 1.7, 0)), 1, 2, 4)
        v.append((x, y, z))
for j in range(N - 1):
    for i in range(N - 1):
        a = j * N + i; f.append((a, a + 1, a + N + 1, a + N))
me = bpy.data.meshes.new("t"); me.from_pydata(v, [], f)
for p in me.polygons: p.use_smooth = True
t = bpy.data.objects.new("t", me); S.collection.objects.link(t)
m = bpy.data.materials.new("fjell"); m.use_nodes = True
nt = m.node_tree; b = nt.nodes["Principled BSDF"]; b.inputs["Roughness"].default_value = .95
geo = nt.nodes.new("ShaderNodeNewGeometry"); sep = nt.nodes.new("ShaderNodeSeparateXYZ"); nt.links.new(geo.outputs["Normal"], sep.inputs[0])
pos = nt.nodes.new("ShaderNodeSeparateXYZ"); nt.links.new(geo.outputs["Position"], pos.inputs[0])
nz = nt.nodes.new("ShaderNodeTexNoise"); nz.inputs["Scale"].default_value = 1.3; nz.inputs["Detail"].default_value = 8
def math_(op, a, c):
    n = nt.nodes.new("ShaderNodeMath"); n.operation = op
    for k, x in enumerate((a, c)):
        if isinstance(x, (int, float)): n.inputs[k].default_value = x
        else: nt.links.new(x, n.inputs[k])
    return n.outputs[0]
h = math_("ADD", math_("MULTIPLY", pos.outputs[2], .22), math_("MULTIPLY", nz.outputs["Fac"], .9))
h = math_("ADD", h, math_("MULTIPLY", sep.outputs[2], .9))
ramp = nt.nodes.new("ShaderNodeValToRGB"); nt.links.new(math_("MULTIPLY", h, .42), ramp.inputs[0])
e = ramp.color_ramp.elements
e[0].position = .50; e[0].color = (.018, .035, .03, 1); e[1].position = .86; e[1].color = (.75, .82, .95, 1)
q = e.new(.70); q.color = (.075, .08, .10, 1)
nt.links.new(ramp.outputs[0], b.inputs["Base Color"]); me.materials.append(m)

# Vann
bpy.ops.mesh.primitive_plane_add(size=300, location=(0, 60, 0)); w = bpy.context.object
wm = mat("vann", (.01, .03, .05), .06); w.data.materials.append(wm)
wn = wm.node_tree; tx = wn.nodes.new("ShaderNodeTexNoise"); tx.inputs["Scale"].default_value = 60; mp = wn.nodes.new("ShaderNodeMapping"); co = wn.nodes.new("ShaderNodeTexCoord")
mp.inputs["Scale"].default_value = (1, 3, 1); wn.links.new(co.outputs["Generated"], mp.inputs[0]); wn.links.new(mp.outputs[0], tx.inputs["Vector"])
bu = wn.nodes.new("ShaderNodeBump"); bu.inputs["Strength"].default_value = .10; wn.links.new(tx.outputs["Fac"], bu.inputs["Height"]); wn.links.new(bu.outputs[0], wn.nodes["Principled BSDF"].inputs["Normal"])

# Rorbuer med lys i vinduene
rod = mat("rod", (.35, .03, .02)); tak = mat("tak", (.03, .03, .035)); lys = mat("lys", (1, .6, .2), glod=(1, .55, .18), styrke=14); hvit = mat("hvit", (.7, .7, .7))
def kloss(x, y, z, a, b_, c, m, rz=0):
    bpy.ops.mesh.primitive_cube_add(size=1, location=(x, y, z), rotation=(0, 0, rz)); o = bpy.context.object; o.scale = (a, b_, c); o.data.materials.append(m); return o
def hytte(x, y, s, rz):
    kloss(x, y, .34 * s, 1.0 * s, .8 * s, .6 * s, rod, rz)
    me = bpy.data.meshes.new("tak"); a, b_, c0, c1 = .56 * s, .48 * s, .62 * s, 1.02 * s
    me.from_pydata([(-a, -b_, c0), (a, -b_, c0), (a, b_, c0), (-a, b_, c0), (0, -b_, c1), (0, b_, c1)], [], [(0, 1, 4), (2, 3, 5), (1, 2, 5, 4), (3, 0, 4, 5), (0, 3, 2, 1)])
    o = bpy.data.objects.new("tak", me); o.location = (x, y, 0); o.rotation_euler[2] = rz; me.materials.append(tak); S.collection.objects.link(o)
    for dx in (-.25, .22):
        c, si = math.cos(rz), math.sin(rz); lx, ly = dx * s, -.41 * s
        kloss(x + lx * c - ly * si, y + lx * si + ly * c, .38 * s, .24 * s, .02, .22 * s, hvit, rz)
        ly = -.42 * s; kloss(x + lx * c - ly * si, y + lx * si + ly * c, .38 * s, .17 * s, .03, .16 * s, lys, rz)
    kloss(x, y, .0, 1.3 * s, 1.1 * s, .08, tak, rz)
for a in ((2.6, 11.5, .95, -.25), (3.9, 13.2, .9, -.35), (4.6, 15.6, .95, -.3), (-3.3, 24, 1.0, .4)): hytte(*a)

# Himmel: skumring med varmt lys bak fjellet
W = bpy.data.worlds.new("w"); S.world = W; W.use_nodes = True; wt = W.node_tree; bg = wt.nodes["Background"]
tc = wt.nodes.new("ShaderNodeTexCoord"); sx = wt.nodes.new("ShaderNodeSeparateXYZ"); wt.links.new(tc.outputs["Generated"], sx.inputs[0])
rr = wt.nodes.new("ShaderNodeValToRGB"); wt.links.new(sx.outputs[2], rr.inputs[0]); wt.links.new(rr.outputs[0], bg.inputs[0])
e = rr.color_ramp.elements; e[0].position = 0; e[0].color = (1.0, .42, .16, 1); e[1].position = .62; e[1].color = (.012, .03, .10, 1)
for p, c in ((.08, (.95, .34, .22, 1)), (.17, (.50, .20, .34, 1)), (.30, (.12, .11, .32, 1))): e.new(p).color = c
bg.inputs[1].default_value = .9
bpy.ops.object.light_add(type="SUN", rotation=(math.radians(68), 0, math.radians(215))); bpy.context.object.data.energy = 2.4; bpy.context.object.data.color = (1, .55, .32); bpy.context.object.data.angle = .02
bpy.ops.object.light_add(type="SUN", rotation=(math.radians(50), 0, math.radians(-30))); bpy.context.object.data.energy = .55; bpy.context.object.data.color = (.45, .6, 1)

cam = bpy.data.objects.new("c", bpy.data.cameras.new("c")); S.collection.objects.link(cam); S.camera = cam
cam.location = (-.6, .5, 2.3); cam.rotation_euler = (math.radians(92.5), 0, math.radians(-3)); cam.data.lens = 27
S.render.engine = "CYCLES"; S.cycles.device = "CPU"; S.cycles.samples = 48; S.cycles.use_denoising = False
S.render.resolution_x, S.render.resolution_y = 1024, 768
S.view_settings.view_transform = "AgX"; S.view_settings.look = "AgX - Medium High Contrast"
S.render.filepath = ut; bpy.ops.render.render(write_still=True)
