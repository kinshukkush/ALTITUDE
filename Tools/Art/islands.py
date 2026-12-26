"""Second generation of the floating islands: broken, faceted rock instead of smooth ridges, and an underside with its own shape.
Usage: uv run --with numpy --with scipy --with scikit-image --with numba Tools/Art/islands.py <name> [voxel size in metres]
The solid is a function of position, worked out only near its surface, so the detail is not limited by memory. Writes ArtSource/Generated2."""
import sys, os, time, json, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np, mountains as M
from mountains import noise2, alpine, rain, write_glb, pieces, noise3
from scipy import ndimage as ndi
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components
from skimage import measure
from numba import njit, prange
from concurrent.futures import ThreadPoolExecutor
M.OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'ArtSource', 'Generated2'); os.makedirs(M.OUT, exist_ok=True); T0 = time.time(); f32 = np.float32

@njit(cache=True, inline='always')
def hsh(i, j, k, s):
    h = (i*374761393 + j*668265263 + k*2147483647 + s*1442695041) & 0xffffffff; h = ((h ^ (h >> 13))*1274126177) & 0xffffffff; h = ((h ^ (h >> 16))*2246822519) & 0xffffffff; return h ^ (h >> 13)
@njit(cache=True, inline='always')
def r01(h, n): return ((h*(2*n+1)*40503 + n*7919) & 0xffffff)/16777216.0

@njit(cache=True, fastmath=True)
def vn(x, y, z, s):
    """Smooth value noise, -1 to 1."""
    i, j, k = math.floor(x), math.floor(y), math.floor(z); u, v, w = x-i, y-j, z-k; u = u*u*u*(u*(u*6-15)+10); v = v*v*v*(v*(v*6-15)+10); w = w*w*w*(w*(w*6-15)+10); o = 0.0
    for a in range(2):
        for b in range(2):
            for c in range(2): o += (u if a else 1-u)*(v if b else 1-v)*(w if c else 1-w)*r01(hsh(int(i)+a, int(j)+b, int(k)+c, s), 0)
    return o*2-1

@njit(cache=True, fastmath=True)
def facet(x, y, z, cell, tall, s, width):
    """Broken blocks. Space is split into random cells; each cell has its own flat, tilted face. Neighbouring faces meet in a step `width` wide.
    Returns the push outward (-1 to 1) and the distance to the nearest joint, both in cell units."""
    px, py, pz = x/cell, y/cell, z/(cell*tall); i, j, k = int(math.floor(px)), int(math.floor(py)), int(math.floor(pz)); d1 = d2 = 1e9; h1 = h2 = 0; ax = ay = az = bx = by = bz = 0.0
    for a in range(-1, 2):
        for b in range(-1, 2):
            for c in range(-1, 2):
                h = hsh(i+a, j+b, k+c, s); qx = px-(i+a+0.1+0.8*r01(h, 1)); qy = py-(j+b+0.1+0.8*r01(h, 2)); qz = pz-(k+c+0.1+0.8*r01(h, 3)); d = qx*qx+qy*qy+qz*qz
                if d < d1: d2, h2, bx, by, bz = d1, h1, ax, ay, az; d1, h1, ax, ay, az = d, h, qx, qy, qz
                elif d < d2: d2, h2, bx, by, bz = d, h, qx, qy, qz
    def_ = 6.2831853; t = r01(h1, 4)*def_; f1 = (ax*math.cos(t)+ay*math.sin(t))*1.15+az*(r01(h1, 5)-0.35)*1.3+(r01(h1, 6)-0.5)*0.9; t = r01(h2, 4)*def_; f2 = (bx*math.cos(t)+by*math.sin(t))*1.15+bz*(r01(h2, 5)-0.35)*1.3+(r01(h2, 6)-0.5)*0.9
    e = math.sqrt(d2)-math.sqrt(d1); w = 0.5*max(0.0, 1-e/width); return f1*(1-w)+f2*w, e

