// Presses a key and times how long it takes until the picture on the output changes.
// Usage: latency SAMPLES   Prints one time in milliseconds per line.
#define _GNU_SOURCE
#include <fcntl.h>
#include <poll.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>
#include <wayland-client.h>
#include <xkbcommon/xkbcommon.h>
#include "screencopy.h"
#include "virtual-keyboard.h"

static struct wl_shm *shm;
static struct wl_output *output;
static struct wl_seat *seat;
static struct zwlr_screencopy_manager_v1 *copier;
static struct zwp_virtual_keyboard_manager_v1 *keyboards;
static struct wl_buffer *buffer;
static uint8_t *pixels, *before;
static size_t size;
static bool offered, ready, failed;

static double now_ms(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1e3 + t.tv_nsec / 1e6;
}

static void on_global(void *d, struct wl_registry *r, uint32_t id, const char *name, uint32_t v) {
    (void)d; (void)v;
    if (!strcmp(name, "wl_shm")) shm = wl_registry_bind(r, id, &wl_shm_interface, 1);
    if (!strcmp(name, "wl_output")) output = wl_registry_bind(r, id, &wl_output_interface, 1);
    if (!strcmp(name, "wl_seat")) seat = wl_registry_bind(r, id, &wl_seat_interface, 1);
    if (!strcmp(name, "zwlr_screencopy_manager_v1")) copier = wl_registry_bind(r, id, &zwlr_screencopy_manager_v1_interface, 2);
    if (!strcmp(name, "zwp_virtual_keyboard_manager_v1")) keyboards = wl_registry_bind(r, id, &zwp_virtual_keyboard_manager_v1_interface, 1);
}
static void on_gone(void *d, struct wl_registry *r, uint32_t id) { (void)d; (void)r; (void)id; }
static const struct wl_registry_listener registry_events = { on_global, on_gone };

static void on_buffer(void *d, struct zwlr_screencopy_frame_v1 *f, uint32_t fmt, uint32_t w, uint32_t h, uint32_t stride) {
    (void)d; (void)f;
    if (!buffer) {
        size = (size_t)stride * h;
        int fd = memfd_create("shot", 0);
        if (fd < 0 || ftruncate(fd, size)) exit(3);
        pixels = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        before = calloc(1, size);
        struct wl_shm_pool *pool = wl_shm_create_pool(shm, fd, size);
        buffer = wl_shm_pool_create_buffer(pool, 0, w, h, stride, fmt);
    }
    offered = true;
}
static void on_flags(void *d, struct zwlr_screencopy_frame_v1 *f, uint32_t x) { (void)d; (void)f; (void)x; }
static void on_ready(void *d, struct zwlr_screencopy_frame_v1 *f, uint32_t a, uint32_t b, uint32_t c) { (void)d; (void)f; (void)a; (void)b; (void)c; ready = true; }
static void on_failed(void *d, struct zwlr_screencopy_frame_v1 *f) { (void)d; (void)f; failed = true; }
static void on_damage(void *d, struct zwlr_screencopy_frame_v1 *f, uint32_t x, uint32_t y, uint32_t w, uint32_t h) { (void)d; (void)f; (void)x; (void)y; (void)w; (void)h; }
static const struct zwlr_screencopy_frame_v1_listener frame_events = { on_buffer, on_flags, on_ready, on_failed, on_damage, NULL, NULL };

static struct zwlr_screencopy_frame_v1 *ask(struct wl_display *dpy, bool on_change) {
    offered = ready = failed = false;
    // The top strip holds every character this test types.
    struct zwlr_screencopy_frame_v1 *f = zwlr_screencopy_manager_v1_capture_output_region(copier, 0, output, 0, 0, 1920, 60);
    zwlr_screencopy_frame_v1_add_listener(f, &frame_events, NULL);
    while (!offered && !failed) if (wl_display_roundtrip(dpy) < 0) exit(1);   // the display is gone
    if (on_change) zwlr_screencopy_frame_v1_copy_with_damage(f, buffer);
    else zwlr_screencopy_frame_v1_copy(f, buffer);
    wl_display_flush(dpy);
    return f;
}

// Waits for the picture; false when nothing came before the deadline.
static bool wait_ready(struct wl_display *dpy, double deadline) {
    while (!ready && !failed) {
        if (wl_display_get_error(dpy)) exit(1);   // the display is gone
        while (wl_display_prepare_read(dpy)) if (wl_display_dispatch_pending(dpy) < 0) exit(1);
        wl_display_flush(dpy);
        struct pollfd p = { wl_display_get_fd(dpy), POLLIN, 0 };
        int left = (int)(deadline - now_ms());
        if (left <= 0 || poll(&p, 1, left) <= 0) { wl_display_cancel_read(dpy); return false; }
        wl_display_read_events(dpy);
        wl_display_dispatch_pending(dpy);
    }
    return ready;
}

int main(int argc, char **argv) {
    int samples = argc > 1 ? atoi(argv[1]) : 50;
    struct wl_display *dpy = wl_display_connect(NULL);
    if (!dpy) return 2;
    wl_registry_add_listener(wl_display_get_registry(dpy), &registry_events, NULL);
    wl_display_roundtrip(dpy);
    if (!shm || !output || !seat || !copier || !keyboards) return 2;

    struct xkb_context *ctx = xkb_context_new(0);
    struct xkb_rule_names us = { .layout = "us" };
    char *map = xkb_keymap_get_as_string(xkb_keymap_new_from_names(ctx, &us, 0), XKB_KEYMAP_FORMAT_TEXT_V1);
    int fd = memfd_create("keymap", 0);
    if (write(fd, map, strlen(map) + 1) < 0) return 2;
    struct zwp_virtual_keyboard_v1 *kb = zwp_virtual_keyboard_manager_v1_create_virtual_keyboard(keyboards, seat);
    zwp_virtual_keyboard_v1_keymap(kb, 1, fd, strlen(map) + 1);
    wl_display_roundtrip(dpy);
    usleep(300000);

    srand(7);
    // The first presses warm up fonts and the keymap and are not reported.
    for (int i = -5; i < samples; i++) {
        struct zwlr_screencopy_frame_v1 *f = ask(dpy, false);
        wait_ready(dpy, now_ms() + 1000);
        memcpy(before, pixels, size);
        zwlr_screencopy_frame_v1_destroy(f);

        f = ask(dpy, true);
        usleep(25000 + rand() % 17000);
        uint32_t key = 30 + (i + 5) % 8;  // a s d f g h j k
        double t0 = now_ms(), end = t0 + 1000;
        zwp_virtual_keyboard_v1_key(kb, (uint32_t)t0, key, 1);
        wl_display_flush(dpy);
        bool seen = false;
        while (wait_ready(dpy, end)) {
            if (memcmp(before, pixels, size)) { seen = true; break; }
            zwlr_screencopy_frame_v1_destroy(f);
            f = ask(dpy, true);
        }
        double t1 = now_ms();
        zwp_virtual_keyboard_v1_key(kb, (uint32_t)t1, key, 0);
        wl_display_flush(dpy);
        zwlr_screencopy_frame_v1_destroy(f);
        if (i >= 0) printf(seen ? "%.3f\n" : "missed\n", t1 - t0);
    }
    return 0;
}
