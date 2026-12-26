"""Average brightness of each scanned rock, from the copies Tools/Unreal/cliff_mean.py wrote. Writes ArtSource/Cliffs/mean.json. Needs numpy and pillow."""
import json, os, numpy as np
from PIL import Image; Image.MAX_IMAGE_PIXELS = None
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'); K = json.load(open(R+'/ArtSource/Cliffs/kit.json')); out = {}
for p, v in K.items():
    t = next((x['tx'].get('Albedo') or x['tx'].get('Unique_BaseColor') for x in v['mats'] if x['tx'].get('Albedo') or x['tx'].get('Unique_BaseColor')), None)
    if not t: continue
    f = f'{R}/Saved/Rock/scan/{t.split("/")[-1]}.png'
    if not os.path.exists(f): print('no scan', t); continue
    a = np.asarray(Image.open(f).convert('RGB').resize((192, 192), Image.BOX), float)/255; l = np.where(a <= .04045, a/12.92, ((a+.055)/1.055)**2.4)@[.3, .59, .11]; out[p] = round(float(l[l > 0.012].mean()), 4)
json.dump(out, open(R+'/ArtSource/Cliffs/mean.json', 'w'), indent=1); print(len(out), 'rocks, brightness', min(out.values()), 'to', max(out.values()))
