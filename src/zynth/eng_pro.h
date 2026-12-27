/* VADER 0.11.0 -- the PRO voices (PrLogueXXL's oscillators): eng_pro.c and pro_waves.cc */
#pragma once
#include "eng.h"
#ifdef __cplusplus
extern "C" {
#endif
void provco_render(ProVcoSt *s, const EngIn *in, float *out, int n, int fresh);
void pronoise_render(ProNoiseSt *s, const EngIn *in, float *out, int n, int fresh);
void provpm_render(ProVpmSt *s, const EngIn *in, float *out, int n, int fresh);
void prowaves_render(ProWavesSt *s, const EngIn *in, float *out, int n, int fresh);
#ifdef __cplusplus
}
#endif
