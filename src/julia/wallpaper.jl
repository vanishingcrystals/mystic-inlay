# Wallpaper for the four walls, in two states: ordinary (m=0) and wrong (m=1).
# Pure Julia, no packages. Each tile is drawn as signed-distance ornament and written as PPM for POV-Ray.
using Printf
const N = 768
smooth(d, w=0.006) = clamp(0.5 - d / (2w), 0, 1)
disc(x, y, r) = hypot(x, y) - r
ell(x, y, a, b) = (hypot(x / a, y / b) - 1) * min(a, b)
vesica(x, y, r, d) = max(hypot(x - d, y) - r, hypot(x + d, y) - r)      # upright almond
rot(x, y, t) = (x * cos(t) + y * sin(t), -x * sin(t) + y * cos(t))
petal(x, y, t, l, w) = (p = rot(x, y, t); vesica(p[1], p[2] - l / 2, (l^2 / 4 + w^2 / 4) / w, (l^2 / 4 - w^2 / 4) / w))
seg(x, y, x0, y0, x1, y1) = (dx = x1 - x0; dy = y1 - y0; u = clamp(((x - x0) * dx + (y - y0) * dy) / (dx^2 + dy^2), 0, 1); hypot(x - x0 - u * dx, y - y0 - u * dy))

function eye(x, y, s, m)                       # an almond that is only an almond until m rises
    x, y = x / s, y / s
    lid = vesica(y, x, 0.62, 0.62 - 0.02 - 0.20 * m)
    a = smooth(lid, 0.02)
    m < 0.5 && return 0.85a
    iris = smooth(disc(x - 0.03, y, 0.17), 0.02) - smooth(disc(x - 0.03, y, 0.075), 0.02)
    ringline = smooth(abs(lid) - 0.018, 0.01)
    return clamp(0.25a + 0.9ringline + iris, 0, 1)
end
function damask(x, y, m)                       # one motif, mirrored in x, centre 0,0, extent about .5
    X = abs(x); v = 0.0
    ogee = abs(X - 0.25 * (1 + cos(2pi * y)) / 2 - 0.004) - 0.010
    v = max(v, 0.75smooth(ogee))
    for (t, l, w) in ((0.0, 0.20, 0.07), (0.45, 0.19, 0.06), (0.9, 0.16, 0.055), (1.35, 0.13, 0.05))
        v = max(v, 0.9smooth(petal(X, y - 0.09, -t, l, w)))
        v = max(v, 0.7smooth(petal(X, -y - 0.10, -t, l * 0.8, w)))
    end
    for k in 1:4
        v = max(v, 0.8smooth(disc(X - 0.03k - 0.02, y + 0.13 + 0.045k - 0.012k^2, 0.012)))
    end
    if hypot(x / 0.12, y / 0.075) < 1.25; v = min(v, 0.0); end
    max(v, eye(x, y, 0.2, m))
end
function nursery(x, y, m)                      # ribbons and small rabbits; later, the ears are fingers
    X = mod(x + 0.5, 0.5) - 0.25
    v = 0.55smooth(abs(abs(X) - 0.22) - 0.010) + 0.35smooth(abs(abs(X) - 0.20) - 0.003, 0.003)
    yy = mod(y + (x > 0 ? 0.25 : 0.0) + 0.5, 0.5) - 0.25
    body = min(ell(X, yy + 0.05, 0.055, 0.045), disc(X - 0.035, yy - 0.005, 0.032))
    if m < 0.5
        for (dx, t) in ((0.028, -0.15), (0.045, 0.2)); p = rot(X - dx, yy - 0.055, t); body = min(body, ell(p[1], p[2], 0.010, 0.038)); end
    else
        body = ell(X, yy + 0.045, 0.045, 0.040)
        for (dx, t, l) in ((-0.034, -0.35, 0.036), (-0.014, -0.1, 0.050), (0.008, 0.08, 0.054), (0.030, 0.28, 0.046), (0.052, 0.95, 0.032))
            p = rot(X - dx * 1.2, yy - 0.02 - (dx > 0.045 ? -0.05 : 0.0), t); body = min(body, ell(p[1], p[2], 0.0105, l)); end
    end
    max(v, 0.85smooth(body))
end
function reeds(x, y, m)                        # standing water and reeds; later, it is hair
    v = 0.0
    for k in 0:9
        ph = 2.399k; amp = m < 0.5 ? 0.012 : 0.045
        c = -0.5 + k / 10 + amp * sin(2pi * y + ph) + (m < 0.5 ? 0.0 : 0.02 * sin(4pi * y + 1.7ph))
        d = abs(mod(x - c + 0.5, 1) - 0.5)
        v = max(v, (0.35 + 0.35 * abs(sin(ph))) * smooth(d - 0.0035 * (1 + abs(cos(pi * y + ph)))))
        if m < 0.5
            yy = mod(y + 0.1k * 3 + 0.5, 1) - 0.5
            v = max(v, 0.8smooth(ell(mod(x - c + 0.5, 1) - 0.5, yy, 0.012, 0.055)))
        end
    end
    max(v, 0.25smooth(abs(mod(y + 0.01sin(4pi * x), 0.125) - 0.06) - 0.0015, 0.003))
end
function tile(name, f, base, ink, m)
    img = zeros(UInt8, 3, N, N)
    Threads.@threads for j in 1:N
        for i in 1:N
            x = (i - 0.5) / N - 0.5; y = 0.5 - (j - 0.5) / N
            v = 0.0
            for (ox, oy) in ((0, 0), (0.5, 0.5), (-0.5, 0.5), (0.5, -0.5), (-0.5, -0.5))
                f === damask ? (v = max(v, f((x - ox) , (y - oy), m))) : (ox == 0 && (v = f(x, y, m)))
            end
            weave = 0.04 * (sin(i * pi / 2) + sin(j * pi / 2)) / 2
            for c in 1:3
                img[c, i, j] = round(UInt8, 255clamp((base[c] * (1 - v) + ink[c] * v) * (1 + weave), 0, 1))
            end
        end
    end
    open("build/art/$name.ppm", "w") do io; write(io, "P6\n$N $N\n255\n"); write(io, img); end
end
for (m, s) in ((0.0, "a"), (1.0, "b"))
    tile("wp1$s", damask,  (0.17, 0.33, 0.20), (0.46, 0.60, 0.34), m)     # Scheele's green
    tile("wp2$s", nursery, (0.52, 0.33, 0.33), (0.80, 0.62, 0.56), m)
    tile("wp3$s", reeds,   (0.10, 0.16, 0.24), (0.34, 0.45, 0.50), m)
    tile("wp5$s", damask,  (0.24, 0.15, 0.17), (0.44, 0.30, 0.28), m)     # the long gallery
end
