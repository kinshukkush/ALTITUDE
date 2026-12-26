"""Build the second version of the level: broken islands over layered cloud. map_world.py still builds the first one.
Arguments: trees=N (how many spruces on the Massif, default 700)."""
import sys, unreal, random, math; sys.path.insert(0, unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + 'Tools/Unreal')
from altlib import *
NT = next((int(a[6:]) for a in sys.argv if a.startswith('trees=')), 700); W2 = '/Game/World2/'; M = '/Game/Maps/L_Archipelago2'; LS = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); AS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
LS.load_level(M) if EAL.does_asset_exist(M) else LS.new_level(M)
for a in AS.get_all_level_actors():
    if not isinstance(a, (unreal.WorldSettings, unreal.Brush)): AS.destroy_actor(a)
def add(c, x=0, y=0, z=0, r=(0, 0, 0), name=None):
    a = AS.spawn_actor_from_class(c, unreal.Vector(x*100, y*100, z*100), unreal.Rotator(roll=r[0], pitch=r[1], yaw=r[2])); name and a.set_actor_label(name); return a
MOV = unreal.ComponentMobility.MOVABLE
sun = add(unreal.DirectionalLight, 0, 0, 900, (0, -24, 128), 'Sun'); c = sun.light_component; c.set_mobility(MOV)
for k, v in dict(intensity=88000.0, atmosphere_sun_light=True, cast_cloud_shadows=False, cast_shadows_on_clouds=True, cloud_scattered_luminance_scale=unreal.LinearColor(1.0, 1.0, 1.0), light_source_angle=0.55, dynamic_shadow_distance_movable_light=400000.0, light_color=unreal.Color(r=255, g=246, b=233, a=255)).items(): c.set_editor_property(k, v)
sa = add(unreal.SkyAtmosphere, 0, 0, -3200, name='Sky'); sa.sky_atmosphere_component.set_editor_property('transform_mode', unreal.SkyAtmosphereTransformMode.PLANET_TOP_AT_COMPONENT_TRANSFORM)
cl = add(unreal.VolumetricCloud, 0, 0, -3200, name='Clouds').get_component_by_class(unreal.VolumetricCloudComponent); src = cl.get_editor_property('material')
CM = EAL.load_asset(W2+'MI_CloudSea2')
for n, v in dict(material=CM, layer_bottom_altitude=1.25, layer_height=1.70, tracing_start_max_distance=70.0, tracing_max_distance=60.0, view_sample_count_scale=1.6, shadow_view_sample_count_scale=1.0, planet_radius=6360.0).items(): cl.set_editor_property(n, v)
# clouds below throw sunlight back up: a wide, weak light from underneath, without shadows of its own
bo = add(unreal.DirectionalLight, 0, 0, -900, (0, 68, 300), 'Bounce'); bo.tags = ['Bounce']; c = bo.light_component; c.set_mobility(MOV)
for k, v in dict(intensity=3000.0, atmosphere_sun_light=False, cast_shadows=False, light_color=unreal.Color(r=226, g=236, b=255, a=255), specular_scale=0.0, affect_translucent_lighting=False).items(): c.set_editor_property(k, v)
sk = add(unreal.SkyLight, name='SkyLight').light_component; sk.set_mobility(MOV); sk.set_editor_property('real_time_capture', True); sk.set_editor_property('lower_hemisphere_is_black', False); sk.set_editor_property('intensity', 1.9)
f = add(unreal.ExponentialHeightFog, 0, 0, -520, name='Haze').component
for k, v in dict(fog_density=0.0032, fog_height_falloff=0.012, fog_max_opacity=0.96, start_distance=40000.0).items(): f.set_editor_property(k, v)
pp = add(unreal.PostProcessVolume, name='Look'); pp.set_editor_property('unbound', True); s = pp.settings
for n, v in dict(auto_exposure_min_brightness=11.5, auto_exposure_max_brightness=15.5, auto_exposure_bias=0.35, auto_exposure_speed_up=2.0, auto_exposure_speed_down=1.5, motion_blur_amount=0.28, bloom_intensity=0.35, vignette_intensity=0.28, film_slope=0.86, film_toe=0.47, film_shoulder=0.30, local_exposure_highlight_contrast_scale=0.72, local_exposure_shadow_contrast_scale=0.74, local_exposure_detail_strength=1.05, lumen_scene_view_distance=120000.0, lumen_max_trace_distance=60000.0).items(): s.set_editor_property('override_'+n, True); s.set_editor_property(n, v)
pp.set_editor_property('settings', s)
MESH = {a.rsplit('.', 1)[1]: a for a in EAL.list_assets('/Game/World2/Import', True) if '/StaticMeshes/' in a}
[EAL.load_asset(a) for a in MESH.values() if '_Bits_' not in a and '_Peak_' not in a]; [unreal.SystemLibrary.execute_console_command(None, c) for c in ('Editor.AsyncStaticMeshCompilationFinishAll', 'Editor.AsyncAssetCompilationFinishAll')]
def rock(mesh, x, y, z, yaw=0, scale=1, tilt=(0, 0), name=None, mat=None):
    a = add(unreal.StaticMeshActor, x, y, z, (tilt[0], tilt[1], yaw), name or mesh); m = a.static_mesh_component; m.set_static_mesh(EAL.load_asset(MESH[mesh])); a.set_actor_scale3d(unreal.Vector(scale, scale, scale)); a.tags = ['Mountain']
    if mesh == 'SM_Mtn_Spire' and not name.startswith('Top'): t = rock('SM_Mtn_SpireTop', x, y, z, yaw, scale, tilt, 'Top'+name, mat); t.tags = ['Mountain', 'Peak']; t.attach_to_actor(a, '', unreal.AttachmentRule.KEEP_WORLD, unreal.AttachmentRule.KEEP_WORLD, unreal.AttachmentRule.KEEP_WORLD, False)
    if mat: m.set_material(0, EAL.load_asset(W2+mat))
    return a
