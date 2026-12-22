"""the conductor: has every language play its part, seats the players, folds the tails into perfect loops and writes four stems per cue.
   python3 conduct.py play|mix|ost [cue ...]"""
import sys, os, subprocess, glob, numpy as np, soundfile as sf, cs
from pedalboard import Pedalboard, HighpassFilter, LowpassFilter, PeakFilter, Compressor, Reverb, HighShelfFilter, LowShelfFilter, load_plugin
R = cs.ROOT; W = R + 'build/wav/'; S = R + 'build/score/'; SR = 48000; TAIL = 9.0; J = os.environ.get('JULIA', 'julia')
#        pad(bright cents patch) synth plk box arp glass sour vowel root    stem players and levels
CUE = [dict(pad=(.35, 34, 0), syn=0, plk=0, box=1, duty=1, gl=2, sour=6, vow=.35, root=38), dict(pad=(.55, 26, 1), syn=1, plk=0, box=0, duty=0, gl=2, sour=8, vow=.5, root=40),
       dict(pad=(.45, 40, 2), syn=1, plk=1, box=2, duty=1, gl=2, sour=14, vow=.4, root=42), dict(pad=(.40, 58, 0), syn=2, plk=1, box=1, duty=2, gl=2, sour=12, vow=.6, root=36),
       dict(pad=(.50, 48, 3), syn=2, plk=2, box=2, duty=0, gl=2, sour=22, vow=.8, root=37), dict(pad=(.70, 44, 3), syn=3, plk=0, box=0, duty=1, gl=2, sour=18, vow=.9, root=41),
       dict(pad=(.42, 36, 1), syn=0, plk=1, box=1, duty=2, gl=2, sour=9, vow=.5, root=43), dict(pad=(.62, 60, 3), syn=3, plk=2, box=2, duty=0, gl=2, sour=30, vow=1., root=37), dict(pad=(.30, 40, 0), syn=0, plk=1, box=2, duty=1, gl=2, sour=16, vow=.6, root=38)]
STEM = [dict(pad=1.0, bow=2.0, choir=.70, bass=.85), dict(drums=.62, arp=1.5, pluck=1.7, acid=.75), dict(box=.80, glass=1.5, lead=.75), dict(stairs=.62, cloud=1.0, sour=.75)]
WET = dict(pad=.30, bow=.40, choir=.55, bass=.03, drums=.10, arp=.35, pluck=.30, acid=.18, box=.42, glass=.50, lead=.38, stairs=.30, cloud=.60, sour=.65); PAN = dict(arp=.25, pluck=-.22, lead=.10, box=-.08, bow=.15)
EQ = dict(pad=[HighpassFilter(110), PeakFilter(320, -3, .8)], bow=[HighpassFilter(140)], choir=[HighpassFilter(160), PeakFilter(2600, -5, 1.0)], bass=[HighpassFilter(32), LowpassFilter(2600)], drums=[HighpassFilter(28)], arp=[HighpassFilter(300), LowpassFilter(7000)],
          pluck=[HighpassFilter(110)], acid=[HighpassFilter(90)], box=[HighpassFilter(220)], glass=[HighpassFilter(200)], lead=[HighpassFilter(180), PeakFilter(3000, -2, .9)], stairs=[HighpassFilter(40), LowpassFilter(3200)], cloud=[HighpassFilter(300)], sour=[HighpassFilter(120)])
