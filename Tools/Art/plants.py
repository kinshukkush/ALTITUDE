"""Grown shapes: a spruce, hanging roots and the sheet of a waterfall. Usage: plants.py [name ...]. Writes ArtSource/Generated2.
The spruce is real geometry, not cards: Nanite draws solid needles faster than see-through ones."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np, mountains as M, islands as I
f32 = np.float32
class Mesh:
    def __init__(s): s.v, s.t, s.c, s.n = [], [], [], 0
    def add(s, v, t, c): v = np.asarray(v, float); s.v.append(v); s.t.append(np.asarray(t)+s.n); s.c.append(np.broadcast_to(np.asarray(c, float), (len(v), 3))); s.n += len(v)
    def tube(s, path, rad, k, c):
        path = np.asarray(path, float); d = np.gradient(path, axis=0); d /= np.linalg.norm(d, axis=1, keepdims=True)+1e-9; a = np.cross(d, [0.31, 0.17, 0.93]); a /= np.linalg.norm(a, axis=1, keepdims=True)+1e-9; b = np.cross(d, a); th = np.arange(k)*2*np.pi/k; v = (path[:, None]+np.asarray(rad)[:, None, None]*(np.cos(th)[None, :, None]*a[:, None]+np.sin(th)[None, :, None]*b[:, None])).reshape(-1, 3); m = len(path); q = np.arange(m-1)[:, None]*k+np.arange(k); w = np.arange(m-1)[:, None]*k+(np.arange(k)+1) % k; s.add(v, np.concatenate([np.stack([q, w, w+k], -1).reshape(-1, 3), np.stack([q, w+k, q+k], -1).reshape(-1, 3)]), c)
    def out(s, name, smooth=True):
        v, t, c = np.concatenate(s.v), np.concatenate(s.t), np.concatenate(s.c); f = np.cross(v[t[:, 1]]-v[t[:, 0]], v[t[:, 2]]-v[t[:, 0]]); n = np.stack([np.bincount(t.ravel(), np.repeat(f[:, a], 3), len(v)) for a in range(3)], 1); n /= np.linalg.norm(n, axis=1, keepdims=True)+1e-9; return v, t, n, c
def spruce(name, seed, high=15.0):
    """red: 1 needle, 0 bark. green: how far out on the branch (for wind and lighter tips). blue: shade inside the crown.
    Every bough is a few long blades with ragged edges that hold together, so the crown keeps its shape far away."""
    r = np.random.default_rng(seed); m = Mesh(); bend = lambda z: np.stack([np.sin(z*0.25+seed)*0.12, np.cos(z*0.2)*0.10, z], -1); zz = np.linspace(-0.6, high, 14); m.tube(bend(zz), 0.23*(1-zz/high*0.97).clip(0.02), 8, (0, 0, 0.45)); z = high*0.075; k = 0
    def blade(P, side, W, w0, tint):
        n = len(P); u = np.linspace(0, 1, n); jag = np.where(np.arange(n) % 2 == 0, 1.0, 0.50)*r.uniform(0.8, 1.2, n); w = W*np.clip(np.sin(np.pi*np.clip(u*0.80+0.16, 0, 1)), 0, 1)**0.8*jag; w[-1] = 0; swept = (P[-1]-P[0])*0.055; a = P+side*w[:, None]+swept*jag[:, None]; b = P-side*w[:, None]+swept*np.roll(jag, 1)[:, None]; v = np.concatenate([a, P+[0, 0, 0.02], b]); i = np.arange(n-1); t = np.concatenate([np.stack([i, i+1, i+n], 1), np.stack([i+1, i+n+1, i+n], 1), np.stack([i+n, i+n+1, i+2*n], 1), np.stack([i+n+1, i+2*n+1, i+2*n], 1)]); tip = np.clip(0.25+0.75*u, 0, 1)*tint; sh = np.clip(w0+0.75*u, 0, 1); c = np.stack([np.ones(n), tip, sh], 1); m.add(v, t, np.concatenate([np.minimum(c*[1, 1.25, 1.1], 1), c*[1, 0.7, 0.8], np.minimum(c*[1, 1.25, 1.1], 1)]))
    while z < high*0.97:
        f = (z-high*0.075)/(high*0.9); L = (high*0.215)*(1-f)**0.88*(0.6+0.4*min(1, f*8))+0.22; n = max(4, int(8.5-3.5*f)); a0 = r.uniform(0, 6.28)
        for i in range(n):
            a = a0+i*2*np.pi/n+r.uniform(-.25, .25); l = L*r.uniform(0.72, 1.12); drop = 0.52-0.75*f+r.uniform(-.1, .1); q = max(7, int(l*5.5)); u = np.linspace(0, 1, q); x = u*l; P = bend(np.full(q, z))+np.stack([np.cos(a)*x, np.sin(a)*x, -drop*l*(u-0.42*u*u)*1.2+0.09*l*u**3], 1); s_ = np.array([-np.sin(a), np.cos(a), 0]); W = 0.20+0.155*l; tint = r.uniform(0.75, 1.0)
            for roll, k_ in ((0.0, 1.0), (0.95, 0.62), (-0.95, 0.62)): blade(P, s_*np.cos(roll)+np.array([0, 0, 1])*np.sin(roll), W*k_, 0.22, tint)
            if l > 1.0:
                for w in (0.38, 0.62, 0.82):
                    for sg in (-1, 1):
                        p = np.array([np.interp(w, u, P[:, c]) for c in range(3)]); d = np.array([np.cos(a), np.sin(a), 0])*0.8+s_*sg*0.9+[0, 0, -0.42]; d /= np.linalg.norm(d); g = np.linspace(0, 1, 6)[:, None]*l*0.30*(1.25-w); Q = p+d*g; e = np.cross(d, [0, 0, 1.0]); e /= np.linalg.norm(e); blade(Q, e, W*0.42, 0.45, tint); blade(Q, np.array([0, 0, 1.0]), W*0.30, 0.45, tint*0.9)
        z += (0.46-0.20*f)*(high/15); k += 1
    top = np.linspace(0, 1, 8)[:, None]*[0, 0, 0.95]+bend(np.array(high*0.955)); [blade(top, np.array([np.cos(t), np.sin(t), 0]), 0.16, 0.8, 1) for t in (0, 1.05, 2.1)]
    v, t, n, c = m.out(name); leaf = c[:, 0] > 0.5; rad = v*[1, 1, 0]; rad = rad/(np.linalg.norm(rad, axis=1, keepdims=True)+0.25); soft = rad*0.72+[0, 0, 0.60]; soft /= np.linalg.norm(soft, axis=1, keepdims=True); n[leaf] = n[leaf]*0.22+soft[leaf]; n /= np.linalg.norm(n, axis=1, keepdims=True)+1e-9; t2 = t[leaf[t[:, 0]]]; I.save(name, v, n, np.concatenate([t, t2[:, ::-1]]), np.clip(c, 0, 1), f'{k} rings')
def roots(name, seed):
    """A curtain of old roots about 12 m wide that hangs over a broken edge."""
    r = np.random.default_rng(seed); m = Mesh()
    for i in range(46):
        x = r.uniform(-6, 6); L = r.gamma(3.0, 2.2)+1.5; k = max(8, int(L*2.2)); u = np.linspace(0, 1, k); wob = np.cumsum(r.normal(size=(k, 2)), 0)*0.10*np.sqrt(L/8); wob -= wob[0]; P = np.stack([x+wob[:, 0], -1.6*(1-u)**4+0.25+wob[:, 1]*0.7, -0.35*(1-u)**4-u*L], 1); R = r.uniform(0.05, 0.19)*(1-u*0.93); m.tube(P, R, 5, (0, 0, 0.6))
        for b in range(r.integers(1, 5)):
            j = r.integers(2, k-2); l = L*(1-u[j])*r.uniform(0.3, 0.9)+0.4; q = np.linspace(0, 1, 7); d = r.normal(size=2)*0.5; m.tube(P[j]+np.stack([d[0]*np.sin(q*2.2)*l*0.28+0.10*np.sin(q*9+b), abs(d[1])*q*l*0.15+0.08*np.cos(q*7+b), -q*l], 1), R[j]*0.6*(1-q*0.9), 4, (0, 0, 0.5))
    v, t, n, c = m.out(name); I.save(name, v, n, t, c)
def fall(name, layers=3):
    """Water that runs along a short bed, bends over the lip and falls 300 m, spreading as it goes. x is the way it flows. The mesh carries its own coordinates:
    red: across the stream; green: 0 at the top to 1 at the bottom; blue: which sheet."""
    m = Mesh(); r = np.random.default_rng(4); K, W = 150, 28
    for a in range(layers):
        s = np.concatenate([np.linspace(-26, 0, 26), 300*np.linspace(0, 1, K-26)**1.55+0.3]); x = np.where(s < 0, s, 0); z = np.where(s < 0, -s*0.035, 0.0); down = np.clip(s, 0, None); t = np.sqrt(2*down/9.81); x = x+4.2*t*(1-0.055*t)+a*0.55*np.clip(down/8, 0, 1); z = z-down; wide = (3.4+1.1*np.sin(s*0.35)*(s < 0)+0.030*down+0.7*np.sqrt(down*0.25))*(1-0.13*a); c = np.linspace(-1, 1, W)
        y = c[None]*wide[:, None]; rip = 0.35*np.sin(c*5.1+a*2)[None]*np.clip(down/20, 0, 1)[:, None]*(1+down[:, None]*0.012)+0.5*np.sin(c*2.3+a)[None]*np.clip(down/60, 0, 1)[:, None]; bow = -(c**2)[None]*np.clip(down/30, 0, 1)[:, None]*(0.6+0.012*down[:, None]); v = np.stack([x[:, None]+rip+bow, y, np.broadcast_to(z[:, None], y.shape)+0.10*(1-c[None]**2)*(down[:, None] < .4)], -1).reshape(-1, 3); g = (np.arange(K)/(K-1)); G = np.concatenate([np.zeros(26), np.linspace(0, 1, K-26)**1.55]); col = np.stack([np.broadcast_to((c+1)/2, (K, W)), np.broadcast_to(G[:, None], (K, W)), np.full((K, W), a/2.)], -1).reshape(-1, 3); i = (np.arange(K-1)[:, None]*W+np.arange(W-1)).ravel(); m.add(v, np.concatenate([np.stack([i, i+1, i+W], 1), np.stack([i+1, i+W+1, i+W], 1)]), col)
    v, t, n, c = m.out(name); I.save(name, v, n, t, c)
J = dict(SM_Spruce=lambda: spruce('SM_Spruce', 3), SM_Roots_A=lambda: roots('SM_Roots_A', 2), SM_Roots_B=lambda: roots('SM_Roots_B', 9), SM_Fall=lambda: fall('SM_Fall'))
for n in (sys.argv[1:] or J): J[n]()
