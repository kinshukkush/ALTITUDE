"""Sounds for the gun drone: rotors, gun, rocket, blast, fire, falling stone, night vision. Same recipe style as sounds.py, which is left alone."""
import numpy as np, wave, os
from scipy.signal import butter, sosfilt
R = 48000; O = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'ArtSource', 'Audio'); g = np.random.default_rng(17)
def save(n, x, peak=0.8): x = x/np.abs(x).max()*peak; w = wave.open(f'{O}/{n}.wav', 'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(R); w.writeframes((x*32767).astype('<i2').tobytes()); w.close(); print(n, round(len(x)/R, 2), 's')
def band(x, lo=None, hi=None, o=2): return sosfilt(butter(o, [lo, hi] if lo and hi else (lo or hi), 'band' if lo and hi else 'high' if lo else 'low', fs=R, output='sos'), x)
def loop(x, fade=0.5): k = int(fade*R); a = np.sqrt(np.linspace(0, 1, k)); y = x[:-k].copy(); y[:k] = x[:k]*a+x[-k:]*a[::-1]; return y
def noise(s): return g.normal(size=int(s*R))
def slow(s, hz): return np.interp(np.arange(int(s*R))/R, np.arange(int(s*hz)+2)/hz, g.uniform(0, 1, int(s*hz)+2))
T = lambda s: np.arange(int(s*R))/R; n1 = lambda x: x/np.abs(x).max()
# four ducted rotors, each turning at a slightly different speed, so they beat against each other
s = 5.0; t = T(s); x = 0
for f, p in ((96, 0), (97.3, 1.1), (98.1, 2.0), (95.2, .6)): ph = 2*np.pi*f*t+0.5*np.sin(2*np.pi*0.7*t+p); x = x+sum(a*np.sin(3*ph*k+p*k) for k, a in ((1, 1), (2, .55), (3, .30), (4, .20), (6, .10)))+0.35*np.sin(ph+p)+0.10*np.sin(ph*21+p)
air = band(noise(s), 500, 6500)*(0.7+0.3*np.sin(2*np.pi*97*3*t)); save('S_Rotor', loop(np.tanh(0.35*x)+0.55*n1(air)*1.4, 0.6), 0.75)
# one round: the crack of the bullet, the thump of the gas, the bolt, and a short echo from the rock
t = T(0.42); shot = 1.0*n1(band(noise(.42), 1800, 12000)*np.exp(-t*150))+1.3*np.sin(2*np.pi*(70*t+190*(1-np.exp(-t*55))/55))*np.exp(-t*34)+0.7*n1(band(noise(.42), 180, 1700)*np.exp(-t*42)); d = int(.034*R); shot[d:] += 0.18*n1(band(noise(.42), 2500, 9000))[d:]*np.exp(-(t[d:]-.034)*170); e = band(noise(.42), 200, 1500)*np.exp(-t*11); save('S_Shot', np.tanh(1.8*(shot+0.12*n1(e))), 0.85)
t = T(1.6); v = noise(1.6); save('S_Rocket', np.tanh(1.6*(1.1*n1(band(v, 250, 7000)*np.exp(-t*2.3)*np.minimum(1, t/.012))+0.8*n1(band(noise(1.6), 40, 260)*np.exp(-t*3.2))+0.5*n1(band(noise(1.6), 1500, 12000)*np.exp(-t*30)))), 0.85)
t = T(3.4); crack = n1(band(noise(3.4), 900, 11000)*np.exp(-t*38)); low = np.sin(2*np.pi*(30*t+62*(1-np.exp(-t*9))/9))*np.exp(-t*2.1); body = n1(band(noise(3.4), 50, 900)*np.exp(-t*2.4)); rub = n1(band(noise(3.4), 700, 4200)*np.exp(-t*1.3)*(slow(3.4, 30) > .74)); save('S_Blast', np.tanh(2.2*(0.8*crack+1.2*low+1.0*body+0.22*rub)), 0.95)
s = 7.0; roar = band(noise(s), 60, 700)*(0.55+0.45*slow(s, 5)); hiss = band(noise(s), 1200, 6000)*(0.4+0.6*slow(s, 9)); pops = np.zeros(int(s*R))
for at in g.uniform(0, s-.05, 95): i = int(at*R); k = int(.02*R); pops[i:i+k] += g.uniform(.2, 1)**2*g.normal(size=k)*np.exp(-np.arange(k)/R*g.uniform(200, 700))
save('S_Fire', loop(n1(roar)+0.25*n1(hiss)+0.9*n1(band(pops, 700, 9000)), 1), 0.7)
t = T(2.2); x = np.zeros(len(t))
for at in np.sort(g.exponential(.42, 46)):
    i = int(at*R); k = min(int(.16*R), len(x)-i)
    if k > 200: u = np.arange(k)/R; f = g.uniform(90, 520); x[i:i+k] += g.uniform(.2, 1)*(np.sin(2*np.pi*f*u)*np.exp(-u*42)+0.7*band(g.normal(size=k), 300, 3800)*np.exp(-u*60))
save('S_Rubble', np.tanh(1.5*n1(x)+0.35*n1(band(noise(2.2), 80, 700)*np.exp(-t*2))), 0.85)
t = T(0.9); save('S_NightOn', 0.5*n1(band(noise(.9), 1500, 7000)*np.exp(-t*220))+0.5*np.sin(2*np.pi*(1800*t+3600*t*t))*np.exp(-t*4.2)*np.minimum(1, t/.05)*0.6, 0.35)
t = T(0.10); save('S_Hit', n1(band(noise(.1), 1200, 9000)*np.exp(-t*70))+0.6*np.sin(2*np.pi*2300*t)*np.exp(-t*60), 0.5)
t = T(0.6); save('S_Swap', n1(band(noise(.6), 200, 3500)*np.sin(np.pi*t/.6)**2)+0.7*np.sin(2*np.pi*(120*t+260*t*t))*np.sin(np.pi*t/.6), 0.6)