def head(c): b, m, n = open(f'{S}cue{c}.chords').readline().split(); b, m, n = float(b), int(m), int(n); return b, round(n * m * 60 / b * SR)
def sh(*a): r = subprocess.run([str(x) for x in a], capture_output=True, text=True); assert r.returncode == 0, (a, r.stderr[-800:]); return r
def play(c):
    q = CUE[c]; bpm, n = head(c); s = n / SR + TAIL; o = lambda p: f'{W}cue{c}.{p}.wav'; t = lambda p: f'{S}cue{c}.{p}.txt'; has = lambda p: os.path.exists(t(p)) and os.path.getsize(t(p)) > 4
    if has('pad'): sh(J, R + 'src/julia/pad.jl', t('pad'), bpm, s, o('pad'), *q['pad'])
    for p in ('drums', 'bass', 'acid', 'lead'):
        if has(p): sh(R + 'build/inlaysynth', p, t(p), bpm, s, o(p), q['syn'])
    if has('arp'): sh(R + 'build/chip', 'arp', t('arp'), bpm, s, o('arp'), q['duty'])
    if has('pluck'): sh(R + 'build/strings', 'pluck', t('pluck'), bpm, s, o('pluck'), q['plk'])
    if has('box'): sh(R + 'build/strings', 'box', t('box'), bpm, s, o('box'), q['box'])
    if has('glass'): sh('chuck', '--silent', '--srate:48000', f"{R}src/chuck/glass.ck:{t('glass')}:{bpm}:{s}:{o('glass')}:{q['gl']}")
    if has('choir'): cs.part(t('choir'), 'Choir', bpm, s, o('choir'), f"{q['vow']} {q['sour']}"); cs.part(t('choir'), 'Choir', bpm, s, o('sour'), f"{min(1, q['vow'] + .3)} {q['sour'] * 4 + 40}")
    if has('bow'): cs.part(t('bow'), 'Bow', bpm, s, o('bow'))
    sh(R + 'build/strings', 'stairs', q['root'], 0, n / SR, o('stairs'), c % 2)
    sh(R + 'build/cloud', n / SR, o('cloud'), c + 1, 14 + 3 * c, [-3, -5, -7, -5, -12, -8, -4, -12, -9][c], *sorted(glob.glob(R + 'assets/voice/w*.wav')))
def hall():
    try: p = load_plugin('/usr/lib/vst3/DragonflyHallReverb.vst3'); p.dry_level = 0.0; p.early_level = 20.0; p.late_level = 40.0; p.decay_s = 3.6; p.size_m = 26.0; p.predelay_ms = 14.0; p.width = 105.0; return p
    except Exception as e: print('hall fallback', e); return Reverb(room_size=.82, damping=.45, wet_level=.33, dry_level=0, width=1)
def fold(x, n):
    y = x[:n].copy(); k = n
    while k < len(x): m = min(n, len(x) - k); y[:m] += x[k:k + m]; k += m
    return y
def tilt(x, p): return x * np.array([np.cos((p + 1) * np.pi / 4), np.sin((p + 1) * np.pi / 4)]) * 2 ** .5
def rms(x): return float(np.sqrt(np.mean(x ** 2)) + 1e-9)
def mix(c):
    bpm, n = head(c); H = hall(); out = []; rep = []
    for i, st in enumerate(STEM):
        dry = np.zeros((n, 2)); send = np.zeros((n, 2))
        for p, g in st.items():
            f = f'{W}cue{c}.{p}.wav'
            if not os.path.exists(f): continue
            x, sr = sf.read(f, dtype='float32', always_2d=True); assert sr == SR; x = x[:, :2] if x.shape[1] > 1 else np.repeat(x, 2, 1)
            x = np.nan_to_num(x); x = Pedalboard(EQ[p])(np.concatenate([x, np.zeros((4800, 2), 'float32')]).T, SR).T; x = tilt(fold(x.astype(float), n), PAN.get(p, 0))
            a = {'pad': .055, 'bow': .022, 'choir': .05, 'bass': .075, 'drums': .10, 'arp': .024, 'pluck': .024, 'acid': .05, 'box': .045, 'glass': .026, 'lead': .045, 'stairs': .06, 'cloud': .035, 'sour': .04}[p]; x *= a / rms(x) * g   # one loudness reference per seat
            rep.append(f'{p} {20 * np.log10(rms(x)):.0f}'); dry += x; send += x * WET[p]
        w = H(np.concatenate([send] * 2).astype('float32').T, SR).T[n:2 * n].astype(float)                                    # second lap: the hall already remembers the end of the first
        y = dry + w * .9; y = Pedalboard([LowShelfFilter(110, -1.5), HighShelfFilter(3200, 6.0)])(np.concatenate([y] * 2).astype('float32').T, SR).T[n:].astype(float)   # air, again on the second lap
        out.append(y * (1.4 if i == 1 and c in (5, 7) else 1.0))
    k = .085 / rms(sum(out[:3])) ; out = [np.tanh(x * k * 1.05) / 1.05 for x in out]; tot = sum(out); pk = np.max(np.abs(tot)); g = min(1, .98 / pk); out = [x * g for x in out]
    j = [max(np.max(np.abs(x[0] - x[-1])) for x in out), max(np.percentile(np.abs(np.diff(x, axis=0)), 99.9) for x in out)]
    for i, x in enumerate(out): sf.write(f'{W}stem_{c}_{i}.wav', x.astype('float32'), SR, subtype='FLOAT'); sh('sox', f'{W}stem_{c}_{i}.wav', '-C', '5', f'{R}game/data/music/cue_{c}_{i}.ogg')
    print(f'cue {c} {n / SR:.1f}s peak {pk * g:.2f} rms ' + ' '.join(f'{20 * np.log10(rms(x)):.1f}' for x in out) + f' seam {j[0]:.3f} (typical step {j[1]:.3f}) | ' + ', '.join(rep), flush=True)
