#include "lattice.h"
#include "shapes.h"
#include <math.h>
#include <string.h>
#define H 0.86602540378f
#define PI 3.14159265359f
#define R0 2.4f           /* hub radius of the wheel, in rings */
static int wrap(int a, int n) { a %= n; return a < 0 ? a + n : a; }
const ShapeDef *lat_shape(int lat, int id) { return &SHAPES[lat ? 1 : 0][id]; }

static LatCell tri_from(const int v[3][2]) {
    int a = v[0][0], b = v[0][1], s = 0, i; LatCell c;
    for (i = 0; i < 3; i++) { if (v[i][0] < a) a = v[i][0]; if (v[i][1] < b) b = v[i][1]; s += v[i][0]; }
    c.a = (short)a; c.b = (short)b; c.k = (short)(s - 3 * a == 2); return c;
}
static void tri_verts(LatCell c, int v[3][2]) {
    if (c.k == 0) { v[0][0] = c.a; v[0][1] = c.b; v[1][0] = c.a + 1; v[1][1] = c.b; v[2][0] = c.a; v[2][1] = c.b + 1; }
    else { v[0][0] = c.a + 1; v[0][1] = c.b; v[1][0] = c.a + 1; v[1][1] = c.b + 1; v[2][0] = c.a; v[2][1] = c.b + 1; }
}
int lat_orient(int lat, int id, int rot, int mirror, LatCell *out) {
    const ShapeDef *s = lat_shape(lat, id); int i, r, j, ma = 999, mb = 999;
    for (i = 0; i < s->n; i++) {
        LatCell c = s->c[i];
        if (lat == LAT_TRI) {
            int v[3][2]; tri_verts(c, v);
            if (mirror) for (j = 0; j < 3; j++) { int t = v[j][0]; v[j][0] = v[j][1]; v[j][1] = t; }
            for (r = 0; r < rot % 6; r++) for (j = 0; j < 3; j++) { int a = v[j][0], b = v[j][1]; v[j][0] = -b; v[j][1] = a + b; }
            c = tri_from((const int (*)[2])v);
        } else {
            if (mirror) c.a = (short)-c.a;
            for (r = 0; r < rot % 4; r++) { short a = c.a; c.a = (short)-c.b; c.b = a; }
        }
        out[i] = c; if (c.a < ma) ma = c.a; if (c.b < mb) mb = c.b;
    }
    for (i = 0; i < s->n; i++) { out[i].a = (short)(out[i].a - ma); out[i].b = (short)(out[i].b - mb); }
    return s->n;
}
void lat_center(int lat, const LatCell *c, int n, float *a, float *b) {
    float sa = 0, sb = 0; int i;
    for (i = 0; i < n; i++) { float o = lat ? .5f : (c[i].k ? 2.f / 3 : 1.f / 3); sa += c[i].a + o; sb += c[i].b + o; }
    *a = sa / n; *b = sb / n;
}
void lat_unit(int lat, int sectors, float a, float b, float *x, float *y) {
    if (lat == LAT_TRI) { *x = a + b * .5f; *y = -b * H; }
    else if (lat == LAT_SQR) { *x = a; *y = -b; }
    else { float t = 2 * PI * a / sectors, r = R0 + b; *x = r * sinf(t); *y = -r * cosf(t); }
}
void lat_axes(int lat, int sectors, float x, float y, float *a, float *b) {
    if (lat == LAT_TRI) { *b = -y / H; *a = x - *b * .5f; }
    else if (lat == LAT_SQR) { *a = x; *b = -y; }
    else { float t = atan2f(x, -y); if (t < 0) t += 2 * PI; *a = t * sectors / (2 * PI); *b = sqrtf(x * x + y * y) - R0; }
}
int lat_poly(int lat, int sectors, LatCell c, float *xy) {
    if (lat == LAT_TRI) { int v[3][2], i; tri_verts(c, v); for (i = 0; i < 3; i++) lat_unit(lat, sectors, (float)v[i][0], (float)v[i][1], xy + 2 * i, xy + 2 * i + 1); return 3; }
    lat_unit(lat, sectors, c.a, c.b, xy, xy + 1); lat_unit(lat, sectors, c.a + 1.f, c.b, xy + 2, xy + 3);
    lat_unit(lat, sectors, c.a + 1.f, c.b + 1.f, xy + 4, xy + 5); lat_unit(lat, sectors, c.a, c.b + 1.f, xy + 6, xy + 7); return 4;
}
/* Boundary of a stone: collect directed cell edges, cancel shared ones, walk the loop. */
int lat_outline(int lat, int sectors, const LatCell *c, int n, float *xy, int maxpts) {
    int e[LAT_MAXCELLS * 4][4], ne = 0, i, j, k, np = 0, cur, start;
    for (i = 0; i < n; i++) {
        int v[4][2], m = lat ? 4 : 3;
        if (lat == LAT_TRI) tri_verts(c[i], v);
        else { v[0][0] = c[i].a; v[0][1] = c[i].b; v[1][0] = c[i].a + 1; v[1][1] = c[i].b; v[2][0] = c[i].a + 1; v[2][1] = c[i].b + 1; v[3][0] = c[i].a; v[3][1] = c[i].b + 1; }
        for (j = 0; j < m; j++) {
            int p[4] = { v[j][0], v[j][1], v[(j + 1) % m][0], v[(j + 1) % m][1] }, hit = 0;
            for (k = 0; k < ne; k++) if (e[k][0] == p[2] && e[k][1] == p[3] && e[k][2] == p[0] && e[k][3] == p[1]) { ne--; memcpy(e[k], e[ne], sizeof e[k]); hit = 1; break; }
            if (!hit) memcpy(e[ne++], p, sizeof p);
        }
    }
    cur = 0; start = 0;
    { int used[LAT_MAXCELLS * 4] = { 0 }, step, sx = e[0][0], sy = e[0][1];
      for (step = 0; step < ne && np < maxpts - 6; step++) {
        int sub = 1, q; used[cur] = 1;
        if (lat == LAT_RND && e[cur][1] == e[cur][3]) sub = 4;
        for (q = 0; q < sub; q++) { float t = (float)q / sub; lat_unit(lat, sectors, e[cur][0] + t * (e[cur][2] - e[cur][0]), (float)e[cur][1] + t * (e[cur][3] - e[cur][1]), xy + 2 * np, xy + 2 * np + 1); np++; }
        if (e[cur][2] == sx && e[cur][3] == sy) break;
        for (k = 0; k < ne; k++) if (!used[k] && e[k][0] == e[cur][2] && e[k][1] == e[cur][3]) break;
        if (k == ne) break; cur = k;
      } }
    (void)start;
    /* merge collinear points so bevels stay clean */
    { int m = 0; float t[LAT_MAXPTS * 2];
      for (i = 0; i < np; i++) { int a = (i + np - 1) % np, b = (i + 1) % np; float ax = xy[2 * i] - xy[2 * a], ay = xy[2 * i + 1] - xy[2 * a + 1], bx = xy[2 * b] - xy[2 * i], by = xy[2 * b + 1] - xy[2 * i + 1];
        if (fabsf(ax * by - ay * bx) > 1e-3f) { t[2 * m] = xy[2 * i]; t[2 * m + 1] = xy[2 * i + 1]; m++; } }
      memcpy(xy, t, sizeof(float) * 2 * m); np = m; }
    return np;
}
void lat_board_init(LatBoard *b, int lat, int sectors) { memset(b, 0, sizeof *b); b->lat = lat; b->sectors = sectors; }
short *lat_at(LatBoard *b, int a, int bb, int k) {
    if (b->lat == LAT_RND) a = wrap(a, b->sectors) - LAT_OFF;
    a += LAT_OFF; bb += LAT_OFF / 2;
    if (a < 0 || bb < 0 || a >= LAT_SPAN || bb >= LAT_SPAN) return 0;
    return &b->g[a][bb][k];
}
void lat_board_add(LatBoard *b, const short *v, int n) {
    int i; for (i = 0; i < n; i++) { short *p = lat_at(b, v[3 * i], v[3 * i + 1], v[3 * i + 2]); if (p && !*p) { *p = 1; b->cells++; b->empty++; } }
}
int lat_fits(LatBoard *b, const LatCell *c, int n, int da, int db) {
    int i; for (i = 0; i < n; i++) { short *p = lat_at(b, c[i].a + da, c[i].b + db, c[i].k); if (!p || *p != 1) return 0; } return 1;
}
void lat_put(LatBoard *b, const LatCell *c, int n, int da, int db, int v) {
    int i; for (i = 0; i < n; i++) { short *p = lat_at(b, c[i].a + da, c[i].b + db, c[i].k); if (!p) continue; if (*p == 1 && v != 1) b->empty--; if (*p > 1 && v == 1) b->empty++; *p = (short)v; }
}
int lat_neighbours(int lat, int sectors, LatCell c, LatCell *o) {
    if (lat == LAT_TRI) { int s = c.k ? 1 : -1; LatCell t = c; t.k = (short)!c.k; o[0] = t; o[1] = t; o[1].a = (short)(o[1].a + s); o[2] = t; o[2].b = (short)(o[2].b + s); return 3; }
    { int i; for (i = 0; i < 4; i++) o[i] = c; } o[0].a++; o[1].a--; o[2].b++; o[3].b--;
    if (lat == LAT_RND) { o[0].a = (short)wrap(o[0].a, sectors); o[1].a = (short)wrap(o[1].a, sectors); } return 4;
}
int lat_snap(LatBoard *b, const LatCell *c, int n, float x, float y, float maxd, int *oa, int *ob) {
    float ca, cb, ma, mb, best = maxd * maxd; int i, j, a0, b0, ok = 0;
    lat_center(b->lat, c, n, &ca, &cb); lat_axes(b->lat, b->sectors, x, y, &ma, &mb);
    a0 = (int)floorf(ma - ca + .5f); b0 = (int)floorf(mb - cb + .5f);
    for (i = -2; i <= 2; i++) for (j = -2; j <= 2; j++) {
        float ux, uy, d; if (!lat_fits(b, c, n, a0 + i, b0 + j)) continue;
        lat_unit(b->lat, b->sectors, ca + a0 + i, cb + b0 + j, &ux, &uy); d = (ux - x) * (ux - x) + (uy - y) * (uy - y);
        if (d < best) { best = d; *oa = a0 + i; *ob = b0 + j; ok = 1; }
    }
    return ok;
}
int lat_empties(LatBoard *b, LatCell *out, int max) {
    int a, bb, k, n = 0, nk = b->lat ? 1 : 2, na = b->lat == LAT_RND ? b->sectors : LAT_SPAN;
    for (a = 0; a < na; a++) for (bb = 0; bb < LAT_SPAN; bb++) for (k = 0; k < nk; k++) if (b->g[a][bb][k] == 1 && n < max) {
        out[n].a = (short)(b->lat == LAT_RND ? a : a - LAT_OFF); out[n].b = (short)(bb - LAT_OFF / 2); out[n].k = (short)k; n++; }
    return n;
}
