"""Cut the filmed shots into the title background: slow crossfades, and the end runs into the beginning so the loop has no seam.
Writes Content/Movies/title.mp4, Content/UI/Pictures/title.jpg and ArtSource/Audio/S_Title.wav (the same shots heard from far away). Run by Tools/film.sh cut."""
import subprocess, re, os, sys, wave
import numpy as np
from scipy.signal import butter, sosfilt
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')); F = 'Saved/Film'; R = 48000; X = 1.0
ORDER = [8, 1, 9, 3, 4, 2, 5, 7]                       # calm, moon strike, guns, wall, rockets, tunnel, second moon, collapse, and round again
LOOP = {8: ('S_Engine', .22), 1: ('S_Engine', .22), 9: ('S_Rotor', .30), 3: ('S_Rotor', .26), 4: ('S_Rotor', .10), 2: ('S_Engine', .30), 5: ('S_Wind', .20), 7: ('S_Engine', .22)}
size = os.environ.get('SIZE', '2560:1440'); crf = os.environ.get('CRF', '23')
n = {s: float(subprocess.run(['ffprobe', '-v', 'error', '-show_entries', 'format=duration', '-of', 'csv=p=0', f'{F}/shot{s}.mov'], capture_output=True, text=True).stdout) for s in ORDER}
total = sum(n.values()) - X * len(ORDER); print('shots', n, 'film', round(total, 2), 's')
inp = []; [inp.extend(['-i', f'{F}/shot{s}.mov']) for s in ORDER]
f = [f'[0:v]split[h0][h1];[h0]trim=start={X},setpts=PTS-STARTPTS,fps=30[a0];[h1]trim=end={X},setpts=PTS-STARTPTS,fps=30[tail]']; f += [f'[{i}:v]setpts=PTS-STARTPTS,fps=30[a{i}]' for i in range(1, len(ORDER))]
at, last = n[ORDER[0]] - X, 'a0'
for i in range(1, len(ORDER)): at -= X; f.append(f'[{last}][a{i}]xfade=transition=fade:duration={X}:offset={at:.4f}[x{i}]'); last = f'x{i}'; at += n[ORDER[i]]
f.append(f'[{last}][tail]xfade=transition=fade:duration={X}:offset={at - X:.4f},scale={size}:flags=lanczos,format=yuv420p[v]')
if '--sound' not in sys.argv:
    os.makedirs('Content/Movies', exist_ok=True); os.makedirs('Content/UI/Pictures', exist_ok=True)
    subprocess.run(['ffmpeg', '-v', 'error', '-y', *inp, '-filter_complex', ';'.join(f), '-map', '[v]', '-an', '-t', f'{total:.4f}', '-c:v', 'libx264', '-preset', 'slow', '-crf', crf, '-profile:v', 'high', '-maxrate', '24M', '-bufsize', '40M', '-g', '30', '-bf', '2', '-color_primaries', 'bt709', '-color_trc', 'bt709', '-colorspace', 'bt709', '-color_range', 'tv', '-movflags', '+faststart', '-map_metadata', '-1', 'Content/Movies/title.mp4'], check=True)
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-ss', '2.2', '-i', f'{F}/shot1.mov', '-frames:v', '1', '-vf', 'scale=2560:-1:flags=lanczos', '-q:v', '3', '-map_metadata', '-1', 'Content/UI/Pictures/title.jpg'], check=True)
def wav(name):
    w = wave.open(f'ArtSource/Audio/{name}.wav'); return np.frombuffer(w.readframes(w.getnframes()), '<i2') / 32768
N = int(total * R); mix = np.zeros(N); start = -X                                  # the first shot starts one fade before zero
def add(x, t, gain):
    i = int(round(t * R)) % N; k = np.arange(len(x)) + i; np.add.at(mix, k % N, x * gain)
for s in ORDER:
    d = n[s]; name, g = LOOP[s]; x = wav(name); x = np.tile(x, int(d * R / len(x)) + 2)[:int(d * R)]; e = np.ones(len(x)); k = int(X * R); e[:k] = np.sqrt(np.linspace(0, 1, k)); e[-k:] = np.sqrt(np.linspace(1, 0, k)); add(x * e, start, g)
    wind = np.tile(wav('S_Wind'), 3)[:len(e)]; add(wind * e, start, .16)
    for name, t, v in re.findall(r'FILMSOUND (\S+) (-?[\d.]+) ([\d.]+)', open(f'{F}/shot{s}.log', errors='ignore').read()):
        t = float(t); a = np.clip(min(t, d - t) / X, 0, 1) if t < d else 0
        if a > 0.05 and not name.startswith(('S_Click', 'V_')): add(wav(name), start + t, min(1.2, float(v)) * a * (.14 if 'Shot' in name else .8))
    start += d - X
far = sosfilt(butter(3, 620, 'low', fs=R, output='sos'), np.concatenate([mix, mix]))[N:]; thump = sosfilt(butter(2, 32, 'high', fs=R, output='sos'), np.concatenate([far, far]))[N:]
y = np.tanh(thump / np.percentile(np.abs(thump), 99.7) * 0.75) * 0.8; w = wave.open('ArtSource/Audio/S_Title.wav', 'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(R); w.writeframes((y * 32767).astype('<i2').tobytes()); w.close(); print('sound', round(N / R, 2), 's, seam step', round(abs(float(y[0] - y[-1])), 4))