@njit(cache=True, fastmath=True)
def solid(x, y, z, A, ox, dx, P, seed, detail):
    """Signed distance, roughly, to the island. A holds the height maps; P the sizes."""
    R, c1, a1, cut, mode, arch, peak, squash, vox = P[0], P[1], P[2], P[3], P[4], P[5], P[6], P[7], P[8]; n = A.shape[0]; u = (x-ox)/dx; v = (y-ox)/dx
    if u < 0 or v < 0 or u >= n-1.001 or v >= n-1.001: return 60.0
    i, j = int(u), int(v); u -= i; v -= j; q = [0.0]*6
    for m in range(6): q[m] = (A[i, j, m]*(1-u)+A[i+1, j, m]*u)*(1-v)+(A[i, j+1, m]*(1-u)+A[i+1, j+1, m]*u)*v
    T, B, t, kt, kb, st = q; dt = (z-T)*kt; db = (B-z)*kb; de = (t-1)*R*0.6
    if abs(de) < 45: de += R*0.022*vn(x/(R*0.09), y/(R*0.09), z/(R*0.07), seed+5)+max(0.0, T-z)*0.22*(0.6+0.8*vn(x/(R*0.16), y/(R*0.16), z/(R*0.16), seed+6))
    d = max(dt, db, de)
    if arch > 0: d = max(d, -(math.sqrt((y-0.12*R)**2+((z-peak*0.16)*0.85)**2)-0.115*R-7*vn(x/60, y/60, z/60, seed+9)))
    if len(P) > 9:
        # tunnels and windows cut right through: each is a bent pipe with rough, uneven walls that opens out at both ends
        for q_ in range(int(P[9])):
            o = 10+q_*8; ax, ay, az = P[o], P[o+1], P[o+2]; bx, by, bz = P[o+3]-ax, P[o+4]-ay, P[o+5]-az; g = min(max(((x-ax)*bx+(y-ay)*by+(z-az)*bz)/(bx*bx+by*by+bz*bz), 0.0), 1.0); lxy = math.sqrt(bx*bx+by*by)+1e-9; side = P[o+7]*math.sin(3.14159265*g)
            cx = ax+g*bx-by/lxy*side; cy = ay+g*by+bx/lxy*side; cz = az+g*bz; rr = P[o+6]*(1+0.35*(2*g-1)**4+0.20*vn(x/45, y/45, z/45, seed+41+q_))+5*vn(x/17, y/17, z/17, seed+44); d = max(d, rr-math.sqrt((x-cx)**2+(y-cy)**2+((z-cz)*1.12)**2))
    if abs(d) < a1*2.2+18:
        # newer islands keep a thicker skin, or cracks below break through the meadow as slits
        low = min(max((T-1.5-z)/5, 0), 1) if len(P) < 10 else min(max((T-9-z)/16, 0), 1); s = max(st, low); under = min(max((T-35-z)/60, 0), 1)
        wx = x+0.16*c1*vn(x/c1*1.3, y/c1*1.3, z/c1*1.3, seed+1); wy = y+0.16*c1*vn(x/c1*1.3, y/c1*1.3, z/c1*1.3, seed+2); wz = z+0.12*c1*vn(x/c1*1.3, y/c1*1.3, z/c1*1.3, seed+3)
        if s > 0.01:
            # the rock lies tilted, so joints do not line up level with the horizon
            tz = wz+0.33*wx-0.21*wy; tx = wx-0.33*wz; ty = wy+0.21*wz; k1 = 0.85+0.75*under; f, e = facet(tx, ty, tz, c1, 1.35, seed+11, 2.2*vox/c1); d -= s*k1*a1*f; d += s*a1*0.42*max(0.0, 1-e/0.10)
            f, e = facet(tx+31, ty, tz, c1*0.40, 1.25, seed+12, 2.2*vox/(c1*0.40)); d -= s*k1*a1*0.46*f; d += s*a1*0.20*max(0.0, 1-e/0.12)
            if detail > 0: f, e = facet(tx, ty+17, tz, c1*0.165, 1.1, seed+13, 2.2*vox/(c1*0.165)); d -= s*a1*0.21*f; d += s*a1*0.08*max(0.0, 1-e/0.14)
            if detail > 1 and c1*0.07 > 2.2*vox: f, e = facet(tx, ty, tz+9, c1*0.07, 1.0, seed+14, 2.2*vox/(c1*0.07)); d -= s*a1*0.095*f
        # open ground: long gentle swells, and outcrops where the soil is thin
        g = 1-s
        if g > 0.01: d -= g*(1.1*vn(x/38, y/38, z/60, seed+21)+0.35*vn(x/11, y/11, z/20, seed+22)); o = vn(x/46, y/46, 0.0, seed+23)-0.52; d -= g*max(0.0, o)*(9+7*facet(wx, wy, wz, 9.0, 0.8, seed+24, 0.2)[0])
    if mode != 0: face = z-cut-9*vn(x/70, y/70, z/70, seed+31)-0.12*x-5*facet(x, y, z, 26.0, 1.0, seed+32, 0.1)[0]; d = max(d, face) if mode == 1 else max(d, -face-0.4)
    return d

