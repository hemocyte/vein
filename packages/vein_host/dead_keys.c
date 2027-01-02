// Types both signs when a dead key is followed by a key that it can't be combined with, so that a dead
// ~ and then / give ~/ as on a Mac. `ui` would type nothing at all. And remembers which sign a key gives with
// Shift: `ui` reports Ctrl+Shift with the sign that the key gives alone, and a shortcut such as Ctrl+/ needs
// Shift on some keyboards.
// Blood: `ui` does both on purpose. Other programs under X11 drop the two signs too, and terminals want the
// sign without Shift.
#if defined(__linux__)
#define _GNU_SOURCE
#endif
#include <stdint.h>
#if defined(__linux__)
#include <dlfcn.h>
#include <pthread.h>
#include <stdbool.h>
#include <string.h>
#include <xkbcommon/xkbcommon-compose.h>

// These replace the functions of the same name in libxkbcommon, for `ui` in Vein only.
#define INSTEAD_OF(name) __asm__(name) __attribute__((visibility("hidden")))
enum xkb_compose_feed_result feed(struct xkb_compose_state *, xkb_keysym_t) INSTEAD_OF("xkb_compose_state_feed");
enum xkb_compose_status status_of(struct xkb_compose_state *) INSTEAD_OF("xkb_compose_state_get_status");
int text_of(struct xkb_compose_state *, char *, size_t) INSTEAD_OF("xkb_compose_state_get_utf8");
void reset(struct xkb_compose_state *) INSTEAD_OF("xkb_compose_state_reset");
xkb_keysym_t key_of_press(struct xkb_state *, xkb_keycode_t) INSTEAD_OF("xkb_state_key_get_one_sym");

static struct {
    enum xkb_compose_feed_result (*feed)(struct xkb_compose_state *, xkb_keysym_t);
    enum xkb_compose_status (*status)(struct xkb_compose_state *);
    int (*text)(struct xkb_compose_state *, char *, size_t);
    void (*reset)(struct xkb_compose_state *);
    xkb_keysym_t (*key_of_press)(struct xkb_state *, xkb_keycode_t);
} real;
static pthread_once_t once = PTHREAD_ONCE_INIT;

// The keys of the sequence so far, and what a broken one types. There is one keyboard.
static xkb_keysym_t first;
static int count;
static char both[32];

static void find_real(void) {
    *(void **)&real.feed = dlsym(RTLD_NEXT, "xkb_compose_state_feed");
    *(void **)&real.status = dlsym(RTLD_NEXT, "xkb_compose_state_get_status");
    *(void **)&real.text = dlsym(RTLD_NEXT, "xkb_compose_state_get_utf8");
    *(void **)&real.reset = dlsym(RTLD_NEXT, "xkb_compose_state_reset");
    *(void **)&real.key_of_press = dlsym(RTLD_NEXT, "xkb_state_key_get_one_sym");
}

// What the keys give with Shift, for `vein_with_shift`. Two keys rarely share a place, and then the last one counts.
static struct { uint32_t plain, shifted; } signs[256];

xkb_keysym_t key_of_press(struct xkb_state *state, xkb_keycode_t key) {
    pthread_once(&once, find_real);
    const xkb_keysym_t sym = real.key_of_press(state, key);
    const xkb_layout_index_t layout = xkb_state_key_get_layout(state, key);
    const xkb_keysym_t *plain;
    if (layout == XKB_LAYOUT_INVALID || xkb_state_key_get_level(state, key, layout) != 1) return sym;
    if (xkb_keymap_key_get_syms_by_level(xkb_state_get_keymap(state), key, layout, 0, &plain) != 1) return sym;
    const uint32_t sign = xkb_keysym_to_utf32(*plain);
    signs[sign % 256].plain = sign;
    signs[sign % 256].shifted = xkb_keysym_to_utf32(sym);
    return sym;
}

int32_t vein_with_shift(int32_t sign) {
    const uint32_t plain = (uint32_t)sign;
    return signs[plain % 256].plain == plain ? (int32_t)signs[plain % 256].shifted : 0;
}

// The sign on the dead key, which is what it gives with the space bar.
static size_t sign_of(struct xkb_compose_state *state, xkb_keysym_t dead, char *out, size_t room) {
    struct xkb_compose_state *own = xkb_compose_state_new(xkb_compose_state_get_compose_table(state), XKB_COMPOSE_STATE_NO_FLAGS);
    if (!own) return 0;
    real.feed(own, dead);
    real.feed(own, XKB_KEY_space);
    int n = real.status(own) == XKB_COMPOSE_COMPOSED ? real.text(own, out, room) : 0;
    xkb_compose_state_unref(own);
    return n > 0 && (size_t)n < room ? (size_t)n : 0;
}

enum xkb_compose_feed_result feed(struct xkb_compose_state *state, xkb_keysym_t key) {
    pthread_once(&once, find_real);
    enum xkb_compose_feed_result result = real.feed(state, key);
    if (result != XKB_COMPOSE_FEED_ACCEPTED) return result;
    both[0] = '\0';
    enum xkb_compose_status status = real.status(state);
    if (status == XKB_COMPOSE_COMPOSING) {
        if (count++ == 0) first = key;
        return result;
    }
    // Every dead key has its keysym in this range. Enter and the arrows type nothing, so they get no sign.
    const bool dead = count == 1 && first >= XKB_KEY_dead_grave && first <= 0xfe9f;
    count = 0;
    if (status != XKB_COMPOSE_CANCELLED || !dead || xkb_keysym_to_utf32(key) <= ' ') return result;
    size_t n = sign_of(state, first, both, sizeof both / 2);
    if (n) xkb_keysym_to_utf8(key, both + n, sizeof both - n);
    return result;
}

enum xkb_compose_status status_of(struct xkb_compose_state *state) {
    return both[0] ? XKB_COMPOSE_COMPOSED : real.status(state);
}

int text_of(struct xkb_compose_state *state, char *out, size_t room) {
    if (!both[0]) return real.text(state, out, room);
    const size_t n = strlen(both);
    if (room) {
        const size_t some = n < room ? n : room - 1;
        memcpy(out, both, some);
        out[some] = '\0';
    }
    return (int)n;
}

void reset(struct xkb_compose_state *state) {
    pthread_once(&once, find_real);
    both[0] = '\0';
    count = 0;
    real.reset(state);
}

void vein_hold_repeats(void) {}
#else
#include <CoreFoundation/CoreFoundation.h>
#include <objc/message.h>
#include <objc/runtime.h>

int32_t vein_with_shift(int32_t sign) { (void)sign; return 0; }

// Once `ui` lets macOS make the text, a held letter would open a list of letters with accents. This only changes
// the default of this program, so what the user chose for all programs still counts.
void vein_hold_repeats(void) {
    const void *key = CFSTR("ApplePressAndHoldEnabled"), *value = kCFBooleanFalse;
    CFDictionaryRef defaults = CFDictionaryCreate(NULL, &key, &value, 1, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    if (!defaults) return;
    id user = ((id (*)(id, SEL))objc_msgSend)((id)objc_getClass("NSUserDefaults"), sel_registerName("standardUserDefaults"));
    ((void (*)(id, SEL, CFDictionaryRef))objc_msgSend)(user, sel_registerName("registerDefaults:"), defaults);
    CFRelease(defaults);
}
#endif