TITLE = ['The Household', 'Arsenic Green', 'Twenty Inches', 'The Water Stair', 'Plaster', 'Down the Well', 'The Long Gallery', 'Not to Be Finished Around', 'A Good Likeness']
#      stem levels at the start of each quarter-lap (bed, pulse, glass, dread)
ARR = [(.8, 0, 0, 0), (1, 0, .7, 0), (1, .4, 1, 0), (1, 1, 1, .1), (1, 1, 1, .2), (.9, .2, .6, .6), (.7, 0, .9, .9), (1, 1, 1, .5), (1, 1.05, 1, .3), (1, 1, 1, .6), (.9, .3, .8, .8), (.7, 0, .7, .5)]
def ost(c):
    bpm, n = head(c); s = [sf.read(f'{W}stem_{c}_{i}.wav')[0] for i in range(4)]; A = [(.6, 0, 0, .3), (.8, 1, 0, .2)] + ARR[3:] if c in (5, 7) else ARR; m = n * len(A) // 4; t = np.arange(m); y = np.zeros((m, 2))
    for i in range(4): y += s[i][t % n] * np.interp(t, [k * n / 4 + d for k in range(len(A)) for d in (0, n / 4 - SR * 2)], [a[i] for a in A for _ in (0, 1)])[:, None]
    f = int(7 * SR); y[-f:] *= (.5 + .5 * np.cos(np.linspace(0, np.pi, f)))[:, None]; f = int(.8 * SR); y[:f] *= np.linspace(0, 1, f)[:, None]; y = np.concatenate([y, np.zeros((SR, 2))])
    sf.write(f'{W}ost{c}.wav', y.astype('float32'), SR, subtype='FLOAT'); g = -17.5 - 20 * np.log10(rms(y)) + 2.5; r = sh(R + 'build/master', f'{W}ost{c}.wav', f'{W}ost{c}m.wav', f'{g:.2f}', '-1.0'); os.makedirs(R + 'ost', exist_ok=True)
    o = f"{R}ost/{c + 1:02d} {TITLE[c]}.flac"; sh('sox', f'{W}ost{c}m.wav', '-b', '24', o); sh('metaflac', f'--set-tag=TITLE={TITLE[c]}', '--set-tag=ALBUM=Mystic Inlay', f'--set-tag=TRACKNUMBER={c + 1}', o); print(TITLE[c], f'{len(y) / SR:.0f}s', r.stdout.strip(), flush=True)
if __name__ == '__main__':
    for c in map(int, sys.argv[2:] or range(9)): globals()[sys.argv[1]](c)
