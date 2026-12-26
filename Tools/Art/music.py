"""The menu music and the small sounds of the menu, made from nothing. Slow, dark and open: held strings, a far bell, a low pulse. D minor, 66 beats a minute, a seamless loop.
Writes ArtSource/Audio/S_Music.wav (stereo) and S_UiMove, S_UiPick, S_UiBack. Run: uv run --with numpy --with scipy python Tools/Art/music.py"""
import numpy as np, wave, os
from scipy.signal import butter, sosfilt, fftconvolve
R = 48000; O = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'ArtSource', 'Audio'); g = np.random.default_rng(11); B = 60 / 66; BARS = 16; N = int(round(BARS * 4 * B * R))
def save(n, x, peak):
    x = np.atleast_2d(x); x = x / np.abs(x).max() * peak; w = wave.open(f'{O}/{n}.wav', 'wb'); w.setnchannels(x.shape[0]); w.setsampwidth(2); w.setframerate(R); w.writeframes((x.T * 32767).astype('<i2').tobytes()); w.close(); print(n, x.shape, round(x.shape[1] / R, 2), 's')
def filt(x, lo=None, hi=None, o=2): return sosfilt(butter(o, [lo, hi] if lo and hi else (lo or hi), 'band' if lo and hi else 'high' if lo else 'low', fs=R, output='sos'), x)
f = lambda n: 440 * 2 ** ((n - 69) / 12)
L, Rr = np.zeros(N), np.zeros(N)                                                # everything is laid on a ring, so tails run over the seam
def put(x, t, pan=0.0, gain=1.0):
    k = (int(t * R) + np.arange(len(x))) % N; np.add.at(L, k, x * gain * np.cos((pan + 1) * np.pi / 4)); np.add.at(Rr, k, x * gain * np.sin((pan + 1) * np.pi / 4))
def string(n, s, bright=1.0):                                                    # several slightly mistuned saws, slowly opening and closing
    t = np.arange(int(s * R)) / R; y = np.zeros(len(t))
    for d in (-7, -3, 0, 4, 8): h = f(n) * 2 ** (d / 1200) * (1 + 0.0011 * np.sin(2 * np.pi * (0.11 + 0.03 * d / 8) * t + d)); p = 2 * np.pi * np.cumsum(h) / R + g.uniform(0, 6.28); y += sum(np.sin(k * p) / k ** 1.55 * (1 if k * f(n) < 5200 * bright else 0) for k in range(1, 12))
    a = np.minimum(1, t / 2.6) * np.minimum(1, (s - t) / 3.2); return filt(y * np.sin(a * np.pi / 2) ** 2, hi=1500 * bright)
# Dm9, Bbmaj7, Gm9, Am sus: four bars each
for i, (low, notes) in enumerate(((38, (57, 60, 64, 65)), (34, (58, 62, 65, 69)), (43, (58, 62, 65, 69)), (45, (57, 62, 64, 67)))):
    t0, s = i * 16 * B, 16 * B + 3.2
    for j, n in enumerate(notes): put(string(n, s, 0.8 + 0.12 * j), t0, (-0.7, 0.5, -0.3, 0.8)[j], 0.16)
    put(string(low, s, 0.4), t0, 0, 0.34); put(string(low - 12 if low > 40 else low, s, 0.3), t0, 0, 0.22)
