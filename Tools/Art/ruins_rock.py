"""Make room for the ruins in the Massif: a copy of the mountain with a flat, rough face where the temple stands and an opening for its corridor,
and a dark rock lining around the rooms. Needs numpy. Writes ArtSource/Generated2/SM_Mtn_MassifCut.glb and SM_RuinLining.glb. The first Massif is not touched."""
import json, math, os, struct, numpy as np
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'); G = R+'/ArtSource/Generated2/'; SPOT = json.load(open(R+'/ArtSource/Ruins/spot.json'))
def load(p):
    b = open(p, 'rb').read(); n = struct.unpack('<I', b[12:16])[0]; j = json.loads(b[20:20+n]); d = b[28+n:]
    def acc(i): a = j['accessors'][i]; v = j['bufferViews'][a['bufferView']]; k = {'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4}[a['type']]; t = {5126:'<f4',5125:'<u4',5123:'<u2',5121:'u1'}[a['componentType']]; return np.frombuffer(d, t, a['count']*k, v.get('byteOffset',0)+a.get('byteOffset',0)).reshape(-1, k).copy()
    q = j['meshes'][0]['primitives'][0]; assert len(j['meshes']) == 1 and len(j['meshes'][0]['primitives']) == 1; return {k: acc(i) for k, i in q['attributes'].items()}, acc(q['indices']).reshape(-1, 3).astype(np.uint32), {k: j['accessors'][i].get('normalized', False) for k, i in q['attributes'].items()}
def save(p, name, A, F, norm={}):
    bufs, views, accs, at = [], [], [], 0
    def put(x, target, **kw):
        nonlocal at
        b = x.tobytes(); b += b'\0'*(-len(b) % 4); views.append(dict(buffer=0, byteOffset=at, byteLength=len(b), target=target)); bufs.append(b); at += len(b); c = {'f':5126,'u':{4:5125,2:5123,1:5121}[x.itemsize] if x.dtype.kind == 'u' else 0}[x.dtype.kind]; accs.append(dict(bufferView=len(views)-1, componentType=c, count=len(x), type={1:'SCALAR',2:'VEC2',3:'VEC3',4:'VEC4'}[x.shape[1]], **kw)); return len(accs)-1
    at_ = {}
    for k, v in A.items(): at_[k] = put(v, 34962, **(dict(min=[float(z) for z in v.min(0)], max=[float(z) for z in v.max(0)]) if k == 'POSITION' else dict(normalized=True) if norm.get(k) else {}))
    i = put(F.reshape(-1, 1).astype('<u4'), 34963); j = dict(asset=dict(version='2.0'), scene=0, scenes=[dict(nodes=[0])], nodes=[dict(mesh=0, name=name)], meshes=[dict(name=name, primitives=[dict(attributes=at_, indices=i)])], buffers=[dict(byteLength=at)], bufferViews=views, accessors=accs); js = json.dumps(j).encode(); js += b' '*(-len(js) % 4); B = b''.join(bufs)
    open(p, 'wb').write(struct.pack('<4sII', b'glTF', 2, 28+len(js)+len(B))+struct.pack('<I4s', len(js), b'JSON')+js+struct.pack('<I4s', len(B), b'BIN\0')+B); print('MADE', name, len(A['POSITION']), 'points', len(F), 'triangles')
def hash_(i): i = (i[..., 0]*374761393+i[..., 1]*668265263+i[..., 2]*2147483647) & 0xffffffff; i = ((i ^ (i >> 13))*1274126177) & 0xffffffff; return ((i ^ (i >> 16)) & 0xffff)/65535.0
def noise(p):
    i = np.floor(p).astype(np.int64); f = p-i; f = f*f*(3-2*f); o = 0
    for c in range(8): k = np.array([c & 1, c >> 1 & 1, c >> 2 & 1]); o = o+hash_(i+k)*np.prod(np.where(k, f, 1-f), -1)
    return o
def fbm(p, n=4): return sum(noise(p*2**i+i*17.3)*0.5**i for i in range(n))/sum(0.5**i for i in range(n))
# section metres <-> mountain metres
a = math.radians(SPOT['yaw_local']); RZ = np.array([[math.cos(a), -math.sin(a), 0], [math.sin(a), math.cos(a), 0], [0, 0, 1]]); P0, O = np.array(SPOT['at_local']), np.array(SPOT['door'])
to_section = lambda w: (w-P0)@RZ+O; to_world = lambda s: (s-O)@RZ.T+P0
A, F, norm = load(G+'SM_Mtn_Massif.glb'); swap = [0, 2, 1]; V = A['POSITION'][:, swap].astype(np.float64); s = to_section(V)
# 1. anything that stands in front of the temple's back wall is pushed back to a rough face, and hollows in it are filled; the edges of the cut fade out over a few metres
face = 24.5; rough = (fbm(s*np.array([.25, .16, .16]))-0.5)*5+(fbm(s*0.9+40, 3)-0.5)*1.4; inside = np.minimum.reduce([(s[:, 1]+15)/7, (27-s[:, 1])/7, (s[:, 2]-2)/9, (97-s[:, 2])/12]); k = np.clip(inside, 0, 1); k = k*k*(3-2*k); near = (s[:, 0] > -60) & (s[:, 0] < face+16) & (k > 0)
moved = np.zeros(len(s), bool); n = s.copy(); n[near, 0] = s[near, 0]+(face+rough[near]-s[near, 0])*k[near]; moved = near & (np.abs(n[:, 0]-s[:, 0]) > 0.01); V2 = V.copy(); V2[moved] = to_world(n[moved]); print('pushed back', moved.sum(), 'points, up to', round(float(np.abs(n-s).max()), 1), 'm')
# 2. the opening for the corridor
c = to_section(V2[F].mean(1)); hole = (c[:, 0] > 5) & (c[:, 0] < 50) & (np.abs(c[:, 1]-SPOT['hole'][0]) < SPOT['hole'][1]) & (c[:, 2] > SPOT['hole'][2]) & (c[:, 2] < SPOT['hole'][3]); print('opened', hole.sum(), 'triangles'); F2 = F[~hole]
t = moved[F2].any(1); T = V2[F2[t]]; fn = np.cross(T[:, 1]-T[:, 0], T[:, 2]-T[:, 0]); N = A['NORMAL'][:, swap].astype(np.float64); T0 = V[F[:20000]]; sign = np.sign((np.cross(T0[:, 1]-T0[:, 0], T0[:, 2]-T0[:, 0])*N[F[:20000, 0]]).sum()); acc = np.zeros_like(N); [np.add.at(acc, F2[t][:, i], fn*sign) for i in range(3)]; touched = np.zeros(len(V), bool); touched[F2[t].ravel()] = True; touched &= np.linalg.norm(acc, axis=1) > 1e-9; N[touched] = acc[touched]/np.linalg.norm(acc[touched], axis=1, keepdims=True)
B = dict(A); B['POSITION'] = V2[:, swap].astype('<f4'); B['NORMAL'] = N[:, swap].astype('<f4'); save(G+'SM_Mtn_MassifCut.glb', 'SM_Mtn_MassifCut', B, F2, norm)
# 3. the lining: a rounded box of rock seen from within, open at the corridor
lo, hi = np.array(SPOT['lining'][0], float), np.array(SPOT['lining'][1], float); m, h = (lo+hi)/2, (hi-lo)/2; step = 0.8; Vs, Fs, off = [], [], 0
for ax in range(3):
    for sg in (-1, 1):
        u, v = [i for i in range(3) if i != ax]; nu, nv = int(2*h[u]/step), int(2*h[v]/step); gu, gv = np.meshgrid(np.linspace(-1, 1, nu+1), np.linspace(-1, 1, nv+1), indexing='ij'); q = np.zeros((nu+1, nv+1, 3)); q[..., ax] = sg; q[..., u] = gu; q[..., v] = gv; q = q.reshape(-1, 3)
        i = np.arange((nu+1)*(nv+1)).reshape(nu+1, nv+1); a_, b_, c_, d_ = i[:-1, :-1].ravel(), i[1:, :-1].ravel(), i[1:, 1:].ravel(), i[:-1, 1:].ravel(); f = np.concatenate([np.stack([a_, b_, c_], 1), np.stack([a_, c_, d_], 1)]); Vs.append(q); Fs.append(f+off); off += len(q)
q, f = np.concatenate(Vs), np.concatenate(Fs); r = np.linalg.norm(np.abs(q)**1.0, axis=1, keepdims=True); d = q/np.maximum(1, (np.abs(q)**8).sum(1, keepdims=True)**(1/8)); w = m+d*h; rr = (fbm(w*0.11, 5)-0.5)*9+(1-np.abs(2*fbm(w*0.23+90, 3)-1))*2.2; w = w-d*rr[:, None]*np.array([.8, .8, 1]); _, first, inv = np.unique(np.round(w, 3), axis=0, return_index=True, return_inverse=True); inv = inv.ravel(); w, f = w[first], inv[f]
cc = w[f].mean(1); open_ = (cc[:, 0] < lo[0]+9) & (np.abs(cc[:, 1]-SPOT['hole'][0]) < SPOT['hole'][1]+1) & (cc[:, 2] > SPOT['hole'][2]-1) & (cc[:, 2] < SPOT['hole'][3]+1); f = f[~open_]; W_ = to_world(w); fn = np.cross(W_[f[:, 1]]-W_[f[:, 0]], W_[f[:, 2]]-W_[f[:, 0]]); inward = to_world(m[None])[0]-W_[f].mean(1); flip = (fn*inward).sum(1) < 0; f[flip] = f[flip][:, [0, 2, 1]]; fn[flip] *= -1; N = np.zeros_like(W_); [np.add.at(N, f[:, i], fn) for i in range(3)]; N /= np.linalg.norm(N, axis=1, keepdims=True)+1e-12
f = f if sign > 0 else f[:, [0, 2, 1]]; keep = {k: v for k, v in A.items() if k.startswith(('COLOR', 'TEXCOORD'))}; ex = {}
for k, v in keep.items(): z = np.zeros((len(W_), v.shape[1]), v.dtype); one = 65535 if v.dtype == np.uint16 else 255 if v.dtype == np.uint8 else 1; z[:] = (np.array([.45, .02, .5, 0][:v.shape[1]])*one).astype(v.dtype) if 'COLOR' in k else 0; ex[k] = z
save(G+'SM_RuinLining.glb', 'SM_RuinLining', dict(POSITION=W_[:, swap].astype('<f4'), NORMAL=N[:, swap].astype('<f4'), **ex), f, norm)
