"""Grow floating mountains, planets and boulders as solid shapes and write them as .glb for Unreal.
Usage: uv run --with numpy --with scipy --with scikit-image --with numba Tools/Art/mountains.py <name> [voxel size in metres]
Each shape is a signed distance grid: an eroded alpine top, an inverted root, rock layers and overhang noise."""
import sys, json, struct, time, os
import numpy as np
from scipy import ndimage as ndi
from skimage import measure
from numba import njit
T0 = time.time(); OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'ArtSource', 'Generated'); f32 = np.float32

def noise2(x, y, seed):
    """Gradient noise with its slope, so the erosion trick below can use it."""
    xi, yi = np.floor(x).astype(np.int64), np.floor(y).astype(np.int64); u, v = x-xi, y-yi
    def g(a, b):
        h = (a*374761393 + b*668265263 + seed*1442695041) & 0xffffffff; h = ((h ^ (h >> 13))*1274126177) & 0xffffffff; return ((h ^ (h >> 16)) & 0xffff)/32767.5-1
    a, b, c, d = g(xi, yi), g(xi+1, yi), g(xi, yi+1), g(xi+1, yi+1); su, sv = u*u*u*(u*(u*6-15)+10), v*v*v*(v*(v*6-15)+10); du, dv = 30*u*u*(u*(u-2)+1), 30*v*v*(v*(v-2)+1); k = a-b-c+d
    return a+(b-a)*su+(c-a)*sv+k*su*sv, du*((b-a)+k*sv), dv*((c-a)+k*su)

def alpine(x, y, seed, octaves=11):
    """Ridged noise whose detail fades on steep ground, which leaves sharp crests and smooth gullies like eroded rock."""
    s = np.zeros_like(x); a, amp = 1.0, 0.0; dx = np.zeros_like(x); dy = np.zeros_like(x); c, si = 0.8, 0.6
    for o in range(octaves):
        n, nx, ny = noise2(x, y, seed+o); r = 1-np.abs(n); sg = -np.sign(n); dx += nx*sg*a*0.6; dy += ny*sg*a*0.6; s += a*r*r/(1+0.9*(dx*dx+dy*dy)); amp += a; a *= 0.5; x, y = 2*(c*x-si*y), 2*(si*x+c*y)
    return s/amp

def noise3(shape, cell, seed):
    """Smooth random 3D field with features about `cell` voxels across, from -1 to 1."""
    r = np.random.default_rng(seed); n = [int(np.ceil(s/cell))+4 for s in shape]; g = r.uniform(-1, 1, n).astype(f32)
    return ndi.map_coordinates(ndi.spline_filter(g, 3, output=f32), np.meshgrid(*[np.arange(s, dtype=f32)/cell+1.5 for s in shape], indexing='ij', sparse=False), order=3, prefilter=False, output=f32, mode='nearest') if np.prod(shape) < 3e6 else zoomed(g, shape, cell)

def zoomed(g, shape, cell):
    o = g
    for ax, s in enumerate(shape):
        t = np.arange(s)/cell+1.5; i = t.astype(int); f = (t-i).astype(f32); w = [(1-f)**3/6, (3*f**3-6*f**2+4)/6, (-3*f**3+3*f**2+3*f+1)/6, f**3/6]; sh = [1]*3; sh[ax] = s
        o = sum(np.take(o, i-1+k, axis=ax)*w[k].reshape(sh) for k in range(4)).astype(f32)
    return o*1.8

def write_glb(name, v, n, c, tri):
    v, n, c, tri = v.astype(f32), n.astype(f32), c.astype(np.uint8), tri.astype(np.uint32); uv = (v[:, [0, 2]]/10).astype(f32); parts = [v, n, uv, c, tri]; blob = b''; views = []
    for p in parts:
        b = p.tobytes(); views.append(dict(buffer=0, byteOffset=len(blob), byteLength=len(b))); blob += b+b'\0'*(-len(b) % 4)
    acc = [dict(bufferView=0, componentType=5126, count=len(v), type='VEC3', min=v.min(0).tolist(), max=v.max(0).tolist()), dict(bufferView=1, componentType=5126, count=len(v), type='VEC3'), dict(bufferView=2, componentType=5126, count=len(v), type='VEC2'), dict(bufferView=3, componentType=5121, normalized=True, count=len(v), type='VEC4'), dict(bufferView=4, componentType=5125, count=tri.size, type='SCALAR')]
    g = dict(asset=dict(version='2.0'), scene=0, scenes=[dict(nodes=[0])], nodes=[dict(mesh=0, name=name)], materials=[dict(name='Rock')], meshes=[dict(name=name, primitives=[dict(attributes=dict(POSITION=0, NORMAL=1, TEXCOORD_0=2, COLOR_0=3), indices=4, material=0)])], accessors=acc, bufferViews=views, buffers=[dict(byteLength=len(blob))])
    j = json.dumps(g).encode(); j += b' '*(-len(j) % 4)
    with open(f'{OUT}/{name}.glb', 'wb') as f: f.write(struct.pack('<4sII', b'glTF', 2, 28+len(j)+len(blob))+struct.pack('<II', len(j), 0x4E4F534A)+j+struct.pack('<II', len(blob), 0x004E4942)+blob)