@njit(cache=True, parallel=True, fastmath=True)
def grid(o, n, h, A, ox, dx, P, seed, detail):
    D = np.empty((n[0], n[1], n[2]), np.float32)
    for i in prange(n[0]):
        for j in range(n[1]):
            for k in range(n[2]): D[i, j, k] = solid(o[0]+i*h, o[1]+j*h, o[2]+k*h, A, ox, dx, P, seed, detail)
    return D

@njit(cache=True, parallel=True, fastmath=True)
def shade(V, N, A, ox, dx, P, seed):
    """Per point: shelter (red), open sky above (green), sharp outer edge versus crease (blue)."""
    C = np.empty((len(V), 4), np.float32); n0 = A.shape[0]
    for i in prange(len(V)):
        x, y, z = V[i]; nx, ny, nz = N[i]; occ = 0.0; tot = 0.0
        for d, w in ((3.0, 1.0), (7.0, 1.0), (16.0, 0.9), (38.0, 0.7)): s = solid(x+nx*d, y+ny*d, z+nz*d, A, ox, dx, P, seed, 1); occ += w*min(max(s/d, 0.0), 1.0); tot += w
        sky = 1.0; d = 3.0
        for k in range(16):
            s = solid(x+nx*1.5, y+ny*1.5, z+nz*1.5+d, A, ox, dx, P, seed, 0); sky = min(sky, max(0.0, 0.5+3.0*s/d)); d *= 1.32
            if sky <= 0: break
        e = solid(x-nx*4, y-ny*4, z-nz*4, A, ox, dx, P, seed, 1); C[i, 0] = occ/tot; C[i, 1] = min(sky, 1.0); C[i, 2] = min(max(0.5+(e+4)/8, 0.0), 1.0); a = min(max(int((x-ox)/dx+0.5), 0), n0-1); b = min(max(int((y-ox)/dx+0.5), 0), n0-1); C[i, 3] = 1-min(max((A[a, b, 0]-z)/14, 0.0), 1.0)
    return C

def surface(lo, hi, h, F, reach):
    """Marching cubes in blocks, only where the surface can be; the blocks share their edges, so the mesh joins up."""
    B = 72; n = [int(math.ceil((b-a)/h/B)) for a, b in zip(lo, hi)]; jobs = []; c = B*h/4
    Q = F(np.array(lo, float), tuple(int(k*4+1) for k in n), c, 0)
    for i in range(n[0]):
        for j in range(n[1]):
            for k in range(n[2]):
                q = Q[i*4:i*4+5, j*4:j*4+5, k*4:k*4+5]
                if q.min() < reach+c and q.max() > -reach-c: jobs.append((i, j, k))
    VV, TT = [], []; base = 0
    for i, j, k in jobs:
        d = F(np.array([lo[0]+i*B*h, lo[1]+j*B*h, lo[2]+k*B*h]), (B+1,)*3, h, 2)
        if d.min() >= 0 or d.max() <= 0: continue
        v, t, _, _ = measure.marching_cubes(d, 0); VV.append(v+[i*B, j*B, k*B]); TT.append(t+base); base += len(v)
    v = np.concatenate(VV); t = np.concatenate(TT); q = np.round(v*256).astype(np.int64); key = (q[:, 0] << 42) | (q[:, 1] << 21) | q[:, 2]; _, idx, inv = np.unique(key, return_index=True, return_inverse=True); v = v[idx]*h+np.array(lo); t = inv[t]; t = t[(t[:, 0] != t[:, 1]) & (t[:, 1] != t[:, 2]) & (t[:, 0] != t[:, 2])]
    k, lab = connected_components(coo_matrix((np.ones(len(t)*2), (np.r_[t[:, 0], t[:, 1]], np.r_[t[:, 1], t[:, 2]])), shape=(len(v),)*2), directed=False); big = np.argmax(np.bincount(lab)); keep = lab == big; new = np.cumsum(keep)-1; return v[keep], new[t[keep[t[:, 0]]]]

