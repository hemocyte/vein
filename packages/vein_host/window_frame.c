// Moves, resizes, hides and enlarges the window, for desktops that draw no title bar around it. GNOME
// leaves that to every program, and `ui` has no calls for it. `ui` makes the window through libwayland,
// and frame_wait.c sees every listener that it adds, so the window, the seat and the pointer are found
// there. The pointer shapes come from here too, because `ui` has none for the corners.
// Blood: hemocyte/.github#31.
// It also counts key presses, so that holding a shortcut doesn't answer the question before closing.
// Blood: hemocyte/.github#32.
#include <stdint.h>
#if defined(__linux__)
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <wayland-client.h>

// Of xdg_toplevel, in xdg-shell.xml.
enum { MOVE = 5, RESIZE = 6, SET_MAXIMIZED = 9, UNSET_MAXIMIZED = 10, SET_MINIMIZED = 13 };
enum { STATE_MAXIMIZED = 1, STATE_FULLSCREEN = 2, STATE_TILED_LEFT = 5, STATE_TILED_RIGHT, STATE_TILED_TOP, STATE_TILED_BOTTOM };
// How xdg_toplevel counts the sides of a window. A corner is the sum of two.
enum { TOP = 1, BOTTOM = 2, LEFT = 4, RIGHT = 8, ALL = 15 };
// Of zxdg_toplevel_decoration_v1.
enum { SERVER_SIDE = 2 };
// Of wp_cursor_shape_manager_v1 and the device that it makes. `ui` has the descriptions of both.
enum { DESTROY = 0, GET_POINTER = 1, SET_SHAPE = 1 };
extern const struct wl_interface wp_cursor_shape_manager_v1_interface, wp_cursor_shape_device_v1_interface;

typedef void (**Listener)(void);
typedef void (*Configure)(void *, struct wl_proxy *, int32_t, int32_t, struct wl_array *);
typedef void (*Mode)(void *, struct wl_proxy *, uint32_t);

static struct wl_proxy *window, *seat, *shapes, *pointer_shape;
static uint32_t press, enter, sides = ALL;
static bool framed, maximized;
// The side whose pointer shows, or 0 for one that `ui` set.
static int32_t shown;
static void (*window_listener[4])(void), (*frame_listener[1])(void);
static Configure real_configure;
static Mode real_mode;
static struct wl_pointer_listener pointer_listener;
static void (*real_button)(void *, struct wl_pointer *, uint32_t, uint32_t, uint32_t, uint32_t);
static void (*real_enter)(void *, struct wl_pointer *, uint32_t, struct wl_surface *, wl_fixed_t, wl_fixed_t);
static struct wl_keyboard_listener keyboard_listener;
static void (*real_key)(void *, struct wl_keyboard *, uint32_t, uint32_t, uint32_t, uint32_t);
static uint32_t key_presses;
static struct wl_registry_listener registry_listener;
static void (*real_global)(void *, struct wl_registry *, uint32_t, const char *, uint32_t);

