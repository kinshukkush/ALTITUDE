"""Build the third version of the level from a fresh copy of the second: new island shapes in place of repeated ones, layered rock, Megascans cliffs and boulders, and streams of floating stones.
L_Archipelago2 is only read. Hand edits to L_Archipelago3 are lost when this runs. Arguments: few (a third of the rocks, to try things quickly)."""
import sys, unreal, random, math, json, collections; ROOT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()); sys.path.insert(0, ROOT+'Tools/Unreal')
from altlib import *
A, M = '/Game/Maps/L_Archipelago2', '/Game/Maps/L_Archipelago3'; W3 = '/Game/World3/'; LS = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); AS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem); ML = unreal.MathLibrary
if EAL.does_asset_exist(M): log('Run this through Tools/world3.sh, which clears the old copy first'); sys.exit()
if not LS.new_level_from_template(M, A): log('NO COPY'); sys.exit()
LV = LS.get_current_level().get_outer(); R = random.Random(77); FEW = 0.33 if 'few' in sys.argv else 1.0; IMP = lambda n: EAL.load_asset(f'/Game/World2/Import/{n}/StaticMeshes/{n}'); mat = {n: EAL.load_asset(W3+'MI_'+n) for n in ('Mountain', 'Chunk')}; STONE = json.load(open(ROOT+'ArtSource/Cliffs/stone.json'))
LAB = {a.get_actor_label(): a for a in AS.get_all_level_actors()}
def add(c, x, y, z, rot=(0, 0, 0), name=None): a = AS.spawn_actor_from_class(c, unreal.Vector(x*100, y*100, z*100), unreal.Rotator(roll=rot[0], pitch=rot[1], yaw=rot[2])); name and a.set_actor_label(name); return a
def island(name, mesh, x, y, z, yaw, scale, tags=('Mountain',)):
    a = LAB.get(name) or add(unreal.StaticMeshActor, x, y, z, name=name); LAB[name] = a; a.static_mesh_component.set_mobility(unreal.ComponentMobility.STATIC); a.set_actor_location_and_rotation(unreal.Vector(x*100, y*100, z*100), unreal.Rotator(roll=0, pitch=0, yaw=yaw), False, True); a.set_actor_scale3d(unreal.Vector(scale, scale, scale)); a.static_mesh_component.set_static_mesh(IMP(mesh)); a.tags = list(tags); return a
