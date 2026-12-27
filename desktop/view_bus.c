/* VADER desktop (0.7.0): the engine's screen data without the Force's display plane. 0.11.1: the phone's web server is the
 * Force's own (src/web.c).
 *
 * src/engine.c publishes what to draw (overlay_publish / overlay_publish_shape) every block, and asks overlay.c to
 * show it on the Force's hardware overlay. On the desktop the plugin's own window
 * draws it, so these replace overlay.c: the publish calls fill the same two seqlock snapshots (the audio
 * thread writes, the window's thread reads, nobody waits), and the display plane does nothing.
 * Same signatures as overlay.h, so engine.c is the same file in both builds. */
#include <stdint.h>
#include <string.h>
#include <sched.h>
#include "overlay.h"

static void write_locked(unsigned *seq, void *dst, const void *src, size_t n) {
    __atomic_store_n(seq, *seq + 1, __ATOMIC_RELEASE);
    __atomic_thread_fence(__ATOMIC_RELEASE);
    memcpy(dst, src, n);
    __atomic_thread_fence(__ATOMIC_RELEASE);
    __atomic_store_n(seq, *seq + 1, __ATOMIC_RELEASE);
}
static void read_locked(unsigned *seq, const void *src, void *dst, size_t n) {
    unsigned s0, s1;
    do {
        s0 = __atomic_load_n(seq, __ATOMIC_ACQUIRE);
        if (s0 & 1) { sched_yield(); continue; }
        memcpy(dst, src, n);
        __atomic_thread_fence(__ATOMIC_ACQUIRE);
        s1 = __atomic_load_n(seq, __ATOMIC_ACQUIRE);
    } while (s0 != s1 || (s0 & 1));
}

/* "started" is what makes engine.c publish; "live" stays 0 so the engine goes on as it does without a display plane */
void overlay_start(overlay_t *o, const char *plugin_dir) {
    (void)plugin_dir;
    memset(o, 0, sizeof *o);
    o->fd = -1;
    o->started = 1;
}
void overlay_stop(overlay_t *o) { o->started = 0; }
void overlay_publish(overlay_t *o, const ovl_view_t *v) { write_locked(&o->seq, &o->view, v, sizeof *v); }
void overlay_publish_shape(overlay_t *o, const ovl_shape_t *sh) { write_locked(&o->seq2, &o->shape, sh, sizeof *sh); }
void overlay_read_view(overlay_t *o, ovl_view_t *v) { read_locked(&o->seq, &o->view, v, sizeof *v); }
void overlay_read_shape(overlay_t *o, ovl_shape_t *sh) { read_locked(&o->seq2, &o->shape, sh, sizeof *sh); }
unsigned overlay_shape_version(overlay_t *o) { return __atomic_load_n(&o->seq2, __ATOMIC_ACQUIRE); }
int overlay_live(const overlay_t *o) { (void)o; return 0; }

/* which page a device shows: only the device knows */
void overlay_page_open(const char *plugin_dir) { (void)plugin_dir; }
void overlay_page_close(void) {}
void overlay_page_start(int want) { (void)want; }
int overlay_page(void) { return -1; }
void overlay_page_ask(int page) { (void)page; }