rock('SM_Mtn_Massif', 0, 0, 0, 20, name='Massif'); rock('SM_Mtn_Spire', 1750, 850, 120, 70, name='Spire'); rock('SM_Mtn_Ridge', 1050, -1650, -90, 35, name='Ridge'); rock('SM_Mtn_Arch', 2650, -550, 210, 100, name='Arch')
rock('SM_Mtn_Spire', 3700, 1750, -120, 200, 1.35, name='SpireFar'); rock('SM_Mtn_Massif', 4300, -1900, 60, 140, 1.1, name='MassifFar'); rock('SM_Mtn_Ridge', -300, 2300, 40, 100, 0.9, name='RidgeNorth')
rock('SM_Mtn_Spire', -2300, -2600, -60, 310, 1.1, name='SpireWest'); rock('SM_Mtn_Shard', -1500, -140, 40, 15, 1.0, name='Home').tags = ['Mountain', 'Home']
R = random.Random(12)
for i in range(34):
    for k in range(60):
        x, y, z, sc = R.uniform(-1900, 4700), R.uniform(-3000, 3000), R.uniform(-160, 420), R.choice([0.25, 0.35, 0.5, 0.7, 0.9, 1.2])
        if all(math.hypot(x-a, y-b) > d+130*sc for a, b, d in ((0, 0, 760), (1750, 850, 440), (1050, -1650, 620), (2650, -550, 380), (3700, 1750, 560), (4300, -1900, 830), (-300, 2300, 560), (-1500, -140, 420))): break
    rock(R.choice(['SM_Mtn_Shard', 'SM_Mtn_ShardB']), x, y, z, R.uniform(0, 360), sc, (R.uniform(-9, 9), R.uniform(-9, 9)), f'Shard{i:02d}')
for i in range(16):
    a = i*2*math.pi/16+R.uniform(-.15, .15); d = R.uniform(7500, 13500); g = rock(R.choice(['SM_Mtn_Spire', 'SM_Mtn_Massif', 'SM_Mtn_Ridge']), 1500+d*math.cos(a), d*math.sin(a), R.uniform(-250, 250), R.uniform(0, 360), R.uniform(1.8, 3.4), name=f'Distant{i:02d}'); g.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
for a in AS.get_all_level_actors():
    n = a.get_actor_label()
    if n.startswith('Shard'): a.tags = ['Mountain', 'Shard']
    if n == 'Spire': a.tags = ['Mountain', 'Collapse']
t_ = EAL.load_asset(MESH['SM_Mtn_Shard']); log('collision', t_.get_editor_property('body_setup').get_editor_property('collision_trace_flag'), 'tris', t_.get_num_triangles(0))
def ground(x, y):
    h = unreal.SystemLibrary.line_trace_single(LS.get_current_level().get_outer(), unreal.Vector(x*100, y*100, 160000), unreal.Vector(x*100, y*100, -90000), unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, [], unreal.DrawDebugTrace.NONE, True); return h.to_tuple()[4].z/100 if h else None
def flattest(cx, cy, reach, size):
    best = None
    for i in range(-6, 7):
        for k in range(-6, 7):
            x, y = cx+i*reach/6, cy+k*reach/6; q = [ground(x+a*size, y+b*size) for a, b in ((0, 0), (1, 0), (-1, 0), (0, 1), (0, -1))]
            if None in q: continue
            r = max(q)-min(q); best = min(best, (r, x, y, max(q), min(q))) if best else (r, x, y, max(q), min(q))
    return best