def finish(name, d, h, org, quiet=False):
    """Keep the one connected solid, mesh it, and store occlusion (red) and exposure to the sky (green) per vertex."""
    lab, k = ndi.label(d < 0)
    if k > 1: big = np.argmax(np.bincount(lab.ravel())[1:])+1; d = np.where((lab > 0) & (lab != big), f32(h), d)
    v, tri, n, _ = measure.marching_cubes(d, 0, spacing=(h, h, h)); solid = (d < 0).astype(f32); q = v/h
    near, wide = [ndi.map_coordinates(ndi.uniform_filter(solid, w), q.T, order=1) for w in (7, 25)]; occ = np.clip(1.6-1.3*near-0.5*wide+0.05, 0, 1)
    top = np.maximum.accumulate(solid[:, :, ::-1], axis=2)[:, :, ::-1]; sky = 1-ndi.map_coordinates(ndi.uniform_filter(top, 5), (q+[0, 0, 3]).T, order=1, mode='nearest'); v = v+np.array(org)
    # z up, metres -> glTF y up; Unreal turns it back
    V = np.stack([v[:, 0], v[:, 2], v[:, 1]], 1); N = np.stack([n[:, 0], n[:, 2], n[:, 1]], 1); e = np.cross(V[tri[:, 1]]-V[tri[:, 0]], V[tri[:, 2]]-V[tri[:, 0]]); N = N if (e*N[tri[:, 0]]).sum() > 0 else N
    C = np.stack([occ*255, np.clip(sky, 0, 1)*255, np.clip(wide, 0, 1)*255, np.full(len(v), 255)], 1); g = np.stack([*np.gradient(d, h)], -1) if d.size < 0 else None
    out = (V-V.mean(0))*N; N = -N if out.sum() < 0 else N; tri = tri[:, ::-1] if (e*N[tri[:, 0]]).sum() < 0 else tri
    write_glb(name, V, N, C, tri); quiet or print(f'{name}: {len(tri):,} triangles, box {np.ptp(v, 0).round()} m, {k} pieces found, {time.time()-T0:.0f}s', flush=True)

@njit(cache=True, fastmath=True)
def rain(H, n, seed, life=70, inertia=0.06, cap=5.0, rate=0.28, settle=0.25, keep=None):
    """Hydraulic erosion: each drop runs downhill, cuts where it is fast and drops silt where it slows."""
    np.random.seed(seed); X, Y = H.shape
    for _ in range(n):
        x, y = np.random.random()*(X-3)+1, np.random.random()*(Y-3)+1; dx = dy = 0.0; v = 1.0; water = 1.0; silt = 0.0
        if keep[int(x), int(y)] < 0.02: continue
        for _ in range(life):
            i, j = int(x), int(y); u, w = x-i, y-j; a, b, c, d = H[i, j], H[i+1, j], H[i, j+1], H[i+1, j+1]; gx = (b-a)*(1-w)+(d-c)*w; gy = (c-a)*(1-u)+(d-b)*u; h = a*(1-u)*(1-w)+b*u*(1-w)+c*(1-u)*w+d*u*w
            dx = dx*inertia-gx*(1-inertia); dy = dy*inertia-gy*(1-inertia); L = (dx*dx+dy*dy)**0.5
            if L < 1e-9: break
            dx /= L; dy /= L; nx, ny = x+dx, y+dy
            if nx < 2 or ny < 2 or nx > X-4 or ny > Y-4: break
            i2, j2 = int(nx), int(ny); u2, w2 = nx-i2, ny-j2; h2 = H[i2, j2]*(1-u2)*(1-w2)+H[i2+1, j2]*u2*(1-w2)+H[i2, j2+1]*(1-u2)*w2+H[i2+1, j2+1]*u2*w2; dh = h2-h; C = max(-dh, 0.01)*v*water*cap
            if silt > C or dh > 0:
                q = min(dh, silt) if dh > 0 else (silt-C)*settle; silt -= q; H[i, j] += q*(1-u)*(1-w); H[i+1, j] += q*u*(1-w); H[i, j+1] += q*(1-u)*w; H[i+1, j+1] += q*u*w
            else:
                q = min((C-silt)*rate, -dh)*keep[i, j]; silt += q; s = 0.0
                for k in range(-2, 3):
                    for l in range(-2, 3): s += max(0.0, 2.6-(k*k+l*l)**0.5)
                for k in range(-2, 3):
                    for l in range(-2, 3):
                        if 0 <= i+k < X and 0 <= j+l < Y: H[i+k, j+l] -= q*max(0.0, 2.6-(k*k+l*l)**0.5)/s
            v = min(max(v*v-dh*4, 0.01)**0.5, 6.0); water *= 0.985; x, y = nx, ny

