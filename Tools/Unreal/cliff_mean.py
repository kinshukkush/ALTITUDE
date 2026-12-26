"""Measure how bright each rock scan is, so all of them can be brought to one palette. Writes small copies to Saved/Rock/scan for Tools/Art/cliff_mean.py."""
import sys, unreal, json; sys.path.insert(0, unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + 'Tools/Unreal')
from altlib import *
K = json.load(open(P+'ArtSource/Cliffs/kit.json')); os.makedirs(P+'Saved/Rock/scan', exist_ok=True); seen = set()
for p, v in K.items():
    for x in v['mats']:
        t = x['tx'].get('Albedo') or x['tx'].get('Unique_BaseColor')
        if not t or t in seen: continue
        seen.add(t); e = unreal.AssetExportTask(); e.object = EAL.load_asset(t); e.filename = P+f'Saved/Rock/scan/{t.split("/")[-1]}.png'; e.automated = True; e.replace_identical = True; e.prompt = False; e.exporter = unreal.TextureExporterPNG(); unreal.Exporter.run_asset_export_task(e)
log('SCANS', len(seen))
