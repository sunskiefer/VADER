/* The effects after the voices, in this order: drive (amount, colour), chorus (speed, depth, colour), a stereo
 * ping-pong delay (time, feedback; synced or free), a reverb (size, colour), then the master volume and a soft
 * limiter so nothing clips on MPC's mixer. Stereo float, 44.1 kHz. */
#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "vader.h"

#define CH_MAX 2048          /* chorus line: 46 ms */
#define DLY_MAX 88200        /* delay line: 2 s */
#define NREV 8

static const int REV_LEN[NREV] = {1597, 1801, 2053, 2287, 2579, 2861, 3109, 3389};   /* x size (0.35 .. 1.4) */
#define REV_MAXLEN 4800
static const int AP_LEN[4] = {142, 107, 379, 277};

struct fx_s {
    float drv_lp[2];
    float ch[2][CH_MAX];
    int ch_w;
    float ch_ph, ch_lp[2], ch_hp[2];
    float dly[2][DLY_MAX];
    int dly_w;
    float dly_time_s;          /* the delay time, slewed (a change bends instead of clicking) */
    float dly_lp[2];
    float dly_old, dly_xfade, dly_hold_len, dly_wow, dly_fbsm, dly_lpz[2], dly_hpz[2];
    int dly_rev_pos;
    float rev[NREV][REV_MAXLEN];
    int rev_w[NREV];
    float rev_lp[NREV];
    float ap[4][400];
    int ap_w[4];
    float rev_mod;
    int hold_need;             /* 0.11.1: 1 after fx_clear: HOLD first records one TIME of what is played, then loops it */
    long hold_got;
    int dly_n;                 /* 0.11.2: how much of the delay's line is this sound's; further back is silence */
};

fx_t *fx_new(void) { return calloc(1, sizeof(fx_t)); }
void fx_free(fx_t *f) { free(f); }
/* 0.11.2: the delay's line (700 KB) is not wiped but counted as empty from here back: wiping it took too long inside a block of sound */
void fx_clear(fx_t *f) {
    size_t a = offsetof(fx_t, dly), b = offsetof(fx_t, dly_w);
    memset(f, 0, a);
    memset((char *)f + b, 0, sizeof *f - b);
    f->hold_need = 1;
}

static inline float soft(float x) {   /* a cheap tanh */
    if (x > 3) return 1;
    if (x < -3) return -1;
    float x2 = x * x;
    return x * (27 + x2) / (27 + 9 * x2);
}

static inline float read_frac(const float *buf, int len, int w, float d) {
    float r = (float)w - d;
    while (r < 0) r += (float)len;
    int i = (int)r;
    float fr = r - (float)i;
    int j = i + 1 >= len ? 0 : i + 1;
    return buf[i] + (buf[j] - buf[i]) * fr;
}

static inline float read_dly(const fx_t *f, const float *buf, float d) { return d > (float)f->dly_n ? 0 : read_frac(buf, DLY_MAX, f->dly_w, d); }

