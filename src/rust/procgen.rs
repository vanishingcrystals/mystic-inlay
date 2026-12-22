//! MYSTIC INLAY -- the endless gallery's hands (Rust, staticlib).
//! Generates panels nobody drew, deals stones that keep every panel finishable, and cuts the skyline of the Well.
#![crate_type = "staticlib"]
use std::collections::BTreeSet;
mod architect;
use std::slice::{from_raw_parts, from_raw_parts_mut};

#[repr(C)] #[derive(Clone, Copy, Default)] pub struct LatCell { a: i16, b: i16, k: i16 }
extern "C" {
    pub fn lat_orient(lat: i32, id: i32, rot: i32, mirror: i32, out: *mut LatCell) -> i32;
}
type C = (i32, i32, i32);
const N_SHAPES: usize = 9;

pub struct Rng(u64);
impl Rng {
    pub fn new(s: u64) -> Self { let mut r = Rng(s ^ 0x9E37_79B9_7F4A_7C15); for _ in 0..4 { r.next(); } r }
    pub fn next(&mut self) -> u64 { self.0 = self.0.wrapping_add(0x9E37_79B9_7F4A_7C15); let mut z = self.0; z = (z ^ (z >> 30)).wrapping_mul(0xBF58_476D_1CE4_E5B9); z = (z ^ (z >> 27)).wrapping_mul(0x94D0_49BB_1331_11EB); z ^ (z >> 31) }
    pub fn f(&mut self) -> f64 { (self.next() >> 11) as f64 / (1u64 << 53) as f64 }
    pub fn r(&mut self, a: f64, b: f64) -> f64 { a + (b - a) * self.f() }
    pub fn i(&mut self, n: usize) -> usize { if n == 0 { 0 } else { (self.next() % n as u64) as usize } }
}
fn centre(lat: i32, c: C) -> (f64, f64) {
    let o = if lat == 0 { if c.2 == 1 { 2.0 / 3.0 } else { 1.0 / 3.0 } } else { 0.5 };
    let (a, b) = (c.0 as f64 + o, c.1 as f64 + o);
    if lat == 0 { (a + b * 0.5, b * 0.866_025_403_784) } else { (a, b) }
}
pub fn neighbours(lat: i32, n: i32, c: C) -> Vec<C> {
    match lat {
        0 => { let s = if c.2 == 1 { 1 } else { -1 }; vec![(c.0, c.1, 1 - c.2), (c.0 + s, c.1, 1 - c.2), (c.0, c.1 + s, 1 - c.2)] }
        1 => vec![(c.0 + 1, c.1, 0), (c.0 - 1, c.1, 0), (c.0, c.1 + 1, 0), (c.0, c.1 - 1, 0)],
        _ => vec![((c.0 + 1).rem_euclid(n), c.1, 0), ((c.0 - 1).rem_euclid(n), c.1, 0), (c.0, c.1 + 1, 0), (c.0, c.1 - 1, 0)],
    }
}
/// Every panel is one body: keep the largest connected piece, fill pinholes, trim whiskers.
fn heal(lat: i32, n: i32, mut s: BTreeSet<C>) -> BTreeSet<C> {
    for _ in 0..2 {
        let rim: BTreeSet<C> = s.iter().flat_map(|c| neighbours(lat, n, *c)).filter(|c| !s.contains(c)).collect();
        for c in rim { if neighbours(lat, n, c).iter().all(|q| s.contains(q)) { s.insert(c); } }
    }
    let mut best = BTreeSet::new(); let mut left = s.clone();
    while let Some(&f) = left.iter().next() {
        let mut comp = BTreeSet::new(); let mut st = vec![f]; left.remove(&f);
        while let Some(c) = st.pop() { comp.insert(c); for q in neighbours(lat, n, c) { if left.remove(&q) { st.push(q); } } }
        if comp.len() > best.len() { best = comp; }
    }
    best
}
fn raster(lat: i32, w: f64, h: f64, f: &dyn Fn(f64, f64) -> bool) -> BTreeSet<C> {
    let mut s = BTreeSet::new(); let k = if lat == 0 { 2 } else { 1 };
    let hb = if lat == 0 { (h / 0.866) as i32 + 1 } else { h as i32 + 1 };
    for b in -hb..=hb { for a in -(w as i32) - hb..=(w as i32) + hb { for t in 0..k {
        let (x, y) = centre(lat, (a, b, t)); if x.abs() <= w && y.abs() <= h && f(x, y) { s.insert((a, b, t)); }
    } } }
    s
}
/// kind: 0 inkblot, 1 mandala, 2 creature, 3 rooms, 4 cameo (nested rings), 5 letterform, 6 wheel (round lattice only)
pub fn make(kind: i32, lat: i32, n: i32, target: f64, r: &mut Rng) -> BTreeSet<C> {
    let area = if lat == 0 { target * 0.433 } else { target };
    let rad = (area / 3.1).sqrt();
    if lat == 2 {
        let rings = (target / n as f64 * 1.5).ceil().clamp(4.0, 8.0) as i32; let sym = [2, 3, 4, 6][r.i(4)]; let seg = n / sym;
        let mut s = BTreeSet::new();
        let pat: Vec<Vec<bool>> = (0..rings).map(|_| { let d = r.r(0.45, 1.0); let half: Vec<bool> = (0..=seg / 2).map(|_| r.f() < d).collect(); (0..seg).map(|i| half[(i.min(seg - i)) as usize % half.len()]).collect() }).collect();
        for b in 0..rings { for a in 0..n { if b == rings / 2 || pat[b as usize][(a % seg) as usize] { s.insert((a, b, 0)); } } }
        return heal(lat, n, s);
    }
    match kind {
        0 | 2 => { // mirrored metaballs: an inkblot; with a head and limbs it becomes something you nearly know
            let mut b: Vec<(f64, f64, f64)> = Vec::new(); let m = if kind == 0 { 6 + r.i(5) } else { 4 };
            for _ in 0..m { b.push((r.r(0.0, 1.35) * rad, r.r(-1.1, 1.1) * rad, r.r(0.22, 0.6) * rad)); }
            if kind == 2 {
                b.push((0.0, r.r(0.8, 1.2) * rad, r.r(0.35, 0.5) * rad)); b.push((0.0, 0.0, 0.6 * rad));
                for _ in 0..2 + r.i(2) { let (mut x, mut y) = (0.4 * rad, r.r(-0.7, 0.5) * rad); let (dx, mut dy) = (r.r(0.16, 0.34) * rad, r.r(-0.3, 0.3) * rad); for q in 0..5 { b.push((x, y, (0.30 - 0.03 * q as f64) * rad)); x += dx; y += dy; dy += r.r(-0.16, 0.16) * rad; } }
            }
            let mut th = 1.0;
            for _ in 0..14 {
                let bb = b.clone(); let t = th;
                let s = raster(lat, rad * 2.3, rad * 1.55, &move |x, y| bb.iter().map(|q| { let d = (x.abs() - q.0).powi(2) + (y - q.1).powi(2); q.2 * q.2 / (d + 0.02) }).sum::<f64>() > t);
                let s = heal(lat, n, s); let c = s.len() as f64;
                if (c - target).abs() < target * 0.12 { return s; } th *= (c / target).clamp(0.6, 1.6).powf(0.8);
                if (th - t).abs() < 1e-4 { return s; }
            }
            let bb = b; heal(lat, n, raster(lat, rad * 2.3, rad * 1.55, &move |x, y| bb.iter().map(|q| { let d = (x.abs() - q.0).powi(2) + (y - q.1).powi(2); q.2 * q.2 / (d + 0.02) }).sum::<f64>() > th))
        }
        1 => { let k = [3.0, 4.0, 5.0, 6.0, 8.0][r.i(5)]; let (a, b, p, h) = (r.r(0.18, 0.42), r.r(0.05, 0.25), r.r(0.0, 6.28), r.r(0.0, 0.32)); let q = rad * 1.12;
            heal(lat, n, raster(lat, rad * 1.8, rad * 1.6, &move |x, y| { let (d, t) = ((x * x + y * y).sqrt() / q, y.atan2(x)); d < 1.0 + a * (k * t).cos() + b * (2.0 * k * t + p).cos() && !(d < h && d > h * 0.45) })) }
        3 => { // a floor plan with one room too many
            let mut v: Vec<(f64, f64, f64, f64)> = vec![(-0.6 * rad, -0.5 * rad, 0.6 * rad, 0.5 * rad)];
            for _ in 0..5 + r.i(3) { let b = v[r.i(v.len())]; let (w, h) = (r.r(0.5, 1.0) * rad, r.r(0.45, 0.8) * rad); let s = r.i(4); let (cx, cy) = match s { 0 => (b.2 + w / 2.2, r.r(b.1, b.3)), 1 => (b.0 - w / 2.2, r.r(b.1, b.3)), 2 => (r.r(b.0, b.2), b.3 + h / 2.2), _ => (r.r(b.0, b.2), b.1 - h / 2.2) }; v.push((cx - w / 2.0, cy - h / 2.0, cx + w / 2.0, cy + h / 2.0)); }
            let hole = v[r.i(v.len())]; let hx = (hole.0 + hole.2) / 2.0; let hy = (hole.1 + hole.3) / 2.0; let mut s = BTreeSet::new(); let t = target;
            for m in 1..=v.len() { let w = v[..m].to_vec(); s = heal(lat, n, raster(lat, rad * 2.4, rad * 1.55, &move |x, y| w.iter().any(|q| x > q.0 && x < q.2 && y > q.1 && y < q.3) && (x - hx).powi(2) + (y - hy).powi(2) > 0.6)); if s.len() as f64 > t { break; } }
            s }
        4 => { let (a, w) = (r.r(0.9, 1.35), r.r(0.24, 0.36)); let q = rad * 1.35; let g = r.r(0.10, 0.18); let turn = r.r(0.0, 6.28);
            heal(lat, n, raster(lat, rad * 2.2, rad * 1.6, &move |x, y| { let d = ((x / a).powi(2) + y * y).sqrt() / q; let t = y.atan2(x); (d < 1.0 && d > 1.0 - w) || (d < 1.0 - w - g) || (d < 1.0 && ((t - turn).sin().abs() < 0.24)) })) }
        _ => { // a letter from an alphabet nobody taught you
            let mut st: Vec<(f64, f64, f64, f64)> = Vec::new(); let g = |i: usize| (i as f64 - 1.0) * 1.05 * rad; let (mut x, mut y) = (r.i(3), r.i(3));
            for _ in 0..5 + r.i(3) { let (nx, ny) = loop { let q = (r.i(3), r.i(3)); if q != (x, y) && (q.0 as i32 - x as i32).abs() <= 1 && (q.1 as i32 - y as i32).abs() <= 1 { break q; } }; st.push((g(x) * 1.25, g(y), g(nx) * 1.25, g(ny))); x = nx; y = ny; }
            let w = r.r(0.24, 0.32) * rad;
            heal(lat, n, raster(lat, rad * 2.0, rad * 1.5, &move |x, y| st.iter().any(|q| { let (dx, dy) = (q.2 - q.0, q.3 - q.1); let u = (((x - q.0) * dx + (y - q.1) * dy) / (dx * dx + dy * dy)).clamp(0.0, 1.0); (x - q.0 - u * dx).powi(2) + (y - q.1 - u * dy).powi(2) < w * w }))) }
    }
}
#[no_mangle] pub unsafe extern "C" fn rs_panel(seed: u64, kind: i32, lat: i32, sectors: i32, target: i32, out: *mut i16, max: i32) -> i32 {
    let mut r = Rng::new(seed); let mut s = BTreeSet::new();
    for _ in 0..6 { s = make(kind, lat, sectors, target as f64, &mut r); if s.len() as i32 >= target / 2 && s.len() as i32 <= target * 2 { break; } }
    if s.len() < 6 { s = raster(lat.min(1), 4.0, 3.0, &|x, y| x * x + y * y < 9.0); }
    let o = from_raw_parts_mut(out, max as usize * 3); let mut i = 0;
    for c in s { if i >= max as usize { break; } o[3 * i] = c.0 as i16; o[3 * i + 1] = c.1 as i16; o[3 * i + 2] = c.2 as i16; i += 1; }
    i as i32
}
#[no_mangle] pub extern "C" fn rs_rand(state: &mut u64) -> f32 { let mut r = Rng(*state); let v = r.f(); *state = r.0; v as f32 }
/// Deal one stone. With probability `mercy` it is guaranteed to fit somewhere on the panel as it stands.
#[no_mangle] pub unsafe extern "C" fn rs_deal(state: &mut u64, lat: i32, sectors: i32, empties: *const LatCell, n: i32, weights: *const f32, mercy: f32, rot: &mut i32, mir: &mut i32) -> i32 {
    let mut r = Rng(*state); let e = from_raw_parts(empties, n.max(0) as usize); let w = from_raw_parts(weights, N_SHAPES);
    let turns = if lat == 0 { 6 } else { 4 }; let total: f32 = w.iter().sum();
    let pick = |r: &mut Rng| { let mut t = r.f() as f32 * total; for (i, x) in w.iter().enumerate() { t -= x; if t <= 0.0 { return i as i32; } } 0 };
    let mut id = pick(&mut r); *rot = r.i(turns) as i32; *mir = r.i(2) as i32;
    if n > 0 && (r.f() as f32) < mercy {
        let set: BTreeSet<C> = e.iter().map(|c| (c.a as i32, c.b as i32, c.k as i32)).collect(); let mut buf = [LatCell::default(); 8];
        'find: for t in 0..60 {
            let s = if t < 48 { pick(&mut r) } else { [2, 1, 0][(t - 48) / 4 % 3] }; let c0 = e[r.i(e.len())]; let (q0, m) = (r.i(turns) as i32, r.i(2) as i32);
            for q in 0..turns as i32 { let ro = (q0 + q) % turns as i32; let k = lat_orient(lat, s, ro, m, buf.as_mut_ptr()) as usize;
                for j in 0..k { if buf[j].k != c0.k { continue; } let (da, db) = (c0.a as i32 - buf[j].a as i32, c0.b as i32 - buf[j].b as i32);
                    if buf[..k].iter().all(|c| { let mut a = c.a as i32 + da; if lat == 2 { a = a.rem_euclid(sectors); } set.contains(&(a, c.b as i32 + db, c.k as i32)) }) { id = s; *rot = r.i(turns) as i32; *mir = m; break 'find; } } }
        }
    }
    *state = r.0; id
}
/// Skyline for a new storey of the Well: how many cells of dead plaster already sit at the bottom of each lane.
#[no_mangle] pub unsafe extern "C" fn rs_skyline(state: &mut u64, lanes: i32, height: i32, rough: f32, out: *mut i32) {
    let mut r = Rng(*state); let o = from_raw_parts_mut(out, lanes as usize); let sym = [1, 2, 3, 4][r.i(4)]; let seg = (lanes as usize / sym).max(1); let mut h = r.i(height as usize + 1) as f64;
    let base: Vec<i32> = (0..seg).map(|_| { h += r.r(-1.0, 1.0) * rough as f64 * 2.0; h = h.clamp(0.0, height as f64); h.round() as i32 }).collect();
    for (i, v) in o.iter_mut().enumerate() { *v = base[i % seg]; }
    if o.iter().all(|v| *v == height) { o[0] = 0; o[lanes as usize / 2] = 0; }
    *state = r.0;
}
