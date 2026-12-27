/* VADER 0.11.1: a saved sound keeps its image and its four samples by name.
 *  1  an image and four samples, saved; files added, moved and removed; loaded again: the same five files
 *  2  a file that isn't there is named, nothing plays in its place, and it is found again once it is back
 *  3  the FILE list: folders open and close, long names keep their ending
 *  4  a preset change is silent at once: no delay, HOLD or reverb tail, no click; HOLD loops the new notes */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "engine.h"

static const mpc_engine_t *E;
static int fails;
#define CHECK(c, ...) do { int ok_ = (c); if (!ok_) fails++; printf("%s ", ok_ ? "ok  " : "FAIL"); printf(__VA_ARGS__); printf("\n"); } while (0)
static void set(void *s, const char *k, double v) { char b[32]; snprintf(b, sizeof b, "%.6g", v); E->set_param(s, k, b); }
static const char *str(void *s, const char *k) { static char b[4][256]; static int n; char *p = b[n++ & 3]; p[0] = 0; E->get_param(s, k, p, 256); return p; }
static void note(void *s, int on, int n) { uint8_t m[3] = {on ? 0x90 : 0x80, (uint8_t)n, 110}; E->midi(s, m, 3); }
static void sh(const char *c) { if (system(c)) { printf("FAIL %s\n", c); fails++; } }
static float buf[44100 * 8];
static int nb;
static double run(void *s, int blocks) {
    int16_t o[256];
    double e = 0;
    nb = 0;
    for (int b = 0; b < blocks; b++) {
        E->render(s, o, 128);
        for (int i = 0; i < 128; i++) { double x = o[i * 2] / 32768.0; e += x * x; if (nb < (int)(sizeof buf / sizeof *buf)) buf[nb++] = (float)x; }
    }
    return sqrt(e / (blocks * 128.0));
}
static void settle(void *s) { for (int k = 0; k < 400; k++) { usleep(5000); run(s, 1); if (k > 20 && strcmp(str(s, "file_display"), "LOADING...")) break; } }
static char st[300 * 1024];
static char *line(const char *k) { static char l[700]; char q[64]; snprintf(q, sizeof q, "\n%s", k); char *p = strstr(st, q); l[0] = 0; if (p) sscanf(p + 1, "%699[^\n]", l); return l; }
static void pick(void *s, const char *row) {   /* taps the row that says this */
    for (int off = 0; off <= 100; off += 5) {
        set(s, "file_scroll", off);
        for (int i = 0; i < 10; i++) { char k[24]; snprintf(k, sizeof k, "file_row_%d", i); if (strstr(str(s, k), row)) { snprintf(k, sizeof k, "file_pick_%d", i); set(s, k, 1); return; } }
    }
    printf("FAIL no row %s\n", row);
    fails++;
}
#define LONGN "a very long picture name that somebody downloaded from the internet and never renamed 2026-12-26 final 07.png"
int main(void) {
    char root[] = "/tmp/vader_nmXXXXXX", c[2000], dir[200], d2[200];
    if (!mkdtemp(root)) return 1;
    snprintf(dir, sizeof dir, "%s/Shapes", root);
    snprintf(d2, sizeof d2, "%s/two/Shapes", root);
    snprintf(c, sizeof c, "mkdir -p '%s/Rocks/Deep' '%s/Trees' '%s' && cp shapes/wave.svg '%s/' && cp shapes/crescent.png '%s/Rocks/moon.png' && cp shapes/gear.png '%s/Rocks/Deep/" LONGN "' && cp shapes/crescent.png '%s/Trees/moon.png'"
             " && for i in 5 6 7 8 9; do cp \"Samples/vader $i.wav\" '%s/kick '$i.wav; done", dir, dir, d2, dir, dir, dir, dir, dir);
    sh(c);
    E = mpc_engine();
    void *s = E->create(dir);
    /* 3: the folders */
    CHECK(strstr(str(s, "file_row_0"), "+ Rocks") && strstr(str(s, "file_row_1"), "+ Trees") && strstr(str(s, "file_row_2"), "wave.svg"), "the list opens at the top: folders first (%s,%s,%s)", str(s, "file_row_0"), str(s, "file_row_1"), str(s, "file_row_2"));
    pick(s, "+ Rocks");
    CHECK(strstr(str(s, "file_row_0"), "< BACK") && strstr(str(s, "file_row_1"), "+ Deep") && strstr(str(s, "file_row_2"), "moon.png"), "a folder opens: BACK, its folders, its files");
    pick(s, "+ Deep");
    const char *l = str(s, "file_row_1");
    CHECK(strlen(l) <= 38 && strstr(l, "...") && !strcmp(l + strlen(l) - 6, "07.png"), "a long name fits, with its ending: '%s'", l);
    pick(s, "07.png"); settle(s);
    CHECK(strstr(str(s, "file_display"), "07.png") && strstr(str(s, "file_row_1"), "> "), "and it loads: FILE says '%s'", str(s, "file_display"));
    pick(s, "< BACK"); pick(s, "< BACK"); pick(s, "+ Trees"); pick(s, "moon.png"); settle(s);
    /* 1: save, change the folders, load */
    set(s, "smp_a", 1); set(s, "smp_b", 3); set(s, "smp_c", 5); set(s, "smp_d", 2);
    for (int k = 0; k < 4; k++) { snprintf(c, sizeof c, "smp_len_%c", 'a' + k); set(s, c, 1); }
    char want[4][64];
    for (int k = 0; k < 4; k++) { snprintf(c, sizeof c, "smp_%c_display", 'a' + k); snprintf(want[k], 64, "%s", str(s, c)); }
    E->get_param(s, "state", st, sizeof st);
    CHECK(!strcmp(line("image"), "image Trees/moon.png") && !strcmp(line("sample a"), "sample a kick 5.wav") && !strcmp(line("sample d"), "sample d kick 6.wav"), "saved by name: '%s', '%s' ...", line("image"), line("sample a"));
    CHECK(!strstr(st, root), "no full path is saved");
    char *saved = strdup(st);
    snprintf(c, sizeof c, "cp shapes/torus.obj '%s/aaa.obj'; for i in 1 2 3; do cp \"Samples/vader $i.wav\" '%s/aaa '$i.wav; done; rm '%s/kick 8.wav'", dir, dir, dir);
    sh(c);
    void *t = E->create(dir);
    E->set_param(t, "state", saved); settle(t);
    int same = !strcmp(str(t, "file_display"), "moon.png");
    for (int k = 0; k < 4; k++) { snprintf(c, sizeof c, "smp_%c_display", 'a' + k); same += !strcmp(str(t, c), want[k]); }
    E->get_param(t, "state", st, sizeof st);
    CHECK(same == 5 && !strcmp(line("image"), "image Trees/moon.png"), "files added and removed, loaded again: the same five files (%d of 5)", same);
    CHECK(atoi(line("g smp_a") + 8) == 4, "  (sample A stands at %s now, it was 1)", line("g smp_a") + 8);
    /* 2: another place, without these files; the sample's voice plays */
    snprintf(c, sizeof c, "cp shapes/wave.svg '%s/'; cp 'Samples/vader 5.wav' '%s/other.wav'", d2, d2); sh(c);
    void *u = E->create(d2);
    E->set_param(u, "state", saved); settle(u);
    CHECK(strstr(str(u, "file_display"), "NOT FOUND: moon.png") && strstr(str(u, "smp_a_display"), "NOT FOUND: kick 5.wav"), "not there: '%s', '%s'", str(u, "file_display"), str(u, "smp_a_display"));
    note(u, 1, 60); double r = run(u, 200); note(u, 0, 60);
    CHECK(r > 0.003, "  the corners play their voices meanwhile (rms %.4f)", r);
    E->get_param(u, "state", st, sizeof st);
    CHECK(!strcmp(line("image"), "image Trees/moon.png") && !strcmp(line("sample a"), "sample a kick 5.wav"), "  saved from there, the names are still in it");
    snprintf(c, sizeof c, "mkdir -p '%s/New' && cp shapes/crescent.png '%s/New/MOON.png' && cp 'Samples/vader 5.wav' '%s/New/kick 5.wav'", d2, d2, d2); sh(c);
    set(u, "rescan", 1); settle(u);
    CHECK(strstr(str(u, "file_display"), "MOON.png") && !strcmp(str(u, "smp_a_display"), "kick 5.wav"), "put back (in another folder) and RESCAN: '%s', '%s'", str(u, "file_display"), str(u, "smp_a_display"));
    /* saved from a card or an added folder: its tag is no part of the name */
    E->set_param(u, "state", "VADER 1\nimage [My Rocks] moon.png\nsample c [CARD] drums/kick 5.wav\n"); settle(u);
    CHECK(!strcmp(str(u, "file_display"), "MOON.png") && !strcmp(str(u, "smp_c_display"), "kick 5.wav"), "saved from an added folder and a card, found in another folder: '%s', '%s'", str(u, "file_display"), str(u, "smp_c_display"));
    E->set_param(u, "extra_folders", d2); pick(u, "< BACK"); set(u, "file_scroll", 0);   /* the list was in the loaded file's folder */
pick(u, "+ [Shapes]");
    CHECK(strstr(str(u, "file_row_0"), "< BACK") && strstr(str(u, "file_row_1"), "+ New"), "an added folder is in the list under its name, and opens");
    /* an old save: a full Windows path, numbers only */
    E->set_param(t, "state", "VADER 1\ng smp_a 2\ng smp_b 900\ng file 400\na shape 15\nuser C:/Users/x/AppData/Roaming/VADER/Shapes/wave.svg\n"); settle(t);
    E->get_param(t, "state", st, sizeof st);
    CHECK(!strcmp(line("user"), "user wave.svg") && !strcmp(line("sample a"), "sample a aaa 2.wav") && !line("sample b")[0], "an old save: '%s', a number past the list is no sample", line("user"));
    /* a picture that an old version loaded as the shape */
    E->set_param(t, "state", "VADER 1\na shape 15\nuser moon.png\n"); settle(t);
    CHECK(strstr(str(t, "shape_display"), "USER: ") != NULL, "a picture saved as the shape is the shape again (%s)", str(t, "shape_display"));
    /* 4: the cut */
    void *v = E->create("shapes");
    set(v, "dly_hold", 1); set(v, "dly_add", 1); set(v, "mix_dly", 1); set(v, "dly_time", .3); set(v, "mix_rev", 1); set(v, "rev_size", 1); set(v, "release", 1); set(v, "smp_len_a", 5);
    note(v, 1, 60); note(v, 1, 64); double loud = run(v, 700); note(v, 0, 60); note(v, 0, 64); double tail = run(v, 700);
    double lastx = buf[nb - 1];
    set(v, "preset", 1);
    run(v, 1); double step = fabs(buf[0] - lastx); for (int i = 1; i < nb; i++) if (fabs(buf[i] - buf[i - 1]) > step) step = fabs(buf[i] - buf[i - 1]);
    run(v, 14); double after = run(v, 300);
    CHECK(loud > .02 && tail > .01 && after < 1e-4, "preset change with HOLD and a long reverb (tail %.4f): silent after 43 ms (%.6f)", tail, after);
    CHECK(step < .02, "  and no click (largest step %.4f)", step);
    set(v, "preset", 0);
    set(v, "dly_mode", 1); set(v, "dly_time", .3); set(v, "mix_dly", 1); set(v, "release", 0); set(v, "sustain", 1); set(v, "mix_rev", 0); set(v, "mix_ch", 0);
    set(v, "dly_hold", 1); set(v, "dly_add", 0);
    E->get_param(v, "state", st, sizeof st);
    char *hs = strdup(st);
    E->set_param(v, "state", hs);
    run(v, 300);
    note(v, 1, 60); run(v, 30); note(v, 0, 60); run(v, 1500);
    r = run(v, 1000);
    CHECK(r > .003, "HOLD without ADD after a preset change: the first notes played are the loop (rms %.4f two seconds later)", r);
    E->destroy(s); E->destroy(t); E->destroy(u); E->destroy(v);
    snprintf(c, sizeof c, "rm -rf '%s'", root); sh(c);
    printf(fails ? "FAILED: %d\n" : "NAMES TEST PASSED\n", fails);
    return fails != 0;
}
