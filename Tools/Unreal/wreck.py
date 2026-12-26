"""Import the broken airframe and give every drone part a simple shape, so it can tumble after a crash."""
import sys, unreal; sys.path.insert(0, unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + 'Tools/Unreal')
from altlib import *
N = ('SM_Wreck_Hull', 'SM_Wreck_WingL', 'SM_Wreck_WingR'); D = '/Game/UAV/Wreck'; I = '/Game/UAV/Import/UAV/StaticMeshes/'; SM = unreal.EditorStaticMeshLibrary; bring([(f'{P}ArtSource/Wreck/{n}.glb', n) for n in N], D+'/In'); body = EAL.load_asset(I+'UAV_Airframe').get_material(0)
for n in N:
    if EAL.does_asset_exist(f'{D}/{n}'): EAL.delete_asset(f'{D}/{n}')
    o = EAL.duplicate_asset(f'{D}/In/{n}/StaticMeshes/{n}', f'{D}/{n}'); o.set_material(0, body); s = o.get_editor_property('nanite_settings'); s.set_editor_property('enabled', False); o.set_editor_property('nanite_settings', s); SM.remove_collisions(o); SM.add_simple_collisions(o, unreal.ScriptCollisionShapeType.NDOP26); EAL.save_loaded_asset(o); b = o.get_bounding_box(); log(n, [round(x) for x in (b.min.x, b.max.x, b.min.y, b.max.y)])
EAL.delete_directory(D+'/In')
for n in ('UAV_Engine', 'UAV_Propeller', 'UAV_Elevon_L_Inner', 'UAV_Elevon_L_Outer', 'UAV_Elevon_R_Inner', 'UAV_Elevon_R_Outer'): o = EAL.load_asset(I+n); SM.remove_collisions(o); SM.add_simple_collisions(o, unreal.ScriptCollisionShapeType.NDOP18); EAL.save_loaded_asset(o)
log('WRECK DONE')
