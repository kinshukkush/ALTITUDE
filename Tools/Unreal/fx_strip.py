"""Take Unreal's sample emitter ("Fountain") out of every effect that already exists. New effects are made without it."""
import unreal
EAL, B = unreal.EditorAssetLibrary, unreal.AltFxBuilder
for p in sorted(EAL.list_assets('/Game/FX')):
    if '/NS_' not in p: continue
    s = EAL.load_asset(p.split('.')[0]); n = B.strip(s); r = B.finish(s) if n else 'clean'
    if n: EAL.save_loaded_asset(s)
    unreal.log(f'ALTPY strip {s.get_name()} removed={n} {r}')
unreal.log('ALTPY STRIP DONE')
