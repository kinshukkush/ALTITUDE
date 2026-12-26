"""Bring the generated sounds in and set which ones loop."""
import sys, unreal; sys.path.insert(0, unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + 'Tools/Unreal')
from altlib import *
fs = [(f, os.path.basename(f)[:-4]) for f in sorted(glob.glob(P+'ArtSource/Audio/*.wav'))]; only = sys.argv[1:]; fs = [x for x in fs if not only or x[1] in only]; bring(fs, '/Game/Audio')  # with names after the script, only those sounds
for f, n in fs: s = EAL.load_asset('/Game/Audio/'+n); s.set_editor_property('looping', n in ('S_Engine', 'S_Wind', 'S_Rumble', 'S_Static', 'S_Waterfall', 'S_Rotor', 'S_Fire', 'S_Music', 'S_Title')); EAL.save_loaded_asset(s)
for n, c in () if only else (('MI_Glow', (1.0, 0.62, 0.20)), ('MI_Glow_Red', (1.0, 0.06, 0.03))):
    m = material('/Game/World/'+n); m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT); m.set_editor_property('used_with_instanced_static_meshes', True); g = Graph(m); e = g.node('Constant3Vector', constant=unreal.LinearColor(*[x*60000 for x in c], 1)); g.out(e, 'EMISSIVE_COLOR'); g.done()
log('AUDIO DONE', len(fs))