def crack(shape, cell, seed, tall=1.0):
    """Creases where a smooth field crosses zero: reads as joints and broken faces. `tall` stretches them upright."""
    if tall == 1: return np.abs(noise3(shape, cell, seed))
    g = np.random.default_rng(seed).uniform(-1, 1, [int(np.ceil(shape[0]/cell))+4, int(np.ceil(shape[1]/cell))+4, int(np.ceil(shape[2]/(cell*tall)))+4]).astype(f32); o = g
    for ax, c in ((0, cell), (1, cell), (2, cell*tall)):
        t = np.arange(shape[ax])/c+1.5; i = t.astype(int); f = (t-i).astype(f32); w = [(1-f)**3/6, (3*f**3-6*f**2+4)/6, (-3*f**3+3*f**2+3*f+1)/6, f**3/6]; sh = [1]*3; sh[ax] = shape[ax]; o = sum(np.take(o, i-1+k, axis=ax)*w[k].reshape(sh) for k in range(4)).astype(f32)
    return np.abs(o*1.8)

def pieces(name, d, h, org, seed, n, inside=None):
    """Split a solid into rough chunks that fit together, each saved with its own centre. Prints the centres for the game."""
    r = np.random.default_rng(seed); solid = np.argwhere(d < -2*h); 
    if inside is not None: solid = solid[inside(solid*h+np.array(org))]
    P = solid[r.choice(len(solid), n, replace=False)].astype(f32)
    for _ in range(3): s = solid[r.choice(len(solid), 60000)].astype(f32); k = np.argmin(((s[:, None]-P[None])**2).sum(-1), 1); P = np.array([s[k == i].mean(0) if (k == i).any() else P[i] for i in range(n)], f32)
    g = np.meshgrid(*[np.arange(s, dtype=f32) for s in d.shape], indexing='ij', sparse=True); wob = [noise3(d.shape, 9, seed+5+i)*3.0+noise3(d.shape, 3.4, seed+9+i)*0.7 for i in range(3)]; best = np.full(d.shape, 1e9, f32); own = np.zeros(d.shape, np.int16); second = np.full(d.shape, 1e9, f32)
    for i in range(n):
        q = np.sqrt(sum((g[a]+wob[a]-P[i, a])**2 for a in range(3))); near = q < best; second = np.where(near, best, np.minimum(second, q)); best = np.where(near, q, best); own[near] = i
    gap = (second-best)*0.5*h; info = {}
    for i in range(n):
        e = np.where(own == i, np.maximum(d, -gap+0.05*h), np.maximum(d, gap+0.05*h)); m = np.argwhere(e < 0)
        if len(m) < 60: continue
        lo = np.maximum(m.min(0)-2, 0); hi = m.max(0)+3; sub = np.pad(e[tuple(slice(a, b) for a, b in zip(lo, hi))], 1, constant_values=h); o = np.array(org)+(lo-1)*h; c = o+(m.mean(0)-lo+1)*h; k = f'{name}_{i:02d}'; finish(k, sub, h, tuple(o-c), quiet=True); info[k] = [round(float(v), 3) for v in c]
    json.dump(info, open(f'{OUT}/{name}.json', 'w')); print(f'{name}: {len(info)} pieces, {time.time()-T0:.0f}s', flush=True)

