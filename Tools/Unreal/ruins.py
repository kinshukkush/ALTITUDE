"""Prepare the copied Dark Ruins files for this game: collision for the drone and bullets, and textures no larger than needed. Only the copies in this project change.
Arguments: collide, shrink."""
import sys, unreal, json; sys.path.insert(0, unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + 'Tools/Unreal'); sys.path.insert(0, unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + 'Tools')
from altlib import *
from ruins_copy import J, keep; SM = unreal.EditorStaticMeshLibrary; ms = sorted({p['m'] for p in J['parts'] if keep(p)}); want = lambda k: len(sys.argv) < 2 or k in sys.argv
LOOSE = ('Board', 'Barrel', 'Crate', 'Column_', 'Coffin', 'Lantern', 'Candles', 'Pole', 'Pot_', 'Bell', 'Decoration')
if want('collide'):
    for p in ms:
        o = EAL.load_asset(p); b = o.get_bounding_box(); s = max(b.max.x-b.min.x, b.max.y-b.min.y, b.max.z-b.min.z); n = p.split('/')[-1]; loose = any(k in n for k in LOOSE)
        if loose: SM.remove_collisions(o); SM.add_simple_collisions(o, unreal.ScriptCollisionShapeType.NDOP18 if any(k in n for k in ('Barrel', 'Column_', 'Pot_', 'Bell', 'Lantern')) else unreal.ScriptCollisionShapeType.BOX)
        o.get_editor_property('body_setup').set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_DEFAULT if loose else unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE); EAL.save_loaded_asset(o, False)
    log('COLLIDE OK', len(ms))
if want('shrink'):
    n = 0; seen = set()
    for f in sorted({x for p in J['parts'] if keep(p) for u in [p['m']]+[k for k in p['k'] if k] for x in J['need'].get(u, [])}):
        t = EAL.load_asset(f)
        if isinstance(t, unreal.Texture2D) and t.get_editor_property('max_texture_size') != 2048: t.set_editor_property('max_texture_size', 2048); EAL.save_loaded_asset(t, False); n += 1
    log('SHRINK OK', n)
log('RUINS DONE')