static void on_configure(void *data, struct wl_proxy *proxy, int32_t w, int32_t h, struct wl_array *states) {
    maximized = false;
    sides = ALL;
    const uint32_t *state;
    wl_array_for_each(state, states) {
        switch (*state) {
            case STATE_MAXIMIZED: maximized = true; sides = 0; break;
            case STATE_FULLSCREEN: sides = 0; break;
            case STATE_TILED_LEFT: sides &= ~LEFT; break;
            case STATE_TILED_RIGHT: sides &= ~RIGHT; break;
            case STATE_TILED_TOP: sides &= ~TOP; break;
            case STATE_TILED_BOTTOM: sides &= ~BOTTOM; break;
        }
    }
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

static void on_key(void *data, struct wl_keyboard *k, uint32_t serial, uint32_t time, uint32_t key, uint32_t state) {
    if (state == WL_KEYBOARD_KEY_STATE_PRESSED) key_presses++;
    real_key(data, k, serial, time, key, state);
}

static void on_enter(void *data, struct wl_pointer *p, uint32_t serial, struct wl_surface *surface, wl_fixed_t x, wl_fixed_t y) {
    enter = serial;
    // `ui` sets its own shape again here.
    shown = 0;
    if (!pointer_shape && shapes)
        pointer_shape = wl_proxy_marshal_flags(shapes, GET_POINTER, &wp_cursor_shape_device_v1_interface, 1, 0, NULL, p);
    real_enter(data, p, serial, surface, x, y);
}

static void on_global(void *data, struct wl_registry *registry, uint32_t name, const char *class, uint32_t version) {
    if (!shapes && strcmp(class, "wp_cursor_shape_manager_v1") == 0)
        shapes = wl_registry_bind(registry, name, &wp_cursor_shape_manager_v1_interface, 1);
    real_global(data, registry, name, class, version);
}

// Called for every listener that `ui` adds. Returns the one to add instead.
__attribute__((visibility("hidden"))) Listener vein_listener(struct wl_proxy *proxy, Listener listener) {
    const char *class = wl_proxy_get_class(proxy);
    if (strcmp(class, "xdg_toplevel") == 0) {
        window = proxy;
        framed = maximized = false;
        sides = ALL;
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
        real_enter = pointer_listener.enter;
        pointer_listener.enter = on_enter;
        // A mouse that was plugged in again is a new pointer.
        if (pointer_shape) wl_proxy_marshal_flags(pointer_shape, DESTROY, NULL, 1, WL_MARSHAL_FLAG_DESTROY);
        pointer_shape = NULL;
        return (Listener)&pointer_listener;
    }
    if (strcmp(class, "wl_keyboard") == 0) {
        keyboard_listener = *(const struct wl_keyboard_listener *)listener;
        real_key = keyboard_listener.key;
        keyboard_listener.key = on_key;
        return (Listener)&keyboard_listener;
    }
    if (strcmp(class, "wl_registry") == 0) {
        // A new connection. `ui` makes a second one when the window can't open at first, and what came from
        // the first one is gone by then.
        window = seat = shapes = pointer_shape = NULL;
        registry_listener = *(const struct wl_registry_listener *)listener;
        real_global = registry_listener.global;
        registry_listener.global = on_global;
        return (Listener)&registry_listener;
    }
    return listener;
}

// `ui` gives up on Wayland and takes X11 when no window comes. Then these are gone too.
__attribute__((visibility("hidden"))) void vein_connection_closes(void) { window = seat = shapes = pointer_shape = NULL; }

// 1 when nobody draws a title bar around the window. VEIN_OWN_BUTTONS=1 is for the tests. Always 0 under X11.
int32_t vein_window_bare(void) {
    static int asked = -1;
    if (asked < 0) asked = getenv("VEIN_OWN_BUTTONS") != NULL;
    return window && (!framed || asked);
}

// How often a key went down, without the repeats of one that is held. Always 0 under X11 and on a Mac.
uint32_t vein_key_presses(void) { return key_presses; }

static void request(uint32_t what) { wl_proxy_marshal_flags(window, what, NULL, wl_proxy_get_version(window), 0); }

// Lets the pointer drag the window. Only while a mouse button is down.
void vein_window_move(void) {
    if (window && seat) wl_proxy_marshal_flags(window, MOVE, NULL, wl_proxy_get_version(window), 0, seat, press);
}
// The sides that can be dragged now: none of a maximized window, and in one half of the screen only the free one.
int32_t vein_window_sides(void) { return vein_window_bare() ? (int32_t)sides : 0; }
void vein_window_resize(int32_t side) {
    if (window && seat) wl_proxy_marshal_flags(window, RESIZE, NULL, wl_proxy_get_version(window), 0, seat, press, (uint32_t)side);
}

// Shows the pointer for a side or a corner, or the usual one for 0.
void vein_window_point(int32_t side) {
    // In cursor-shape-v1.xml.
    static const uint32_t shape[ALL + 1] = {
        [0] = 1, [RIGHT] = 18, [TOP] = 19, [TOP | RIGHT] = 20, [TOP | LEFT] = 21, [BOTTOM] = 22,
        [BOTTOM | RIGHT] = 23, [BOTTOM | LEFT] = 24, [LEFT] = 25,
    };
    if (side == shown || side < 0 || side > ALL || !shape[side] || !pointer_shape) return;
    wl_proxy_marshal_flags(pointer_shape, SET_SHAPE, NULL, 1, 0, enter, shape[side]);
    shown = side;
}
void vein_window_hide(void) { if (window) request(SET_MINIMIZED); }
void vein_window_zoom(void) { if (window) request(maximized ? UNSET_MAXIMIZED : SET_MAXIMIZED); }
#else
uint32_t vein_key_presses(void) { return 0; }
int32_t vein_window_bare(void) { return 0; }
void vein_window_move(void) {}
int32_t vein_window_sides(void) { return 0; }
void vein_window_resize(int32_t side) { (void)side; }
void vein_window_point(int32_t side) { (void)side; }
void vein_window_hide(void) {}
void vein_window_zoom(void) {}
#endif
