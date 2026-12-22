# Lager ikonene som små isometriske 3D-modeller.  blender -b -P ikoner.py -- utmappe
import bpy, sys, math
ut = sys.argv[sys.argv.index("--") + 1]
bpy.ops.wm.read_factory_settings(use_empty=True)
S = bpy.context.scene
M = {}
def mat(h, ru=.5, glod=0):
    k = (h, ru, glod)
    if k in M: return M[k]
    m = bpy.data.materials.new(h); m.use_nodes = True; b = m.node_tree.nodes["Principled BSDF"]
    c = [((int(h[i:i + 2], 16) / 255) ** 2.2) for i in (0, 2, 4)]
    b.inputs["Base Color"].default_value = (*c, 1); b.inputs["Roughness"].default_value = ru
    if glod: b.inputs["Emission Color"].default_value = (*c, 1); b.inputs["Emission Strength"].default_value = glod
    M[k] = m; return m
def kloss(x, y, z, a, b, c, h, rot=(0, 0, 0), fas=.03, **k):
    bpy.ops.mesh.primitive_cube_add(size=1, location=(x, y, z), rotation=rot); o = bpy.context.object; o.scale = (a, b, c)
    bpy.ops.object.transform_apply(location=False, rotation=False)
    if fas: q = o.modifiers.new("b", "BEVEL"); q.width = fas; q.segments = 2
    o.data.materials.append(mat(h, **k)); return o
def flate(p, h, **k):
    me = bpy.data.meshes.new("f"); me.from_pydata(p, [], [tuple(range(len(p)))]); o = bpy.data.objects.new("f", me); me.materials.append(mat(h, **k)); S.collection.objects.link(o); return o
def sylinder(x, y, z, r, d, h, rot=(0, 0, 0), **k):
    bpy.ops.mesh.primitive_cylinder_add(radius=r, depth=d, location=(x, y, z), rotation=rot, vertices=48); o = bpy.context.object; o.data.materials.append(mat(h, **k)); return o

def megler():
    kloss(0, 0, .08, 1.9, .9, .16, "8a5a2c")
    kloss(0, .1, .95, 1.8, .16, 1.5, "20505a"); kloss(0, .0, .95, 1.6, .08, 1.3, "0d2a30", fas=0)
    for x, h, c in ((-.55, .45, "e0564a"), (-.18, .70, "f2c14e"), (.19, .62, "e0564a"), (.56, 1.05, "57c785")):
        kloss(x, -.12, .36 + h / 2, .24, .12, h, c, glod=.25)
def nyheter():
    for i, r in enumerate((.10, -.05, .0)):
        kloss(0, 0, .10 + i * .14, 1.55, 1.9, .10, "e9e4d4", rot=(0, 0, r), fas=.02)
    z = .435
    kloss(0, .68, z, 1.25, .26, .01, "23262b", fas=0)
    kloss(-.33, .12, z, .60, .62, .01, "4f7f9a", fas=0)
    for k in range(5): kloss(.36, .36 - k * .14, z, .52, .05, .01, "6a6a66", fas=0)
    for k in range(3): kloss(0, -.42 - k * .14, z, 1.25, .05, .01, "6a6a66", fas=0)
def epost():
    kloss(0, 0, .75, 1.9, .14, 1.3, "f3ead2", rot=(math.radians(-12), 0, 0))
    r = math.radians(-12); f = lambda x, z, y=-.085: (x, y * math.cos(r) - (z - .75) * math.sin(r) , .75 + (z - .75) * math.cos(r) + y * math.sin(r))
    flate([f(-.95, 1.4), f(0, .62), f(.95, 1.4)], "d9c79c"); 
    flate([f(-.95, 1.4, -.10), f(0, .70, -.10), f(.95, 1.4, -.10)], "fff8e4")
    sylinder(*f(0, .74, -.13), .19, .08, "c8322b", rot=(math.radians(78), 0, 0))
def butikk():
    kloss(0, 0, .55, 1.5, 1.2, 1.05, "c08a4e", fas=.02)
    kloss(0, 0, 1.085, 1.5, .22, .02, "e6cf9a", fas=0); kloss(0, -.605, .88, .22, .02, .42, "e6cf9a", fas=0)
    for s in (-1, 1): kloss(s * .95, 0, 1.2, .5, 1.2, .04, "d19c60", rot=(0, s * .5, 0), fas=.01)
    kloss(0, .05, 1.42, .74, .10, .74, "2f6fb3", rot=(math.radians(-8), math.radians(10), 0)); kloss(.05, -.02, 1.62, .36, .05, .26, "d8dde2", rot=(math.radians(-8), math.radians(10), 0), fas=0)
    kloss(-.42, -.612, .34, .34, .02, .26, "c8322b", fas=0)
