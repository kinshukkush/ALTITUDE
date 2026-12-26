"""How loud each recording of -AltTest=sound is, and where its sounds start. Run: uv run --with numpy python Tools/Art/listen.py"""
import glob, wave, numpy as np, os
for f in sorted(glob.glob(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../Saved/AltTests/sound_*.wav'))):
    w = wave.open(f); x = np.frombuffer(w.readframes(w.getnframes()), '<i2').reshape(-1, w.getnchannels()).mean(1)/32768; r = w.getframerate(); k = r//10; e = np.array([np.sqrt((x[i:i+k]**2).mean()) for i in range(0, len(x)-k, k)])+1e-7
    print(f"{os.path.basename(f)[6:-4]:16} {len(x)/r:4.1f} s   loudness {20*np.log10(np.sqrt((x**2).mean())+1e-7):6.1f} dB   peak {20*np.log10(np.abs(x).max()+1e-7):6.1f} dB   by tenths: {' '.join(f'{20*np.log10(v):.0f}' for v in e[:20])}")
