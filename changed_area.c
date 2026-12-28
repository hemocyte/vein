// Tells the Wayland compositor which rows of the window changed.
//
// The Vulkan driver marks the whole window as changed on every frame, because `ui` has no way to
// tell it more. The compositor then redraws the whole screen, which takes about 1 ms longer at
// 1920x1080 than redrawing a few rows. The driver marks the area with `wl_proxy_marshal_flags`, a
// function in libwayland-client. The one below takes its place in this program. It replaces that
// one mark, and only while Vein presents a frame. With a driver that marks the area in another
// way, or on X11, the whole window stays marked.
#include <stddef.h>
#include <stdint.h>
#if defined(__linux__)
#include <stdarg.h>
#include <stdbool.h>
#include <string.h>
#include <wayland-client-core.h>

// The numbers of `wl_surface.damage` and `wl_surface.damage_buffer` in the Wayland protocol. The
// first counts in the window's own units, which are the points Vein counts in at every scale.
enum { DAMAGE = 2, DAMAGE_BUFFER = 9 };
// No request of the protocol has more than 20 arguments.
enum { MAX_BANDS = 4, WHOLE_WINDOW = 100000, MAX_ARGS = 20 };

// Only the thread that presents may use the bands, so each thread has its own.
static _Thread_local struct { int32_t top, height; } bands[MAX_BANDS];
static _Thread_local int32_t band_count, marked;

// `rows` holds a top and a height in points for each band. None, or too many, is the whole window.
void vein_changed_rows(const int32_t *rows, size_t len) {
    marked = 0;
    band_count = len / 2 <= MAX_BANDS ? (int32_t)(len / 2) : 0;
    for (int32_t i = 0; i < band_count; i++) {
        bands[i].top = rows[2 * i];
        bands[i].height = rows[2 * i + 1];
    }
}

// Ends what `vein_changed_rows` started. Returns 1 when only those rows were marked.
int32_t vein_changed_rows_done(void) {
    band_count = 0;
    return marked;
}

__attribute__((visibility("default")))
struct wl_proxy *wl_proxy_marshal_flags(struct wl_proxy *proxy, uint32_t opcode, const struct wl_interface *interface, uint32_t version, uint32_t flags, ...) {
    // The types of the arguments are not known here. On 64-bit Linux each one takes 8 bytes,
    // whether it is a number or a pointer, and libwayland reads only the ones the call has.
    union wl_argument args[MAX_ARGS];
    va_list list;
    va_start(list, flags);
    for (int i = 0; i < MAX_ARGS; i++) args[i].o = va_arg(list, void *);
    va_end(list);
    bool whole = (opcode == DAMAGE || opcode == DAMAGE_BUFFER) && args[2].i > WHOLE_WINDOW;
    if (band_count > 0 && whole && strcmp(wl_proxy_get_class(proxy), "wl_surface") == 0) {
        for (int32_t i = 0; i < band_count; i++) {
            union wl_argument area[4] = { { .i = 0 }, { .i = bands[i].top }, { .i = INT32_MAX }, { .i = bands[i].height } };
            wl_proxy_marshal_array_flags(proxy, DAMAGE, NULL, version, flags, area);
        }
        marked = 1;
        return NULL;
    }
    return wl_proxy_marshal_array_flags(proxy, opcode, interface, version, flags, args);
}
#else
void vein_changed_rows(const int32_t *rows, size_t len) { (void)rows; (void)len; }
int32_t vein_changed_rows_done(void) { return 0; }
#endif
