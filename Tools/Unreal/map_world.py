"""Build the main level: mountains floating above a sea of cloud."""
import sys, unreal, random, math; sys.path.insert(0, unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + 'Tools/Unreal')
from altlib import *
M = '/Game/Maps/L_Archipelago'; LS = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); AS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
LS.load_level(M) if EAL.does_asset_exist(M) else LS.new_level(M)
for a in AS.get_all_level_actors():
    if not isinstance(a, (unreal.WorldSettings, unreal.Brush)): AS.destroy_actor(a)
def add(c, x=0, y=0, z=0, r=(0, 0, 0), name=None):
    a = AS.spawn_actor_from_class(c, unreal.Vector(x*100, y*100, z*100), unreal.Rotator(roll=r[0], pitch=r[1], yaw=r[2])); name and a.set_actor_label(name); return a
MOV = unreal.ComponentMobility.MOVABLE
sun = add(unreal.DirectionalLight, 0, 0, 900, (0, -24, 128), 'Sun'); c = sun.light_component; c.set_mobility(MOV)
for k, v in dict(intensity=95000.0, atmosphere_sun_light=True, cast_cloud_shadows=False, light_source_angle=0.55, dynamic_shadow_distance_movable_light=400000.0, light_color=unreal.Color(r=255, g=246, b=233, a=255)).items(): c.set_editor_property(k, v)
sa = add(unreal.SkyAtmosphere, 0, 0, -3200, name='Sky'); sa.sky_atmosphere_component.set_editor_property('transform_mode', unreal.SkyAtmosphereTransformMode.PLANET_TOP_AT_COMPONENT_TRANSFORM)
cl = add(unreal.VolumetricCloud, 0, 0, -3200, name='Clouds').get_component_by_class(unreal.VolumetricCloudComponent); src = cl.get_editor_property('material')
log('cloud material', src.get_path_name(), 'scalars', [f'{n}={MEL.get_material_instance_scalar_parameter_value(src, n):.3g}' if isinstance(src, unreal.MaterialInstanceConstant) else str(n) for n in MEL.get_scalar_parameter_names(src)])
CM = instance('/Game/World/MI_CloudSea', src)
for n, v in dict(Cloud_GlobalCoverage=0.05, Cloud_GlobalDensity=0.05, Layout_CloudGlobalScale=60.0).items(): MEL.set_material_instance_scalar_parameter_value(CM, n, v)
EAL.save_loaded_asset(CM)
for n, v in dict(material=CM, layer_bottom_altitude=0.9, layer_height=1.7, tracing_start_max_distance=60.0, tracing_max_distance=70.0, view_sample_count_scale=1.6, planet_radius=6360.0).items(): cl.set_editor_property(n, v)
sk = add(unreal.SkyLight, name='SkyLight').light_component; sk.set_mobility(MOV); sk.set_editor_property('real_time_capture', True); sk.set_editor_property('lower_hemisphere_is_black', False); sk.set_editor_property('intensity', 1.5)
f = add(unreal.ExponentialHeightFog, 0, 0, -520, name='Haze').component
for k, v in dict(fog_density=0.010, fog_height_falloff=0.09, fog_max_opacity=0.92, start_distance=8000.0).items(): f.set_editor_property(k, v)
pp = add(unreal.PostProcessVolume, name='Look'); pp.set_editor_property('unbound', True); s = pp.settings
for n, v in dict(auto_exposure_min_brightness=11.5, auto_exposure_max_brightness=15.5, auto_exposure_bias=0.35, auto_exposure_speed_up=2.0, auto_exposure_speed_down=1.5, motion_blur_amount=0.28, bloom_intensity=0.35, vignette_intensity=0.28, film_slope=0.90, film_toe=0.56, lumen_scene_view_distance=120000.0, lumen_max_trace_distance=60000.0).items(): s.set_editor_property('override_'+n, True); s.set_editor_property(n, v)
pp.set_editor_property('settings', s)
MESH = {a.rsplit('.', 1)[1]: a for a in EAL.list_assets('/Game/World/Import', True) if '/StaticMeshes/' in a}
def rock(mesh, x, y, z, yaw=0, scale=1, tilt=(0, 0), name=None, mat=None):
    a = add(unreal.StaticMeshActor, x, y, z, (tilt[0], tilt[1], yaw), name or mesh); m = a.static_mesh_component; m.set_static_mesh(EAL.load_asset(MESH[mesh])); a.set_actor_scale3d(unreal.Vector(scale, scale, scale)); a.tags = ['Mountain']
    if mesh == 'SM_Mtn_Spire' and not name.startswith('Top'): t = rock('SM_Mtn_SpireTop', x, y, z, yaw, scale, tilt, 'Top'+name, mat); t.tags = ['Mountain', 'Peak']; t.attach_to_actor(a, '', unreal.AttachmentRule.KEEP_WORLD, unreal.AttachmentRule.KEEP_WORLD, unreal.AttachmentRule.KEEP_WORLD, False)
    if mat: m.set_material(0, EAL.load_asset('/Game/World/'+mat))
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
falls = 0
for cx, cy, reach in ((0, 0, 760), (1050, -1650, 640), (1750, 850, 440), (2650, -550, 380), (-300, 2300, 560)):
    # walk outward along a few headings to the last ground before the drop, and pour the stream from the lowest rim
    rims = []
    for k in range(24):
        a = k*math.pi/12; last = None
        for d in range(int(reach*0.4), int(reach*1.25), 12):
            z = ground(cx+d*math.cos(a), cy+d*math.sin(a))
            if z is None or (last and z < last[2]-60): break
            last = (cx+d*math.cos(a), cy+d*math.sin(a), z, a)
        if last: rims.append(last)
    rims.sort(key=lambda r: r[2])
    for x, y, z, a in rims[:1]+rims[4:5]:
        n = add(unreal.NiagaraActor, x+4*math.cos(a), y+4*math.sin(a), z-1, (0, 0, math.degrees(a)-90), f'Waterfall{falls}'); n.niagara_component.set_asset(EAL.load_asset('/Game/FX/NS_Waterfall')); falls += 1
log('waterfalls', falls)
add(unreal.PlayerStart, q[1]+16, q[2], q[3]+22, (0, 8, 0), name='Start'); log('saved', LS.save_current_level(), len(AS.get_all_level_actors()), 'actors')
