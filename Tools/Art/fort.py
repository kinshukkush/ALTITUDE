"""Make the breakable fort's parts and the rocket pod, in Blender with no window:
   /Applications/Blender.app/Contents/MacOS/Blender -b --factory-startup -P Tools/Art/fort.py
Every part is centred on its own middle, in metres, and written to ArtSource/Fort. Vertex colour red marks worn edges, green picks the material area."""
import bpy, bmesh, math, os, random
from mathutils import Vector, noise, Matrix
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'ArtSource', 'Fort'); os.makedirs(OUT, exist_ok=True)
def fresh(): bpy.ops.wm.read_factory_settings(use_empty=True)
def put(bm, name, smooth=40):
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free(); o = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(o); me.shade_smooth(); me.set_sharp_from_angle(angle=math.radians(smooth)); return o
def paint(bm, wear, area=0.0):
    c = bm.loops.layers.color.get('Col') or bm.loops.layers.color.new('Col')
    for f in bm.faces:
        for l in f.loops: l[c] = (wear(l.vert.co), area(l.vert.co) if callable(area) else area, 0, 1)
def save(name):
    n = sum(len(p.vertices)-2 for o in bpy.context.scene.objects for p in o.data.polygons); bpy.ops.export_scene.gltf(filepath=f'{OUT}/{name}.glb', export_format='GLB', export_yup=True, export_vertex_color='ACTIVE', export_all_vertex_colors=True, export_materials='NONE'); print('MADE', name, n, 'triangles')
def fbm(p, o=4): return sum(noise.noise(p*2**i)/2**i for i in range(o))
def block(name, size, seed, chip=0.05, cuts=15, round_=0.045):
    """A hand-cut stone: a rounded box with hollows, tool marks and a few broken corners."""
    fresh(); bm = bmesh.new(); bmesh.ops.create_cube(bm, size=2); bmesh.ops.subdivide_edges(bm, edges=bm.edges[:], cuts=cuts, use_grid_fill=True); R = random.Random(seed); h = Vector(size)/2; off = Vector((seed*7.3, seed*3.1, seed*5.7))
    bad = [(Vector((R.choice((-1, 1))*h.x, R.choice((-1, 1))*h.y, R.choice((-1, 1))*h.z)), R.uniform(0.09, 0.20)) for _ in range(3)]; edge = {}
    for v in bm.verts:
        p = Vector(math.sin(c*math.pi/2)**1 if abs(c) < 1 else c for c in v.co); p = Vector((p.x*h.x, p.y*h.y, p.z*h.z)); inner = Vector(max(-h[i]+round_, min(h[i]-round_, p[i])) for i in range(3)); d = p-inner
        q = inner+(d.normalized()*round_ if d.length > 1e-6 else d); n = d.normalized() if d.length > 1e-6 else Vector((0, 0, 1)); near = sorted(h[i]-abs(p[i]) for i in range(3))[1]; edge[v] = max(0, 1-near/0.09)
        q -= n*(0.020*(0.5+0.5*fbm(q*2.2+off))+0.012*abs(fbm(q*7+off, 3))+0.010*edge[v]*(1+noise.noise(q*11+off)))
        for c, r in bad:
            e = (q-c).length
            if e < r: q += (inner-q).normalized()*(r-e)*0.55*(0.8+0.5*noise.noise(q*14+off)); edge[v] = 1
        v.co = q
    paint(bm, lambda co: 0); c = bm.loops.layers.color.get('Col')
    for f in bm.faces:
        for l in f.loops: l[c] = (edge[l.vert], 0, 0, 1)
    put(bm, name, 50); save(name)
for i, s in enumerate(((1.10, 0.80, 0.55), (0.80, 0.80, 0.55), (1.40, 0.80, 0.55), (0.55, 0.80, 0.55))): block('SM_Block_%s' % 'ABCD'[i], s, i+1)
def rubble(name, seed, size=0.42):
    """A broken lump with flat fresh faces."""
    fresh(); bm = bmesh.new(); R = random.Random(seed); [bm.verts.new((R.gauss(0, 1)*size*0.55, R.gauss(0, 1)*size*0.45, R.gauss(0, 1)*size*0.36)) for _ in range(22)]; r = bmesh.ops.convex_hull(bm, input=bm.verts[:]); bmesh.ops.delete(bm, geom=[g for g in r['geom_interior'] if isinstance(g, bmesh.types.BMVert)], context='VERTS')
    bmesh.ops.triangulate(bm, faces=bm.faces[:]); bmesh.ops.subdivide_edges(bm, edges=bm.edges[:], cuts=3, use_grid_fill=True); bm.normal_update()
    for v in bm.verts: v.co += v.normal*fbm(v.co*9+Vector((seed, 0, 0)), 3)*0.022
    paint(bm, lambda co: 0.6); put(bm, name, 25); save(name)