def bell(n, s=5.5): t = np.arange(int(s * R)) / R; h = f(n); return sum(a * np.sin(2 * np.pi * h * r * t + 1.4 * np.sin(2 * np.pi * h * 2.01 * t) * np.exp(-t * 5)) * np.exp(-t * d) for r, a, d in ((1, 1, .8), (2.003, .35, 1.6), (3.01, .16, 2.6), (5.4, .05, 5))) * np.minimum(1, t / 0.006)
# a short phrase that answers itself, with long gaps
for bar, beat, n, v in ((1, 0, 77, .9), (1, 2.5, 76, .6), (2, 1, 72, .7), (5, 0, 74, .9), (5, 2.5, 72, .6), (6, 1, 69, .8), (9, 0, 77, .8), (9, 1.5, 79, .7), (10, 1, 74, .8), (13, 0, 76, .9), (13, 2.5, 74, .6), (14, 1, 69, .8)): put(bell(n), (bar * 4 + beat) * B, 0.45 * np.sin(n * 1.7), 0.115 * v)
def low_hit(v): t = np.arange(int(2.4 * R)) / R; return (np.sin(2 * np.pi * (43 * t + 26 * (1 - np.exp(-t * 16)) / 16)) * np.exp(-t * 2.6) + 0.10 * filt(g.normal(size=len(t)), 80, 500) * np.exp(-t * 9)) * np.minimum(1, t / 0.004) * v
for bar in range(BARS): put(low_hit(1.0 if bar % 4 == 0 else 0.6), bar * 4 * B, 0, 0.42); bar % 2 and put(low_hit(0.42), (bar * 4 + 2.5) * B, 0, 0.42)
def tick(v): t = np.arange(int(.10 * R)) / R; return filt(g.normal(size=len(t)), 3500, 9000) * np.exp(-t * 60) * v
for k in range(BARS * 8):
    if k % 8 in (2, 5, 7) and k % 32 > 7: put(tick(0.5 + 0.5 * (k % 8 == 5)), k * B / 2, 0.5 * (-1) ** k, 0.020)
air = filt(g.normal(size=N * 2), 300, 1800); e = 0.5 + 0.5 * np.sin(2 * np.pi * np.arange(N) / N * 4 - 1.5); k = int(2 * R); a = air[:N].copy(); r = np.linspace(0, 1, k); a[:k] = a[:k] * np.sqrt(r) + air[N:N + k] * np.sqrt(1 - r); put(a * e, 0, -0.3, 0.012); put(np.roll(a * e, N // 3), 0, 0.4, 0.012)
# a big quiet space, also on the ring
n = int(4.5 * R); t = np.arange(n) / R; out = []
for x, seed in ((L, 1), (Rr, 2)): h = np.random.default_rng(seed).normal(size=n) * np.exp(-t * 1.5) * np.minimum(1, t / 0.02); h = filt(h, 180, 3800); h /= np.sqrt((h ** 2).sum()); wet = fftconvolve(np.concatenate([x, x]), h)[N:2 * N]; out.append(filt(np.concatenate([x + 0.55 * wet] * 2), lo=28)[N:])
y = np.array(out); y = np.tanh(y / np.percentile(np.abs(y), 99.8) * 0.85); save('S_Music', y, 0.72); print('seam', round(float(np.abs(y[:, 0] - y[:, -1]).max()), 4), 'level', round(20 * np.log10(np.sqrt((y ** 2).mean())), 1), 'dB')
def soft(fr, s, d, a=0.002): t = np.arange(int(s * R)) / R; return sum(v * np.sin(2 * np.pi * h * t) for h, v in fr) * np.exp(-t * d) * np.minimum(1, t / a) * np.minimum(1, (s - t) / 0.01)
save('S_UiMove', soft(((1180, 1), (2360, .25)), .07, 62) + 0.25 * np.pad(filt(g.normal(size=int(.012 * R)), 2500, 8000), (0, int(.07 * R) - int(.012 * R))), 0.26)
p = soft(((587, 1), (1174, .35)), .34, 13); q = soft(((880, 1), (1760, .30)), .34, 12); m = np.zeros(int(.42 * R)); m[:len(p)] += p; m[int(.055 * R):int(.055 * R) + len(q)] += q; save('S_UiPick', m, 0.42)
p = soft(((587, 1), (1174, .25)), .25, 17); q = soft(((440, 1), (880, .25)), .25, 16); m = np.zeros(int(.32 * R)); m[:len(p)] += p; m[int(.05 * R):int(.05 * R) + len(q)] += q; save('S_UiBack', m, 0.34)
