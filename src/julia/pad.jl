# MYSTIC INLAY -- PADsynth (after Nasca Octavian Paul's algorithm): every note is one huge, perfectly looping wave table.
# julia pad.jl notes.txt bpm secs out.wav bright(0..1) bandwidth(cents) patch
const RATE = 48000; const N = 2^18
function fft!(x::Vector{ComplexF64}, inv = false)                       # iterative radix-2; Base Julia has no FFT
    n = length(x); j = 1
    for i in 1:n; if j > i; x[i], x[j] = x[j], x[i]; end; m = n >> 1; while m >= 2 && j > m; j -= m; m >>= 1; end; j += m; end
    len = 2
    while len <= n
        h = len >> 1; w = [cispi((inv ? 2 : -2) * k / len) for k in 0:h-1]
        for i in 1:len:n, k in 0:h-1; a = x[i+k]; b = x[i+k+h] * w[k+1]; x[i+k] = a + b; x[i+k+h] = a - b; end
        len <<= 1
    end; x
end
mutable struct LCG; s::UInt64; end
rnd(r::LCG) = (r.s = r.s * 6364136223846793005 + 1442695040888963407; Float64(r.s >> 11) / 2.0^53)
hz(m) = 440 * 2.0^((m - 69) / 12)
# harmonic recipe: patch 0 = breathing organ, 1 = arsenic glass, 2 = wet reed, 3 = something with a throat
function recipe(k, f, bright, patch)
    a = 1 / k^(2.1 - 1.1bright)
    patch == 1 && (a *= k in (1, 3, 4, 6, 9, 11) ? 1.3 : 0.25); patch == 2 && (a *= isodd(k) ? 1.2 : 0.35)
    patch == 3 && (g = k * f; a *= 0.12 + 1.7exp(-((g - 640) / 170)^2) + 1.0exp(-((g - 1190) / 220)^2) + 0.45exp(-((g - 2750) / 380)^2))
    a
end
function table(m, bright, cents, patch)
    f = hz(m); amp = zeros(N ÷ 2 + 1); r = LCG(UInt64(m * 7919 + patch * 104729 + 17))
    for k in 1:64
        fk = k * f * (1 + (patch == 1 ? 0.0009k^2 / 8 : 0.0)); fk > 15000 && break; a = recipe(k, f, bright, patch)
        bw = (2.0^(cents / 1200) - 1) * f * k^0.85; sig = bw * N / RATE / 2; c = fk * N / RATE; lo = max(2, floor(Int, c - 5sig)); hi = min(N ÷ 2, ceil(Int, c + 5sig))
        for i in lo:hi; amp[i+1] += a * exp(-((i - c) / sig)^2) / sqrt(sig); end
    end
    X = zeros(ComplexF64, N); for i in 1:N÷2-1; p = cispi(2rnd(r)) * amp[i+1]; X[i+1] = p; X[N-i+1] = conj(p); end
    fft!(X, true); y = real.(X); y ./ sqrt(sum(abs2, y) / N)
end
function main()
    notes, bpm, secs, out, bright, cents, patch = ARGS[1], parse(Float64, ARGS[2]), parse(Float64, ARGS[3]), ARGS[4], parse(Float64, ARGS[5]), parse(Float64, ARGS[6]), parse(Int, ARGS[7])
    n = round(Int, secs * RATE); L = zeros(n); R = zeros(n); T = Dict{Int,Vector{Float64}}()
    for (q, ln) in enumerate(filter(!isempty, readlines(notes)))
        b, d, m, v = parse.(Float64, split(ln)); mi = Int(m); t = get!(() -> table(mi, bright, cents, patch), T, mi)
        at = round(Int, b * 60 / bpm * RATE); hold = round(Int, d * 60 / bpm * RATE); atk = min(1.6, 0.45d * 60 / bpm) * RATE; rel = 2.6RATE; pan = 0.35sin(mi * 2.4)
        o1 = (q * 48611) % N; o2 = (q * 90533 + N ÷ 3) % N; g = 0.052v * (60 / mi)^0.6
        for i in 0:hold+round(Int, rel)-1
            at + i >= n && break
            e = i < atk ? 0.5 - 0.5cospi(i / atk) : 1.0; i > hold && (e *= 0.5 + 0.5cospi((i - hold) / rel))
            L[at+i+1] += t[(o1+i)%N+1] * e * g * (1 - pan); R[at+i+1] += t[(o2+i)%N+1] * e * g * (1 + pan)
        end
    end
    open(out, "w") do f
        write(f, "RIFF", UInt32(36 + 8n), "WAVEfmt ", UInt32(16), UInt16(3), UInt16(2), UInt32(RATE), UInt32(RATE * 8), UInt16(8), UInt16(32), "data", UInt32(8n)); s = Matrix{Float32}(undef, 2, n); s[1, :] = L; s[2, :] = R; write(f, s)
    end
end
main()