for i in range(3): rubble('SM_Rubble_%s' % 'ABC'[i], i+11)
def wood(bm, size, at=(0, 0, 0), seed=0, cuts=8, rot=None):
    """A sawn timber along X with split ends and a slight bow."""
    b = bmesh.new(); bmesh.ops.create_cube(b, size=1); long = [e for e in b.edges if abs(e.verts[0].co.x-e.verts[1].co.x) > 0.5]; bmesh.ops.subdivide_edges(b, edges=long, cuts=cuts); bmesh.ops.scale(b, vec=size, verts=b.verts[:]); w = min(size[1], size[2]); bmesh.ops.bevel(b, geom=[e for e in b.edges if e.is_manifold and e.calc_face_angle(0) > 1], offset=w*0.07, segments=1, affect='EDGES')
    for v in b.verts: p = v.co; k = Vector((seed*3.7, seed, 0)); v.co = p+Vector((0, noise.noise(p*1.7+k)*w*0.10, noise.noise(p*1.3-k)*w*0.10+0.0*p.x)); e = abs(p.x)/(size[0]/2); v.co.x -= math.copysign(max(0, e-0.9)*abs(noise.noise(Vector((p.y*30, p.z*30, seed))))*0.9*w, p.x)
    m = Matrix.Translation(at) @ (rot.to_matrix().to_4x4() if rot else Matrix()); b.transform(m); me = bpy.data.meshes.new('t'); b.to_mesh(me); b.free(); bm.from_mesh(me); bpy.data.meshes.remove(me)
from mathutils import Euler
fresh(); bm = bmesh.new(); wood(bm, (4.0, 0.26, 0.30), seed=3, cuts=20); paint(bm, lambda c: max(0, abs(c.x)-1.7)*2); put(bm, 'SM_Beam'); save('SM_Beam')
fresh(); bm = bmesh.new(); wood(bm, (1.10, 0.17, 0.032), seed=5); paint(bm, lambda c: 0.2); put(bm, 'SM_Plank'); save('SM_Plank')
fresh(); bm = bmesh.new(); S = 0.55
for f in range(6):
    r = [Euler((0, 0, 0)), Euler((math.pi, 0, 0)), Euler((math.pi/2, 0, 0)), Euler((-math.pi/2, 0, 0)), Euler((0, math.pi/2, 0)), Euler((0, -math.pi/2, 0))][f]
    for k in range(6): p = Vector((0, (k-2.5)*0.178, S-0.02)); p.rotate(r); wood(bm, (1.06, 0.168, 0.030), p, f*10+k, 6, r)
    for s in (-1, 1): p = Vector((s*0.46, 0, S+0.012)); p.rotate(r); q = (r.to_matrix() @ Euler((0, 0, math.pi/2)).to_matrix()).to_euler(); wood(bm, (1.10, 0.12, 0.034), p, f+s, 6, q)
    p = Vector((0, 0, S+0.010)); p.rotate(r); q = (r.to_matrix() @ Euler((0, 0, 0.80)).to_matrix()).to_euler(); wood(bm, (1.18, 0.11, 0.026), p, f+40, 6, q)
paint(bm, lambda c: 0.25); put(bm, 'SM_Crate'); save('SM_Crate')
def lathe(bm, prof, n=36, at=(0, 0, 0), axis='z', area=0.0, wear=0.0):
    b = bmesh.new(); rings = [[b.verts.new((r*math.cos(a), r*math.sin(a), z)) for a in (i*2*math.pi/n for i in range(n))] if r > 1e-5 else [b.verts.new((0, 0, z))] for r, z in prof]
    for A, B in zip(rings, rings[1:]):
        for i in range(n):
            j = (i+1) % n
            if len(A) == 1 and len(B) == 1: continue
            b.faces.new((A[0], B[j], B[i]) if len(A) == 1 else (A[i], A[j], B[0]) if len(B) == 1 else (A[i], A[j], B[j], B[i]))
    bmesh.ops.recalc_face_normals(b, faces=b.faces[:])
    if axis == 'x': b.transform(Euler((0, math.pi/2, 0)).to_matrix().to_4x4())
    b.transform(Matrix.Translation(at)); paint(b, lambda c: wear, area); me = bpy.data.meshes.new('t'); b.to_mesh(me); b.free(); bm.from_mesh(me); bpy.data.meshes.remove(me)
def box(bm, size, at=(0, 0, 0), bev=0.008, area=0.0, rot=None):
    b = bmesh.new(); bmesh.ops.create_cube(b, size=1); bmesh.ops.scale(b, vec=size, verts=b.verts[:]); bmesh.ops.bevel(b, geom=b.edges[:], offset=bev, segments=2, affect='EDGES'); rot and b.transform(rot.to_matrix().to_4x4()); b.transform(Matrix.Translation(at)); paint(b, lambda c: 0.5, area); me = bpy.data.meshes.new('t'); b.to_mesh(me); b.free(); bm.from_mesh(me); bpy.data.meshes.remove(me)
