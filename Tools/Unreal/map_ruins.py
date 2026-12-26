"""Set the Dark Ruins into the west face of the Massif: temple front, corridor and cave, with their lights and targets. Changes only actors tagged Ruins, and swaps the Massif for its carved copy.
Can be run again at any time. The argument "out" takes the ruins away and puts the old mountain back."""
import sys, unreal, json, math, collections; ROOT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()); sys.path[:0] = [ROOT+'Tools/Unreal', ROOT+'Tools']
from altlib import *
from ruins_copy import J, keep
LS = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); AS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem); LS.load_level('/Game/Maps/L_Archipelago2'); MOV = unreal.ComponentMobility.MOVABLE; IMP = '/Game/World2/Import/%s/StaticMeshes/%s'
SPOT = json.load(open(ROOT+'ArtSource/Ruins/spot.json')); O = SPOT['door']; PW, YAW = SPOT['at_world'], SPOT['yaw_world']
for a in AS.get_all_level_actors():
    if a.actor_has_tag('Ruins'): AS.destroy_actor(a)
    elif a.get_actor_label() == 'Massif': m = a; m.static_mesh_component.set_static_mesh(EAL.load_asset(IMP % (('SM_Mtn_Massif',)*2 if 'out' in sys.argv else ('SM_Mtn_MassifCut',)*2)))
if 'out' in sys.argv: LS.save_current_level(); log('RUINS OUT'); sys.exit()
def world(x, y, z): c, s = math.cos(math.radians(YAW)), math.sin(math.radians(YAW)); x, y, z = x-O[0], y-O[1], z-O[2]; return unreal.Vector((PW[0]+x*c-y*s)*100, (PW[1]+x*s+y*c)*100, (PW[2]+z)*100)
def add(cls, x, y, z, rot=(0, 0, 0), name=None): a = AS.spawn_actor_from_class(cls, world(x, y, z), unreal.Rotator(roll=rot[0], pitch=rot[1], yaw=rot[2]+YAW)); a.set_actor_label(name or cls.__name__); a.tags = ['Ruins']; return a
lining = AS.spawn_actor_from_class(unreal.StaticMeshActor, m.get_actor_location(), m.get_actor_rotation()); lining.set_actor_label('RuinLining'); lining.tags = ['Ruins']; lining.static_mesh_component.set_static_mesh(EAL.load_asset(IMP % (('SM_RuinLining',)*2)))
# the sample's layered cave rock shows red outside its own project, so those walls wear a dark version of this game's rock
ROCK = instance('/Game/World2/MI_RuinRock', EAL.load_asset('/Game/World2/M_Rock2'))
for k, v in dict(RockA=(0.060, 0.060, 0.064, 1), RockB=(0.150, 0.144, 0.134, 1), RockC=(0.115, 0.098, 0.080, 1)).items(): MEL.set_material_instance_vector_parameter_value(ROCK, k, unreal.LinearColor(*v))
for k, v in dict(Snow=0.0, Ground=0.0, Streaks=1.0, Scale=1.6, SnowLine=4000.0, Wet=0.35).items(): MEL.set_material_instance_scalar_parameter_value(ROCK, k, v)
MEL.update_material_instance(ROCK); EAL.save_loaded_asset(ROCK); lining.static_mesh_component.set_material(0, ROCK); OURS = ('MI_ullqbb1ga_RM', 'MI_vdssailfa_Smart', 'MI_venrdcgga_RM')
# every mesh once, with all its places. The actor's own space is the sample level's space, moved so the door is at zero
R = add(unreal.AltRuins, *O, name='DarkRuins'); G = collections.defaultdict(list); left = collections.Counter()
HP = (('Candles', 8), ('FlameCard', 0), ('Bell', 8), ('Pot_', 12), ('Lantern', 20), ('Board', 26), ('Barrel', 45), ('Crate', 50), ('Pole', 60), ('Decoration', 260), ('Coffin', 420), ('Column_', 300))
def hp(n, size): h = next((v for k, v in HP if k in n), 0); return h*max(1, min(2.2, size/250)) if h else 0
for p in J['parts']:
    n = p['m'].split('/')[-1]
    if not keep(p) or 'FlameCard' in n: continue
    size = 2*max(p['e']); h = hp(n, size); G[(p['m'], tuple(k or '' for k in p['k']), h > 0, size > 45 and p['s'], size > 60)].append((p, h))
for (mesh, mats, breaks, shadow, solid), ps in G.items():
    at = [unreal.Transform(unreal.Vector(t[0]-O[0]*100, t[1]-O[1]*100, t[2]-O[2]*100), unreal.Quat(*t[3:7]).rotator(), unreal.Vector(*t[7:10])) for t in (p['t'] for p, _ in ps)]; base = EAL.load_asset(mesh); own = [x.material_interface.get_path_name().split('.')[0] if x.material_interface else '' for x in base.static_materials]
    R.add_set(base, [ROCK if k.endswith(OURS) else EAL.load_asset(k) if k and k != own[i] else None for i, k in enumerate(mats) if i < len(own)], at, float(sum(h for _, h in ps)/len(ps)) if breaks else 0.0, solid or breaks, shadow)
