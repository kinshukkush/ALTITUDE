"""List the size, detail and textures of every Megascans rock the game holds. Reads only. Writes ArtSource/Cliffs/kit.json."""
import sys, unreal, json; sys.path.insert(0, unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + 'Tools/Unreal')
from altlib import *
KEYS = ('Cliff', 'Boulder', 'Icelandic', 'Formation', 'Nordic_Beach_Rock', 'Limestone', 'Beach_Rock', 'Rocky_Ground', 'Beach_Stone'); out = {}
for a in EAL.list_assets('/Game/MS/3D', True):
    n = a.rsplit('.', 1)[1]
    if not n.startswith('SM_') or not any(k in a for k in KEYS): continue
    o = EAL.load_asset(a)
    if not isinstance(o, unreal.StaticMesh): continue
    b = o.get_bounding_box(); mats = []
    for s in o.static_materials:
        m = s.material_interface
        if not m: continue
        tx = {}
        for k in MEL.get_texture_parameter_names(m): t = MEL.get_material_instance_texture_parameter_value(m, k) if isinstance(m, unreal.MaterialInstanceConstant) else None; tx[str(k)] = t.get_path_name().split('.')[0] if t else None
        mats.append(dict(m=m.get_path_name().split('.')[0], base=m.get_base_material().get_path_name().split('.')[0], tx=tx))
    out[a.split('.')[0]] = dict(lo=[round(v, 1) for v in (b.min.x, b.min.y, b.min.z)], hi=[round(v, 1) for v in (b.max.x, b.max.y, b.max.z)], nanite=o.get_editor_property('nanite_settings').enabled, fall=o.get_num_triangles(0), uv=o.get_num_uv_channels(0) if hasattr(o, 'get_num_uv_channels') else -1, mats=mats)
os.makedirs(P+'ArtSource/Cliffs', exist_ok=True); json.dump(out, open(P+'ArtSource/Cliffs/kit.json', 'w'), indent=1); log('KIT', len(out))