# a 200 litre fuel drum
P = [(0, -.425), (.262, -.425), (.262, -.44), (.292, -.44), (.292, -.415), (.284, -.40)]
for z in (-.145, .145): P += [(.284, z-.05), (.290, z-.028), (.299, z-.012), (.299, z+.012), (.290, z+.028), (.284, z+.05)]
P += [(.284, .40), (.292, .415), (.292, .44), (.262, .44), (.262, .425), (0, .425)]
def drum(name, crush=0.0):
    fresh(); bm = bmesh.new(); lathe(bm, P, 44); lathe(bm, [(0, .425), (.034, .425), (.034, .447), (.026, .452), (0, .452)], 14, (.17, .05, 0), wear=0.8); lathe(bm, [(0, .425), (.020, .425), (.020, .442), (0, .444)], 12, (-.19, -.03, 0), wear=0.8)
    for v in bm.verts:
        q = Vector((v.co.x, v.co.y, 0)); k = 1+0.010*noise.noise(v.co*6)
        if crush: a = math.atan2(v.co.y, v.co.x); k *= 1+crush*max(0, math.cos(a-0.6))**3*math.exp(-(v.co.z/.26)**2)*0.9-0.25*crush*max(0, math.cos(a+2.2))**2; v.co.z *= 1-0.10*crush
        v.co.x *= k; v.co.y *= k
    put(bm, name, 32); save(name)
drum('SM_Drum'); drum('SM_Drum_Burst', 1.0)
# the power core: a caged glowing column in a machined frame. Green 1 = glows
fresh(); bm = bmesh.new()
lathe(bm, [(0, -1.10), (.74, -1.10), (.78, -1.06), (.78, -.92), (.70, -.88), (.62, -.86), (.60, -.74), (0, -.74)], 48); lathe(bm, [(0, .74), (.60, .74), (.62, .86), (.70, .88), (.78, .92), (.78, 1.06), (.70, 1.10), (.30, 1.10), (.28, 1.22), (0, 1.22)], 48)
lathe(bm, [(0, -.74), (.36, -.74), (.40, -.60), (.40, .60), (.36, .74), (0, .74)], 40, area=1.0)
for z in (-.36, 0, .36): lathe(bm, [(.415, z-.05), (.50, z-.05), (.52, z-.03), (.52, z+.03), (.50, z+.05), (.415, z+.05), (.415, z-.05)], 48, wear=0.4)
for i in range(6): a = i*math.pi/3; box(bm, (.10, .07, 1.62), (.60*math.cos(a), .60*math.sin(a), 0), .012, rot=Euler((0, 0, a))); lathe(bm, [(0, -.03), (.05, -.03), (.05, .03), (0, .03)], 6, (.70*math.cos(a+.52), .70*math.sin(a+.52), 1.085), wear=0.9)
put(bm, 'SM_Core', 35); save('SM_Core')
# iron fire bowl on three legs
fresh(); bm = bmesh.new(); lathe(bm, [(0, .22), (.20, .24), (.36, .34), (.44, .50), (.47, .50), (.40, .30), (.22, .18), (0, .15)], 32)
for i in range(3): a = i*2*math.pi/3; box(bm, (.045, .045, .95), (.30*math.cos(a), .30*math.sin(a), -.10), .006, rot=Euler((0.0, -0.28, a)))
lathe(bm, [(.28, -.30), (.31, -.30), (.31, -.26), (.28, -.26), (.28, -.30)], 28)
put(bm, 'SM_Brazier', 35); save('SM_Brazier')
# rocket pod: four launch tubes in a shell with a pylon; tubes open to +X. Origin on the pylon's top, where it bolts to the drone
fresh(); bm = bmesh.new(); T = [(y, z-0.150) for y in (-.053, .053) for z in (-.053, .053)]
for y, z in T: lathe(bm, [(.036, -.44), (.036, .50), (.047, .50), (.047, .47), (.047, -.44), (.036, -.44)], 24, (0, y, z), 'x', wear=0.7); lathe(bm, [(0, -.40), (.036, -.40)], 24, (0, y, z), 'x')
box(bm, (.80, .222, .222), (0.0, 0, -.150), .034)
for x in (-.36, .36): box(bm, (.05, .236, .236), (x, 0, -.150), .034)
box(bm, (.34, .040, .060), (0, 0, -.020), .008); box(bm, (.44, .070, .022), (0, 0, .004), .006)
for x in (-.12, .12): lathe(bm, [(0, -.026), (.011, -.026), (.011, .026), (0, .026)], 6, (x, 0, -.010), wear=1.0)
put(bm, 'SM_RocketPod', 35); save('SM_RocketPod')
# the rocket: 66 mm body, ogive nose, four fins, nozzle; nose along +X
fresh(); bm = bmesh.new(); lathe(bm, [(0, .46)]+[(.033*math.sin(math.acos(min(1, k/6)))**0.8, .30+.16*k/6) for k in (5.7, 5, 4, 3, 2, 1)]+[(.033, .30), (.033, .285), (.030, .28), (.030, .27), (.033, .265), (.033, -.36), (.029, -.38), (.022, -.42), (.018, -.42), (.012, -.37), (0, -.36)][:], 24, axis='x')
for i in range(4): a = i*math.pi/2+math.pi/4; box(bm, (.13, .058, .005), (-.33, .056*math.cos(a), .056*math.sin(a)), .002, rot=Euler((a, 0, 0)))
put(bm, 'SM_Rocket', 35); save('SM_Rocket')