def normals(v, t):
    f = np.cross(v[t[:, 1]]-v[t[:, 0]], v[t[:, 2]]-v[t[:, 0]]); vol = (v[t[:, 0]]*f).sum(); 
    if vol < 0: t = t[:, ::-1]; f = -f
    n = np.stack([np.bincount(t.ravel(), np.repeat(f[:, a], 3), len(v)) for a in range(3)], 1); return n/np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9), t

def save(name, v, n, t, c, note=''):
    V = np.stack([v[:, 0], v[:, 2], v[:, 1]], 1); N = np.stack([n[:, 0], n[:, 2], n[:, 1]], 1); C = np.clip(c, 0, 1)*255; C = C if C.shape[1] == 4 else np.concatenate([C, np.zeros((len(v), 1))], 1); write_glb(name, V, N, C, t[:, ::-1]); print(f'{name}: {len(t):,} triangles, box {np.ptp(v, 0).round()} m, {time.time()-T0:.0f}s {note}', flush=True)

def slump(H, hold, n):
    """Loose rock slides until no slope is steeper than `hold` (rise per cell)."""
    for _ in range(n):
        D = np.zeros_like(H)
        for ax in (0, 1):
            g = np.diff(H, axis=ax); h = np.minimum(hold[1:] if ax == 0 else hold[:, 1:], hold[:-1] if ax == 0 else hold[:, :-1]); m = np.clip(np.abs(g)-h, 0, None)*np.sign(g)*0.24
            if ax == 0: D[:-1] += m; D[1:] -= m
            else: D[:, :-1] += m; D[:, 1:] -= m
        H += D
    return H