R.set_rooms(unreal.Vector(300, -4600, -1400), unreal.Vector(8800, 3000, 4200)); log('sets', len(G), 'things', sum(map(len, G.values())))
# eyes get used to the dark in here: an exposure of its own for the rooms
pp = add(unreal.PostProcessVolume, 66, -6, 40, name='RuinEyes'); pp.set_actor_scale3d(unreal.Vector(42, 28, 20)); s = pp.get_editor_property('settings'); pp.set_editor_property('priority', 10.0); pp.set_editor_property('blend_radius', 700.0)
for n, v in dict(auto_exposure_min_brightness=2.0, auto_exposure_max_brightness=8.0, auto_exposure_bias=-1.1, bloom_intensity=0.7, bloom_threshold=1.0, white_temp=6300.0, vignette_intensity=0.38, lumen_scene_lighting_quality=0.5, lumen_scene_detail=0.5, lumen_final_gather_quality=0.5, lumen_scene_view_distance=9000.0, lumen_max_trace_distance=7000.0).items(): s.set_editor_property('override_'+n, True); s.set_editor_property(n, v)
pp.set_editor_property('settings', s)
def lamp(kind, x, y, z, cd, rgb, radius, rot=(0, 0, 0), shadow=False, name='Lamp', src=12, **kw):
    a = add(kind, x, y, z, rot, name); c = a.get_component_by_class(unreal.LocalLightComponent); c.set_mobility(MOV); c.set_editor_property('intensity_units', unreal.LightUnits.CANDELAS); c.set_intensity(cd); c.set_light_color(unreal.LinearColor(*rgb, 1)); c.set_attenuation_radius(radius*100); c.set_cast_shadows(shadow); c.set_editor_property('max_draw_distance', 16000.0); c.set_editor_property('max_distance_fade_range', 3000.0)
    for k, v in dict(source_radius=src, **kw).items(): c.set_editor_property(k, v)
    return a
PT, SP = unreal.PointLight, unreal.SpotLight; WARM, COLD, GREEN = (1.0, .46, .17), (.55, .74, 1.0), (.16, 1.0, .42)
# daylight falling through the broken roof, colder than the fires; green light from the chasm behind the great arch
ORIG = {i: (lambda r: (r.roll, r.pitch, r.yaw))(unreal.Quat(*next(l['t'] for l in J['lights'] if l['n'].startswith(n) and abs(l['t'][0]-x) < 5)[3:7]).rotator()) for i, n, x in ((1, 'Cave_Spot', 6457.36), (2, 'Cave_Spot', 7907.6), (3, 'Chasm_Spot', 7635.4), (4, 'Chasm_Spot', 9388.71))}
lamp(SP, 64.6, -17.1, 51.4, 2600, COLD, 32, ORIG[1], False, 'RoofLight', 120, inner_cone_angle=12.0, outer_cone_angle=34.0, volumetric_scattering_intensity=6.0); lamp(SP, 79.1, -6.8, 48.3, 1500, COLD, 30, ORIG[2], False, 'RoofLight2', 120, inner_cone_angle=12.0, outer_cone_angle=34.0, volumetric_scattering_intensity=6.0)
lamp(SP, 76.4, 15.4, 25.4, 900, GREEN, 24, ORIG[3], False, 'GreenGlow', 60, inner_cone_angle=20.0, outer_cone_angle=60.0, volumetric_scattering_intensity=3.0); lamp(SP, 93.9, 10.6, 23.1, 900, GREEN, 24, ORIG[4], False, 'GreenGlow2', 60, inner_cone_angle=20.0, outer_cone_angle=60.0, volumetric_scattering_intensity=3.0)
C = [p for p in J['parts'] if 'Candles' in p['m'] and keep(p)]; P = [[v/100 for v in p['o']] for p in C]; seeds = []
for q in sorted(P, key=lambda q: -sum(math.dist(q, r) < 3 for r in P)):
    if all(math.dist(q, r[0]) > 5 for r in seeds): seeds.append((q, sum(math.dist(q, r) < 3 for r in P)))
for q, k in seeds[:9]: lamp(PT, q[0], q[1], q[2]+0.7, 30+6.0*min(k, 12), WARM, 11, name='Candlelight')
log('candle groups', len(seeds), [[round(v) for v in q]+[k] for q, k in seeds[:12]])
f = add(unreal.AltFort, *O, rot=(0, 0, 180), name='RuinTargets'); f.set_editor_property('plan', 1)
LS.save_current_level(); log('RUINS MAP DONE')