void fx_process(fx_t *f, const fx_params_t *p, float *L, float *R, int n) {
    /* ---- drive: a tilt (colour) into a soft clipper, level kept */
    if (p->drive > 0.001f) {
        float g = 1 + p->drive * p->drive * 24, mk = 1.0f / soft(g * 0.5f) * 0.5f;
        float tilt = (p->drive_col - 0.5f) * 2;   /* -1 dark .. +1 bright */
        for (int i = 0; i < n; i++) {
            float *s[2] = {&L[i], &R[i]};
            for (int c = 0; c < 2; c++) {
                float x = *s[c];
                f->drv_lp[c] += 0.08f * (x - f->drv_lp[c]);
                float lo = f->drv_lp[c], hi = x - lo;
                x = lo * (1 - 0.6f * tilt) + hi * (1 + 0.9f * tilt);
                *s[c] = soft(x * g) * mk;
            }
        }
    }
    /* ---- chorus: two lines, quadrature LFOs */
    if (p->ch_mix > 0.001f) {
        float rate = p->ch_rate_hz * INV_SR, depth = 0.5f + p->ch_depth * 7.5f, base = 9.0f;
        float lpc = 0.05f + 0.9f * p->ch_col, fb = p->ch_col > 0.5f ? (p->ch_col - 0.5f) * 0.6f : 0;
        for (int i = 0; i < n; i++) {
            f->ch_ph += rate;
            if (f->ch_ph >= 1) f->ch_ph -= 1;
            float m0 = sinf(TWO_PI * f->ch_ph), m1 = cosf(TWO_PI * f->ch_ph);
            float d0 = (base + depth * (1 + m0)) * SR * 0.001f, d1 = (base + depth * (1 + m1)) * SR * 0.001f;
            float wl = read_frac(f->ch[0], CH_MAX, f->ch_w, d0), wr = read_frac(f->ch[1], CH_MAX, f->ch_w, d1);
            f->ch_lp[0] += lpc * (wl - f->ch_lp[0]);
            f->ch_lp[1] += lpc * (wr - f->ch_lp[1]);
            f->ch[0][f->ch_w] = L[i] + f->ch_lp[1] * fb;
            f->ch[1][f->ch_w] = R[i] + f->ch_lp[0] * fb;
            if (++f->ch_w >= CH_MAX) f->ch_w = 0;
            L[i] += p->ch_mix * f->ch_lp[0];
            R[i] += p->ch_mix * f->ch_lp[1];
        }
    }
    /* ---- delay (0.8: the delay of LXRXXL ZYNTH, from its manual: TAPE or DIGITAL, HOLD, ADD, REVERSE) */
    {
        const int tape = p->dly_tape, add = p->dly_add, rev = p->dly_rev;
        float target = p->dly_sec * SR;
        if (target < 32) target = 32;
        if (target > DLY_MAX - 4) target = DLY_MAX - 4;
        if (f->dly_time_s <= 0) f->dly_time_s = target;
        const float fbT = p->dly_fb * 1.08f;
        const float lpA = 1.f - expf(-6.2831853f * (tape ? 4500.f : 15000.f) / SR);
        const float hpA = 1.f - expf(-6.2831853f * 40.f / SR);
        if (!tape && fabsf(target - f->dly_time_s) > 1.f && f->dly_xfade >= 1.f) {   /* DIGITAL: a new time crossfades */
            f->dly_old = f->dly_time_s;
            f->dly_time_s = target;
            f->dly_xfade = 0.f;
        }
        if (!p->dly_hold) f->hold_need = 0;
        int hold = p->dly_hold && !f->hold_need;
        if (!hold) f->dly_hold_len = tape ? f->dly_time_s : target;
        for (int i = 0; i < n; i++) {
            float d, wet[2];
            if (f->hold_need) {   /* from the first sound on, one TIME of it: then the loop closes */
                if (f->hold_got || fabsf(L[i]) + fabsf(R[i]) > 1e-4f) f->hold_got++;
                if (f->hold_got > (long)f->dly_hold_len) { f->hold_need = 0; f->hold_got = 0; hold = 1; }
            }
            f->dly_fbsm += 0.001f * (fbT - f->dly_fbsm);
            if (tape) {
                f->dly_time_s += 0.00012f * (target - f->dly_time_s);   /* the tape's slew: a change bends the pitch */
                f->dly_wow += 0.55f / SR;
                if (f->dly_wow >= 1.f) f->dly_wow -= 1.f;
                d = f->dly_time_s + 6.f * sinf(6.2831853f * f->dly_wow);
            } else d = f->dly_time_s;
            if (hold) d = f->dly_hold_len;
            if (d < 2.f) d = 2.f;
            if (d > DLY_MAX - 4) d = DLY_MAX - 4;
            for (int c = 0; c < 2; c++) {
                const float *bf = f->dly[c];
                float y;
                if (rev) {   /* backwards: two heads half a window apart, crossfaded */
                    float win = d > DLY_MAX / 2 - 4 ? DLY_MAX / 2 - 4 : d;
                    float j0 = (float)(f->dly_rev_pos % (int)win), j1 = fmodf(j0 + win * 0.5f, win);
                    float w0 = 1.f - fabsf(2.f * j0 / win - 1.f), w1 = 1.f - fabsf(2.f * j1 / win - 1.f);
                    y = read_dly(f, bf, 2.f * j0 + 1.f) * w0 + read_dly(f, bf, 2.f * j1 + 1.f) * w1;
                } else if (!tape && f->dly_xfade < 1.f && !hold) {
                    y = read_dly(f, bf, f->dly_old) * (1.f - f->dly_xfade) + read_dly(f, bf, d) * f->dly_xfade;
                } else y = read_dly(f, bf, d);
                wet[c] = y;
            }
            if (rev) f->dly_rev_pos++;
            if (!tape && f->dly_xfade < 1.f) f->dly_xfade += 1.f / 2048.f;
            for (int c = 0; c < 2; c++) {
                float *bf = f->dly[c];
                const float sin_ = c ? R[i] : L[i];
                float wr;
                if (hold) {   /* the buffer loops TIME long; ADD layers the input on it */
                    float loop = read_dly(f, bf, f->dly_hold_len);
                    wr = loop + (add ? soft(sin_) * 0.7f : 0.f);
                    wr = soft(wr * 0.98f);
                } else {
                    float fb = wet[c] * f->dly_fbsm;
                    f->dly_lpz[c] += lpA * (fb - f->dly_lpz[c]);
                    fb = f->dly_lpz[c];
                    f->dly_hpz[c] += hpA * (fb - f->dly_hpz[c]);
                    fb -= f->dly_hpz[c];
                    wr = soft(sin_ + (tape ? soft(fb * 1.2f) * 0.85f : fb));
                }
                bf[f->dly_w] = wr;
                if (c) R[i] += p->dly_mix * wet[c]; else L[i] += p->dly_mix * wet[c];
            }
            if (++f->dly_w >= DLY_MAX) f->dly_w = 0;
            if (f->dly_n < DLY_MAX) f->dly_n++;
        }
    }
    /* ---- reverb: two allpasses into an 8-line feedback network (Hadamard) */
    if (p->rev_mix > 0.001f) {
        float size = 0.35f + 1.05f * p->rev_size;
        float rt = 0.5f + 7.5f * p->rev_size * p->rev_size;           /* seconds */
        float damp = 0.12f + 0.8f * p->rev_col;
        float len[NREV], g[NREV];
        for (int k = 0; k < NREV; k++) {
            len[k] = REV_LEN[k] * size;
            if (len[k] > REV_MAXLEN - 8) len[k] = REV_MAXLEN - 8;
            g[k] = powf(10.0f, -3.0f * len[k] / (rt * SR));
        }
        /* the lines' slow wobble, worked out once a block */
        f->rev_mod += 0.00002f * n;
        if (f->rev_mod > 1) f->rev_mod -= 1;
        float dl[NREV];
        for (int k = 0; k < NREV; k++) dl[k] = len[k] + (k & 1 ? 3.0f : -3.0f) * sinf(TWO_PI * (f->rev_mod + k * 0.125f));
        for (int i = 0; i < n; i++) {
            float x = (L[i] + R[i]) * 0.3f;
            for (int a = 0; a < 2; a++) {
                float *b = f->ap[a];
                int w = f->ap_w[a], l = AP_LEN[a];
                int r = w - l;
                if (r < 0) r += 400;
                float d = b[r], y = d - 0.6f * x;
                b[w] = x + 0.6f * y;
                f->ap_w[a] = (w + 1) % 400;
                x = y;
            }
            float o[NREV];
            for (int k = 0; k < NREV; k++) {
                float v = read_frac(f->rev[k], REV_MAXLEN, f->rev_w[k], dl[k]);
                f->rev_lp[k] += damp * (v - f->rev_lp[k]);
                o[k] = f->rev_lp[k] * g[k];
            }
            /* Hadamard 8 */
            float h[NREV];
            for (int k = 0; k < NREV; k++) h[k] = o[k];
            for (int s = 1; s < NREV; s <<= 1)
                for (int k = 0; k < NREV; k += 2 * s)
                    for (int j = k; j < k + s; j++) {
                        float a = h[j], b = h[j + s];
                        h[j] = a + b;
                        h[j + s] = a - b;
                    }
            for (int k = 0; k < NREV; k++) {
                f->rev[k][f->rev_w[k]] = h[k] * 0.35355339f + x;
                if (++f->rev_w[k] >= REV_MAXLEN) f->rev_w[k] = 0;
            }
            float wl = o[0] + o[2] + o[4] + o[6], wr = o[1] + o[3] + o[5] + o[7];
            L[i] += p->rev_mix * wl * 0.5f;
            R[i] += p->rev_mix * wr * 0.5f;
        }
    }
    /* ---- master volume and a soft limit */
    float v = p->volume * p->volume * 1.6f;
    for (int i = 0; i < n; i++) {
        L[i] = soft(L[i] * v);
        R[i] = soft(R[i] * v);
    }
}
