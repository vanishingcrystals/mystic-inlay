#define STB_VORBIS_NO_STDIO
#define STB_VORBIS_NO_PUSHDATA_API
#include "stb_vorbis.c"
#undef L
#undef C
#undef R
#include "mixer.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
enum { NSTEM = 4, RING = 8192, NVOICE = 40, NSFX = 64, NLINE = 8 };
typedef struct { stb_vorbis *v; short buf[RING][2]; } Stem;
typedef struct { Stem st[NSTEM]; int live; double pos; long filled; long total; float gain, target, step; float lv[NSTEM], tg[NSTEM]; float bpm; } Deck;
typedef struct { short *pcm; int n, ch; } Sample;
typedef struct { const Sample *s; double p, inc; float gl, gr, send; } Voice;
struct Mixer { int rate, cur; Deck d[2]; float tape, tapet, wow, wowt, lp, lpt, z[2], z2[2], ph1, ph2, vm, vs; Sample sf[NSFX]; Voice vo[NVOICE];
    float *line[NLINE]; int ln[NLINE], lp_[NLINE]; float lz[NLINE]; float env, peak; stb_vorbis *say; short sayb[1024][2]; int sayn, sayp; float sayg, sayt, says, duck; };
Mixer *mx_open(int rate) {
    static const int L_[NLINE] = { 1423, 1777, 2137, 2521, 2887, 3271, 3671, 4091 }; int i;
    Mixer *m = calloc(1, sizeof *m); m->rate = rate; m->tape = m->tapet = 1; m->lp = m->lpt = 1; m->vm = m->vs = 1; m->duck = 1;
    for (i = 0; i < NLINE; i++) { m->ln[i] = (int)(L_[i] * (rate / 48000.0)); m->line[i] = calloc(m->ln[i], sizeof(float)); } return m;
}
static void deck_free(Deck *d) { int i; for (i = 0; i < NSTEM; i++) if (d->st[i].v) stb_vorbis_close(d->st[i].v); memset(d, 0, sizeof *d); }
void mx_close(Mixer *m) { int i; if (!m) return; if (m->say) stb_vorbis_close(m->say); deck_free(&m->d[0]); deck_free(&m->d[1]); for (i = 0; i < NSFX; i++) free(m->sf[i].pcm); for (i = 0; i < NLINE; i++) free(m->line[i]); free(m); }
int mx_cue(Mixer *m, const unsigned char *const data[4], const int len[4], float bpm, float fade) {
    Deck *o = &m->d[m->cur], *d; int i, err; if (fade < .02f) fade = .02f;
    o->target = 0; o->step = 1.f / (fade * m->rate); m->cur ^= 1; d = &m->d[m->cur]; deck_free(d);
    for (i = 0; i < NSTEM; i++) if (data[i]) { d->st[i].v = stb_vorbis_open_memory(data[i], len[i], &err, 0); if (d->st[i].v) { long n = (long)stb_vorbis_stream_length_in_samples(d->st[i].v); if (!d->total || n < d->total) d->total = n; } }
    d->live = d->total > 0; d->bpm = bpm; d->target = 1; d->step = 1.f / (fade * m->rate); d->lv[0] = d->tg[0] = 1; return d->live;
}
void mx_levels(Mixer *m, const float lv[4]) { memcpy(m->d[m->cur].tg, lv, sizeof(float) * 4); }
void mx_tape(Mixer *m, float r, float w, float l) { m->tapet = r; m->wowt = w; m->lpt = l; }
void mx_master(Mixer *m, float a, float b) { m->vm = a; m->vs = b; }
double mx_beat(Mixer *m) { Deck *d = &m->d[m->cur]; return d->live ? d->pos / m->rate * d->bpm / 60.0 : 0; }
float mx_peak(Mixer *m) { return m->peak; }
int mx_sfx_load(Mixer *m, int id, const unsigned char *data, int len) {
    int ch, sr; short *o; int n; if (id < 0 || id >= NSFX) return 0; n = stb_vorbis_decode_memory(data, len, &ch, &sr, &o); if (n <= 0) return 0;
    m->sf[id].pcm = o; m->sf[id].n = n; m->sf[id].ch = ch; return 1;
}
void mx_sfx(Mixer *m, int id, float g, float pan, float st, float send) {
    int i, b = 0; double far = -1; if (id < 0 || id >= NSFX || !m->sf[id].pcm) return;
    for (i = 0; i < NVOICE; i++) { if (!m->vo[i].s) { b = i; break; } if (m->vo[i].p > far) { far = m->vo[i].p; b = i; } }
    if (pan < -1) pan = -1; if (pan > 1) pan = 1;
    m->vo[b].s = &m->sf[id]; m->vo[b].p = 0; m->vo[b].inc = pow(2, st / 12) * 48000.0 / m->rate; m->vo[b].gl = g * sqrtf(.5f * (1 - pan)); m->vo[b].gr = g * sqrtf(.5f * (1 + pan)); m->vo[b].send = send;
}
float mx_say(Mixer *m, const unsigned char *data, int len, float g, float send) {
    int err; if (m->say) stb_vorbis_close(m->say); m->sayn = m->sayp = 0; m->say = data ? stb_vorbis_open_memory(data, len, &err, 0) : 0; if (!m->say) return 0;
    m->sayg = m->sayt = g; m->says = send; return stb_vorbis_stream_length_in_samples(m->say) / 48000.f;
}
void mx_hush(Mixer *m) { m->sayt = 0; }
int mx_speaking(Mixer *m) { return m->say != 0; }
static void deck_fill(Deck *d, long upto) { /* decode ahead, looping sample-exactly */
    while (d->filled < upto) {
        int i, at = (int)(d->filled % RING), n = RING - at; long inloop = d->filled % d->total; if (n > 1024) n = 1024; if (inloop + n > d->total) n = (int)(d->total - inloop);
        for (i = 0; i < NSTEM; i++) if (d->st[i].v) {
            int got = 0; if (inloop == 0 && d->filled > 0) stb_vorbis_seek_start(d->st[i].v);
            while (got < n) { int g = stb_vorbis_get_samples_short_interleaved(d->st[i].v, 2, &d->st[i].buf[at + got][0], (n - got) * 2); if (g <= 0) { memset(&d->st[i].buf[at + got], 0, sizeof(short) * 2 * (n - got)); break; } got += g; } }
        d->filled += n;
    }
}
void mx_render(Mixer *m, float *out, int frames) {
    int f, i, k; const float s16 = 1 / 32768.f; float ks = 1 - expf(-1.f / (.12f * m->rate)), kf = 1 - expf(-1.f / (.35f * m->rate));
    for (f = 0; f < frames; f++) {
        float L = 0, R = 0, sl = 0, sr = 0, rate, c;
        m->tape += (m->tapet - m->tape) * kf; m->wow += (m->wowt - m->wow) * kf; m->lp += (m->lpt - m->lp) * kf;
        m->ph1 += 6.2831853f * .47f / m->rate; if (m->ph1 > 6.2831853f) m->ph1 -= 6.2831853f; m->ph2 += 6.2831853f * .131f / m->rate; if (m->ph2 > 6.2831853f) m->ph2 -= 6.2831853f;
        rate = m->tape * (1 + m->wow * .012f * (sinf(m->ph1) + .6f * sinf(m->ph2)));
        for (k = 0; k < 2; k++) { Deck *d = &m->d[k]; long p; float fr, a = 0, b = 0; if (!d->live) continue;
            if (d->gain < d->target) { d->gain += d->step; if (d->gain > d->target) d->gain = d->target; } else if (d->gain > d->target) { d->gain -= d->step; if (d->gain <= 0) { d->gain = 0; d->live = 0; continue; } }
            p = (long)d->pos; fr = (float)(d->pos - p); if (p + 2 >= d->filled) deck_fill(d, p + 1024);
            for (i = 0; i < NSTEM; i++) { const short *x, *y; d->lv[i] += (d->tg[i] - d->lv[i]) * kf; if (!d->st[i].v || d->lv[i] < 1e-4f) continue;
                x = d->st[i].buf[p % RING]; y = d->st[i].buf[(p + 1) % RING]; a += d->lv[i] * (x[0] + fr * (y[0] - x[0])); b += d->lv[i] * (x[1] + fr * (y[1] - x[1])); }
            L += a * s16 * d->gain; R += b * s16 * d->gain; d->pos += rate; }
        c = m->lp * m->lp; c = c > .995f ? 1 : .012f + .6f * c; m->z[0] += c * (L - m->z[0]); m->z[1] += c * (R - m->z[1]); m->z2[0] += c * (m->z[0] - m->z2[0]); m->z2[1] += c * (m->z[1] - m->z2[1]);
        m->duck += ((m->say && m->sayt > 0 ? .50f : 1.f) - m->duck) * (m->say ? kf : kf * .3f); L = m->z2[0] * m->vm * m->duck; R = m->z2[1] * m->vm * m->duck;
        if (m->say) { if (m->sayp >= m->sayn) { m->sayp = 0; m->sayn = stb_vorbis_get_samples_short_interleaved(m->say, 2, &m->sayb[0][0], 2048); }
            if (m->sayn <= 0 || (m->sayt <= 0 && m->sayg < 1e-3f)) { stb_vorbis_close(m->say); m->say = 0; }
            else { const short *x = m->sayb[m->sayp++]; float a = x[0] * s16 * m->sayg, b = x[1] * s16 * m->sayg; m->sayg += (m->sayt - m->sayg) * ks; sl += a; sr += b; m->lz[0] += a * m->says; m->lz[1] += b * m->says; } }
        for (i = 0; i < NVOICE; i++) if (m->vo[i].s) { Voice *v = &m->vo[i]; int p = (int)v->p; float fr = (float)(v->p - p), x; const Sample *s = v->s; if (p + 1 >= s->n) { v->s = 0; continue; }
            if (s->ch == 1) { x = (s->pcm[p] + fr * (s->pcm[p + 1] - s->pcm[p])) * s16; sl += x * v->gl; sr += x * v->gr; m->lz[0] += x * v->send * .5f; m->lz[1] += x * v->send * .5f; }
            else { x = s->pcm[2 * p] * s16; sl += x * v->gl * 1.4f; sr += s->pcm[2 * p + 1] * s16 * v->gr * 1.4f; m->lz[0] += x * v->send * .5f; m->lz[1] += x * v->send * .5f; }
            v->p += v->inc; }
        { /* small feedback-delay hall for the SFX: Householder matrix, flush-safe */
            float t[NLINE], sum = 0; for (i = 0; i < NLINE; i++) { t[i] = m->line[i][m->lp_[i]]; sum += t[i]; } sum *= 2.f / NLINE;
            for (i = 0; i < NLINE; i++) { float in = (i < 2 ? m->lz[i] : 0), w = (t[i] - sum) * .80f; if (i < 2) m->lz[i] = 0; else { m->lz[i] += .45f * (w - m->lz[i]); w = m->lz[i]; } m->line[i][m->lp_[i]] = in + w + 1e-20f; if (++m->lp_[i] >= m->ln[i]) m->lp_[i] = 0; }
            sl += (t[0] + t[2] - t[4] + t[6]) * .5f; sr += (t[1] + t[3] - t[5] + t[7]) * .5f; }
        L += sl * m->vs; R += sr * m->vs; ks = ks; 
        { float a = fabsf(L) > fabsf(R) ? fabsf(L) : fabsf(R), g; m->env = a > m->env ? a : m->env * .9997f; g = m->env > .92f ? .92f / m->env : 1; L *= g; R *= g; m->peak = m->env * g; }
        out[2 * f] = L; out[2 * f + 1] = R;
    }
}
