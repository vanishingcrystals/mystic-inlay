//! THE ARCHITECT -- the intelligence that builds the long gallery.
//!
//! 1. It models you. A small neural network (16-20-1, trained online with Adam) learns how long *you* take to place a
//!    given stone in a given situation. Running averages keep your habits: which stones you fumble, how full you let the belt get.
//! 2. It imagines you. Candidate panels are bred (generate, mutate, select) and each is played by a simulated player whose
//!    reaction times come from that network.
//! 3. It paces you. The candidate whose predicted pressure best follows a rising-and-releasing tension curve, and which least
//!    resembles what you have seen, is the one that gets delivered. Which *kind* of picture to draw is a Thompson-sampled bandit
//!    rewarded by your engagement.
//! Everything runs locally, in milliseconds, with no network and no pretrained data beyond a synthetic prior.
use crate::{lat_orient, make, neighbours, LatCell, Rng, C};
use std::collections::BTreeSet;

pub const NI: usize = 16; pub const NH: usize = 20; const NW: usize = NI * NH + NH + NH + 1; const KINDS: usize = 7; const HIST: usize = 16; const NF: usize = 8;
pub const MAGIC: f32 = 20261.0;

#[repr(C)] #[derive(Clone, Copy)] pub struct Architect {
    magic: f32, w: [f32; NW], m: [f32; NW], v: [f32; NW], t: f32,
    arm_mu: [f32; KINDS], arm_n: [f32; KINDS],
    slow: [[f32; 9]; 2], seen: [[f32; 9]; 2],          // log-time residual per stone, evidence
    beat: f32, drop: f32, waste: f32, fill: f32, skill: f32, plays: f32, losses: f32, tools: f32,
    hist: [[f32; NF]; HIST], hist_n: f32, cur: [f32; NF], cur_kind: f32, cur_target: f32, cur_time: f32,
}
#[repr(C)] #[derive(Clone, Copy)] pub struct Design {
    pub kind: i32, pub lat: i32, pub sectors: i32, pub cells: i32, pub interval: f32, pub mercy: f32, pub swirl: f32, pub weights: [f32; 9],
    pub grows: i32, pub warden: i32, pub remark: i32, pub remark_arg: i32, pub pred_time: f32, pub pred_fill: f32, pub tension: f32, pub considered: i32,
}
/// What the game knows at the moment a stone is set.
#[repr(C)] #[derive(Clone, Copy)] pub struct Moment { pub lat: i32, pub shape: i32, pub left: f32, pub fill: f32, pub contact: f32, pub turns: i32, pub dread: f32, pub chain: f32, pub seconds: f32 }

