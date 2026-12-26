"""A tiling texture of hewn stone, made from noise: colour in RGB, and a normal map. Writes ArtSource/Textures2/T_Hewn_C.png and T_Hewn_N.png."""
import numpy as np, os; from PIL import Image; from scipy.ndimage import gaussian_filter
O = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'ArtSource', 'Textures2'); N = 1024; g = np.random.default_rng(8); f = np.hypot(np.fft.fftfreq(N)[:, None], np.fft.fftfreq(N)[None])*N; f[0, 0] = 1
def n(lo, hi, slope):
    x = np.fft.ifft2(np.fft.fft2(g.normal(size=(N, N)))*f**-slope*(f > lo)*(f < hi)).real; return (x-x.mean())/x.std()
b = lambda x, s: gaussian_filter(x, s, mode='wrap'); sm = lambda x, a, c: np.clip((x-a)/(c-a), 0, 1)**2*(3-2*np.clip((x-a)/(c-a), 0, 1))
broad, mid, fine = n(1, 9, 1.0), n(6, 60, 1.1), n(50, 400, 0.6); pits = sm(n(18, 90, 0.4), 1.25, 2.3); small = sm(n(70, 260, 0.2), 1.9, 2.9)
y, x = np.mgrid[0:N, 0:N]/N; warp = 0.9*b(n(2, 7, 1), 3); chisel = np.maximum(0, np.sin(2*np.pi*(14*x+9*y)+warp*2.2))**5*sm(n(3, 10, 1), 0.1, 1.0); crack = sm(0.055-np.abs(b(n(2, 14, 1.3), 1.5)-0.55), 0, 0.05)*sm(n(1, 5, 1), 0.9, 1.7)*0.7
h = 0.30*broad+0.42*mid+0.11*fine-1.7*pits-0.7*small-0.42*chisel-1.3*crack; dx, dy = (np.roll(h, -1, 1)-np.roll(h, 1, 1))/2, (np.roll(h, -1, 0)-np.roll(h, 1, 0))/2; k = 3.0; v = np.stack([-dx*k, -dy*k, np.ones_like(h)], -1); v /= np.linalg.norm(v, axis=-1, keepdims=True); Image.fromarray(((v*0.5+0.5)*255).astype(np.uint8)).save(O+'/T_Hewn_N.png')
hole = np.clip(1-0.62*pits-0.45*small-0.6*crack, 0, 1)*np.clip(1+0.10*(h-b(h, 12)), 0.7, 1.25); c = np.array([0.47, 0.435, 0.375])[None, None]*(1+0.10*broad+0.09*mid+0.055*fine)[..., None]; stain = sm(n(1, 12, 1.0), 0.5, 1.9)[..., None]; rust = sm(n(2, 16, 1.0), 0.9, 2.1)[..., None]; lich = (sm(n(8, 70, 0.7), 1.3, 1.8)*sm(broad, -0.2, 0.9))[..., None]
c = c*(1-0.42*stain)+np.array([0.02, 0.022, 0.024])*stain*0.4; c = c*(1-0.35*rust)+np.array([0.36, 0.235, 0.12])*0.35*rust; c = c*(1-0.55*lich)+np.array([0.50, 0.50, 0.42])*0.55*lich; c = np.clip(c*hole[..., None], 0, 1); Image.fromarray((np.where(c < .0031308, c*12.92, 1.055*c**(1/2.4)-.055)*255).astype(np.uint8)).save(O+'/T_Hewn_C.png'); print('mean', c.mean((0, 1)))