def island(name, seed, radius, peak, depth, h, peaks=1, squash=1.0, arch=False, cut=None, chunks=0, bores=(), table=None, new=False):
    dx = max(radius/360, 0.55); X = int(2.5*radius/dx); ox = -X/2*dx; ax = (np.arange(X)-X/2)*dx; x, y = np.meshgrid(ax, ax*squash, indexing='ij'); r = np.random.default_rng(seed); n2 = lambda f, s, a=0: noise2(x/radius*f+a, y/radius*f+a, s)[0]
    wx, wy = n2(1.3, seed+50)*0.26*radius, n2(1.3, seed+60)*0.26*radius
    ragged = sum(a*noise2((x+wx*0.4)/radius*f+9, (y+wy*0.4)/radius*f+9, seed+70+i)[0] for i, (f, a) in enumerate(((1.4, 0.20), (3.1, 0.13), (6.7, 0.075), (14, 0.035), (30, 0.016)))); t = np.hypot(x, y)/(radius*(0.86+ragged)); soft = lambda w: (lambda q: q*q*(3-2*q))(np.clip((1-t)/w, 0, 1)); dome = np.zeros_like(x); summit = (0.0, 0.0)
    for i in range(peaks):
        a = r.uniform(0, 2*np.pi)+i*2*np.pi/peaks; q = 0 if peaks == 1 else 0.36*radius; s = 1 if i == 0 else r.uniform(0.6, 0.9); dome = np.maximum(dome, s*np.exp(-(((x+wx-q*np.cos(a))**2+(y+wy-q*np.sin(a))**2)/(0.46*radius)**2)**0.8)); summit = (q*np.cos(a), q*np.sin(a)) if i == 0 else summit
    # the top: ridges, then rain, then loose rock sliding to its natural slope while hard bands stand as cliffs
    al = alpine((x+wx)/radius*1.7+seed, (y+wy)/radius*1.7, seed, 7); H = np.ascontiguousarray(soft(0.30)*peak*(0.80*dome*(0.35+1.05*al)+0.16*al*al+0.03)/dx); keep = soft(0.12)+1e-9
    rain(H, int(X*X*0.45), seed, keep=keep, life=90, cap=4.0); hard = np.clip(0.5+1.5*n2(3.6, seed+90)+0.5*n2(9, seed+91)+0.9*(dome-0.55), 0, 1); H = slump(H, 0.72+2.9*hard, 90); top = ndi.gaussian_filter(H, 0.7)*dx
    if table: lid = table*(1+0.10*n2(2.0, seed+95)+0.04*n2(7, seed+96)); over = top-lid; top = np.where(over > -30, lid-30+30*np.tanh((over+30)/30)+np.clip(over, 0, None)*0.06, top) # a table mountain: the peak is worn down to a broad flat top
    # the underside: a thick torn edge, then several blunt keels of different size, the deepest well away from under the summit
    a0 = math.atan2(summit[1], summit[0])+2.4 if peaks > 1 else r.uniform(0, 6.28); keel = np.zeros_like(x); m = 6 if radius > 200 else 3
    for i in range(m):
        a = a0+i*2.39996+r.uniform(-.3, .3); q = radius*(0.24 if i == 0 else r.uniform(0.22, 0.48)); rr = radius*(0.55 if i == 0 else r.uniform(0.20, 0.40)); D = depth*(0.74 if i == 0 else 0.56 if i == 1 else r.uniform(0.22, 0.46)); u = np.hypot(x+wx*0.8-q*np.cos(a), (y+wy*0.8-q*np.sin(a))*r.uniform(0.8, 1.35))/rr; keel = np.maximum(keel, D*np.clip(1-u**1.1*(1+0.45*n2(3.1, seed+130+i)), 0, None)**0.9*(1+0.45*n2(5.5, seed+110+i)))
    edge = depth*(0.085+0.055*n2(2.2, seed+100)+0.05*n2(6, seed+101))*np.clip((1-t)/0.05, 0, 1)**0.6; belly = depth*0.24*np.clip(1-t, 0, 1)**0.75; under = edge+np.maximum(keel*soft(0.34), belly*(1+0.5*n2(5, seed+103))); bot = -ndi.gaussian_filter(slump(np.ascontiguousarray(under/dx), np.full_like(under, 1.9), 260)*dx, 1.2)
    gt = ndi.gaussian_filter(np.hypot(*np.gradient(top, dx)), 1.2); gb = ndi.gaussian_filter(np.hypot(*np.gradient(bot, dx)), 1.0); st = np.clip((gt-0.62)/0.45, 0, 1); A = np.stack([top, bot, t, 1/np.sqrt(1+gt**2), 1/np.sqrt(1+gb**2), st*st*(3-2*st)], -1).astype(np.float64)
    c1 = min(78.0, radius*0.17); P = [radius, c1, c1*0.155, cut or 0.0, 0.0, 1.0 if arch else 0.0, peak, squash, h]+([float(len(bores))]+[float(v) for b in bores for v in b]+[0.0] if new else []); a1 = P[2]; lo = (ox, ox, float(bot.min())-a1*3-4); hi = (-ox, -ox, float(top.max())+a1*2+6)
    def go(nm, mode, zlo, zhi, vox, note=''):
        p = np.array(P); p[4] = mode; p[8] = vox; F = lambda o, n, s, det: grid(o, n, s, A, ox, dx, p, seed, det); v, t_ = surface((lo[0], lo[1], zlo), (hi[0], hi[1], zhi), vox, F, a1*2.2+18); n, t_ = normals(v, t_); C = np.concatenate([shade(v[i:i+400000], n[i:i+400000], A, ox, dx, p, seed) for i in range(0, len(v), 400000)]); save(nm, v, n, t_, C, note); return F
    if cut is None: F = go(name, 0, lo[2], hi[2], h)
    else:
        go(name, 1, lo[2], cut+90, h); F = go(name+'Top', 2, cut-80, hi[2], h); m = np.argwhere(top > cut-70)*dx+ox; a, b = m.min(0)-20, m.max(0)+20; q = h*3; o = (a[0], a[1], cut-80); n = tuple(int((e-s)/q) for s, e in zip(o, (b[0], b[1], hi[2]))); pieces(name+'_Peak', big_only(F(np.array(o, float), n, q, 1), q), q, o, seed, chunks)
    if cut is None and chunks: q = h*2; n = tuple(int((b-a)/q) for a, b in zip(lo, hi)); pieces(name+'_Bits', big_only(F(np.array(lo, float), n, q, 1), q), q, lo, seed, chunks)