fn features(o: &Moment) -> [f32; NI] {
    let mut x = [0.0; NI]; x[(o.shape as usize).min(8)] = 1.0; x[9] = if o.lat == 1 { 1.0 } else { 0.0 }; x[10] = if o.lat == 2 { 1.0 } else { 0.0 };
    x[11] = 1.0 - (o.left / 120.0).min(1.0); x[12] = o.fill; x[13] = o.contact; x[14] = o.dread; x[15] = (o.chain / 12.0).min(1.0); x
}
impl Architect {
    pub fn fresh() -> Self {
        let mut a: Architect = unsafe { std::mem::zeroed() }; a.magic = MAGIC; let mut r = Rng::new(7);
        for (i, w) in a.w.iter_mut().enumerate() { *w = if i < NI * NH { r.r(-0.35, 0.35) as f32 } else { 0.0 }; }
        a.w[NW - 1] = 0.6; a.fill = 0.4; a.beat = 0.35;
        // prior: awkward stones and nearly finished panels take longer
        for _ in 0..3500 {
            let sh = r.i(9) as i32; let lat = r.i(3) as i32; let left = r.r(2.0, 130.0) as f32; let fill = r.f() as f32;
            let hard = [0.0, 0.05, 0.12, 0.15, 0.2, 0.3, 0.4, 0.22, 0.45][sh as usize];
            let y = 0.55 + hard + 0.45 * (1.0 - (left / 120.0).min(1.0)).powi(2) + if lat == 2 { 0.2 } else { 0.0 } - 0.15 * fill;
            let o = Moment { lat, shape: sh, left, fill, contact: r.f() as f32, turns: 0, dread: r.f() as f32, chain: 12.0 * r.f() as f32, seconds: y.exp() };
            a.learn(&o, 0.01);
        }
        a.m = [0.0; NW]; a.v = [0.0; NW]; a.t = 0.0; a
    }
    fn forward(&self, x: &[f32; NI], h: &mut [f32; NH]) -> f32 {
        let mut y = self.w[NW - 1];
        for j in 0..NH { let mut s = self.w[NI * NH + j]; for i in 0..NI { s += self.w[j * NI + i] * x[i]; } h[j] = s.tanh(); y += h[j] * self.w[NI * NH + NH + j]; } y
    }
    pub fn think_time(&self, o: &Moment) -> f32 { let mut h = [0.0; NH]; self.forward(&features(o), &mut h).clamp(-1.2, 3.2).exp() }
    fn learn(&mut self, o: &Moment, lr: f32) {
        let x = features(o); let mut h = [0.0; NH]; let e = (self.forward(&x, &mut h) - o.seconds.clamp(0.2, 25.0).ln()).clamp(-1.5, 1.5);
        let mut g = [0.0f32; NW]; g[NW - 1] = e;
        for j in 0..NH { g[NI * NH + NH + j] = e * h[j]; let d = e * self.w[NI * NH + NH + j] * (1.0 - h[j] * h[j]); g[NI * NH + j] = d; for i in 0..NI { g[j * NI + i] = d * x[i]; } }
        self.t += 1.0; let (b1, b2) = (0.9f32, 0.999f32); let (c1, c2) = (1.0 - b1.powf(self.t), 1.0 - b2.powf(self.t));
        for i in 0..NW { self.m[i] = b1 * self.m[i] + (1.0 - b1) * g[i]; self.v[i] = b2 * self.v[i] + (1.0 - b2) * g[i] * g[i]; self.w[i] -= lr * (self.m[i] / c1) / ((self.v[i] / c2).sqrt() + 1e-6); }
    }
    pub fn observe(&mut self, o: &Moment, on_beat: bool) {
        let l = if o.lat == 0 { 0 } else { 1 }; let s = (o.shape as usize).min(8);
        let res = o.seconds.clamp(0.2, 25.0).ln() - self.think_time(o).ln();
        self.slow[l][s] += 0.12 * (res - self.slow[l][s]); self.seen[l][s] += 1.0; self.beat += 0.03 * (on_beat as i32 as f32 - self.beat); self.fill += 0.04 * (o.fill - self.fill);
        for _ in 0..2 { self.learn(o, 0.004); }
    }
    pub fn habit(&mut self, what: i32) { match what { 0 => self.drop += 0.1 * (1.0 - self.drop), 1 => self.tools += 0.1 * (1.0 - self.tools), _ => self.waste += 0.1 * (1.0 - self.waste) } self.drop *= 0.997; self.tools *= 0.997; }
}
struct Verdict { fill: f32, peak: f32, spills: f32, time: f32 }
/// One imagined game: the simulated player sees the belt, takes as long as the network says you would, and sets what fits.
fn imagine(a: &Architect, d: &Design, panel: &BTreeSet<C>, r: &mut Rng) -> Verdict {
    let (lat, n) = (d.lat, d.sectors); let mut left = panel.clone(); let turns = if lat == 0 { 6 } else { 4 };
    let widths: [[f32; 9]; 2] = [[1.0, 1.5, 2.0, 2.0, 2.5, 2.0, 2.2, 2.0, 2.0], [1.0, 1.5, 2.0, 2.0, 2.0, 2.5, 2.5, 2.5, 2.2]]; let cap = 24.0f32;
    let mut tray: Vec<i32> = Vec::new(); let (mut now, mut next, mut busy) = (0.0f32, 0.0f32, 1.2f32); let mut st = r.next(); let mut v = Verdict { fill: 0.0, peak: 0.0, spills: 0.0, time: 0.0 }; let mut ticks = 0.0f32;
    let wt: f32 = d.weights.iter().sum(); let mut buf = [LatCell::default(); 8]; let l = if lat == 0 { 0 } else { 1 };
    while !left.is_empty() && now < 420.0 {
        now += 0.25; ticks += 1.0; let load: f32 = tray.iter().map(|s| widths[l][*s as usize] + 0.2).sum::<f32>() / cap; v.fill += load; v.peak = v.peak.max(load);
        if now >= next { next += d.interval; let mut t = r.f() as f32 * wt; let mut id = 0; for (i, w) in d.weights.iter().enumerate() { t -= w; if t <= 0.0 { id = i; break; } }
            if (r.f() as f32) < d.mercy && left.len() < 12 { id = id.min(r.i(3)); } tray.push(id as i32); if load > 1.0 { v.spills += 1.0; tray.clear(); } }
        if now < busy || tray.is_empty() { continue; }
        let keys: Vec<C> = left.iter().cloned().collect(); let mut best: Option<(usize, Vec<C>, i32)> = None;
        'tries: for _ in 0..26 {
            let ti = r.i(tray.len()); let s = tray[ti]; let k = unsafe { lat_orient(lat, s, r.i(turns) as i32, r.i(2) as i32, buf.as_mut_ptr()) } as usize; let c0 = keys[r.i(keys.len())];
            for j in 0..k { if buf[j].k as i32 != c0.2 { continue; } let (da, db) = (c0.0 - buf[j].a as i32, c0.1 - buf[j].b as i32);
                let cs: Vec<C> = buf[..k].iter().map(|c| { let mut q = c.a as i32 + da; if lat == 2 { q = q.rem_euclid(n); } (q, c.b as i32 + db, c.k as i32) }).collect();
                if cs.iter().all(|c| left.contains(c)) { let touch: i32 = cs.iter().map(|c| neighbours(lat, n, *c).iter().filter(|q| !left.contains(q)).count() as i32).sum::<i32>() + k as i32; if best.as_ref().map_or(true, |b| touch > b.2) { best = Some((ti, cs, touch)); } if touch > 7 { break 'tries; } } }
        }
        if let Some((ti, cs, touch)) = best { let s = tray.remove(ti); for c in &cs { left.remove(c); }
            let o = Moment { lat, shape: s, left: left.len() as f32, fill: load.min(1.0), contact: (touch as f32 / 10.0).min(1.0), turns: 0, dread: 0.4, chain: 3.0, seconds: 0.0 };
            busy = now + a.think_time(&o) * (1.0 + 0.35 * a.slow[l][s as usize]) * r.r(0.75, 1.35) as f32; } else { busy = now + 0.5; if tray.len() > 5 && r.f() < 0.4 { let q = r.i(tray.len()); tray.remove(q); } }
        let _ = &mut st;
    }
    v.time = now; v.fill /= ticks.max(1.0); v
}
fn sketch(p: &BTreeSet<C>, d: &Design) -> [f32; NF] {
    let k = p.len() as f32; let rim = p.iter().map(|c| neighbours(d.lat, d.sectors, *c).iter().filter(|q| !p.contains(q)).count()).sum::<usize>() as f32;
    let (mut x0, mut x1, mut y0, mut y1) = (i32::MAX, i32::MIN, i32::MAX, i32::MIN); for c in p { x0 = x0.min(c.0); x1 = x1.max(c.0); y0 = y0.min(c.1); y1 = y1.max(c.1); }
    let box_ = ((x1 - x0 + 1) * (y1 - y0 + 1)) as f32 * if d.lat == 0 { 2.0 } else { 1.0 };
    [k / 160.0, rim / k, k / box_, (y1 - y0) as f32 / (x1 - x0 + 1) as f32, d.lat as f32 * 0.5, d.kind as f32 / 6.0, 1.0 / d.interval, d.weights[5..].iter().sum::<f32>() / d.weights.iter().sum::<f32>()]
}
impl Architect {
    /// Tension the gallery should have at this depth: three rising steps, then a room to breathe in, each cycle a little higher.
    pub fn tension(depth: i32) -> f32 { let c = [0.42, 0.54, 0.66, 0.36, 0.60, 0.74, 0.40][(depth.max(0) % 7) as usize]; (c + 0.010 * depth as f32).min(0.92) }
    pub fn design(&mut self, seed: u64, depth: i32, force_kind: i32, out: &mut Vec<C>) -> Design {
        let mut r = Rng::new(seed ^ ((depth as u64) << 32)); let tau = Self::tension(depth); let mut n_eval = 0;
        // it is easily bored: whatever it hung in the last three rooms has to be wanted very badly to be hung again
        let mut bored = [0f32; KINDS]; for (back, cost) in [1.6f32, 0.9, 0.45].iter().enumerate() { if (self.hist_n as usize) > back { let h = &self.hist[(self.hist_n as usize - 1 - back) % HIST]; bored[((h[5] * 6.0).round() as usize).min(KINDS - 1)] += cost; } }
        let mut arms: Vec<(f32, i32)> = (0..KINDS as i32).map(|k| { let z = ((-2.0 * r.f().max(1e-9).ln()).sqrt() * (6.2831853 * r.f()).cos()) as f32; (self.arm_mu[k as usize].clamp(-0.7, 0.7) - bored[k as usize] + z * 0.45 / (1.0 + self.arm_n[k as usize]).sqrt(), k) }).collect();
        arms.sort_by(|a, b| b.0.total_cmp(&a.0)); if force_kind >= 0 { arms = vec![(0.0, force_kind)]; }
        let mut pool: Vec<(f32, Design, BTreeSet<C>, Verdict)> = Vec::new();
        for g in 0..12 {
            // first eight are drawn fresh from the three most promising kinds; the last four are bred from the best so far
            let (mut d, p) = if g < 8 || pool.is_empty() {
                let k = arms[g % arms.len().min(3)].1; let lat = if k == 6 { 2 } else if k != 1 && r.f() < 0.3 { 1 } else { 0 };
                let mut d = Design { kind: k, lat, sectors: if lat == 2 { [20, 24, 28][r.i(3)] } else { 24 }, cells: 0, interval: 2.4, mercy: r.r(0.30, 0.62) as f32, swirl: r.r(0.10, 0.18) as f32, weights: [1.0; 9], grows: 0, warden: 0, remark: 0, remark_arg: 0, pred_time: 0.0, pred_fill: 0.0, tension: tau, considered: 0 };
                let l = (lat != 0) as usize; for i in 0..9 { let base = [0.8, 1.2, 1.2, 1.0, 0.9, 0.9, 0.7, 0.8, 0.6][i]; d.weights[i] = (base * (1.0 + 0.9 * (tau - 0.5) * self.slow[l][i].clamp(-1.0, 1.0) * 2.0) * r.r(0.55, 1.5) as f32).max(0.08); }
                let want = (46.0 + 5.0 * (depth as f32).min(18.0) + 60.0 * (tau - 0.4)) * r.r(0.8, 1.2) as f32; let mut p = make(k, lat, d.sectors, want as f64, &mut r); if p.len() < 14 { p = make(0, 0, 24, want as f64, &mut r); d.lat = 0; d.kind = 0; } (d, p)
            } else { pool.sort_by(|a, b| b.0.total_cmp(&a.0)); let q = &pool[r.i(2.min(pool.len()))]; let mut d = q.1; let p = q.2.clone();
                d.interval *= (1.0 + 0.55 * (q.3.fill - (0.10 + 0.42 * tau))).clamp(0.75, 1.3) * r.r(0.95, 1.05) as f32; d.mercy = (d.mercy + r.r(-0.08, 0.08) as f32).clamp(0.2, 0.8); for w in d.weights.iter_mut() { *w *= r.r(0.8, 1.25) as f32; } (d, p) };
            d.cells = p.len() as i32; if g < 8 { d.interval = (3.0 - 1.35 * tau + r.r(-0.25, 0.25) as f32).max(1.05); } d.interval = d.interval.clamp(0.9, 4.0);
            let v = { let a = imagine(self, &d, &p, &mut r); let b = imagine(self, &d, &p, &mut r); Verdict { fill: (a.fill + b.fill) / 2.0, peak: a.peak.max(b.peak), spills: (a.spills + b.spills) / 2.0, time: (a.time + b.time) / 2.0 } }; n_eval += 2;
            let f = sketch(&p, &d); let hn = (self.hist_n as usize).min(HIST); let nov = (0..hn).map(|h| f.iter().zip(&self.hist[h]).map(|(a, b)| (a - b) * (a - b)).sum::<f32>().sqrt()).fold(1.2f32, f32::min);
            let score = -3.0 * (v.fill - (0.10 + 0.42 * tau)).abs() - 0.8 * v.spills * (1.0 - tau) - 0.004 * (v.time - 130.0 - 60.0 * tau).abs() + 0.5 * nov + 0.35 * (self.arm_mu[d.kind as usize].clamp(-0.7, 0.7) - bored[d.kind as usize]);
            d.pred_time = v.time; d.pred_fill = v.fill; pool.push((score, d, p, v));
        }
        pool.sort_by(|a, b| b.0.total_cmp(&a.0)); let (_, mut d, p, _) = pool.remove(0); d.considered = n_eval;
        self.cur = sketch(&p, &d); self.cur_kind = d.kind as f32; self.cur_target = tau; self.cur_time = d.pred_time;
        d.grows = (depth > 3 && r.f() < 0.35) as i32; d.warden = if depth % 7 == 6 { 1 + (depth / 7) % 4 } else { 0 };
        // what it lets slip
        let l = (d.lat != 0) as usize; let mut best = (0.0f32, 0i32, 0i32); let mut say = |w: f32, c: i32, a: i32| if w * r.r(0.6, 1.3) as f32 > best.0 { best = (w, c, a); };
        for s in 0..9 { if self.seen[l][s] > 6.0 { if self.slow[l][s] > 0.10 { say(self.slow[l][s] * 3.0, 1, s as i32); } if self.slow[l][s] < -0.12 { say(-self.slow[l][s] * 2.2, 2, s as i32); } } }
        if self.plays >= 2.0 { if self.beat > 0.55 { say(self.beat, 3, (self.beat * 100.0) as i32); } if self.drop > 0.25 { say(self.drop, 4, 0); } if self.tools > 0.3 { say(self.tools * 0.9, 5, 0); } if self.fill > 0.55 { say(self.fill * 0.8, 6, 0); } if self.fill < 0.22 { say(0.5, 7, 0); } say(0.28, 8, self.cur_time as i32); if self.arm_n[d.kind as usize] > 1.0 && self.arm_mu[d.kind as usize] > 0.2 { say(0.6, 9, d.kind); } }
        d.remark = best.1; d.remark_arg = best.2; out.clear(); out.extend(p); d
    }
    /// After a panel: was it a good room to be in? Close to the predicted time, near but not over the edge, on the beat, finished.
    pub fn finish(&mut self, won: bool, seconds: f32, peak: f32, chain: f32, answered_kind: i32) {
        let k = self.cur_kind as usize % KINDS; let near = 1.0 - (peak - 0.72).abs() / 0.72; let flow = 1.0 - ((seconds / self.cur_time.max(20.0)).ln().abs()).min(1.0);
        let rew = 0.45 * near + 0.3 * flow + 0.25 * (chain / 12.0).min(1.0) - if won { 0.0 } else { 0.7 };
        self.arm_n[k] += 1.0; self.arm_mu[k] += (rew - 0.4 - self.arm_mu[k]) / self.arm_n[k].min(12.0); if answered_kind >= 0 { let q = answered_kind as usize % KINDS; self.arm_mu[q] += 0.08; }
        self.plays += 1.0; if !won { self.losses += 1.0; } self.skill += 0.15 * ((self.cur_time / seconds.max(10.0)).ln() - self.skill);
        let h = self.hist_n as usize % HIST; self.hist[h] = self.cur; self.hist_n += 1.0;
    }
    /// Live pacing: loosen the belt when you are about to drown sooner than it meant you to, tighten it when you are bored.
    pub fn nudge(&self, fill: f32, tau: f32) -> (f32, f32) { let want = 0.12 + 0.5 * tau; let e = (fill - want).clamp(-0.6, 0.6); (1.0 + 0.45 * e, (0.35 * e).clamp(-0.15, 0.25)) }
}
// --- C interface -------------------------------------------------------------
#[no_mangle] pub extern "C" fn arch_size() -> i32 { std::mem::size_of::<Architect>() as i32 }
#[no_mangle] pub unsafe extern "C" fn arch_init(a: *mut Architect) { if (*a).magic != MAGIC || !(*a).w.iter().all(|x| x.is_finite()) { *a = Architect::fresh(); } }
#[no_mangle] pub unsafe extern "C" fn arch_design(a: *mut Architect, seed: u64, depth: i32, kind: i32, d: *mut Design, out: *mut i16, max: i32) -> i32 {
    let mut p = Vec::new(); *d = (*a).design(seed, depth, kind, &mut p); let o = std::slice::from_raw_parts_mut(out, max as usize * 3); let n = p.len().min(max as usize);
    for i in 0..n { o[3 * i] = p[i].0 as i16; o[3 * i + 1] = p[i].1 as i16; o[3 * i + 2] = p[i].2 as i16; } n as i32
}
#[no_mangle] pub unsafe extern "C" fn arch_observe(a: *mut Architect, m: *const Moment, beat: i32) { (*a).observe(&*m, beat != 0) }
#[no_mangle] pub unsafe extern "C" fn arch_habit(a: *mut Architect, what: i32) { (*a).habit(what) }
#[no_mangle] pub unsafe extern "C" fn arch_finish(a: *mut Architect, won: i32, secs: f32, peak: f32, chain: f32, kind: i32) { (*a).finish(won != 0, secs, peak, chain, kind) }
#[no_mangle] pub unsafe extern "C" fn arch_answer(a: *mut Architect, kind: i32) { let k = kind.rem_euclid(KINDS as i32) as usize; (*a).arm_mu[k] += 0.12; }
#[no_mangle] pub unsafe extern "C" fn arch_nudge(a: *const Architect, fill: f32, tau: f32, mercy: *mut f32) -> f32 { let (i, m) = (*a).nudge(fill, tau); *mercy = m; i }
#[no_mangle] pub unsafe extern "C" fn arch_think(a: *const Architect, m: *const Moment) -> f32 { (*a).think_time(&*m) }
#[no_mangle] pub unsafe extern "C" fn arch_skill(a: *const Architect) -> f32 { (*a).skill }
