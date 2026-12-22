// MYSTIC INLAY -- the note a stone makes when it is set in time: a small struck glass, tuned to C5 so the game can play it at any pitch
declare license "MIT";
import("stdfaust.lib");
f0 = 523.2511306;
mode(r, a, d) = pm.modeFilter(f0 * r, d, a);
strike = (ba.pulse(9600000)) : fi.lowpass(1, 5200);
body = strike <: mode(1.0, 1.0, 1.5), mode(1.0024, .5, 1.3), mode(2.756, .42, .55), mode(5.404, .20, .22), mode(8.933, .08, .10), mode(0.5, .16, .9) :> _;
tick = (ba.time < 700) * no.noise * exp(0.0 - (ba.time) / 110.0) : fi.resonbp(4200, 3, .06);
process = body * 0.1 + tick <: _, (_ : de.fdelay(512, 37.3));