def mountain(name, seed, radius, peak, depth, h, peaks=1, squash=1.0, arch=False, cut=None, chunks=0):
    X = int(2.5*radius/h); lo, hi = -depth*1.2, peak*1.25; Z = int((hi-lo)/h); ax = ((np.arange(X)-X/2)*h).astype(np.float64); x, y = np.meshgrid(ax, ax*squash, indexing='ij'); r = np.random.default_rng(seed)
    wx = noise2(x/radius*1.3, y/radius*1.3, seed+50)[0]*0.26*radius; wy = noise2(x/radius*1.3, y/radius*1.3, seed+60)[0]*0.26*radius; ang = np.arctan2(y, x)
    ragged = sum(a*noise2((x+wx*0.4)/radius*f+9, (y+wy*0.4)/radius*f+9, seed+70+i)[0] for i, (f, a) in enumerate(((1.4, 0.20), (3.1, 0.13), (6.7, 0.075), (14, 0.035), (30, 0.016))))
    t = np.hypot(x, y)/(radius*(0.86+ragged)); soft = lambda w: (lambda q: q*q*(3-2*q))(np.clip((1-t)/w, 0, 1)); rim = soft(0.30); dome = np.zeros_like(x)
    for i in range(peaks):
        a = r.uniform(0, 2*np.pi)+i*2*np.pi/peaks; q = 0 if peaks == 1 else 0.36*radius; s = 1 if i == 0 else r.uniform(0.6, 0.9); dome = np.maximum(dome, s*np.exp(-(((x+wx-q*np.cos(a))**2+(y+wy-q*np.sin(a))**2)/(0.46*radius)**2)**0.8))
    al = alpine((x+wx)/radius*1.7+seed, (y+wy)/radius*1.7, seed, 9); top = rim*peak*(0.80*dome*(0.35+1.05*al)+0.20*al*al+0.03); al2 = alpine((x-wx)/radius*2.2+seed+31, (y-wy)/radius*2.2, seed+20, 9); root = np.clip(1-t, 0, 1); hang = soft(0.10)*(0.10+0.06*al2)+root**1.25*(0.35+1.15*al2)
    H = np.ascontiguousarray(top/h); G = np.ascontiguousarray(hang*depth/h); keep = soft(0.12)+1e-9
    rain(H, int(X*X*1.1), seed, keep=keep); rain(G, int(X*X*0.5), seed+1, keep=keep, cap=4.0)
    top = ndi.gaussian_filter(H, 0.6)*h; bot = -ndi.gaussian_filter(G, 0.6)*h; z = (np.arange(Z)*h+lo).astype(f32); gt = ndi.gaussian_filter(np.hypot(*np.gradient(top, h)), 1); gb = ndi.gaussian_filter(np.hypot(*np.gradient(bot, h)), 1); kt = (1/np.sqrt(1+gt**2)).astype(f32); kb = (1/np.sqrt(1+gb**2)).astype(f32); F = lambda v: v[..., None].astype(f32)
    d = np.maximum((z-F(top))*F(kt), (F(bot)-z)*F(kb)); d = np.maximum(d, F((t-1)*radius*0.6)); steep = F(np.clip((np.maximum(gt, 0)-0.55)/0.9, 0, 1)); low = np.clip((F(top)-14-z)/20, 0, 1); steep = np.maximum(steep, low); S = d.shape
    warp = noise3(S, 70/h, seed+1); patch = np.clip(noise3(S, 110/h, seed+8)*1.4+0.35, 0, 1); lay = z+26*warp+F(0.16*x+0.07*y); d += (np.abs(((lay/23) % 1)-0.5)*2-0.5)*1.5*steep*patch; d += warp*8*steep
    d += (0.33-crack(S, 34/h, seed+2, 1.9))*13*(0.12+0.88*steep); d += (0.33-crack(S, 13/h, seed+3, 1.6))*5.2*(0.15+0.85*steep); d += (0.33-crack(S, 5.2/h, seed+4, 1.3))*2.0*(0.25+0.75*steep)
    if arch: d = np.maximum(d, -(np.sqrt((F(y)/squash-0.12*radius)**2+((z-peak*0.16)*0.85)**2)-0.115*radius-7*warp))
    org = (-X/2*h, -X/2*h, lo)
    if cut is not None:
        lab, k = ndi.label(d < 0); d = np.where((lab > 0) & (lab != np.argmax(np.bincount(lab.ravel())[1:])+1), f32(h), d); face = z-cut-9*warp-0.12*F(x); q = 3 if chunks and h < 2.5 else 2; pieces(name+'_Peak', np.maximum(d, -face)[::q, ::q, ::q], h*q, org, seed, chunks); finish(name+'Top', np.maximum(d, -face-0.4), h, org); d = np.maximum(d, face)
    elif chunks: pieces(name+'_Bits', d[::2, ::2, ::2], h*2, org, seed, chunks)
    finish(name, d, h, org)

