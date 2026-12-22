"""run one Csound instrument over a part file (or a raw score line)"""
import os, subprocess, re
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))) + '/'
ORC = open(ROOT + 'src/csound/choir.orc').read()
def run(score, out):
    f = f'/tmp/cs_{os.getpid()}_{abs(hash(out))}.csd'; open(f, 'w').write(f"<CsoundSynthesizer>\n<CsInstruments>\n{ORC}\n</CsInstruments>\n<CsScore>\n{score}\ne\n</CsScore>\n</CsoundSynthesizer>")
    r = subprocess.run(['csound', '-d', '-m0', '-W', '-f', '-o', out, f], capture_output=True, text=True); t = re.sub(r'\x1b\[[0-9;]*m', '', r.stderr)
    if r.returncode or 'syntax error' in t or 'INIT ERROR' in t: print(t[-1500:]); raise SystemExit(1)
def part(path, ins, bpm, secs, out, extra=''):
    s = 60 / bpm; run(f'f 0 {secs}\n' + '\n'.join(f'i "{ins}" {float(b)*s:.5f} {float(d)*s:.5f} {m} {v} {extra}' for b, d, m, v in (l.split() for l in open(path) if l.strip())), out)
