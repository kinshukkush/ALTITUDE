"""Make the tiling map that shapes the cloud sea, 12 km across.
red: cover, spread evenly so that a cover of 0.4 fills 40% of the sky. green: billow height, rounded domes of three sizes. blue: a second cover map for the other layers."""
import os, numpy as np
from PIL import Image
from scipy.spatial import cKDTree
from scipy.ndimage import gaussian_filter
N = 1024; r = np.random.default_rng(12); u = (np.arange(N)+0.5)/N; X, Y = np.meshgrid(u, u, indexing='xy'); P = np.stack([X, Y], -1).reshape(-1, 2)
def even(a): o = a.ravel().argsort(); e = np.empty(a.size); e[o] = np.linspace(0, 1, a.size); return e.reshape(a.shape)
def fog(k0, seed, slope=2.6):
    f = np.fft.fftfreq(N, 1/N); fx, fy = np.meshgrid(f, f); k = np.hypot(fx, fy); w = np.where(k < k0, 0, 1/np.maximum(k, 1)**(slope/1.35)); w[0, 0] = 0
    return np.real(np.fft.ifft2(np.fft.fft2(np.random.default_rng(seed).normal(size=(N, N)))*w))
def domes(cells, seed):
    g = np.random.default_rng(seed); i, j = np.meshgrid(np.arange(cells), np.arange(cells)); c = (np.stack([i, j], -1).reshape(-1, 2)+g.uniform(0.05, 0.95, (cells*cells, 2)))/cells; tall = g.uniform(0.35, 1.0, cells*cells); wide = g.uniform(0.75, 1.15, cells*cells)/cells
    d, n = cKDTree(c, boxsize=1).query(P, k=4); return (tall[n]*np.sqrt(np.clip(1-(d/wide[n])**2, 0, 1))).max(1).reshape(N, N)
wx, wy = fog(3, 5), fog(3, 6); s = 0.010*N/wx.std()
def bend(a): i, j = np.meshgrid(np.arange(N), np.arange(N), indexing='ij'); return a[((i+wx*s*0.6).astype(int)) % N, ((j+wy*s*0.6).astype(int)) % N]
h = bend(domes(9, 1))*0.52+bend(domes(21, 2))*0.29+bend(domes(47, 3))*0.19; h = gaussian_filter(h, 1.2, mode='wrap'); lo, hi = np.percentile(h, [1, 99.7]); h = np.clip((h-lo)/(hi-lo), 0, 1)
out = np.stack([even(fog(2, 8)), h, even(fog(3, 9))], -1); path = os.path.join(os.path.dirname(__file__), '../../ArtSource/Textures2'); os.makedirs(path, exist_ok=True); Image.fromarray((out*255+0.5).astype('uint8')).save(path+'/T_CloudMap.png'); print('cloud map, mean height', h.mean().round(2), 'spread', np.percentile(h, [10, 50, 90]).round(2))