# 1. fewer twins: four big islands get shapes of their own, and one with a tunnel is added in sight of home
for n in ('TopSpireFar',): LAB.get(n) and AS.destroy_actor(LAB.pop(n))
island('SpireFar', 'SM_Mtn_Horn', 3700, 1750, -120, 205, 1.2); island('MassifFar', 'SM_Mtn_Table', 4300, -1900, 60, 140, 1.15); island('Crag', 'SM_Mtn_Crag', -1330, 1330, 25, 62, 0.92)
for i in range(34):
    a = LAB.get(f'Shard{i:02d}')
    if not a: continue
    p = a.get_actor_location()/100
    if math.hypot(p.x+1330, p.y-1330) < 640: a.set_actor_location(unreal.Vector((p.x-1000)*100, (p.y+500)*100, p.z*100), False, True)
    if i % 2: a.static_mesh_component.set_static_mesh(IMP(('SM_Mtn_ShardC', 'SM_Mtn_ShardD')[i//2 % 2]))
for i in range(16):
    a = LAB.get(f'Distant{i:02d}')
    if a and i % 5 != 4:
        t = LAB.pop(f'TopDistant{i:02d}', None); t and AS.destroy_actor(t); a.static_mesh_component.set_static_mesh(IMP(('SM_Mtn_Horn', 'SM_Mtn_Table', 'SM_Mtn_Crag', 'SM_Mtn_Ridge')[i % 5]))
[unreal.SystemLibrary.execute_console_command(None, c) for c in ('Editor.AsyncStaticMeshCompilationFinishAll', 'Editor.AsyncAssetCompilationFinishAll')]
for a in AS.get_all_level_actors():
    if a.actor_has_tag('Mountain') and isinstance(a, unreal.StaticMeshActor):
        n = a.get_actor_label(); k = n if n in STONE else n[3:] if n.startswith('Top') and n[3:] in STONE else f'Shard{int(n[5:]) % 3}' if n.startswith('Shard') else None; a.static_mesh_component.set_material(0, EAL.load_asset(f'{W3}MI_Mountain_{k}') if k else mat['Mountain'])
    elif a.actor_has_tag('Chunk'): a.get_editor_property('set').set_material(0, mat['Chunk'])
ROCKY = {a for a in AS.get_all_level_actors() if a.actor_has_tag('Mountain')}
def probe(ax, ay, az, bx, by, bz):
    """First mountain rock along a line in metres: point and normal, or nothing if anything else is hit first."""
    h = unreal.SystemLibrary.line_trace_single(LV, unreal.Vector(ax*100, ay*100, az*100), unreal.Vector(bx*100, by*100, bz*100), unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, [], unreal.DrawDebugTrace.NONE, True)
    if not h: return None
    t = h.to_tuple(); return (t[4]/100, t[6]) if t[0] and t[9] in ROCKY else None
BIG = {'Massif': 760, 'Ridge': 600, 'Spire': 420, 'Arch': 340, 'RidgeNorth': 540, 'SpireFar': 600, 'MassifFar': 736, 'SpireWest': 460, 'Crag': 432, 'Home': 130}; AT = {}
for n in BIG: p = LAB[n].get_actor_location()/100; AT[n] = (p.x, p.y, p.z, BIG[n], LAB[n].get_actor_scale3d().x)
line_ = lambda n: (AT[n][2]+150*AT[n][4], *STONE[n])
# 2. hanging blocks and roots of the islands that changed are placed again on their new undersides and rims
moved = [AT[n] for n in ('SpireFar', 'MassifFar', 'Crag')]; far = lambda t: all(math.hypot(t.translation.x/100-x, t.translation.y/100-y) > r*1.45 for x, y, z, r, s in moved)
def tf(x, y, z, rot, sc): return unreal.Transform(unreal.Vector(x*100, y*100, z*100), unreal.Rotator(roll=rot[0], pitch=rot[1], yaw=rot[2]), unreal.Vector(sc, sc, sc))
def spots(a): s = a.get_editor_property('set'); return [s.get_instance_transform(i, True) for i in range(s.get_instance_count())]
chunks = {n: [t for t in spots(LAB['Hanging_'+n]) if far(t)] for n in ('SM_Chunk_A', 'SM_Chunk_B', 'SM_Chunk_C')}; roots = {n: [t for t in spots(LAB['Roots_'+n]) if far(t)] for n in ('SM_Roots_A', 'SM_Roots_B')}
for cx, cy, cz, rad, sc0 in moved:
    for i in range(int(8+rad/40)):
        a, d = R.uniform(0, 6.283), rad*R.uniform(0.15, 1.0); x, y = cx+d*math.cos(a), cy+d*math.sin(a); u = probe(x, y, -900, x, y, 600)
        if not u or u[0].z < -560: continue
        sc = rad/420*R.choice([0.35, 0.5, 0.6, 0.9, 1.3]); z0 = u[0].z-R.uniform(14, 60)*max(0.6, sc)-10*sc; chunks[R.choice(list(chunks))].append(tf(x, y, z0, (R.uniform(-14, 14), R.uniform(-14, 14), R.uniform(0, 360)), sc))
        for k in range(R.randint(2, 5)): b = R.uniform(0, 6.283); e = sc*R.uniform(14, 30); chunks[R.choice(list(chunks))].append(tf(x+e*math.cos(b), y+e*math.sin(b), z0+R.uniform(-22, 16)*sc, (R.uniform(-60, 60), R.uniform(-60, 60), R.uniform(0, 360)), sc*R.uniform(0.05, 0.22)))
def rim(cx, cy, rad, n):
    out = []
    for i in range(n):
        a = i*2*math.pi/n+R.uniform(-.01, .01); last = None
        for d in range(int(rad*0.45), int(rad*1.4), 6):
            u = probe(cx+d*math.cos(a), cy+d*math.sin(a), 1600, cx+d*math.cos(a), cy+d*math.sin(a), -900)
            if not u or (last and u[0].z < last[2]-60): break
            last = (u[0].x, u[0].y, u[0].z, a)
        if last: out.append(last)
    return out
RIM = {n: rim(AT[n][0], AT[n][1], BIG[n], int(BIG[n]*(0.42 if n in ('SpireFar', 'MassifFar', 'Crag') else 0.16))) for n in BIG}
for n in ('SpireFar', 'MassifFar', 'Crag'):
    for x, y, z, a in RIM[n]:
        if R.random() < 0.55: roots[R.choice(list(roots))].append(tf(x+0.4*math.cos(a), y+0.4*math.sin(a), z-0.9, (0, 0, math.degrees(a)-90+R.uniform(-15, 15)), R.uniform(0.55, 1.35)))
for n, v in chunks.items(): LAB['Hanging_'+n].fill(IMP(n), v, True, False); LAB['Hanging_'+n].get_editor_property('set').set_material(0, mat['Chunk'])
for n, v in roots.items(): LAB['Roots_'+n].fill(IMP(n), v, False, False)
# lamps along the floor of the tunnel through the Crag, following its bend (the same numbers as SM_Mtn_Crag in Tools/Art/islands.py)
cx, cy, cz, _, cs = AT['Crag']; yw = math.radians(LAB['Crag'].get_actor_rotation().yaw); lamps = 0
for i in range(9):
    g = 0.10+i*0.10; lx, ly, lz = -620+1240*g, -60+100*g, 95-25*g; b = 95*math.sin(math.pi*g); L = math.hypot(1240, 100); lx -= 100/L*b; ly += 1240/L*b; x = cx+cs*(lx*math.cos(yw)-ly*math.sin(yw)); y = cy+cs*(lx*math.sin(yw)+ly*math.cos(yw)); z = cz+cs*lz; u = probe(x, y, z, x, y, z-90); u = u or (unreal.Vector(x, y, z-33*cs), None); roof = [probe(x+q*30*math.cos(yw), y+q*30*math.sin(yw), z, x+q*30*math.cos(yw), y+q*30*math.sin(yw), z+75) for q in (-1, 0, 1)]
    if None in roof: continue # only where there is rock overhead, not in the open at either end
    b = add(unreal.StaticMeshActor, x, y, u[0].z, name=f'CaveBrazier{i}'); b.static_mesh_component.set_static_mesh(EAL.load_asset('/Game/Fort/SM_Brazier')); b.set_actor_scale3d(unreal.Vector(3, 3, 3)); b.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    q = add(unreal.PointLight, x, y, max(u[0].z+12, z-14), name=f'CaveLamp{i}'); q.tags = ['CaveLamp']; c = q.get_component_by_class(unreal.LocalLightComponent); c.set_mobility(unreal.ComponentMobility.MOVABLE); c.set_editor_property('intensity_units', unreal.LightUnits.CANDELAS); c.set_intensity(110000.0); c.set_light_color(unreal.LinearColor(1.0, 0.56, 0.24, 1)); c.set_attenuation_radius(9500); c.set_cast_shadows(False); c.set_editor_property('source_radius', 60.0); c.set_editor_property('max_draw_distance', 160000.0); c.set_editor_property('max_distance_fade_range', 30000.0); lamps += 1
log('tunnel lamps', lamps)
e = add(unreal.PostProcessVolume, cx, cy, cz+80*cs, (0, 0, math.degrees(yw)+4.6), 'CaveEyes'); e.tags = ['Cave']; e.set_actor_scale3d(unreal.Vector(430*cs, 135*cs, 62*cs)); e.set_editor_property('priority', 5.0); e.set_editor_property('blend_radius', 4500.0); v = e.get_editor_property('settings') # eyes get used to the dark in the tunnel; AltWeather sets how far
for n, k in dict(auto_exposure_min_brightness=7.0, auto_exposure_max_brightness=12.5, auto_exposure_bias=0.0, auto_exposure_speed_up=3.0, auto_exposure_speed_down=3.0).items(): v.set_editor_property('override_'+n, True); v.set_editor_property(n, k)
e.set_editor_property('settings', v); o, x_ = e.get_actor_bounds(False); log('cave eyes', [round(q/100) for q in (x_.x, x_.y, x_.z)])
mouth = lambda lx, ly: (cx+cs*(lx*math.cos(yw)-ly*math.sin(yw)), cy+cs*(lx*math.sin(yw)+ly*math.cos(yw)), 62); DOORS = [mouth(-500, -40), mouth(-600, -58), mouth(500, 45), mouth(600, 40), (AT['SpireFar'][0], AT['SpireFar'][1], 40)] # nothing may stand in front of the tunnel
# 3. Megascans rock. Key: width in metres, which way the open back faces (degrees of the front in the scan's own space), and the sizes it is used at
K = json.load(open(ROOT+'ArtSource/Cliffs/kit.json')); PATH = lambda k: next(p for p in K if k in p.split('/')[-1]); KIT = {}
def kit(k, front=-90.0, packed=False): p = PATH(k); v = K[p]; KIT[k] = dict(path=p, w=max(v['hi'][0]-v['lo'][0], v['hi'][1]-v['lo'][1])/100, h=(v['hi'][2]-v['lo'][2])/100, d=min(v['hi'][0]-v['lo'][0], v['hi'][1]-v['lo'][1])/100, front=front, mat='MI_R_'+p.split('/')[4].rsplit('_', 1)[1]+('_S' if packed else '')); return k
WALL = [kit('vdssailfa_RM', packed=True), kit('venrdcgga_RM', packed=True), kit('vffjfgeqx'), kit('vd4iecjva')]; kit('ullqbb1ga_RM', packed=True)
CRAG = [kit('vewjdajqx'), kit('vflrejtfa'), 'vdssailfa_RM', 'venrdcgga_RM', 'vffjfgeqx']; OUT = [kit('vckqccbga'), kit('vfgkajyga_01'), kit('vbwrfhhga'), 'vd4iecjva', kit('veflbabqx')]
BOULDER = [kit(k) for k in ('ukopdins', 'ukopeijs', 'vb1mcicfa', 'ukxmdhuga', 'vcyqebjfa', 'ukopeess')]; LOOSE = ['ukopeijs', 'vb1mcicfa', 'ukxmdhuga', 'vcyqebjfa', 'ukopeess', 'ullqbb1ga_RM']
PUT = collections.defaultdict(list); BIGS = []; count = collections.Counter()
SPOT = json.load(open(ROOT+'ArtSource/Ruins/spot.json'))['at_world']; at = lambda n: LAB[n].get_actor_location()/100
KEEP = [(at('HomePad').x, at('HomePad').y, 62), (at('Fort').x, at('Fort').y, 58), (SPOT[0], SPOT[1], 95), (at('Ruin').x, at('Ruin').y, 48), (at('Waterfall').x, at('Waterfall').y, 34)]+DOORS+[(x, y, 60) for x, y in ((-1050, -80), (-560, 160), (-150, 470), (420, 560), (1050, 620), (1500, 420), (1890, -150), (1500, -700), (820, -1180), (-20, -700))]
clear = lambda x, y, r: all(math.hypot(x-a, y-b) > c+r*0.5 for a, b, c in KEEP)
def room(p, size, k=0.55): return all((p.x-q[0])**2+(p.y-q[1])**2+(p.z-q[2])**2 > (k*(size+q[3])/2)**2 for q in BIGS)
def stand(key, p, out, up, size, sink, line, group='big', by=0.0):
    """Stand a rock at point p, its front toward `out`, its top toward `up`, `size` metres wide, sunk into the rock behind it."""
    k = KIT[key]; s = size/k['w']; q = ML.make_rot_from_zx(up, out); q = ML.compose_rotators(unreal.Rotator(roll=0, pitch=0, yaw=-k['front']+by), q); o = p-out*(sink*k['d']*s)-up*((0.42 if group == 'big' else 0.24)*k['h']*s); PUT[(key, group)].append((unreal.Transform(o*100, q, unreal.Vector(s, s, s*R.uniform(0.95, 1.35 if group == 'big' else 1.1))), line)); count[group] += 1
    if size > 14: BIGS.append((p.x, p.y, p.z, size))
Z = unreal.Vector(0, 0, 1)
for n, (cx, cy, cz, rad, sc) in AT.items():
    if n == 'Home': continue
    lid = cz+(185 if n == 'Spire' else 560*sc if n != 'MassifFar' else 260*sc); goal = int(FEW*rad*0.075); made_ = tries = 0
    # bands of cliff that follow the slope: neighbours overlap, share a direction, and stand half inside the mountain. Every fourth band hangs upside down under the rim
    while made_ < goal and tries < goal*8:
        tries += 1; a, low = R.uniform(0, 6.283), tries % 4 == 0; z = cz+(R.uniform(-190, -18)*sc if low else 18+(lid-cz-18)*R.random()**1.25); size0 = max(16, rad/600*R.choice([22, 28, 34, 42, 54])); turn, drift, was, miss, put = R.choice((-1, 1)), R.uniform(-0.16, 0.16), None, 0, 0
        for k in range(R.randint(4, 12)):
            u = probe(cx+rad*1.7*math.cos(a), cy+rad*1.7*math.sin(a), z, cx, cy, z); size = size0*R.uniform(0.75, 1.25)
            if not u or abs(u[1].z) > 0.72 or u[0].z > lid or not clear(u[0].x, u[0].y, 34) or (was and (u[0]-was[0]).length() > size0*2.2) or not room(u[0], size, 0.30):
                miss += 1; a += turn*0.4*size0/max(60, rad*0.7)
                if miss > 2: break
                continue
            p, q = u; o = unreal.Vector(q.x, q.y, 0).normal(); o = (o+was[1]).normal() if was else o; along = (Z-q*q.dot(Z)).normal(); up = (Z*0.62+along*0.38+unreal.Vector(R.uniform(-.07, .07), R.uniform(-.07, .07), 0)).normal(); flip = low and q.z < 0.1
            stand(R.choice(WALL), p, o, up*-1 if flip else up, size, R.uniform(0.02, 0.20), line_(n), by=R.choice((0, 180))+R.uniform(-16, 16)); was = (p, o); put += 1; away = max(40, math.hypot(p.x-cx, p.y-cy)); a += turn*0.52*size/away; z += (drift+R.uniform(-0.14, 0.14))*size
        made_ += put > 2
    # crags that stand out over the edge, now and then a very big one
    for x, y, z, a in R.sample(RIM[n], min(len(RIM[n]), int(FEW*rad*0.050))):
        size = rad/600*R.choice([14, 20, 26, 34, 58]); p = unreal.Vector(x, y, z-size*0.12)
        if clear(x, y, 30) and room(p, size, 0.7): o = unreal.Vector(math.cos(a), math.sin(a), 0); stand(R.choice(CRAG[2:] if size > 30 else CRAG), p, o, (Z+o*R.uniform(0.0, 0.18)).normal(), size, R.uniform(0.15, 0.40), line_(n), by=R.uniform(-40, 40))
    # outcrops and boulders on open ground, more of them near steep rock
    for i in range(int(FEW*rad*0.95)):
        a, d = R.uniform(0, 6.283), rad*math.sqrt(R.random())*0.98; x, y = cx+d*math.cos(a), cy+d*math.sin(a); u = probe(x, y, 1600, x, y, cz-60)
        if not u or u[1].z < 0.66 or u[0].z > lid: continue
        p, q = u; up = (Z*0.5+q*0.5).normal(); yaw = R.uniform(0, 6.283); o = unreal.Vector(math.cos(yaw), math.sin(yaw), 0)
        if i % 4 == 0:
            size = R.choice([9, 12, 16, 22, 30])*max(0.7, rad/600)
            if clear(x, y, 20) and room(p, size, 0.8): stand(R.choice(OUT+CRAG[:2]), p, o, up, size, 0, line_(n), 'mid')
        elif clear(x, y, 4):
            for k in range(R.randint(1, 5)):
                e = R.uniform(0, 7)*(k > 0); b = R.uniform(0, 6.283); v = probe(x+e*math.cos(b), y+e*math.sin(b), p.z+40, x+e*math.cos(b), y+e*math.sin(b), p.z-40)
                if v and v[1].z > 0.6: stand(R.choice(BOULDER), v[0], o, (Z+unreal.Vector(R.uniform(-.4, .4), R.uniform(-.4, .4), 0)).normal(), R.uniform(0.8, 2.2)*(R.choice([1.6, 2.4, 3.4]) if k == 0 else 1), 0, line_(n), 'small', R.uniform(0, 360))
hx, hy, hz, hr, hs = AT['Home']; px, py = at('HomePad').x, at('HomePad').y
for i in range(26):
    a, d = R.uniform(0, 6.283), R.uniform(45, 135); x, y = hx+d*math.cos(a), hy+d*math.sin(a); u = probe(x, y, 600, x, y, -60)
    if u and u[1].z > 0.55 and math.hypot(x-px, y-py) > 34 and not (x > px and abs(y-py) < 22): stand(R.choice(BOULDER+OUT[2:]), u[0], unreal.Vector(math.cos(a), math.sin(a), 0), (Z*0.6+u[1]*0.4).normal(), R.choice([1.4, 2.0, 3.0, 5.5, 8]), 0, line_('Home'), 'small')
# 4. loose stones that drift in loose ribbons from one island to the next, below the usual flight height
def ribbon(a, b, n, bend, lift):
    (x0, y0, z0, r0, _), (x1, y1, z1, r1, _) = AT[a], AT[b]; L = math.hypot(x1-x0, y1-y0); ux, uy = (x1-x0)/L, (y1-y0)/L; s0, s1 = r0*1.02/L, 1-r1*1.02/L
    for i in range(int(n*(0.5+0.5*FEW))):
        t = s0+(s1-s0)*(R.random()*0.7+0.3*(R.randrange(4)+0.5)/4); w = R.gauss(0, 1)*(26+30*math.sin(math.pi*t)); x = x0+ux*L*t-uy*(bend*math.sin(math.pi*t)+w); y = y0+uy*L*t+ux*(bend*math.sin(math.pi*t)+w); z = z0+(z1-z0)*t+lift*math.sin(math.pi*t)+R.gauss(0, 13)-22; size = min(17.0, 1.1*math.exp(abs(R.gauss(0, 1.05))))
        if all(math.hypot(x-c, y-d) > e+size for c, d, e in KEEP): q = unreal.Vector(R.gauss(0, 1), R.gauss(0, 1), R.gauss(0, 1)).normal(); f = q.cross(unreal.Vector(0.3, 0.8, 0.5)).normal(); key = R.choice(LOOSE if size > 5 else LOOSE[:5]); k = KIT[key]; s = size/k['w']; PUT[(key, 'float')].append((unreal.Transform(unreal.Vector(x*100, y*100, z*100), ML.make_rot_from_zx(q, f), unreal.Vector(s, s*R.uniform(0.8, 1.2), s)), (4000.0, *STONE[a if t < 0.5 else b]))); count['float'] += 1
for v in (('Home', 'Massif', 60, 110, 10), ('Home', 'Crag', 70, -120, 0), ('Crag', 'Massif', 60, 90, -10), ('Massif', 'Spire', 80, 120, -10), ('Massif', 'Ridge', 70, -110, -20), ('Ridge', 'Arch', 70, 140, 20), ('Spire', 'Arch', 60, -130, 0), ('RidgeNorth', 'Massif', 60, 140, -10), ('Spire', 'SpireFar', 60, 100, -40), ('Arch', 'MassifFar', 60, -100, -10)): ribbon(*v)
# 5. trees give way to the new cliffs
if 'Spruces' in LAB:
    t0 = spots(LAB['Spruces']); near = [b for b in BIGS if math.hypot(b[0]-AT['Massif'][0], b[1]-AT['Massif'][1]) < 900]; keep = [t for t in t0 if all(math.hypot(t.translation.x/100-b[0], t.translation.y/100-b[1]) > 0.40*b[3] or abs(t.translation.z/100-b[2]) > b[3]*0.6 for b in near)]; LAB['Spruces'].fill(IMP('SM_Spruce'), keep, True, True); log('trees', len(t0), '->', len(keep))
for (key, group), v in PUT.items():
    a = add(unreal.AltScatter, 0, 0, 0, name=f'Rock_{group}_{key}'); a.tags = ['Rock']; a.fill(EAL.load_asset(KIT[key]['path']), [t for t, _ in v], True, False); a.extra([x for _, l in v for x in l], 1500.0 if group == 'small' else 0.0); a.get_editor_property('set').set_material(0, EAL.load_asset(W3+KIT[key]['mat']))
w = at('Waterfall'); json.dump([round(w.x, 1), round(w.y, 1), 30.0, 0.0], open(ROOT+'ArtSource/Cliffs/wet.json', 'w')); log('rocks', dict(count), 'kinds', len(PUT)); log('MAP3 DONE', LS.save_current_level(), len(AS.get_all_level_actors()), 'actors')
