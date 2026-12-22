# Height map of the plaster wall with somebody leaning on the other side of it (16-bit PGM -> POV-Ray height_field)
cap(x, y, x0, y0, x1, y1, w) = (dx = x1 - x0; dy = y1 - y0; u = clamp(((x - x0) * dx + (y - y0) * dy) / (dx^2 + dy^2), 0, 1); exp(-((x - x0 - u * dx)^2 + (y - y0 - u * dy)^2) / w^2))
hand(x, y, cx, cy, s) = maximum((0.34cap(x, y, cx, cy - 0.3, cx + 0.01, cy + 0.25, 0.42), 0.30cap(x, y, cx - 0.36, cy + 0.4, cx - 0.62, cy + 1.25, 0.16), 0.33cap(x, y, cx - 0.12, cy + 0.5, cx - 0.2, cy + 1.55, 0.16),
    0.33cap(x, y, cx + 0.12, cy + 0.5, cx + 0.2, cy + 1.5, 0.16), 0.30cap(x, y, cx + 0.34, cy + 0.4, cx + 0.58, cy + 1.15, 0.16), 0.28cap(x, y, cx + 0.4s, cy - 0.1, cx + 0.95s, cy + 0.35, 0.18)))
function h(x, y)
    parts = (1.0cap(x, y, -6.6, 1.55, -6.6, 2.35, 1.0), 0.55cap(x, y, -8.1, -0.6, -5.1, -0.6, 1.0), 0.5cap(x, y, -6.6, -1.0, -6.6, -7.0, 1.7), hand(x, y, -9.5, 0.7, 1), hand(x, y, -3.7, 0.9, -1))
    b = sum(p -> p^4, parts)^0.25
    b - 0.30cap(x, y, -6.95, 2.2, -6.94, 2.2, 0.22) - 0.30cap(x, y, -6.25, 2.2, -6.24, 2.2, 0.22) - 0.34cap(x, y, -6.78, 1.2, -6.42, 1.2, 0.24)
end
const W, H = 1300, 700
open("build/art/plaster.pgm", "w") do io
    write(io, "P5\n$W $H\n65535\n")
    for j in 1:H, i in 1:W
        x = -13 + 26(i - 0.5) / W; y = 7 - 14(j - 0.5) / H
        write(io, hton(round(UInt16, 65535 * clamp(h(x, y) / 1.2, 0, 1))))
    end
end