def planet(name, seed, radius, h, craters=60):
    n = int(2.35*radius/h); ax = ((np.arange(n)-n/2)*h).astype(f32); x, y, z = np.meshgrid(ax, ax, ax, indexing='ij'); q = np.sqrt(x*x+y*y+z*z)+1e-3; d = q-radius; r = np.random.default_rng(seed); k = n/100
    d += noise3(d.shape, 34*k, seed)*radius*0.075; d += noise3(d.shape, 13*k, seed+1)*radius*0.028; d += noise3(d.shape, 5*k, seed+2)*radius*0.011
    for i in range(craters):
        u = r.normal(size=3); u /= np.linalg.norm(u); c = radius*min(0.055*(1-r.random())**-0.55, 0.42); cs = np.clip((x*u[0]+y*u[1]+z*u[2])/q, -1, 1); a = np.arccos(cs)*radius/c; bowl = np.where(a < 1, (a*a-1)*0.30, 0)+0.10*np.exp(-((a-1)/0.22)**2); d -= (bowl*c).astype(f32)
    finish(name, d, h, (-n/2*h,)*3); q = 3; pieces(name+'_Bits', d[::q, ::q, ::q], h*q, (-n/2*h,)*3, seed, 26)

def boulder(name, seed, h=0.02):
    n = int(2.6/h); ax = ((np.arange(n)-n/2)*h).astype(f32); x, y, z = np.meshgrid(ax, ax, ax, indexing='ij'); r = np.random.default_rng(seed); d = np.full(x.shape, -9, f32)
    for i in range(16): u = r.normal(size=3); u /= np.linalg.norm(u); d = np.maximum(d, x*u[0]+y*u[1]+z*u[2]-r.uniform(0.62, 0.95))
    d += noise3(d.shape, n/7, seed)*0.07+noise3(d.shape, n/22, seed+1)*0.03; finish(name, d, h, (-n/2*h,)*3)

def box(p, c, b): q = [np.abs(p[i]-c[i])-b[i] for i in range(3)]; return np.sqrt(sum(np.maximum(a, 0)**2 for a in q))+np.minimum(np.maximum(np.maximum(q[0], q[1]), q[2]), 0)
def ruin(name, seed=9, h=0.11):
    """A roofless stone chapel, broken down on one side, with arched windows and fallen blocks."""
    S = (int(25/h), int(17/h), int(12.5/h)); p = np.meshgrid(*[((np.arange(s)+0.5)*h-o).astype(f32) for s, o in zip(S, (12.5, 8.5, 1.5))], indexing='ij'); x, y, z = p; H = 6.2+1.6*noise3(S, 34, seed)+0.8*noise3(S, 12, seed+1)-2.6*np.clip((x-2)/9, 0, 1)*(y > 0); gable = np.where(x < -9, 10.4-np.abs(y)*0.95, H)
    d = np.maximum(box(p, (0, 0, 4), (10.4, 5.4, 6)), -box(p, (0, 0, 5), (9.5, 4.5, 8))); d = np.maximum(d, z-np.minimum(gable, 10)); 
    for wx in (-6.4, -2.2, 2.0, 6.2): d = np.maximum(d, -np.maximum(np.maximum(np.abs(x-wx)-0.62, 1.7-z), np.where(z > 4, np.hypot(x-wx, (z-4)*0.7)-0.62, -1)))
    d = np.maximum(d, -np.maximum(np.maximum(np.abs(y)-1.05, x-9), np.where(z > 2.7, np.hypot(y, (z-2.7)*0.75)-1.05, -1)) if False else d); door = np.maximum(np.maximum(np.abs(y)-1.05, 9-x), np.where(z > 2.7, np.hypot(y, (z-2.7)*0.75)-1.05, -1)); d = np.maximum(d, -door); rose = np.maximum(np.hypot(y, z-7.2)-0.95, x+9); d = np.maximum(d, -rose)
    for bx in (-8.6, -4.3, 0, 4.3): 
        for sy in (-1, 1): d = np.minimum(d, np.maximum(box(p, (bx, sy*5.9, 1.6), (0.45, 0.65, 3.2)), z-H*0.7))
    r = np.random.default_rng(seed)
    for i in range(46): a = r.uniform(0.25, 0.7); c = (r.uniform(-4, 11), r.uniform(1.5, 7.6), a*0.35); t = r.uniform(0, 3.1); q = [(x-c[0])*np.cos(t)+(y-c[1])*np.sin(t), -(x-c[0])*np.sin(t)+(y-c[1])*np.cos(t), z-c[2]]; d = np.minimum(d, box(q, (0, 0, 0), (a, a*0.6, a*0.5)))
    course = np.abs(((z/0.42) % 1)-0.5)*2; row = np.floor(z/0.42); along = np.where(np.abs(np.abs(y)-5) < 0.7, x, y); joint = np.abs(((along/0.85+row*0.5+0.21*np.sin(row*7)) % 1)-0.5)*2; d += 0.055*np.clip((np.maximum(course, joint)-0.86)/0.14, 0, 1); d += noise3(S, 5, seed+3)*0.05+noise3(S, 14, seed+4)*0.07
    d = np.minimum(d, box(p, (0, 0, -0.75), (11.2, 6.4, 0.6))+0.12*noise3(S, 9, seed+6)); finish(name, d, h, (-12.5, -8.5, -1.5))
