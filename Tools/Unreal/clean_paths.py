"""Imported pictures remember the full path of the file they came from. This cuts it down to the file name, so no computer path ends up in Git. Safe to run at any time."""
import sys, unreal; sys.path.insert(0, unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + 'Tools/Unreal')
from altlib import *
n = 0; C = P+'Content/'
for r, d, f in os.walk(C):
    if any(r[len(C):].startswith(k) for k in ('MS', 'Fab', 'CustomAssets', 'Smart', 'Materials', 'Textures', 'Developers', 'StarterContent')): continue
    for x in f:
        if not x.endswith('.uasset') or b'/Users/' not in open(os.path.join(r, x), 'rb').read(): continue
        o = EAL.load_asset('/Game/'+os.path.join(r, x)[len(C):-7])
        if not isinstance(o, unreal.Texture): log('NOT A PICTURE', x); continue
        unreal.AltFxBuilder.forget_source(o, o.get_name()+'.png'); EAL.save_loaded_asset(o, False); n += 1
log('PATHS OK', n)