def big_only(d, h): lab, k = ndi.label(d < 0); return d if k < 2 else np.where((lab > 0) & (lab != np.argmax(np.bincount(lab.ravel())[1:])+1), f32(h), d)

def chunk(name, seed, h=0.32):
    """A torn block, about 22 m, that hangs in the air under an island: flat broken top, tapering below."""
    n = int(34/h); a = ((np.arange(n)-n/2)*h).astype(f32); P = np.array([0.0]); r = np.random.default_rng(seed); x, y, z = np.meshgrid(a, a, a, indexing='ij'); d = np.full(x.shape, -99, f32)
    for i in range(13): u = r.normal(size=3); u[2] = abs(u[2])*0.35-0.55 if i < 9 else u[2]; u /= np.linalg.norm(u); d = np.maximum(d, x*u[0]+y*u[1]+z*u[2]-r.uniform(5.5, 9.5))
    d = np.maximum(d, z-r.uniform(4, 6)-0.18*x); d = d+blocks(x, y, z, seed).astype(f32); v, t, _, _ = measure.marching_cubes(big_only(d, h), 0, spacing=(h,)*3); v = v-n/2*h; m, t = normals(v, t); q = (v+n/2*h)/h; s = (d < 0).astype(f32); near, wide = [ndi.map_coordinates(ndi.uniform_filter(s, w), q.T, order=1) for w in (9, 31)]
    save(name, v, m, t, np.stack([np.clip(1.5-1.2*near-0.5*wide, 0, 1), np.clip(0.55+0.6*m[:, 2], 0, 1), np.clip(1.4-1.6*near, 0, 1)], 1))
@njit(cache=True, parallel=True)
def blocks(x, y, z, seed):
    o = np.empty(x.shape, np.float32)
    for i in prange(x.shape[0]):
        for j in range(x.shape[1]):
            for k in range(x.shape[2]):
                s = 0.0
                for c, a in ((7.5, 1.5), (3.0, 0.65), (1.25, 0.26)): f, e = facet(x[i, j, k], y[i, j, k], z[i, j, k], c, 1.1, seed+int(c*4), 0.7/c); s += -a*f+a*0.45*max(0.0, 1-e/0.12)
                o[i, j, k] = s
    return o

if __name__ == '__main__':
    N = sys.argv[1]; V = float(sys.argv[2]) if len(sys.argv) > 2 else None
    dict(SM_Mtn_Spire=lambda: island(N, 11, 420, 620, 620, V or 1.5, cut=215, chunks=30), SM_Mtn_Massif=lambda: island(N, 23, 760, 560, 640, V or 2.0, peaks=3), SM_Mtn_Ridge=lambda: island(N, 37, 600, 460, 480, V or 1.8, peaks=2, squash=1.6), SM_Mtn_Arch=lambda: island(N, 41, 340, 400, 380, V or 1.4, squash=1.35, arch=True), SM_Mtn_Shard=lambda: island(N, 53, 130, 150, 210, V or 0.7, chunks=24), SM_Mtn_ShardB=lambda: island(N, 67, 120, 90, 260, V or 0.7, chunks=22, squash=1.3),
         # third world: more shapes, so fewer islands look alike. A bore is x0 y0 z0 x1 y1 z1 radius bend, in metres
         SM_Mtn_Crag=lambda: island(N, 71, 470, 400, 520, V or 2.0, peaks=2, new=True, bores=((-620, -60, 95, 620, 40, 70, 37, 95),)), SM_Mtn_Horn=lambda: island(N, 88, 500, 760, 600, V or 2.0, squash=1.2, new=True, bores=((-300, 30, 330, 300, -20, 350, 40, 0),)),
         SM_Mtn_Table=lambda: island(N, 97, 640, 620, 420, V or 2.4, peaks=3, squash=1.25, table=205.0, new=True), SM_Mtn_ShardC=lambda: island(N, 105, 105, 55, 300, V or 0.8, chunks=22, new=True), SM_Mtn_ShardD=lambda: island(N, 119, 140, 260, 150, V or 0.8, chunks=22, new=True, squash=1.2),
         SM_Chunk_A=lambda: chunk(N, 3), SM_Chunk_B=lambda: chunk(N, 8), SM_Chunk_C=lambda: chunk(N, 14))[N]()
