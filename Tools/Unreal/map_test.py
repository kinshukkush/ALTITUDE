"""Build the grey test level: two test islands, sun, sky, clouds, fog, a player start."""
import unreal
log = lambda *a: unreal.log('ALTPY ' + ' '.join(map(str, a))); EAL = unreal.EditorAssetLibrary; M = '/Game/Maps/L_TestIsland'
LS = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); AS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
log('level', LS.load_level(M) if EAL.does_asset_exist(M) else LS.new_level(M))
for a in AS.get_all_level_actors():
    if not isinstance(a, (unreal.WorldSettings, unreal.Brush)): AS.destroy_actor(a)
def add(c, x=0, y=0, z=0, r=(0, 0, 0)): return AS.spawn_actor_from_class(c, unreal.Vector(x*100, y*100, z*100), unreal.Rotator(roll=r[0], pitch=r[1], yaw=r[2]))
sun = add(unreal.DirectionalLight, 0, 0, 900, (0, -32, 40)); c = sun.light_component; c.set_mobility(unreal.ComponentMobility.MOVABLE); c.set_intensity(75000); c.set_editor_property('atmosphere_sun_light', True); c.set_editor_property('cast_cloud_shadows', True)
add(unreal.SkyAtmosphere, 0, 0, -3200); add(unreal.VolumetricCloud, 0, 0, -3200)
sk = add(unreal.SkyLight); k = sk.light_component; k.set_mobility(unreal.ComponentMobility.MOVABLE); k.set_editor_property('real_time_capture', True)
f = add(unreal.ExponentialHeightFog, 0, 0, -400); f.component.set_editor_property('fog_density', 0.004); f.component.set_editor_property('fog_height_falloff', 0.05)
pp = add(unreal.PostProcessVolume); pp.set_editor_property('unbound', True); s = pp.settings
for n, v in dict(auto_exposure_min_brightness=10.0, auto_exposure_max_brightness=16.0, auto_exposure_bias=0.0, motion_blur_amount=0.25).items(): s.set_editor_property('override_' + n, True); s.set_editor_property(n, v)
pp.set_editor_property('settings', s)
I = unreal.load_class(None, '/Script/Altitude.AltTestIsland'); a = add(I); a.set_actor_label('TestIsland')
b = add(I, 1500, -700, 120); b.set_editor_property('seed', 5); b.set_editor_property('radius_m', 260); b.set_actor_label('TestIslandSmall')
add(unreal.PlayerStart, -1100, 0, 230)
for n, z in (('Engine', 1024), ('Propeller', 1024), ('Details', 2048), ('Body', 4096)):
    for t in ('BaseColor', 'Normal', 'ORM'):
        x = EAL.load_asset(f'/Game/UAV/Import/UAV/Textures/M_UAV_{n}_{t}')
        if x and x.get_editor_property('max_texture_size') != z: x.set_editor_property('max_texture_size', z); EAL.save_loaded_asset(x)
log('saved', LS.save_current_level()); log('MAP DONE', len(AS.get_all_level_actors()))
