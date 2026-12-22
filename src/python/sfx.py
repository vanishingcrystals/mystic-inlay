"""gathers the small sounds: FreeBASIC chip voices, the Faust bell, Csound's throat and the whispers -> 47 oggs"""
import cs, subprocess, numpy as np, soundfile as sf
R = cs.ROOT; B = R + 'build/sfx/'; G = R + 'game/data/music/'; SR = 48000
def load(p): x, sr = sf.read(p, always_2d=True); assert sr == SR, p; return x if x.shape[1] == 2 else np.repeat(x, 2, 1)
def ogg(x, out, q=5): sf.write('/tmp/o.wav', x.astype('float32'), SR, subtype='FLOAT'); subprocess.run(['sox', '/tmp/o.wav', '-C', str(q), out], check=True, stderr=subprocess.DEVNULL)
cs.run('i "Scream" 0 3.4', '/tmp/scream.wav'); cs.run('i "Inhale" 0 1.5', '/tmp/inhale.wav')
s = load('/tmp/scream.wav'); w = load(R + 'assets/voice/p03.wav')                                   # under the scream, her own voice played much too fast and backwards
w = w[::-1][::2][:len(s)]; s[:len(w)] += 0.5 * w / np.max(np.abs(w)) * np.max(np.abs(s)); s = np.tanh(s * 1.4 / np.max(np.abs(s)) * 1.3); s *= .97 / np.max(np.abs(s)); f = int(.5 * SR); s[-f:] *= np.linspace(1, 0, f)[:, None] ** 2
i = load('/tmp/inhale.wav'); i *= .75 / np.max(np.abs(i))
for k in range(31):
    x = s if k == 30 else i if k == 29 else load(R + 'assets/voice/w10.wav') * 1.6 if k == 21 else load(B + f'sfx_{k:02d}.wav'); e = np.abs(x).max(1); last = np.nonzero(e > 4e-4)[0][-1]; ogg(x[:last + 1], G + f'sfx_{k:02d}.ogg')
for k in range(12): ogg(load(R + f'assets/voice/w{k:02d}.wav') * 1.5, G + f'sfx_{31 + k}.ogg')
for k in range(4): ogg(load(R + f'assets/voice/p{k:02d}.wav') * 1.3, G + f'sfx_{43 + k}.ogg')
print('47 sounds')
