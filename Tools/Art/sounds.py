"""Make every game sound from scratch: loops that join cleanly, and one-shots. 48 kHz mono WAV in ArtSource/Audio."""
import numpy as np, wave, os
from scipy.signal import butter, sosfilt
R = 48000; O = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'ArtSource', 'Audio'); g = np.random.default_rng(3)
def save(n, x, peak=0.8): x = x/np.abs(x).max()*peak; w = wave.open(f'{O}/{n}.wav', 'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(R); w.writeframes((x*32767).astype('<i2').tobytes()); w.close(); print(n, round(len(x)/R, 2), 's')
def band(x, lo=None, hi=None, o=2): return sosfilt(butter(o, [lo, hi] if lo and hi else (lo or hi), 'band' if lo and hi else 'high' if lo else 'low', fs=R, output='sos'), x)
def loop(x, fade=0.5): k = int(fade*R); a = np.sqrt(np.linspace(0, 1, k)); y = x[:-k].copy(); y[:k] = x[:k]*a+x[-k:]*a[::-1]; return y
def noise(s): return g.normal(size=int(s*R))
def slow(s, hz): return np.interp(np.arange(int(s*R))/R, np.arange(int(s*hz)+2)/hz, g.uniform(0, 1, int(s*hz)+2))
# pusher engine: a two-cylinder motor at 60 Hz firing plus two-blade propeller chop, with uneven strokes
s = 4.0; t = np.arange(int(s*R))/R; x = sum(a*np.sin(2*np.pi*60*k*t+p) for k, a, p in ((1, .9, 0), (2, 1, .4), (3, .6, 1.1), (4, .55, 2), (5, .3, .3), (6, .34, 1.7), (8, .2, .9), (11, .12, 2.2), (16, .07, .1))); chop = 0.6+0.4*np.sin(2*np.pi*120*t)**3; rasp = band(noise(s), 400, 5200)*(0.5+0.5*np.sin(2*np.pi*60*t))**4; e = np.tanh(1.5*x*0.4)*chop+0.5*rasp/np.abs(rasp).max()*2; save('S_Engine', loop(np.concatenate([e, e[:R//2]]), 0.5))
n = noise(9); save('S_Wind', loop(band(n, 160, 1500)*(0.45+0.55*slow(9, 1.3))+0.35*band(n, 1500, 7000)*(0.3+0.7*slow(9, 2.1)), 1), 0.7)
n = noise(9); r = band(n, 18, 75, 3); r /= np.abs(r).max(); save('S_Rumble', loop(np.tanh(2.2*r*(0.55+0.45*slow(9, 2.4)))+0.10*band(n, 90, 340), 1), 0.85)
def boom(s, body, tail, seed=0):
    t = np.arange(int(s*R))/R; n = noise(s); crack = band(n, 900, 9000)*np.exp(-t*26); low = np.sin(2*np.pi*(26*t+34*(1-np.exp(-t*5))/5))*np.exp(-t*body); rubble = band(n, 60, 900)*np.exp(-t*tail)*(0.4+0.6*slow(s, 9)); d = band(noise(s), 500, 3500)*np.exp(-t*1.1)*(slow(s, 26) > 0.72); return np.tanh(1.7*(0.5*crack/np.abs(crack).max()+1.1*low+1.0*rubble/np.abs(rubble).max()+0.28*d/np.abs(d).max()))
save('S_Impact', boom(7, 0.9, 0.62), 0.95); save('S_Crash', boom(2.6, 5, 3.0), 0.9); t = np.arange(int(.5*R))/R; n = noise(.5); save('S_Scrape', (band(n, 700, 6500)*(0.4+0.6*slow(.5, 60))+0.5*np.sin(2*np.pi*1730*t)*np.exp(-t*16))*np.exp(-t*6), 0.7)
def tone(fs, s, a=0.006): t = np.arange(int(s*R))/R; return sum(np.sin(2*np.pi*f*t) for f in fs)*np.minimum(1, np.minimum(t/a, (s-t)/a))
gap = lambda s: np.zeros(int(s*R)); save('S_Gate', np.concatenate([tone((880, 1760), .07), tone((1318, 2637), .16)*np.linspace(1, 0, int(.16*R))]), 0.45); save('S_Warn', np.concatenate([tone((960,), .11), gap(.07), tone((960,), .11), gap(.5)]), 0.4); save('S_Alarm', np.concatenate([tone((1240, 1245), .16), tone((930, 934), .16)]*2), 0.45); save('S_Click', tone((620,), .035)*np.linspace(1, 0, int(.035*R)), 0.3)
n = noise(6); save('S_Static', loop(band(n, 300, 3400)*(0.6+0.4*slow(6, 13)), 0.5), 0.5); n = noise(8); save('S_Waterfall', loop(band(n, 90, 5200, 1)*(0.85+0.15*slow(8, 5)), 1), 0.6)
