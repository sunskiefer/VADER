/* VADER 0.11.0: the factory presets and the PRO voices, on the engine directly.
 *  - every preset has a name, sounds, and stays under full level
 *  - a SunsKiefer preset gives exactly the values of the file it was saved in
 *  - the four PRO voices sound on every setting of their stepped controls, in tune, with no NaN; their values read as names */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "engine.h"
#include "vader_params.h"

static const mpc_engine_t *E;
static int fails;
#define CHECK(c, ...) do { int ok_ = (c); if (!ok_) fails++; if (!ok_ || VERB) { printf("%s ", ok_ ? "ok  " : "FAIL"); printf(__VA_ARGS__); printf("\n"); } } while (0)
static int VERB;
static void set(void *s, const char *k, double v) { char b[32]; snprintf(b, sizeof b, "%.6g", v); E->set_param(s, k, b); }
static double get(void *s, const char *k) { char b[64] = ""; E->get_param(s, k, b, sizeof b); return atof(b); }
static void note(void *s, int on, int n) { uint8_t m[3] = {on ? 0x90 : 0x80, (uint8_t)n, 100}; E->midi(s, m, 3); }
static float buf[44100 * 2];
static int nb;
static double run(void *s, int blocks, double *peak) {
    int16_t o[256]; double e = 0; nb = 0; *peak = 0;
    for (int b = 0; b < blocks; b++) {
        E->render(s, o, 128);
        for (int i = 0; i < 128; i++) { double x = o[i * 2] / 32768.0; e += x * x; if (fabs(x) > *peak) *peak = fabs(x); if (nb < 88200) buf[nb++] = (float)x; }
    }
    return sqrt(e / (blocks * 128.0));
}
int main(int argc, char **argv) {
    int only = argc > 2 ? atoi(argv[2]) : -1;   /* one preset */
    VERB = argc > 1;
    E = mpc_engine();
    void *s = E->create("shapes");
    static char st[256 * 1024], a[256 * 1024], b[256 * 1024];
    int n = 0, quiet = 0; double pk;
    for (int p = 0; p < 200; p++) {
        char k[32], nm[64], path[200];
        snprintf(k, sizeof k, "preset:%d", p);
        if (E->get_param(s, k, nm, sizeof nm) <= 0) break;
        n++; if (only >= 0 && p != only) continue;
        set(s, "preset", p);
        note(s, 1, 48); note(s, 1, 55); note(s, 1, 60);
        double r = run(s, 345, &pk);
        note(s, 0, 48); note(s, 0, 55); note(s, 0, 60);
        if (r < 0.003) r = run(s, 690, &pk);
        if (r < 0.003) { note(s, 1, 72); note(s, 1, 84); r = run(s, 2000, &pk); note(s, 0, 72); note(s, 0, 84); }   /* a slow or a high sound */
        CHECK(pk < 0.9999 && r == r, "preset %3d %-20s rms %.4f peak %.3f", p, nm, r, pk);
        if (r < 0.002) { quiet++; printf("quiet preset %d %s rms %.5f\n", p, nm, r); }
        if (p < 22) continue;
        /* against its own file, restored as a project is */
        snprintf(path, sizeof path, "presets/sunskiefer/%s.vader", nm);
        FILE *f = fopen(path, "rb"); if (!f) { CHECK(0, "no file for %s", nm); continue; }
        size_t g = fread(st, 1, sizeof st - 1, f); st[g] = 0; fclose(f);
        void *x = E->create("shapes"), *y = E->create("shapes");
        set(x, "preset", p); E->set_param(y, "state", st);
        E->get_param(x, "state", a, sizeof a); E->get_param(y, "state", b, sizeof b);
        char *sa, *sb, *la = strtok_r(a, "\n", &sa), *lb = strtok_r(b, "\n", &sb); int bad = 0, lines = 0;
        while (la || lb) {   /* 0.11.1: to the last line: its shape or picture and its samples too */
            if (!la || !lb) { bad++; printf("   %s | %s\n", la ? la : "-", lb ? lb : "-"); break; }
            if (strchr("uis", la[0])) { lines++; if (strcmp(la, lb)) { bad++; printf("   %s | %s\n", la, lb); } la = strtok_r(NULL, "\n", &sa); lb = strtok_r(NULL, "\n", &sb); continue; }
            static const char *own[] = {"timbre ", "corner ", "alt ", "motion ", "file ", "voices ", "qr_show ", "preset ", "user_slot ", "smp_st ", "smp_en ", "smp_ln ", "smp_scroll_", "file_scroll ", "pre_scroll "};
            int skip = 0; for (int i = 0; i < 15; i++) if (la[0] == 'g' && !strncmp(la + 2, own[i], strlen(own[i]))) skip = 1;
            lines++;
            if (!skip && strcmp(la, lb)) { char q1[40], q2[40]; double v1 = 0, v2 = 0; sscanf(la + 2, "%39s %lf", q1, &v1); sscanf(lb + 2, "%39s %lf", q2, &v2);
                if (strcmp(q1, q2) || fabs(v1 - v2) > 1.1e-5) { if (bad++ < 3) printf("   %s | %s\n", la, lb); } }
            la = strtok_r(NULL, "\n", &sa); lb = strtok_r(NULL, "\n", &sb);
        }
        CHECK(!bad && lines > 400, "preset %d %s: its file's own values (%d lines, %d differ)", p, nm, lines, bad);
        E->destroy(x); E->destroy(y);
    }
    CHECK(n == 133, "%d factory presets", n);
    printf("%d presets, %d quiet\n", n, quiet);
    /* the PRO voices */
    set(s, "preset", 0);
    set(s, "mix_rev", 0); set(s, "mix_ch", 0); set(s, "mix_dly", 0); set(s, "sub_size", 0); set(s, "orb_speed", 0); set(s, "sustain", 1);
    static const int st1[4] = {3, 4, 46, 16}; static const char *V[4] = {"PRO VCO", "PRO NOISE", "PRO WAVES", "PRO VPM"};
    for (int v = 0; v < 4; v++) {
        for (int c = 0; c < 4; c++) { char k[8]; snprintf(k, sizeof k, "%c_eng", 'a' + c); set(s, k, 15 + v); snprintf(k, sizeof k, "%c_cutoff", 'a' + c); set(s, k, 1); }
        char d[64]; E->get_param(s, "a_eng_display", d, sizeof d); CHECK(!strcmp(d, V[v]), "voice %d is %s", 15 + v, d);
        double lo = 9, hi = 0;
        for (int i = 0; i < st1[v]; i++) for (int e = 0; e < 3; e++) {
            for (int c = 0; c < 4; c++) { char k[8];
                snprintf(k, sizeof k, "%c_v1", 'a' + c); set(s, k, (i + .5) / st1[v]);
                snprintf(k, sizeof k, "%c_v2", 'a' + c); set(s, k, e * .5);
                snprintf(k, sizeof k, "%c_v3", 'a' + c); set(s, k, v == 0 ? .5 : e * .5);
                snprintf(k, sizeof k, "%c_v4", 'a' + c); set(s, k, e * .5); }
            E->get_param(s, "a_v1_display", d, sizeof d);
            note(s, 1, 57); double r = run(s, v == 1 && i == 2 ? 800 : 60, &pk);   /* PEAK: a band so narrow that its level wanders for a second */ note(s, 0, 57); double q; run(s, 120, &q);
            if (r < lo) lo = r; if (r > hi) hi = r;
            CHECK(r > (v == 1 && i == 2 ? .0025 : .004) && pk < .9999, "%s %s, other controls at %d%%: rms %.4f peak %.3f", V[v], d, e * 50, r, pk);
        }
        printf("%s: level %.3f to %.3f, last value reads \"%s\"\n", V[v], lo, hi, d);
        if (v == 1) continue;
        /* tune: A3 (57) = 220 Hz: the strongest period by autocorrelation */
        for (int c = 0; c < 4; c++) for (int k4 = 1; k4 < 5; k4++) { char k[8]; snprintf(k, sizeof k, "%c_v%d", 'a' + c, k4); set(s, k, v == 0 ? (k4 == 1 ? 1 : k4 == 3 ? .5 : 0) : v == 3 && k4 == 3 ? .125 : 0.); }
        run(s, 300, &pk); note(s, 1, 57); run(s, 200, &pk);
        double best = -1; int bl = 0;
        for (int l = 100; l < 500; l++) { double c = 0; for (int i = 4000; i < 16000; i++) c += buf[i] * buf[i + l]; if (c > best * 1.0001) { best = c; bl = l; } }
        CHECK(abs(bl - 200) <= 2 || bl == 401 || bl == 400, "%s in tune: period %d samples (220 Hz = 200.5)", V[v], bl);
        printf("%s: period %d samples for A 220 Hz (200.5)\n", V[v], bl);
        note(s, 0, 57); run(s, 200, &pk);
    }
    E->destroy(s);
    printf(fails ? "%d FAILED\n" : "pro_test: all passed\n", fails);
    return fails != 0;
}
