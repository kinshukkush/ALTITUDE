"""Import the delta wing from a working copy of the owner's .glb, one mesh per moving part, into /Game/UAV."""
import unreal, shutil, os, sys
P = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()); EAL = unreal.EditorAssetLibrary; log = lambda *a: unreal.log('ALTPY ' + ' '.join(map(str, a)))
src = P + 'UAV_DeltaWing.glb'; tmp = P + 'Intermediate/UAVImport/UAV.glb'; os.makedirs(os.path.dirname(tmp), exist_ok=True); shutil.copyfile(src, tmp)
D = '/Game/UAV'
if 'fix' not in sys.argv:
    t = unreal.AssetImportTask(); t.filename = tmp; t.destination_path = D + '/Import'; t.automated = True; t.save = True; t.replace_existing = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
for a in EAL.list_assets(D + '/Import', True):
    o = EAL.load_asset(a)
    if isinstance(o, unreal.StaticMesh):
        n = o.get_editor_property('nanite_settings'); n.set_editor_property('enabled', False); o.set_editor_property('nanite_settings', n); EAL.save_loaded_asset(o)
        b = o.get_bounding_box(); log('MESH', a, o.get_num_triangles(0), 'min', [round(x, 1) for x in (b.min.x, b.min.y, b.min.z)], 'max', [round(x, 1) for x in (b.max.x, b.max.y, b.max.z)], 'mats', [str(m.material_interface.get_name()) if m.material_interface else None for m in o.static_materials])
    elif isinstance(o, unreal.Texture2D): log('TEX', a, o.blueprint_get_size_x(), 'srgb', o.srgb)
    else: log(type(o).__name__, a)
log('IMPORT DONE')
