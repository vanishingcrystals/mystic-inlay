// MYSTIC INLAY -- granular cloud: takes the whispers apart and lets them drift; writes a perfectly circular loop.
// cloud <secs> <out.wav> <seed> <density/s> <semitones> <in.wav>...
use std::{env, fs, f64::consts::PI};
const SR: f64 = 48000.0;
struct Rng(u64);
impl Rng { fn u(&mut self) -> f64 { self.0 ^= self.0 << 13; self.0 ^= self.0 >> 7; self.0 ^= self.0 << 17; (self.0 >> 11) as f64 / (1u64 << 53) as f64 } fn b(&mut self) -> f64 { 2.0 * self.u() - 1.0 } }
fn read(p: &str) -> Vec<f32> {
    let b = fs::read(p).expect(p); let (mut i, mut ch, mut bits) = (12, 1usize, 32u16);
    while i + 8 <= b.len() { let n = u32::from_le_bytes([b[i + 4], b[i + 5], b[i + 6], b[i + 7]]) as usize; let d = i + 8;
        if &b[i..i + 4] == b"fmt " { ch = b[d + 2] as usize; bits = u16::from_le_bytes([b[d + 14], b[d + 15]]); }
        if &b[i..i + 4] == b"data" { let e = (d + n).min(b.len()); return if bits == 16 { b[d..e].chunks_exact(2 * ch).map(|c| i16::from_le_bytes([c[0], c[1]]) as f32 / 32768.0).collect() } else { b[d..e].chunks_exact(4 * ch).map(|c| f32::from_le_bytes([c[0], c[1], c[2], c[3]])).collect() } }
        i = d + n + (n & 1); }
    vec![]
}
fn main() {
    let a: Vec<String> = env::args().collect(); let n = (a[1].parse::<f64>().unwrap() * SR).round() as usize; let mut r = Rng(a[3].parse::<u64>().unwrap() * 2654435761 + 1893); let dens: f64 = a[4].parse().unwrap(); let semi: f64 = a[5].parse().unwrap();
    let src: Vec<Vec<f32>> = a[6..].iter().map(|p| read(p)).filter(|v| v.len() > 24000).collect(); let mut out = vec![0f64; 2 * n]; let grains = (dens * n as f64 / SR) as usize;
    for g in 0..grains {
        let s = &src[(r.u() * src.len() as f64) as usize % src.len()]; let at = ((g as f64 + r.u()) / dens * SR) as usize; let phase = at as f64 / n as f64;
        let swell = 0.5 - 0.5 * (2.0 * PI * (2.0 * phase + 0.1)).cos(); let len = (SR * (0.09 + 0.55 * r.u().powi(2))) as usize; let rate = 2f64.powf((semi + 7.0 * r.b() * r.u()) / 12.0) * if r.u() < 0.4 { -1.0 } else { 1.0 };
        // follow the whisper's own time, slowly, so that words nearly surface
        let p0 = ((phase * 3.0 + 0.07 * r.u()) % 1.0) * s.len() as f64; let pan = r.b(); let (gl, gr) = ((0.25 * PI * (1.0 - pan)).sin(), (0.25 * PI * (1.0 + pan)).sin()); let amp = (0.25 + 0.75 * swell) * (0.4 + 0.6 * r.u());
        for i in 0..len { let p = (p0 + i as f64 * rate).rem_euclid(s.len() as f64 - 1.0); let k = p as usize; let f = p - k as f64; let x = s[k] as f64 * (1.0 - f) + s[(k + 1).min(s.len() - 1)] as f64 * f; let w = 0.5 - 0.5 * (2.0 * PI * i as f64 / len as f64).cos(); let q = (at + i) % n; out[2 * q] += x * w * amp * gl; out[2 * q + 1] += x * w * amp * gr; }
    }
    let rms = (out.iter().map(|x| x * x).sum::<f64>() / out.len() as f64).sqrt().max(1e-9); let mut w: Vec<u8> = Vec::with_capacity(44 + 8 * n);
    w.extend(b"RIFF"); w.extend((36 + 8 * n as u32).to_le_bytes()); w.extend(b"WAVEfmt "); w.extend(16u32.to_le_bytes()); w.extend(3u16.to_le_bytes()); w.extend(2u16.to_le_bytes()); w.extend(48000u32.to_le_bytes()); w.extend(384000u32.to_le_bytes()); w.extend(8u16.to_le_bytes()); w.extend(32u16.to_le_bytes()); w.extend(b"data"); w.extend((8 * n as u32).to_le_bytes());
    for x in out { w.extend(((x / rms * 0.08).tanh() as f32).to_le_bytes()); } fs::write(&a[2], w).unwrap();
}