q = flattest(-1500, -140, 75, 10); log('home', q); home = rock('SM_HomePad', q[1], q[2], q[3]+0.6, 0, name='HomePad'); home.tags = ['Pad']; r = flattest(1050, -1650, 330, 10); log('ruin', r); u = rock('SM_Ruin', r[1], r[2], r[3]-0.2, 25, name='Ruin'); u.tags = ['Ruin']
LV = LS.get_current_level().get_outer(); R2 = random.Random(5)
def probe(x, y, top, bottom):
    h = unreal.SystemLibrary.line_trace_single(LV, unreal.Vector(x*100, y*100, top*100), unreal.Vector(x*100, y*100, bottom*100), unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, [], unreal.DrawDebugTrace.NONE, True)
    if not h: return None
    t = h.to_tuple(); return (t[4].z/100, t[6]) if t[0] else None
def scatter(name, mesh, at, solid, plant=False, tag=None):
    if at: a = add(unreal.AltScatter, name=name); a.fill(EAL.load_asset(MESH[mesh]), at, solid, plant); a.tags = [tag] if tag else []; log(name, len(at))
def tf(x, y, z, rot, sc): return unreal.Transform(unreal.Vector(x*100, y*100, z*100), unreal.Rotator(roll=rot[0], pitch=rot[1], yaw=rot[2]), unreal.Vector(sc, sc, sc))
BIG = (('Massif', 0, 0, 760), ('Ridge', 1050, -1650, 600), ('Spire', 1750, 850, 420), ('Arch', 2650, -550, 340), ('RidgeNorth', -300, 2300, 540), ('SpireFar', 3700, 1750, 560), ('MassifFar', 4300, -1900, 830), ('SpireWest', -2300, -2600, 460), ('Home', -1500, -140, 130))
# torn blocks that hang below each island, with smaller stones around them
chunks = dict(SM_Chunk_A=[], SM_Chunk_B=[], SM_Chunk_C=[]); grit = []
for n, cx, cy, rad in BIG:
    for i in range(int(7+rad/45)):
        a, d = R2.uniform(0, 6.283), rad*R2.uniform(0.15, 1.02); x, y = cx+d*math.cos(a), cy+d*math.sin(a); u = probe(x, y, -900, 500); z = (u[0] if u else R2.uniform(-120, 0)); sc = rad/420*R2.choice([0.35, 0.5, 0.6, 0.9, 1.3]); gap = R2.uniform(14, 60)*max(0.6, sc); z0 = z-gap-10*sc
        if z0 < -700: continue
        chunks[R2.choice(list(chunks))].append(tf(x, y, z0, (R2.uniform(-14, 14), R2.uniform(-14, 14), R2.uniform(0, 360)), sc))
        for k in range(R2.randint(2, 5)): b = R2.uniform(0, 6.283); e = sc*R2.uniform(14, 30); chunks[R2.choice(list(chunks))].append(tf(x+e*math.cos(b), y+e*math.sin(b), z0+R2.uniform(-22, 16)*sc, (R2.uniform(-60, 60), R2.uniform(-60, 60), R2.uniform(0, 360)), sc*R2.uniform(0.05, 0.22)))
for k, v in chunks.items(): scatter('Hanging_'+k, k, v, True, tag='Chunk')
# roots over the broken edge
roots = dict(SM_Roots_A=[], SM_Roots_B=[]); rims = {}
for n, cx, cy, rad in BIG:
    rims[n] = []
    for i in range(int(rad*0.42)):
        a = i*2*math.pi/int(rad*0.42)+R2.uniform(-.004, .004); last = None
        for d in range(int(rad*0.45), int(rad*1.35), 5 if rad > 200 else 2):
            z = ground(cx+d*math.cos(a), cy+d*math.sin(a))
            if z is None or (last and z < last[2]-70): break
            last = (cx+d*math.cos(a), cy+d*math.sin(a), z, a)
        if last: rims[n].append(last)
    for x, y, z, a in rims[n]:
        if z < 70 and R2.random() < 0.62: roots[R2.choice(list(roots))].append(tf(x+0.4*math.cos(a), y+0.4*math.sin(a), z-0.9, (0, 0, math.degrees(a)-90+R2.uniform(-15, 15)), R2.uniform(0.55, 1.35)))
