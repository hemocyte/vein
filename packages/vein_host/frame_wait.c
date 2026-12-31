// Blood: hemocyte/.github#39.
// Says whether the compositor is ready for the next frame. `ui` asks it to be told, but keeps the
// answer to itself, and showing a frame too early makes it wait up to 17 ms. Nothing is read from the
// shell in that time, and while text pours in that was a third of all time.
//
// For the question `ui` makes a callback, and it destroys that when the answer is there or the frame
// didn't go out. These two functions replace the ones in libwayland-client for Vein's own code, to see
// both. They are hidden, so that the graphics driver, which has callbacks of its own, gets the real ones.
#if defined(__linux__)
#define _GNU_SOURCE
#endif
#include <stdint.h>
#if defined(__linux__)
#include <dlfcn.h>
#include <stdatomic.h>
#include <string.h>
#include <wayland-client-core.h>

#define HIDDEN __attribute__((visibility("hidden")))

// In window_frame.c.
HIDDEN void (**vein_listener(struct wl_proxy *proxy, void (**listener)(void)))(void);
HIDDEN void vein_connection_closes(void);

static _Atomic(struct wl_proxy *) callback;

HIDDEN int wl_proxy_add_listener(struct wl_proxy *proxy, void (**listener)(void), void *data) {
    static int (*_Atomic real)(struct wl_proxy *, void (**)(void), void *);
    if (!real) real = (int (*)(struct wl_proxy *, void (**)(void), void *))dlsym(RTLD_NEXT, "wl_proxy_add_listener");
    if (strcmp(wl_proxy_get_class(proxy), "wl_callback") == 0) callback = proxy;
    return real(proxy, vein_listener(proxy, listener), data);
}

HIDDEN void wl_proxy_destroy(struct wl_proxy *proxy) {
    static void (*_Atomic real)(struct wl_proxy *);
    if (!real) real = (void (*)(struct wl_proxy *))dlsym(RTLD_NEXT, "wl_proxy_destroy");
    if (callback == proxy) callback = NULL;
    if (strcmp(wl_proxy_get_class(proxy), "wl_registry") == 0) vein_connection_closes();
    real(proxy);
}

// 1 while the last frame is not on the screen yet. The answer arrives like any other event. Always 0
// under X11.
int32_t vein_frame_waits(void) { return callback != NULL; }
#else
int32_t vein_frame_waits(void) { return 0; }
#endif
