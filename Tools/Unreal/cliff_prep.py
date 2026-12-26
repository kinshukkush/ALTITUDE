"""Get the Megascans rocks ready for the mountains. Everything it makes goes to /Game/Fab/Rock3, which is not in Git, because it holds copies of Fab textures.
1. Plain copies (no tile streaming, 2048) of the rock surfaces, so the mountain material can read them three ways at once.
2. Which way each rock's open back faces, added to ArtSource/Cliffs/kit.json as "face". Argument "look" also writes small pictures of the surfaces."""
import sys, unreal, json, math; sys.path.insert(0, unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + 'Tools/Unreal')
from altlib import *
D = '/Game/Fab/Rock3'; S = '/Game/MS/Surfaces/'
for src, n in (('Beach_Cliff_wdpmebr/T_Beach_Cliff_wdpmebr_', 'T_CliffA_'), ('Beach_Cliff_xdhicfv/T_Beach_Cliff_xdhicfv_', 'T_CliffB_'), ('Layered_Rock_Cliff_ubulehofw/T_Layered_Rock_Cliff_ubulehofw_', 'T_CliffC_'), ('Gravel_Ground_vi0maebg/T_Gravel_Ground_vi0maebg_', 'T_Gravel_'), ('Rocky_Soil_Ground_vb2qdgwew/T_Rocky_Soil_Ground_vb2qdgwew_', 'T_Soil_')):
    for k in 'DN':
        p = f'{D}/{n}{k}'; made_ = EAL.does_asset_exist(p); t = EAL.load_asset(p) if made_ else EAL.duplicate_asset(S+src+k, p)
        if not t: log('MISSING', src+k); continue
        if not made_ or t.get_editor_property('virtual_texture_streaming') or t.get_editor_property('max_texture_size') != 2048: t.set_editor_property('virtual_texture_streaming', False); t.set_editor_property('max_texture_size', 2048); EAL.save_loaded_asset(t)
        log(n+k, t.blueprint_get_size_x(), 'srgb', t.srgb, str(t.compression_settings)[-14:])
        if 'look' in sys.argv and k == 'D': e = unreal.AssetExportTask(); e.object = t; e.filename = P+f'Saved/Rock/{n}{k}.png'; e.automated = True; e.replace_identical = True; e.prompt = False; e.exporter = unreal.TextureExporterPNG(); unreal.Exporter.run_asset_export_task(e)
F = P+'ArtSource/Cliffs/kit.json'; K = json.load(open(F)); PM = unreal.ProceduralMeshLibrary
for p, v in K.items():
    m = EAL.load_asset(p); s = [0.0]*3; tot = 0.0
    for sec in range(m.get_num_sections(0)):
        vs, tr = PM.get_section_from_static_mesh(m, 0, sec)[:2]; q = [(a.x, a.y, a.z) for a in vs]; tr = list(tr)
        for i in range(0, len(tr), 3):
            a, b, c = q[tr[i]], q[tr[i+1]], q[tr[i+2]]; u = [b[j]-a[j] for j in range(3)]; w = [c[j]-a[j] for j in range(3)]; n = (w[1]*u[2]-w[2]*u[1], w[2]*u[0]-w[0]*u[2], w[0]*u[1]-w[1]*u[0]); s = [s[j]+n[j] for j in range(3)]; tot += math.sqrt(sum(x*x for x in n))
    v['face'] = [round(x/max(tot, 1), 3) for x in s]
json.dump(K, open(F, 'w'), indent=1); log('PREP DONE')
