// MYSTIC INLAY -- glass harmonica and bowls: STK banded waveguides, one pair of bowed rims per note
// chuck --silent glass.ck:notes.txt:bpm:secs:out.wav:preset
me.arg(0) => string notes; Std.atof(me.arg(1)) => float bpm; Std.atof(me.arg(2)) => float secs; me.arg(3) => string out; Std.atoi(me.arg(4)) => int preset;
Gain bus[2]; WvOut2 w; "" => w.autoPrefix; bus[0] => w.chan(0); bus[1] => w.chan(1); out => w.wavFilename; w => blackhole;

fun void ring(float at, float len, int m, float v, int k) {
    at::second => now; Math.sin(k * 2.1) * .6 => float pan;
    BandedWG g => LPF lp => HPF hp => Envelope e; 6500 => lp.freq; 90 => hp.freq; Gain a => bus[0]; Gain b => bus[1]; e => a; e => b; 2.2 * (1 - pan) => a.gain; 2.2 * (1 + pan) => b.gain;
    // a second, slightly wrong glass in front of the first
    SinOsc s => e; SinOsc t => e; Std.mtof(m) * 1.0021 => s.freq; Std.mtof(m) * 2.006 => t.freq; .05 * v => s.gain; .018 * v => t.gain;
    preset => g.preset; 5 => g.gain; Std.mtof(m) => g.freq; .55 => g.bowPressure; .22 => g.strikePosition; .9 => g.modesGain; .25 => g.bowRate;
    Math.min(.5, len * .3)::second => e.duration; e.keyOn(); v * .8 => g.pluck; if (preset == 2) .55 + .4 * v => g.startBowing; now + len::second => time end;
    SinOsc vib => blackhole; 4.1 + .3 * (k % 3) => vib.freq; while (now < end) { Std.mtof(m) * (1 + .0028 * vib.last()) => g.freq; 4::ms => now; }
    2.4::second => e.duration; e.keyOff(); 2.5::second => now; e =< a; e =< b; if (preset == 2) .1 => g.stopBowing; g =< lp; s =< e; t =< e;
}
FileIO f; f.open(notes, FileIO.READ); StringTokenizer tok; 0 => int k; 60. / bpm => float spb;
while (f.more()) { f.readLine() => string l; tok.set(l); if (!tok.more()) continue; Std.atof(tok.next()) * spb => float b; Std.atof(tok.next()) * spb => float d; Std.atoi(tok.next()) => int m; Std.atof(tok.next()) => float v; spork ~ ring(b, d, m, v, k); k++; }
secs::second => now; w.closeFile();
