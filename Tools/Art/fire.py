"""Simulate our own fire: a small 2D fluid solver writes two 8x8 sprite sheets into ArtSource/Textures2.
T_Flame: a steady flame that loops.   T_Blast: one fireball from flash to smoke.   Red = heat, green = smoke, blue = 0."""
import numpy as np, os, sys
from PIL import Image
from scipy.ndimage import map_coordinates, gaussian_filter
from scipy.fft import dctn, idctn
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'ArtSource', 'Textures2'); N = 256
yy, xx = np.mgrid[0:N, 0:N].astype(np.float32); k = np.pi*np.arange(N)/N; lam = (2*np.cos(k)[:, None]+2*np.cos(k)[None]-4); lam[0, 0] = 1
def project(u, v, grow=0):
    """Remove the part of the flow that would squeeze the gas."""
    d = np.zeros_like(u); d[1:-1, 1:-1] = 0.5*(u[1:-1, 2:]-u[1:-1, :-2]+v[2:, 1:-1]-v[:-2, 1:-1]); d = d-grow; p = idctn(dctn(d)/lam); u[1:-1, 1:-1] -= 0.5*(p[1:-1, 2:]-p[1:-1, :-2]); v[1:-1, 1:-1] -= 0.5*(p[2:, 1:-1]-p[:-2, 1:-1]); return u, v
def carry(f, u, v, dt, o=1): return map_coordinates(f, [yy-dt*v, xx-dt*u], order=o, mode='constant')
def swirl(u, v, e):
    """Put back the small curls that the grid smooths away."""
    w = np.gradient(v, axis=1)-np.gradient(u, axis=0); a = np.abs(w); gy, gx = np.gradient(a); m = np.hypot(gx, gy)+1e-5; return e*(gy/m)*w, -e*(gx/m)*w
def run(kind, frames, warm, sub=5, seed=4):
    g = np.random.default_rng(seed); u = np.zeros((N, N), np.float32); v = u.copy(); T = u.copy(); S = u.copy(); out = []; t = 0
    for f in range(warm+frames):
        for _ in range(sub):
            t += 1
            if kind == 'flame':
                wob = sum(np.sin(xx*0.055*q+t*0.021*q*r+q*2) for q, r in ((1, 1), (2.3, -1.4), (4.1, 1.9)))/3
                src = np.clip(1-((xx-N/2-6*np.sin(t*0.013))/(46+9*wob))**2-((yy-N+22)/15)**2, 0, 1); T = np.maximum(T, src*(0.92+0.28*wob)); S += 0.010*src; lift, cool, ex, grow = 0.100, 0.0046, 0.50, 0.010*src
                v[-14:] = np.minimum(v[-14:], -0.15*src[-14:])
            else:
                cx, cy = N/2, N*0.62; an = np.arctan2(yy-cy, xx-cx)
                if t == 1: lump = gaussian_filter(g.normal(size=(N, N)), 7); lump /= np.abs(lump).max(); ph = g.uniform(0, 6.28, 9); fine = gaussian_filter(g.normal(size=(N, N)), 2.5); fine /= np.abs(fine).max(); F = sum(gaussian_filter(g.normal(size=(N, N)), q)*q*w for q, w in ((14, 1), (6, .8), (2.6, .55))); F = np.clip(0.5+F/F.std()*0.27, 0, 1)
                r = np.hypot(xx-cx, yy-cy)/(20+7*lump+3*sum(np.sin(an*(q+2)+ph[q]) for q in range(9))/2.2); src = np.clip(1.6-r, 0, 1); hot = max(0, 1-t/34)
                if t < 16: T = np.maximum(T, src*1.9*(0.75+0.25*hot)); S = np.maximum(S, src*0.7)
                F = carry(F, u, v, 1) if t > 1 else F; lift, cool, ex, grow = 0.016, 0.004+0.021*F, 0.9, np.clip(T, 0, 1.4)*0.165*hot*(1+1.6*lump+1.2*fine); jx, jy = np.roll(fine, t*3, 0), np.roll(fine, (40, t*3), (1, 0)); u += (T*0.16*hot+0.05*S*np.exp(-t/70))*jx; v += (T*0.16*hot+0.05*S*np.exp(-t/70))*jy
            v -= lift*T; a, b = swirl(u, v, ex); u += a; v += b; u, v = project(u, v, grow); u2 = carry(u, u, v, 1); v2 = carry(v, u, v, 1); damp = 0.994 if kind == 'flame' else 0.965; u, v = u2*damp, v2*damp
            edge = np.clip(np.minimum(np.minimum(xx, N-1-xx), yy)/16, 0, 1); T = carry(T, u, v, 1)*edge**0.12; burnt = np.maximum(0, T-np.maximum(0, T-cool*(1+2.2*np.clip(0.5-T, 0, 1)))); T -= burnt; S = carry(S, u, v, 1)*edge**0.12*(0.992 if kind == 'flame' else 0.9965)+burnt*(0.5 if kind == 'flame' else 1.5)
        if f >= warm: out.append((T.copy(), S.copy()))
    return out
def sheet(name, fr):
    A = np.zeros((8*N, 8*N, 3), np.uint8)
    for i, (T, S) in enumerate(fr): y, x = divmod(i, 8); e = np.clip(np.minimum(np.minimum(xx, N-1-xx), np.minimum(yy, N-1-yy))/10, 0, 1); A[y*N:(y+1)*N, x*N:(x+1)*N, 0] = np.clip(T*e/1.25, 0, 1)*255; A[y*N:(y+1)*N, x*N:(x+1)*N, 1] = np.clip(1-np.exp(-1.3*S*e), 0, 1)*255
    Image.fromarray(A).save(f'{OUT}/{name}.png'); print(name, 'heat', round(max(T.max() for T, _ in fr), 2), 'smoke', round(max(S.max() for _, S in fr), 2))
what = sys.argv[1:] or ['flame', 'blast']
if 'flame' in what:
    f = run('flame', 80, 40)
    # join the ends: the last 16 frames fade into the 16 that come before the first
    lo = [(f[i+16][0], f[i+16][1]) if i < 48 else (f[i+16][0]*(1-(i-47)/17)+f[i-48][0]*(i-47)/17, f[i+16][1]*(1-(i-47)/17)+f[i-48][1]*(i-47)/17) for i in range(64)]; sheet('T_Flame', lo)
if 'blast' in what: sheet('T_Blast', run('blast', 64, 0, sub=4))
