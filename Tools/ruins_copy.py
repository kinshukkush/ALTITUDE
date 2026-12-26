"""Copy the files that the chosen part of Dark Ruins needs from the owner's sample project into this game, at the same paths. The sample itself is only read.
On this disk the copies are clones, so they take almost no extra space. Usage: python3 Tools/ruins_copy.py"""
import json, os, subprocess
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'); SRC, DST = R+'/DarkRuinsMegascansSample/Content', R+'/Content'; J = json.load(open(R+'/ArtSource/Ruins/section.json'))
# left out: the far background cliffs, spikes of the next room, effects, and the armour of the fallen soldier, which is far too heavy for its size
OUT = ('Desert_Western', 'BasicSpike', 'SpikeMain', 'SpikeNose', 'SpikeChains', 'StairArch', 'MagicFX', 'Plane', 'Cube_Nanite', 'Armour', 'Strap', 'Scarf', 'Skeleton', 'Sword', 'SeaWeed', 'Button_Mushroom', 'MushroomScatter')
def keep(p):
    n, (x, y, z), z0 = p['m'].split('/')[-1], [v/100 for v in p['o']], p['z']
    if any(k in n for k in OUT): return False
    if z0 == 'Chasm': return x < 97 and 14 < z < 60 and y < 24
    if z0 == 'Beach' and 'ullqbb1ga' in n: return False # loose cliffs behind the front, which would stand above our meadow
    if z0 == 'Beach': return x > 6 and -14 < y < 27 and z > 5
    return z0 in ('MainCorridor', 'Cave')
if __name__ == '__main__':
    parts = [p for p in J['parts'] if keep(p)]; use = {p['m'] for p in parts} | {k for p in parts for k in p['k'] if k and k.startswith('/Game/')}; need = sorted(set().union(*(J['need'][u] for u in use))); done = size = 0
    for n in need:
        for e in ('.uasset', '.ubulk'):
            a, b = SRC+n[5:]+e, DST+n[5:]+e
            if not os.path.exists(a): continue
            size += os.path.getsize(a)
            if os.path.exists(b): continue
            os.makedirs(os.path.dirname(b), exist_ok=True); subprocess.run(['cp', '-c', a, b], check=True); done += 1
    print(len(parts), 'parts,', len({p['m'] for p in parts}), 'meshes,', len(need), 'files,', round(size/1e9, 2), 'GB,', done, 'copied; folders', sorted({n.split('/')[2] for n in need}))