for k, v in roots.items(): scatter('Roots_'+k, k, v, False)
# grit falling from three undersides near the flight path
for n, cx, cy, rad in BIG[:4]:
    u = [(probe(cx+rad*0.45*math.cos(a), cy+rad*0.45*math.sin(a), -900, 500), a) for a in (0.6, 2.5, 4.1)]
    for h, a in u[:2]:
        if h: p_ = add(unreal.NiagaraActor, cx+rad*0.45*math.cos(a), cy+rad*0.45*math.sin(a), h[0]-1, name=f'Pebbles_{n}'); p_.niagara_component.set_asset(EAL.load_asset('/Game/FX/NS_Pebbles')); p_.niagara_component.set_variable_float('User.Size', rad*8.0)
# one waterfall, rebuilt: the calmest stretch of the Massif's edge that faces home, where a stream could really run
best = None
for x, y, z, a in rims['Massif']:
    if not math.radians(140) < a < math.radians(262): continue
    for turn in (-0.3, 0, 0.3):
        c, s_ = math.cos(a+turn), math.sin(a+turn); up = [ground(x-d*c, y-d*s_) for d in (3, 8, 14, 20, 26)]; out = ground(x+9*c, y+9*s_)
        if None in up or (out is not None and out > z-60): continue
        cost = sum(abs(g-(z+0.035*d)) for g, d in zip(up, (3, 8, 14, 20, 26)))+0.15*max(0, z-60)
        if best is None or cost < best[0]: best = (cost, x, y, z, a+turn)
log('waterfall', [round(v, 2) for v in best]); _, x, y, z, a = best; w = rock('SM_Fall', x+0.6*math.cos(a), y+0.6*math.sin(a), z+0.45, math.degrees(a), 1.25, name='Waterfall'); w.tags = ['Water']; c = w.static_mesh_component; c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION); c.set_editor_property('cast_shadow', False)
n = add(unreal.NiagaraActor, x+1.5*math.cos(a), y+1.5*math.sin(a), z, (0, 0, math.degrees(a)), 'WaterfallMist'); n.niagara_component.set_asset(EAL.load_asset('/Game/FX/NS_FallMist'))
# the other waterfalls stay as they were until this one is approved
falls = 0
for key in ('Ridge', 'Spire', 'Arch', 'RidgeNorth'):
    r_ = sorted(rims[key], key=lambda v: v[2])
    for x, y, z, a in r_[:1]+r_[len(r_)//5:len(r_)//5+1]: n = add(unreal.NiagaraActor, x+4*math.cos(a), y+4*math.sin(a), z-1, (0, 0, math.degrees(a)-90), f'OldWaterfall{falls}'); n.niagara_component.set_asset(EAL.load_asset('/Game/FX/NS_Waterfall')); falls += 1
# one kind of tree, on one island: thicker in hollows and on gentle ground, thinning out toward the snow
def lump(x, y): return math.sin(x*0.021+1.3)*math.sin(y*0.019+0.4)+0.6*math.sin(x*0.047-y*0.038)+0.35*math.sin(y*0.09+x*0.07)
trees = []; tries = 0
while len(trees) < NT and tries < NT*60:
    tries += 1; a, d = R2.uniform(0, 6.283), 760*math.sqrt(R2.random())*1.05; x, y = d*math.cos(a), d*math.sin(a)
    if lump(x, y) < R2.uniform(0.0, 0.9): continue
    h = probe(x, y, 700, -80)
    if not h: continue
    z, nr = h; nz = nr.z if hasattr(nr, 'z') else 1
    if nz < 0.80 or z > R2.uniform(70, 135) or math.hypot(x-best[1], y-best[2]) < 14: continue
    trees.append(tf(x, y, z-0.35, (R2.uniform(-2.5, 2.5), R2.uniform(-2.5, 2.5), R2.uniform(0, 360)), R2.choice([0.45, 0.6, 0.75, 0.9, 1.0, 1.1, 1.25])*(1-0.35*max(0, z-60)/75)))
# the fort stands on the flattest ground near the Massif's edge and faces the way in from home; the trees keep clear of it
FX, FY = -400, 498; fz = [ground(FX+a, FY+b) for a in range(-16, 17, 4) for b in range(-16, 17, 4)]; fz = sorted(v for v in fz if v is not None); fort = add(unreal.AltFort, FX, FY, fz[len(fz)//2], (0, 0, 211), 'Fort'); log('fort', FX, FY, [round(v, 1) for v in (fz[0], fz[len(fz)//2], fz[-1])])
trees = [t for t in trees if math.hypot(t.translation.x/100-FX, t.translation.y/100-FY) > 31]
scatter('Spruces', 'SM_Spruce', trees, True, True, 'Tree')
add(unreal.PlayerStart, q[1]+16, q[2], q[3]+22, (0, 8, 0), name='Start'); log('saved', LS.save_current_level(), len(AS.get_all_level_actors()), 'actors')
