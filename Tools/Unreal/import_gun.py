"""Import the gun drone from a working copy of the owner's .glb, one mesh per moving part, into /Game/Gun."""
import sys, unreal, shutil; sys.path.insert(0, unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + 'Tools/Unreal')
from altlib import *
src = P+'gundrone/GunDrone.glb'; tmp = P+'Intermediate/GunImport/GunDrone.glb'; os.makedirs(os.path.dirname(tmp), exist_ok=True); shutil.copyfile(src, tmp); D = '/Game/Gun'; SM = unreal.EditorStaticMeshLibrary
if 'fix' not in sys.argv: bring([(tmp, 'GunDrone')], D+'/Import')
for a in EAL.list_assets(D+'/Import', True):
    o = EAL.load_asset(a)
    if isinstance(o, unreal.StaticMesh):
        n = o.get_editor_property('nanite_settings'); n.set_editor_property('enabled', False); o.set_editor_property('nanite_settings', n); SM.remove_collisions(o); SM.add_simple_collisions(o, unreal.ScriptCollisionShapeType.NDOP18); EAL.save_loaded_asset(o)
        b = o.get_bounding_box(); log('MESH', a, o.get_num_triangles(0), 'min', [round(x, 1) for x in (b.min.x, b.min.y, b.min.z)], 'max', [round(x, 1) for x in (b.max.x, b.max.y, b.max.z)], [str(m.material_interface.get_name()) if m.material_interface else None for m in o.static_materials])
    elif isinstance(o, unreal.Texture2D): log('TEX', a.rsplit('/', 1)[1], o.blueprint_get_size_x(), 'srgb', o.srgb)
    else: log(type(o).__name__, a)
log('GUN DONE')
