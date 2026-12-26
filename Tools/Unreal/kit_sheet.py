"""Lay out rocks in a row on a scratch level, each about 12 m wide, to see their shape and which way they face. Usage: kit_sheet.py key [key ...]
Four rows, 60 m apart, each turned a quarter further: they show the sides that look along -Y, -X, +Y and +X. They wear the game's own cliff material. The level /Game/Developers/KitSheet is scratch."""
import sys, unreal, json; sys.path.insert(0, unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + 'Tools/Unreal')
from altlib import *
K = json.load(open(P+'ArtSource/Cliffs/kit.json')); M = '/Game/Developers/KitSheet'; LS = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); AS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem); LS.load_level(M) if EAL.does_asset_exist(M) else LS.new_level(M)
for a in AS.get_all_level_actors():
    if not isinstance(a, (unreal.WorldSettings, unreal.Brush)): AS.destroy_actor(a)
def add(c, x=0, y=0, z=0, r=(0, 0, 0)): return AS.spawn_actor_from_class(c, unreal.Vector(x*100, y*100, z*100), unreal.Rotator(roll=r[0], pitch=r[1], yaw=r[2]))
MOV = unreal.ComponentMobility.MOVABLE; c = add(unreal.DirectionalLight, 0, 0, 90, (0, -40, 60)).light_component; c.set_mobility(MOV); c.set_intensity(60000); c.set_editor_property('atmosphere_sun_light', True); c = add(unreal.DirectionalLight, 0, 0, 90, (0, -40, 240)).light_component; c.set_mobility(MOV); c.set_intensity(40000); c.set_editor_property('cast_shadows', False)
add(unreal.SkyAtmosphere, 0, 0, -3200); c = add(unreal.SkyLight).light_component; c.set_mobility(MOV); c.set_editor_property('real_time_capture', True)
pp = add(unreal.PostProcessVolume); pp.set_editor_property('unbound', True); s = pp.settings
for n, v in dict(auto_exposure_min_brightness=15.6, auto_exposure_max_brightness=15.6).items(): s.set_editor_property('override_'+n, True); s.set_editor_property(n, v)
pp.set_editor_property('settings', s); keys = [k for q in sys.argv[1:] for k in K if q in k]
for i, k in enumerate(keys):
    b = K[k]; w = max(h-l for h, l in zip(b['hi'], b['lo']))/100; sc = 12/w
    m = k.split('/')[4].rsplit('_', 1)[1]; ours = next((EAL.load_asset(q) for q in (f'/Game/World3/MI_R_{m}_S' if '_RM' in k or '_Smart' in k else f'/Game/World3/MI_R_{m}',) if EAL.does_asset_exist(q)), None)
    for row in range(4): a = add(unreal.StaticMeshActor, i*16, row*60, 0, (0, 0, 90*row)); a.static_mesh_component.set_static_mesh(EAL.load_asset(k)); a.set_actor_scale3d(unreal.Vector(sc, sc, sc)); ours and a.static_mesh_component.set_material(0, ours)
    log(i, k.split('/')[-1])
add(unreal.PlayerStart, 0, -60, 30); log('SHEET', LS.save_current_level())