def pad(name, h=0.12):
    """Home: a poured slab, a launch rail and an antenna mast."""
    S = (int(27/h), int(19/h), int(17.5/h)); p = np.meshgrid(*[((np.arange(s)+0.5)*h-o).astype(f32) for s, o in zip(S, (13.5, 9.5, 3))], indexing='ij'); x, y, z = p; d = box(p, (0, 0, -1.5), (12, 8, 1.45))-0.05
    d = np.minimum(d, box(p, (-9.5, 5.5, 1.3), (1.7, 1.3, 1.3))); a = 0.16; q = [x*np.cos(a)+z*np.sin(a), y, -x*np.sin(a)+z*np.cos(a)]
    for sy in (-0.55, 0.55): d = np.minimum(d, box([q[0], q[1], q[2]], (1, sy, 1.15), (7.2, 0.13, 0.16)))
    for bx in np.arange(-5, 8.1, 2.6): d = np.minimum(d, box(p, (bx, 0, 0.55+bx*0.08), (0.12, 0.75, 0.65+bx*0.08)))
    m = [x-9.6, y+5.6, z]; leg = [np.hypot(m[0]-0.7*np.cos(t)*(1-z/15), m[1]-0.7*np.sin(t)*(1-z/15))-0.12 for t in (0, 2.09, 4.19)]; mast = np.minimum(np.minimum(leg[0], leg[1]), leg[2]); rung = np.maximum(np.abs(((z/1.3) % 1)-0.5)*1.3-0.07, np.hypot(m[0], m[1])-0.62*(1-z/16)); d = np.minimum(d, np.maximum(np.minimum(mast, rung), np.maximum(z-13.6, -z)))
    dish = np.abs(np.sqrt((x-9.6)**2+(y+5.6-0.4)**2+(z-12.4)**2)-1.0)-0.11; d = np.minimum(d, np.maximum(dish, y+5.6-0.1)); finish(name, d, h, (-13.5, -9.5, -3))

if __name__ == '__main__':
    N = sys.argv[1]; H = float(sys.argv[2]) if len(sys.argv) > 2 else None
    J = {'SM_Mtn_Spire': lambda: mountain(N, 11, 420, 620, 620, H or 1.9, cut=215, chunks=30), 'SM_Mtn_Massif': lambda: mountain(N, 23, 760, 560, 640, H or 2.7, peaks=3), 'SM_Mtn_Ridge': lambda: mountain(N, 37, 600, 460, 480, H or 2.3, peaks=2, squash=1.6), 'SM_Mtn_Arch': lambda: mountain(N, 41, 340, 400, 380, H or 1.8, squash=1.35, arch=True), 'SM_Mtn_Shard': lambda: mountain(N, 53, 130, 150, 210, H or 0.9, chunks=24), 'SM_Mtn_ShardB': lambda: mountain(N, 67, 120, 90, 260, H or 0.9, chunks=22, squash=1.3),
     'SM_Planet_A': lambda: planet(N, 3, 50, H or 0.42), 'SM_Planet_B': lambda: planet(N, 7, 50, H or 0.42, 110), 'SM_Rock_A': lambda: boulder(N, 1), 'SM_Rock_B': lambda: boulder(N, 2), 'SM_Rock_C': lambda: boulder(N, 5), 'SM_Ruin': lambda: ruin(N), 'SM_HomePad': lambda: pad(N)}
    J[N]()
