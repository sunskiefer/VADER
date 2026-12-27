/* VADER 0.11.1: the data wheel on the lists of presets, files and samples, as MPC works it: a wheel click is the shown value plus or
 * minus 0.01 to 0.02, kept inside 0..1; a tap on a list's field is MPC's Toggle Switch, whichever way it works that out. */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include "params.h"
typedef struct AEffect AEffect;
typedef intptr_t (*cb)(AEffect*,int32_t,int32_t,intptr_t,void*,float);
struct AEffect { int32_t magic; intptr_t (*d)(AEffect*,int32_t,int32_t,intptr_t,void*,float);
 void*p; void (*setP)(AEffect*,int32_t,float); float (*getP)(AEffect*,int32_t);
 int32_t np,npar,ni,no,flags; intptr_t r1,r2; int32_t a,b,c; float io; void*obj,*user; int32_t uid,ver;
 void (*pr)(AEffect*,float**,float**,int32_t); void*pdr; char f[56]; };
extern AEffect* VSTPluginMain(cb);
static double ti[16];
static float shown[8192];   /* what the host shows: the last value it set, was told or read */
static intptr_t host(AEffect*e,int32_t op,int32_t i,intptr_t v,void*p,float o){ if (op == 0 && i >= 0 && i < 8192) shown[i] = o;  if (op == 7) { ti[4] = 120.0; ((int32_t*)&ti[8])[5] = 1 << 10; return (intptr_t)ti; } return 0; }
static int idx(const char *k) { for (int i = 0; i < NPARAMS; i++) if (!strcmp(PARAMS[i].key, k)) return i; return -1; }
static int fails;
#define CHECK(c, ...) do { printf("%s ", (c) ? "ok  " : "FAIL"); printf(__VA_ARGS__); printf("\n"); if (!(c)) fails++; } while (0)
static void run(AEffect *a) { float L[128], R[128], *o[2] = {L, R}; for (int i = 0; i < 40; i++) a->pr(a, 0, o, 128); }
static void send(AEffect *a, int i, float v) { v = v < 0 ? 0 : v > 1 ? 1 : v; shown[i] = v; a->setP(a, i, v); run(a); shown[i] = a->getP(a, i); }
static void wheel(AEffect *a, int i, float d) { send(a, i, shown[i] + d); }
static void tap(AEffect *a, int i, int way) { float v = shown[i]; send(a, i, way == 0 ? (v > .5f ? 0.f : 1.f) : way == 1 ? 1.f - v : (v > 0 ? 0.f : 1.f)); }
/* does the skin show the list: option 3 of 5, by any way of working out an option from a value */
static int opened(float v) { int a = (int)lroundf(v * 4) == 3, b = (int)(v * 5) == 3, c = (int)(v * 4) == 3; return a + b + c; }
static int num(AEffect *a, const char *k) { int i = idx(k); return (int)lroundf(a->getP(a, i) * (PARAMS[i].max - PARAMS[i].min) + PARAMS[i].min); }
int main(void) {
    AEffect *a = VSTPluginMain(host);
    a->d(a, 0, 0, 0, 0, 0); a->d(a, 10, 0, 0, 0, 44100.f); a->d(a, 11, 0, 128, 0, 0); a->d(a, 12, 0, 1, 0, 0);
    for (int i = 0; i < NPARAMS; i++) shown[i] = a->getP(a, i);
    run(a);
    int pre = idx("preset"), po = idx("preset__open"), fo = idx("file__open"), so = idx("smp_a__open"), sh = idx("shape__open");
    /* the preset itself (a Q-Link, automation): one event, one preset */
    for (int k = 0; k < 10; k++) wheel(a, pre, 1 / 128.f);
    CHECK(num(a, "preset") == 10, "ten Q-Link events on PRESET: preset %d", num(a, "preset"));
    for (int k = 0; k < 3; k++) wheel(a, pre, -0.01f);
    CHECK(num(a, "preset") == 7, "three wheel clicks back: preset %d", num(a, "preset"));
    /* the field: closed, the wheel steps the preset and nothing opens */
    CHECK(opened(a->getP(a, po)) == 0, "the list starts closed");
    for (int k = 0; k < 5; k++) wheel(a, po, 0.01f);
    CHECK(num(a, "preset") == 12 && !opened(a->getP(a, po)), "five wheel clicks on the PRESET field: preset %d, still closed", num(a, "preset"));
    for (int way = 0; way < 3; way++) {
        tap(a, po, way);
        CHECK(opened(a->getP(a, po)) == 3, "tap (way %d): open", way);
        int p0 = num(a, "preset"), ok = 1;
        for (int k = 0; k < 30; k++) { wheel(a, po, k % 3 ? 0.01f : 0.0192f); ok &= opened(a->getP(a, po)) == 3; }
        for (int k = 0; k < 4; k++) { wheel(a, po, -0.0128f); ok &= opened(a->getP(a, po)) == 3; }
        CHECK(num(a, "preset") == p0 + 26 && ok, "  open: 30 clicks on, 4 back: preset %d to %d, the list stays open", p0, num(a, "preset"));
        char t[128] = ""; int marked = 0;
        for (int i = 0; i < 10; i++) { char k[24]; snprintf(k, sizeof k, "pre_row_%d", i); a->d(a, 7, idx(k), 0, t, 0); marked += t[0] == '>'; }
        CHECK(marked == 1, "  and the chosen one is in view");
        tap(a, po, way);
        CHECK(!opened(a->getP(a, po)), "  tap again: closed");
    }
    tap(a, po, 0); send(a, idx("pre_pick_2"), 1); CHECK(opened(a->getP(a, po)) == 3, "a row tapped: the list stays, to hear the next");
    tap(a, fo, 0);
    CHECK(opened(a->getP(a, fo)) == 3 && !opened(a->getP(a, po)) && fabsf(shown[po] - .225f) < 1e-3f, "the FILE list opens: the preset list closes, and the host is told");
    tap(a, fo, 0);
    int s0 = num(a, "smp_a"); wheel(a, so, 0.01f); tap(a, so, 0); wheel(a, so, 0.01f); wheel(a, so, -0.01f); CHECK(num(a, "smp_a") >= s0 && opened(a->getP(a, so)) == 3, "the sample lists do the same");
    tap(a, sh, 0); CHECK(a->getP(a, sh) == 1.f && !opened(a->getP(a, so)), "a short list (SHAPE) is as before: 1 when open");
    a->d(a, 1, 0, 0, 0, 0);
    printf(fails ? "wheel_test: %d FAILED\n" : "wheel_test: all ok\n", fails);
    return fails != 0;
}