def maskin():
    kloss(0, .1, .20, 1.7, 1.3, .36, "d8cfb8"); kloss(.42, -.56, .24, .6, .03, .08, "5b564b", fas=0); kloss(-.6, -.56, .24, .10, .03, .06, "57c785", fas=0, glod=2)
    kloss(0, .15, 1.0, 1.45, 1.05, 1.15, "e2dac4", fas=.08); kloss(0, -.40, 1.04, 1.14, .04, .84, "3a372f", fas=.02); kloss(0, -.425, 1.04, 1.02, .02, .74, "1f8a8c", fas=0, glod=.7)
def disk():
    kloss(0, 0, .8, 1.5, .12, 1.5, "27303a", rot=(math.radians(-12), 0, 0)); kloss(0, -.02, 1.24, .8, .12, .5, "c9ced4", rot=(math.radians(-12), 0, 0), fas=.01); kloss(.18, -.05, 1.24, .16, .10, .34, "27303a", rot=(math.radians(-12), 0, 0), fas=0); kloss(0, -.13, .5, 1.1, .05, .6, "f3ead2", rot=(math.radians(-12), 0, 0), fas=.01)
    for k in range(3): kloss(0, -.19 + k * .03, .36 + k * .14, .9, .02, .03, "c8322b" if k == 2 else "7a8a96", rot=(math.radians(-12), 0, 0), fas=0)

def modem():
    kloss(0, 0, .30, 2.0, 1.3, .42, "3b3f45", fas=.07); kloss(0, -.66, .30, 1.7, .02, .22, "191b1e", fas=0)
    for k in range(6): kloss(-.7 + k * .2, -.675, .30, .09, .02, .06, "ff4a36" if k != 2 else "57c785", fas=0, glod=3)
    kloss(.62, -.675, .30, .22, .02, .10, "c9ced4", fas=0)
    for k in range(5): kloss(-.5 + k * .25, .1, .515, .10, .8, .01, "24272b", fas=0)
    sylinder(.8, .5, .8, .035, 1.0, "191b1e")
def minne():
    r = (math.radians(-14), 0, 0)
    for y, z in ((0, .75), (.55, .75)):
        kloss(0, y, z, 2.15, .05, .72, "1f7a4d", rot=r, fas=0)
        for k in range(8): kloss(-.91 + k * .26, y - .06, z + .06, .19, .06, .40, "1b1d20", rot=r, fas=.01)
        for k in range(26): kloss(-1.0 + k * .08, y - .02 + .07, z - .33, .05, .06, .09, "e8b83a", rot=r, fas=0)
def kursvakt():
    kloss(0, 0, .95, 1.35, .42, 1.8, "7a1f2b", fas=.02); kloss(0, -.215, 1.42, 1.1, .02, .5, "f2c14e", fas=0); kloss(0, -.215, .72, 1.1, .02, .74, "10262b", fas=0)
    for x, h in ((-.38, .2), (-.19, .34), (0, .26), (.19, .46), (.38, .58)): kloss(x, -.235, .40 + h / 2, .11, .03, h, "57c785", fas=0, glod=.6)
    kloss(0, -.235, .86, 1.0, .03, .025, "ff6a4d", fas=0, glod=1); kloss(0, -.235, 1.46, .7, .03, .10, "7a1f2b", fas=0); kloss(0, -.235, 1.32, .5, .03, .06, "7a1f2b", fas=0)

cam = bpy.data.objects.new("c", bpy.data.cameras.new("c")); S.camera = cam
cam.data.type = "ORTHO"; cam.data.ortho_scale = 2.75
d = 10; cam.location = (-.55 * d, -.75 * d, .62 * d + .75)
from mathutils import Vector
cam.rotation_euler = (Vector((0, 0, .78)) - Vector(cam.location)).to_track_quat("-Z", "Y").to_euler()
S.render.engine = "CYCLES"; S.cycles.samples = 64; S.cycles.use_denoising = False; S.render.film_transparent = True
S.render.resolution_x = S.render.resolution_y = 192; S.view_settings.view_transform = "Standard"
W = bpy.data.worlds.new("w"); S.world = W; W.use_nodes = True; W.node_tree.nodes["Background"].inputs[0].default_value = (.62, .68, .8, 1); W.node_tree.nodes["Background"].inputs[1].default_value = .75
for n, fn in dict(megler=megler, nyheter=nyheter, epost=epost, butikk=butikk, maskin=maskin, disk=disk, modem=modem, minne=minne, kursvakt=kursvakt).items():
    for o in list(bpy.data.objects):
        if o is not cam: bpy.data.objects.remove(o)
    if cam.name not in S.collection.objects: S.collection.objects.link(cam)
    fn()
    l = bpy.data.objects.new("l", bpy.data.lights.new("l", "SUN")); S.collection.objects.link(l); l.data.energy = 2.6; l.data.angle = .15; l.rotation_euler = (math.radians(38), math.radians(-28), 0)
    S.render.filepath = f"{ut}/{n}.png"; bpy.ops.render.render(write_still=True)
