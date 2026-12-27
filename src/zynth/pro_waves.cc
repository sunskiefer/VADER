/* VADER 0.11.0 -- PRO WAVES: KORG's "waves" morphing wavetable oscillator with KORG's wavetables A-F, from the logue SDK
 * (third_party/logue-sdk, Copyright (c) 2018, KORG INC., BSD 3-Clause: see its LICENSE). The cycle below is the SDK's
 * waves.cpp with its one global oscillator turned into an argument, so every corner of every voice has its own.
 * V1 WAVE A (tables A-C), V2 WAVE B (tables D-F), V3 MIX (the SDK's SHAPE), V4 SHAPE (its SHIFT SHAPE plus RING MIX). */
#include <math.h>
#include <new>
#include <string.h>
#include "userosc.h"
#include "../../third_party/logue-sdk/waves/waves.hpp"
extern "C" {
#include "eng.h"
}
#include "eng_pro.h"

static_assert(sizeof(Waves) <= sizeof(ProWavesSt), "ProWavesSt is too small for KORG's Waves");

extern "C" float _osc_white(void)
{
    static uint32_t s = 0x9E3779B9u;   /* only the oscillator's 0.05 Hz imperfection: any value will do */
    s ^= s << 13; s ^= s >> 17; s ^= s << 5;
    return (float)(int32_t)s * (1.f / 2147483648.f);
}

extern "C" void prowaves_render(ProWavesSt *st, const EngIn *in, float *out, int n, int fresh)
{
    Waves *w = reinterpret_cast<Waves *>(st);
    if (fresh) { new (w) Waves(); w->state.flags = 0; st->wa = st->wb = 255; }
    Waves::State &s = w->state;
    Waves::Params &p = w->params;
    const int na = k_waves_a_cnt + k_waves_b_cnt + k_waves_c_cnt, nb = k_waves_d_cnt + k_waves_e_cnt + k_waves_f_cnt;
    const int a = eng_step(ENG_PRO_WAVES, 0, in->p[0]) % na, b = eng_step(ENG_PRO_WAVES, 1, in->p[1]) % nb;
    uint16_t fl = 0;
    if (a != st->wa) { st->wa = (uint8_t)a; p.wave0 = (uint8_t)a; fl |= Waves::k_flag_wave0; }
    if (b != st->wb) { st->wb = (uint8_t)b; p.wave1 = (uint8_t)b; fl |= Waves::k_flag_wave1; }
    if (fl) w->updateWaves(fl);
    if (in->trig) s.reset();
    p.shiftshape = in->p[3];
    p.ringmix = in->p[3] * .8f;
    p.submix = .05f + in->p[3] * .25f;
    w->updatePitch(in->freq > 0 ? (in->freq < 20000.f ? in->freq : 20000.f) / 44100.f : 0.f);
    const float mix = clipminmaxf(0.005f, in->p[2], 0.995f);
    float phi0 = s.phi0, phi1 = s.phi1, phisub = s.phisub;
    for (int i = 0; i < n; i++) {
        float sig = (1.f - mix) * osc_wave_scanf(s.wave0, phi0) + mix * osc_wave_scanf(s.wave1, phi1);
        const float sub = osc_wave_scanf(s.subwave, phisub);
        sig = (1.f - p.submix) * sig + p.submix * sub;
        sig = (1.f - p.ringmix) * sig + p.ringmix * (sub * sig);
        sig = clip1m1f(sig);
        sig = w->prelpf.process_fo(sig);
        sig = w->postlpf.process_fo(sig);
        out[i] = osc_softclipf(0.125f, sig) * .8f;
        phi0 += s.w00; phi0 -= (uint32_t)phi0;
        phi1 += s.w01; phi1 -= (uint32_t)phi1;
        phisub += s.w0sub; phisub -= (uint32_t)phisub;
    }
    s.phi0 = phi0; s.phi1 = phi1; s.phisub = phisub;
}
