"""Make the fort's flag and its pole, in Blender with no window:
   /Applications/Blender.app/Contents/MacOS/Blender -b --factory-startup -P Tools/Art/flag.py
The flag hangs from its pole at X = 0 and flies along +X. The pole stands on Z = 0. Metres, written to ArtSource/Fort."""
import bpy, bmesh, math, os
from mathutils import Vector, noise
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'ArtSource', 'Fort')
def fresh(): bpy.ops.wm.read_factory_settings(use_empty=True)
def save(bm, name, smooth=True):
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free(); o = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(o); [setattr(p, 'use_smooth', smooth) for p in me.polygons]
    bpy.ops.export_scene.gltf(filepath=f'{OUT}/{name}.glb', export_format='GLB', export_yup=True, export_materials='NONE'); print('MADE', name, len(me.polygons))
L, H, NX, NZ = 2.6, 1.35, 44, 20
fresh(); bm = bmesh.new(); uv = bm.loops.layers.uv.new('UV'); V = []
for i in range(NX+1):
    # the free edge is torn, and a flag tapers a little as it wears
    row = []
    for k in range(NZ+1):
        u, v = i/NX, k/NZ; end = 1-0.13*abs(noise.noise(Vector((v*9, 3.1, 0))))-0.05*abs(noise.noise(Vector((v*31, 8.1, 0)))); row.append(bm.verts.new((u*L*(1+(end-1)*u**3), 0, (v-0.5)*H*(1-0.06*u))))
    V.append(row)
for i in range(NX):
    for k in range(NZ):
        f = bm.faces.new((V[i][k], V[i+1][k], V[i+1][k+1], V[i][k+1]))
        for l, (a, b) in zip(f.loops, ((i, k), (i+1, k), (i+1, k+1), (i, k+1))): l[uv].uv = (a/NX, b/NZ)
save(bm, 'SM_Flag')
fresh(); bm = bmesh.new(); n = 12; rings = []
for r, z in ((0.055, 0), (0.05, 1.5), (0.042, 3.4), (0.036, 4.7), (0.0, 4.7), (0.03, 4.7), (0.075, 4.78), (0.085, 4.85), (0.06, 4.93), (0.0, 4.99)): rings.append([bm.verts.new((r*math.cos(i*2*math.pi/n), r*math.sin(i*2*math.pi/n), z)) for i in range(n)])
for A, B in zip(rings, rings[1:]):
    for i in range(n): bm.faces.new((A[i], A[(i+1) % n], B[(i+1) % n], B[i]))
bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=1e-5); save(bm, 'SM_FlagPole')
