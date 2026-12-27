/* VADER 0.11.0 -- the PRO voices: PrLogueXXL's oscillators as corner voices (PRO VCO, PRO NOISE, PRO VPM; PRO WAVES is
 * in pro_waves.cc). From PrLogueXXL's src/voice.c (L'Cronx, moved here by its author under VADER's licence): the raw
 * tone only -- VADER's own envelope, filter and effects follow, as for every other voice. */
#include <math.h>
#include <string.h>
#include "eng.h"
#include "eng_pro.h"

#define SR_ 44100.f
static inline float clampp(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static inline float wrap1(float x) { return x - floorf(x); }
static inline float satp(float x)
{
    if (x > 3.f) return 1.f;
    if (x < -3.f) return -1.f;
    return x * (27.f + x * x) / (27.f + 9.f * x * x);
}
/* sin(2 pi x) for any x, without libm */
static inline float sinph(float x)
{
    float y, y2;
    x -= (float)(int)(x + (x >= 0.f ? 0.5f : -0.5f));
    if (x > 0.25f) x = 0.5f - x;
    else if (x < -0.25f) x = -0.5f - x;
    y = x * 6.28318531f;
    y2 = y * y;
    return y * (1.f + y2 * (-0.166666667f + y2 * (0.00833333333f + y2 * (-0.000198412698f + y2 * 2.75573192e-6f))));
}
static inline uint32_t rnd32(uint32_t *s) { uint32_t x = *s; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return *s = x ? x : 0x9E3779B9u; }
static inline float rndf(uint32_t *s) { return (float)(int32_t)rnd32(s) * (1.f / 2147483648.f); }

static inline float blep(float t, float dt)
{
    if (t < dt) { t /= dt; return t + t - t * t - 1.f; }
    if (t > 1.f - dt) { t = (t - 1.f) / dt; return t * t + t + t + 1.f; }
    return 0.f;
}
static inline float saw_bl(float ph, float dt) { return 2.f * ph - 1.f - blep(ph, dt); }
static inline float sqr_bl(float ph, float dt, float pw)
{
    float y = ph < pw ? 1.f : -1.f;
    y += blep(ph, dt);
    y -= blep(wrap1(ph + 1.f - pw), dt);
    return y;
}
static inline float tri_bl(float ph, float dt, float *z)
{
    const float sq = sqr_bl(ph, dt, 0.5f);
    *z = *z * 0.9995f + sq * 4.f * dt;
    return *z;
}
static inline float fold(float x)
{
    x = (x + 1.f) * 0.25f;
    x = x - floorf(x);
    return x < 0.5f ? 4.f * x - 1.f : 3.f - 4.f * x;
}
/* SQR: SHAPE = width; TRI: a folder; SAW: cuts the even harmonics toward a square */
static float vco(int wave, float ph, float dt, float shape, float *tz)
{
    switch (wave) {
    case 0: return sqr_bl(ph, dt, 0.5f - 0.46f * shape);
    case 1: { const float t = tri_bl(ph, dt, tz); return shape > 0.001f ? fold(t * (1.f + 2.6f * shape)) : t; }
    default: return saw_bl(ph, dt) - shape * saw_bl(wrap1(ph + 0.5f), dt);
    }
}

/* PRO VCO: VCO 1 and VCO 2 with the same wave. V1 WAVE, V2 SHAPE, V3 VCO 2 PITCH (-12..+12 semitones, middle = a few
 * cents apart), V4 CROSS MOD (VCO 1 moves VCO 2's frequency) */
void provco_render(ProVcoSt *s, const EngIn *in, float *out, int n, int fresh)
{
    const int wave = eng_step(ENG_PRO_VCO, 0, in->p[0]);
    const float shape = clampp(in->p[1], 0, 1);
    const int semi = eng_step(ENG_PRO_VCO, 2, in->p[2]) - 12;
    const float xm = in->p[3] * in->p[3] * 6.f;
    float dt1, dt2;
    int i;
    if (fresh) { s->rnd = 0x1234567u ^ (uint32_t)(uintptr_t)s; s->ph1 = .5f + .5f * rndf(&s->rnd); s->ph2 = .5f + .5f * rndf(&s->rnd); s->drift = rndf(&s->rnd) * 2.f; }
    if ((rnd32(&s->rnd) & 63u) == 0) s->driftT = rndf(&s->rnd) * 3.f;   /* the slow analog wander of a few cents */
    s->drift += (s->driftT - s->drift) * .005f;
    dt1 = clampp(in->freq / SR_ * (1.f + s->drift * .000577f), 0, .45f);
    dt2 = clampp(in->freq / SR_ * powf(2.f, ((float)semi + .04f) / 12.f) * (1.f - s->drift * .000577f), 0, .45f);
    for (i = 0; i < n; i++) {
        float o1, o2;
        s->ph1 += dt1; if (s->ph1 >= 1.f) s->ph1 -= 1.f;
        o1 = vco(wave, s->ph1, dt1, shape, &s->tri1);
        s->ph2 += dt2 * (1.f + xm * o1);
        s->ph2 -= floorf(s->ph2);
        o2 = vco(wave, s->ph2, dt2, shape, &s->tri2);
        out[i] = (o1 + o2) * .42f;
    }
}

/* PRO NOISE: the MULTI ENGINE's noise. V1 TYPE (HIGH, LOW, PEAK, DECIM), V2 COLOUR (the corner, or DECIM's rate), V3 WIDTH
 * (PEAK's band, HIGH and LOW's edge), V4 KEY TRACK */
void pronoise_render(ProNoiseSt *s, const EngIn *in, float *out, int n, int fresh)
{
    const int type = eng_step(ENG_PRO_NOISE, 0, in->p[0]);
    const float c = clampp(in->p[1], 0, 1), w = clampp(in->p[2], 0, 1), kt = clampp(in->p[3], 0, 1);
    const float key = powf(2.f, (in->note - 60.f) / 12.f * kt);
    float hz, q, g, k, a1, a2, a3, inc, lg;
    int i;
    if (fresh) s->rnd = 0x7f4a7c15u ^ (uint32_t)(uintptr_t)s;
    if (type == 3) {   /* DECIM: 240 Hz .. 48 kHz */
        inc = 240.f * powf(200.f, c) * key / SR_;
        for (i = 0; i < n; i++) {
            const float x = rndf(&s->rnd);
            s->ph += inc;
            if (s->ph >= 1.f) { s->ph -= floorf(s->ph); s->hold = x; }
            out[i] = s->hold * .6f;
        }
        return;
    }
    hz = clampp((type == 2 ? 60.f * powf(130.f, c) : type ? 30.f * powf(500.f, c) : 10.f * powf(800.f, c)) * key, 10.f, SR_ * .48f);
    q = type == 2 ? 30.f * powf(.5f / 30.f, w) : .707f + 6.f * (1.f - w) * (1.f - w);
    g = tanf(3.14159265f * hz / SR_); k = 1.f / q;
    a1 = 1.f / (1.f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    lg = clampp(sqrtf(2000.f / hz), 1.f, 6.f);   /* LOW: a dark noise keeps its loudness */
    for (i = 0; i < n; i++) {
        const float x = rndf(&s->rnd), v3 = x - s->ic2, v1 = a1 * s->ic1 + a2 * v3, v2 = s->ic2 + a2 * s->ic1 + a3 * v3;
        s->ic1 = 2.f * v1 - s->ic1; s->ic2 = 2.f * v2 - s->ic2;
        if (fabsf(s->ic1) < 1e-20f) s->ic1 = 0;
        if (fabsf(s->ic2) < 1e-20f) s->ic2 = 0;
        out[i] = type == 0 ? (x - k * v1 - v2) * (.6f + hz * 1e-4f) : type == 1 ? v2 * .8f * lg : satp(v1 * k * sqrtf(q) * 1.6f) * .8f;
    }
}

/* PRO VPM: the MULTI ENGINE's variable phase modulation, its 16 types. V1 TYPE, V2 DEPTH, V3 RATIO, V4 FEEDBACK */
typedef struct { int carrier, ratioSet; float fb, noise, envInt, att, dec, drive; int evolve; } vpmdef_t;
static const vpmdef_t VPM[16] = {
    {0, 0, 0.0f, 0.0f, 0.0f, 0.002f, 0.6f, 0.f, 0},   /* SIN1 */
    {0, 0, 0.7f, 0.0f, 0.0f, 0.002f, 0.6f, 0.f, 0},   /* SIN2 */
    {0, 2, 0.0f, 0.0f, 0.0f, 0.002f, 0.6f, 0.f, 0},   /* SIN3 */
    {0, 3, 0.0f, 0.0f, 0.0f, 0.002f, 0.6f, 0.f, 0},   /* SIN4 */
    {1, 0, 0.0f, 0.0f, 0.0f, 0.002f, 0.6f, 0.f, 0},   /* SAW1 */
    {3, 0, 0.0f, 0.0f, 0.0f, 0.002f, 0.6f, 0.f, 0},   /* SAW2 */
    {2, 0, 0.0f, 0.0f, 0.0f, 0.002f, 0.6f, 0.f, 0},   /* SQU1 */
    {4, 1, 0.0f, 0.0f, 0.0f, 0.002f, 0.6f, 0.f, 0},   /* SQU2 */
    {5, 4, 0.8f, 0.0f, 0.0f, 0.002f, 0.6f, 2.5f, 0},  /* FAT1 */
    {5, 5, 0.8f, 0.0f, 0.0f, 0.002f, 0.6f, 2.5f, 0},  /* FAT2 */
    {0, 0, 0.0f, 0.7f, 0.0f, 0.002f, 0.6f, 0.f, 0},   /* AIR1 */
    {0, 0, 0.0f, 0.35f, 0.0f, 0.002f, 0.6f, 0.f, 0},  /* AIR2 */
    {0, 0, 0.0f, 0.0f, 0.8f, 0.001f, 0.35f, 0.f, 0},  /* DECAY1 */
    {0, 6, 0.2f, 0.0f, 1.0f, 0.001f, 0.12f, 0.f, 0},  /* DECAY2 */
    {0, 0, 0.4f, 0.1f, 0.5f, 0.4f, 2.5f, 0.f, 1},     /* CREEP */
    {3, 0, 0.9f, 0.05f, 0.6f, 0.25f, 1.6f, 0.5f, 2},  /* THROAT */
};
static float vpm_ratio(int set, float s)
{
    static const float FULL[17] = {0.25f, 0.5f, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};
    static const float SUB[8] = {0.25f, 0.5f, 0.75f, 1, 1.5f, 2, 3, 4};
    static const float SUBOFF[8] = {0.75f, 1.25f, 1.75f, 2.25f, 2.75f, 3.25f, 3.75f, 4.25f};
    s = clampp(s, 0, 1);
    switch (set) {
    case 1: return 2.f + (float)(int)(s * 13.f + 0.5f);
    case 2: return FULL[(int)(s * 16.f + 0.5f)] + 3.f;
    case 3: return FULL[(int)(s * 16.f + 0.5f)] + 4.f;
    case 4: return SUB[(int)(s * 7.f + 0.5f)];
    case 5: return SUBOFF[(int)(s * 7.f + 0.5f)];
    case 6: return 9.f + (float)(int)(s * 6.f + 0.5f);
    default: return FULL[(int)(s * 16.f + 0.5f)];
    }
}
void provpm_render(ProVpmSt *s, const EngIn *in, float *out, int n, int fresh)
{
    const vpmdef_t *d = &VPM[eng_step(ENG_PRO_VPM, 0, in->p[0]) & 15];
    const float dt = clampp(in->freq / SR_, 0, .45f), dtc = (float)n / SR_;
    float ratio = vpm_ratio(d->ratioSet, in->p[2]), fb = clampp(d->fb + in->p[3], 0, 1.6f), idx, inc;
    int i;
    if (fresh) { s->rnd = 0x2545F491u ^ (uint32_t)(uintptr_t)s; s->slow = .5f + .5f * rndf(&s->rnd); }
    if (in->trig || fresh) { s->env = 0; s->att = 0; }
    /* the types' own envelope: attack to 1, then decay to 0 */
    if (s->att < 1.f) { s->att += dtc / d->att; s->env = s->att > 1.f ? 1.f : s->att; }
    else s->env *= 1.f - clampp(dtc / d->dec, 0, 1);
    s->slow = wrap1(s->slow + dtc * .23f);
    idx = (1.f + 14.f * clampp(in->p[1], 0, 1)) * .33f;
    if (d->envInt > 0) idx *= (1.f - d->envInt) + d->envInt * s->env;
    if (d->evolve == 1) ratio *= 1.f + .02f * sinph(s->slow);
    if (d->evolve == 2) idx *= .8f + .4f * (.5f + .5f * sinph(s->slow + s->env));
    inc = dt * ratio;
    for (i = 0; i < n; i++) {
        float mod, pm, car;
        s->phm = wrap1(s->phm + inc);
        mod = sinph(s->phm + fb * s->fbz * .159f);
        s->fbz = mod;
        if (d->noise > 0) mod += d->noise * rndf(&s->rnd) * 1.5f;
        s->phc += dt; if (s->phc >= 1.f) s->phc -= 1.f;
        pm = wrap1(s->phc + idx * mod * .159f);
        switch (d->carrier) {
        case 1: car = saw_bl(pm, dt); break;
        case 2: car = sqr_bl(pm, dt, .5f); break;
        case 3: car = sinph(pm + .25f * sinph(pm)); car = sinph(pm + .30f * car); break;
        case 4: car = (sinph(pm) + .33f * sinph(3.f * pm) + .2f * sinph(5.f * pm)) * .85f; break;
        default: car = sinph(pm); break;
        }
        if (d->drive > 0) car = satp(car * d->drive) / satp(d->drive);
        out[i] = car * .75f;
    }
}
