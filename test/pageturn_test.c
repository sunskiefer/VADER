/* VADER 0.11.2: PLUG's pages both ways, the whole of src/overlay.c's page thread as it runs on a device: a stand-in for the display (found among
 * this process's open files, as MPC's is) and for the touchscreen. A tap on the strip of tabs turns the stand-in's page. */
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>
#include <drm/drm.h>
#include <drm/drm_mode.h>
#include <drm/drm_fourcc.h>
#include <linux/input.h>
#include "overlay.h"
#define W 800
#define H 1280
#define SZ (W * H * 4)
static uint8_t *pic[2][12];        /* [all tabs, eight at a time][page; 11: another screen] */
static int variant, page, first, finger, taps, outside, nogrow, cardfd, name_ok = 1;
static uint8_t *cur;
typedef struct { unsigned long s, u; uint16_t t, c; int32_t v; } ev_t;
static ev_t q[256]; static int qh, qt;
static pthread_mutex_t L = PTHREAD_MUTEX_INITIALIZER;
static int tx, ty, tdown;
static void show(void) { cur = pic[variant][page < 0 ? 11 : page]; }
static void tapped(int rx, int ry) {
    int x = rx * W / 2048, y = ry * H / 2048, u = 1279 - y, v = x;
    taps++;
    if (page < 0 || v < 86 + 628) { outside++; return; }
    if (nogrow) return;
    if (!variant) page = u * 11 / 1280; else page = first + u * 8 / 1280;
    if (page > 10) page = 10;
    if (variant) first = page < 4 ? 0 : page > 6 ? 3 : page - 3;   /* the strip moves the open one to its middle */
    show();
}
ssize_t __real_readlink(const char *, char *, size_t);
ssize_t __wrap_readlink(const char *p, char *b, size_t n) {
    char me[64]; snprintf(me, sizeof me, "/proc/self/fd/%d", cardfd);
    if (!strcmp(p, me)) { memcpy(b, "/dev/dri/card0", 14); return 14; }
    return __real_readlink(p, b, n);
}
int __real_open(const char *, int, ...);
int __wrap_open(const char *p, int f, ...) {
    if (!strncmp(p, "/dev/input/event", 16)) return strcmp(p, "/dev/input/event0") ? (errno = ENOENT, -1) : __real_open("/dev/zero", O_RDWR);
    va_list a; va_start(a, f); int m = va_arg(a, int); va_end(a); return __real_open(p, f, m);
}
static int is_touch(int fd) { char l[64], t[64]; snprintf(l, sizeof l, "/proc/self/fd/%d", fd); ssize_t n = __real_readlink(l, t, 63); return n == 9 && !memcmp(t, "/dev/zero", 9); }
ssize_t __real_read(int, void *, size_t);
ssize_t __wrap_read(int fd, void *b, size_t n) {
    if (!is_touch(fd)) return __real_read(fd, b, n);
    int k = 0; pthread_mutex_lock(&L);
    while (qt < qh && (size_t)(k + 1) * sizeof(ev_t) <= n) ((ev_t *)b)[k++] = q[qt++ % 256];
    pthread_mutex_unlock(&L);
    if (!k) { errno = EAGAIN; return -1; }
    return k * (ssize_t)sizeof(ev_t);
}
ssize_t __real_write(int, const void *, size_t);
static void feed(const ev_t *e, int n) {
    pthread_mutex_lock(&L);
    for (int i = 0; i < n; i++) {
        q[qh++ % 256] = e[i];
        if (e[i].t == EV_ABS && e[i].c == ABS_MT_POSITION_X) tx = e[i].v;
        if (e[i].t == EV_ABS && e[i].c == ABS_MT_POSITION_Y) ty = e[i].v;
        if (e[i].t == EV_ABS && e[i].c == ABS_MT_TRACKING_ID) { if (e[i].v >= 0) tdown = 1; else if (tdown) { tdown = 0; tapped(tx, ty); } }
    }
    pthread_mutex_unlock(&L);
}
ssize_t __wrap_write(int fd, const void *b, size_t n) { if (!is_touch(fd)) return __real_write(fd, b, n); feed(b, (int)(n / sizeof(ev_t))); return (ssize_t)n; }
int __real_ioctl(int, unsigned long, ...);
int __wrap_ioctl(int fd, unsigned long r, ...) {
    va_list a; va_start(a, r); void *p = va_arg(a, void *); va_end(a);
    if (r == DRM_IOCTL_MODE_GETRESOURCES) { struct drm_mode_card_res *c = p; if (c->crtc_id_ptr) *(uint32_t *)(uintptr_t)c->crtc_id_ptr = 37; c->count_crtcs = 1; return 0; }
    if (r == DRM_IOCTL_MODE_GETCRTC) { ((struct drm_mode_crtc *)p)->fb_id = 5; return 0; }
    if (r == DRM_IOCTL_MODE_GETFB2) { struct drm_mode_fb_cmd2 *f = p; f->width = W; f->height = H; f->pitches[0] = W * 4; f->handles[0] = 1; f->pixel_format = DRM_FORMAT_XRGB8888; return 0; }
    if (r == DRM_IOCTL_PRIME_HANDLE_TO_FD) { int m = memfd_create("fb", 0); (void)!ftruncate(m, SZ); __real_write(m, cur, SZ); ((struct drm_prime_handle *)p)->fd = m; return 0; }
    if (r == DRM_IOCTL_GEM_CLOSE) return 0;
    if (r == EVIOCGABS(ABS_MT_POSITION_X) || r == EVIOCGABS(ABS_MT_POSITION_Y)) { struct input_absinfo *i = p; memset(i, 0, sizeof *i); i->maximum = 2048; return 0; }
    if (_IOC_TYPE(r) == 'E' && _IOC_NR(r) == 0x06) { strcpy(p, name_ok ? "ILI2117 Touchscreen" : "Other Touchscreen"); return 20; }
    if (_IOC_TYPE(r) == 'E' && _IOC_NR(r) == 0x09) { ((unsigned char *)p)[0] = 1 << INPUT_PROP_DIRECT; return 8; }
    if (_IOC_TYPE(r) == 'E' && _IOC_NR(r) == 0x18) { if (finger) ((unsigned char *)p)[BTN_TOUCH >> 3] |= 1 << (BTN_TOUCH & 7); return 0; }
    errno = EINVAL; return -1;
}
static int fails;
#define CHECK(c, ...) do { int k_ = (c); if (!k_) fails++; printf("%s ", k_ ? "ok  " : "FAIL"); printf(__VA_ARGS__); printf("\n"); } while (0)
static int until(int p, int ms) { for (int i = 0; i < ms / 20; i++) { if (overlay_page() == p && page == p) return 1; usleep(20000); } return 0; }
static void hand(int u, int v) {
    int rx = v * 2048 / W + 1, ry = (1279 - u) * 2048 / H + 1;
    ev_t d[] = {{0, 0, EV_ABS, ABS_MT_SLOT, 0}, {0, 0, EV_ABS, ABS_MT_TRACKING_ID, 7}, {0, 0, EV_ABS, ABS_MT_POSITION_X, rx}, {0, 0, EV_ABS, ABS_MT_POSITION_Y, ry}, {0}};
    ev_t up[] = {{0, 0, EV_ABS, ABS_MT_TRACKING_ID, -1}, {0}};
    feed(d, 5); usleep(80000); feed(up, 2);
}
int main(int c, char **v) {
    for (int k = 0; k < 2; k++) for (int p = 0; p < 12; p++) {
        char f[600]; snprintf(f, sizeof f, "%s/%d_%d.raw", v[1], k, p);
        pic[k][p] = malloc(SZ); FILE *h = fopen(f, "rb"); if (!h || fread(pic[k][p], 1, SZ, h) != SZ) { puts("no pictures"); return 1; } fclose(h);
    }
    cardfd = __real_open("/dev/null", O_RDWR);
    show(); overlay_page_open("/tmp"); overlay_page_start(1);
    int ok = 1;
    for (int p = 0; p < 11; p++) { page = p; show(); ok &= until(p, 1500); }
    CHECK(ok, "the device's page is known: all 11, through its own display");
    for (variant = 0; variant < 2; variant++) {
        ok = 1; int most = 0; first = 0; page = 0; show(); until(0, 1500); outside = 0;
        for (int i = 0; i < 44; i++) { int p = (i * 7 + 3) % 11; if (p == page) continue; taps = 0; overlay_page_ask(p); int g = until(p, 5000); ok &= g; if (taps > most) most = taps; if (!g) printf("   asked %d, shows %d after %d taps\n", p, page, taps); }
        CHECK(ok && !outside, "asked from the desktop, %s: every page opens (at most %d taps), nothing else touched", variant ? "eight tabs shown at a time" : "all tabs shown", most);
    }
    variant = 0; page = 0; show(); until(0, 1500);
    overlay_page_ask(2); usleep(20000); overlay_page_ask(8); CHECK(until(8, 5000), "two asked quickly: the last one stays");
    finger = 1; taps = 0; overlay_page_ask(4); usleep(1500000); CHECK(!taps && page == 8, "a finger on the glass: nothing is tapped");
    finger = 0; CHECK(until(4, 3000), "  and the page opens once it is lifted");
    page = -1; show(); taps = 0; overlay_page_ask(1); usleep(2500000); CHECK(!taps, "another screen is up: nothing is tapped");
    page = 4; show(); until(4, 1500); nogrow = 1; taps = 0;
    for (int i = 0; i < 6; i++) { overlay_page_ask(i & 1 ? 2 : 9); usleep(5200000); }
    CHECK(taps <= 15, "taps that do nothing: it stops trying (%d taps for 6 requests)", taps);
    nogrow = 0; hand(1280 * 6 / 11 + 40, 750); CHECK(until(6, 1500), "a finger opens a page: known");
    overlay_page_ask(9); CHECK(until(9, 5000), "  and the desktop's requests work again");
    overlay_page_start(0); usleep(400000); overlay_page_close();
    /* another device's touchscreen: only what a finger has shown */
    name_ok = 0; page = 0; show(); overlay_page_open("/tmp"); overlay_page_start(1); until(0, 1500); usleep(300000);
    taps = 0; overlay_page_ask(5); usleep(1500000); CHECK(!taps, "an unknown touchscreen: no blind taps");
    hand(1280 * 5 / 11 + 40, 750); ok = until(5, 1500); usleep(300000); hand(60, 750); ok &= until(0, 1500); usleep(500000);
    overlay_page_ask(5); CHECK(ok && until(5, 3000), "  a page opened there by hand once can then be opened from the desktop");
    overlay_page_close();
    printf(fails ? "pageturn_test: %d FAILED\n" : "pageturn_test: all ok\n", fails);
    return fails != 0;
}
