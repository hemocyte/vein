// Moves, hides and enlarges the window, for desktops that draw no title bar around it. GNOME leaves that
// to every program, and `ui` has no calls for it. `ui` makes the window through libwayland, and
// frame_wait.c sees every listener that it adds, so the window, the seat and the pointer are found there.
#include <stdint.h>
#if defined(__linux__)
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <wayland-client.h>

// Of xdg_toplevel, in xdg-shell.xml.
enum { MOVE = 5, SET_MAXIMIZED = 9, UNSET_MAXIMIZED = 10, SET_MINIMIZED = 13, STATE_MAXIMIZED = 1 };
// Of zxdg_toplevel_decoration_v1.
enum { SERVER_SIDE = 2 };

typedef void (**Listener)(void);
typedef void (*Configure)(void *, struct wl_proxy *, int32_t, int32_t, struct wl_array *);
typedef void (*Mode)(void *, struct wl_proxy *, uint32_t);

static struct wl_proxy *window, *seat;
static uint32_t press;
static bool framed, maximized;
static void (*window_listener[4])(void), (*frame_listener[1])(void);
static Configure real_configure;
static Mode real_mode;
static struct wl_pointer_listener pointer_listener;
static void (*real_button)(void *, struct wl_pointer *, uint32_t, uint32_t, uint32_t, uint32_t);

static void on_configure(void *data, struct wl_proxy *proxy, int32_t w, int32_t h, struct wl_array *states) {
    maximized = false;
    const uint32_t *state;
    wl_array_for_each(state, states) if (*state == STATE_MAXIMIZED) maximized = true;
    real_configure(data, proxy, w, h, states);
}

static void on_mode(void *data, struct wl_proxy *proxy, uint32_t mode) {
    framed = mode == SERVER_SIDE;
    real_mode(data, proxy, mode);
}

static void on_button(void *data, struct wl_pointer *p, uint32_t serial, uint32_t time, uint32_t button, uint32_t state) {
    if (state == WL_POINTER_BUTTON_STATE_PRESSED) press = serial;
    real_button(data, p, serial, time, button, state);
}

// Called for every listener that `ui` adds. Returns the one to add instead.
__attribute__((visibility("hidden"))) Listener vein_listener(struct wl_proxy *proxy, Listener listener) {
    const char *class = wl_proxy_get_class(proxy);
    if (strcmp(class, "xdg_toplevel") == 0) {
        window = proxy;
        framed = maximized = false;
        // Both versions that have more events than these two come after the one that `ui` asks for.
        real_configure = (Configure)listener[0];
        window_listener[0] = (void (*)(void))on_configure;
        window_listener[1] = listener[1];
        return window_listener;
    }
    if (strcmp(class, "zxdg_toplevel_decoration_v1") == 0) {
        framed = true;
        real_mode = (Mode)listener[0];
        frame_listener[0] = (void (*)(void))on_mode;
        return frame_listener;
    }
    if (strcmp(class, "wl_seat") == 0) seat = proxy;
    if (strcmp(class, "wl_pointer") == 0) {
        pointer_listener = *(const struct wl_pointer_listener *)listener;
        real_button = pointer_listener.button;
        pointer_listener.button = on_button;
        return (Listener)&pointer_listener;
    }
    return listener;
}

// 1 when nobody draws a title bar around the window. VEIN_OWN_BUTTONS=1 is for the tests. Always 0 under X11.
int32_t vein_window_bare(void) {
    static int asked = -1;
    if (asked < 0) asked = getenv("VEIN_OWN_BUTTONS") != NULL;
    return window && (!framed || asked);
}

static void request(uint32_t what) { wl_proxy_marshal_flags(window, what, NULL, wl_proxy_get_version(window), 0); }

// Lets the pointer drag the window. Only while a mouse button is down.
void vein_window_move(void) {
    if (window && seat) wl_proxy_marshal_flags(window, MOVE, NULL, wl_proxy_get_version(window), 0, seat, press);
}
void vein_window_hide(void) { if (window) request(SET_MINIMIZED); }
void vein_window_zoom(void) { if (window) request(maximized ? UNSET_MAXIMIZED : SET_MAXIMIZED); }
#else
int32_t vein_window_bare(void) { return 0; }
void vein_window_move(void) {}
void vein_window_hide(void) {}
void vein_window_zoom(void) {}
#endif
