// One lasting virtual keyboard and mouse, driven by lines on standard input:
//   type TEXT    press the keys of TEXT        key ctrl+shift+d    press a chord
//   hold ctrl+shift+w    press a chord and keep it down for a second, so that it repeats
//   press-mods ctrl+shift | release-mods ctrl+shift    hold them while clicking, not while typing
//   move X Y     move the pointer              down | up           left mouse button
//   scroll N     N wheel steps, down is > 0    sleep MS            wait
// The layout is the American one, or the one in VEIN_LAYOUT, such as dk. A chord takes the names of
// xkbcommon, so "key dead_tilde" presses that dead key.
// Prints "ok" after each line, so a script can wait for it.
#define _GNU_SOURCE
#include <locale.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>
#include <wchar.h>
#include <wayland-client.h>
#include <xkbcommon/xkbcommon.h>
#include "virtual-keyboard.h"
#include "virtual-pointer.h"

enum { WIDTH = 1920, HEIGHT = 1080, KEY_GAP_US = 4000 };
static struct wl_display *dpy;
static struct wl_seat *seat;
static struct zwp_virtual_keyboard_manager_v1 *keyboards;
static struct zwlr_virtual_pointer_manager_v1 *pointers;
static struct zwp_virtual_keyboard_v1 *kb;
static struct zwlr_virtual_pointer_v1 *ptr;
static struct xkb_keymap *keymap;

static uint32_t now(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint32_t)(t.tv_sec * 1000 + t.tv_nsec / 1000000);
}

static void on_global(void *d, struct wl_registry *r, uint32_t id, const char *name, uint32_t v) {
    (void)d; (void)v;
    if (!strcmp(name, "wl_seat")) seat = wl_registry_bind(r, id, &wl_seat_interface, 1);
    if (!strcmp(name, "zwp_virtual_keyboard_manager_v1")) keyboards = wl_registry_bind(r, id, &zwp_virtual_keyboard_manager_v1_interface, 1);
    if (!strcmp(name, "zwlr_virtual_pointer_manager_v1")) pointers = wl_registry_bind(r, id, &zwlr_virtual_pointer_manager_v1_interface, 1);
}
static void on_gone(void *d, struct wl_registry *r, uint32_t id) { (void)d; (void)r; (void)id; }
static const struct wl_registry_listener registry_events = { on_global, on_gone };

static uint32_t mod_bit(const char *name) {
    static const struct { const char *name, *xkb; } mods[] = {
        { "ctrl", XKB_MOD_NAME_CTRL }, { "shift", XKB_MOD_NAME_SHIFT }, { "alt", XKB_MOD_NAME_ALT }, { "super", XKB_MOD_NAME_LOGO }, { "altgr", "Mod5" },
    };
    for (size_t i = 0; i < 5; i++)
        if (!strcmp(name, mods[i].name)) return 1u << xkb_keymap_mod_get_index(keymap, mods[i].xkb);
    return 0;
}

// The Shift and Ctrl keys themselves, as a real keyboard sends them.
static void hold_mods(uint32_t mods, int down) {
    static const struct { const char *name; uint32_t code; } keys[] = { { "ctrl", 29 }, { "shift", 42 }, { "alt", 56 }, { "super", 125 }, { "altgr", 100 } };
    for (int i = 0; i < 5; i++) if (mods & mod_bit(keys[i].name)) zwp_virtual_keyboard_v1_key(kb, now(), keys[i].code, down);
    zwp_virtual_keyboard_v1_modifiers(kb, down ? mods : 0, 0, 0, 0);
}

// What to hold for a level of a key, without Caps Lock.
static uint32_t mods_for(xkb_keycode_t key, xkb_level_index_t level) {
    xkb_mod_mask_t masks[16];
    size_t n = xkb_keymap_key_get_mods_for_level(keymap, key, 0, level, masks, 16);
    const uint32_t lock = 1u << xkb_keymap_mod_get_index(keymap, XKB_MOD_NAME_CAPS);
    for (size_t i = 0; i < n; i++) if (!(masks[i] & lock)) return masks[i];
    return 0;
}

// Presses the key that gives `sym`, with Shift and AltGr when the layout needs them.
static void press(xkb_keysym_t sym, uint32_t mods, useconds_t held_us) {
    for (int level = 0; level < 4; level++) {
        for (xkb_keycode_t k = xkb_keymap_min_keycode(keymap); k <= xkb_keymap_max_keycode(keymap); k++) {
            const xkb_keysym_t *syms;
            if (xkb_keymap_key_get_syms_by_level(keymap, k, 0, level, &syms) != 1 || syms[0] != sym) continue;
            mods |= mods_for(k, level);
            hold_mods(mods, 1);
            zwp_virtual_keyboard_v1_key(kb, now(), k - 8, 1);
            wl_display_roundtrip(dpy);
            usleep(held_us);
            zwp_virtual_keyboard_v1_key(kb, now(), k - 8, 0);
            hold_mods(mods, 0);
            wl_display_roundtrip(dpy);
            usleep(KEY_GAP_US);
            return;
        }
    }
    fprintf(stderr, "drive: no key for symbol %u\n", sym);
    exit(1);
}

static uint32_t mods_of(char *text) {
    uint32_t mods = 0;
    for (char *save, *part = strtok_r(text, "+", &save); part; part = strtok_r(NULL, "+", &save)) mods |= mod_bit(part);
    return mods;
}

static void chord(char *text, useconds_t held_us) {
    uint32_t mods = 0;
    char *save, *part = strtok_r(text, "+", &save), *next;
    for (; (next = strtok_r(NULL, "+", &save)); part = next) mods |= mod_bit(part);
    press(xkb_keysym_from_name(part, XKB_KEYSYM_NO_FLAGS), mods, held_us);
}

int main(void) {
    setlocale(LC_CTYPE, "C.UTF-8");
    dpy = wl_display_connect(NULL);
    if (!dpy) return 2;
    wl_registry_add_listener(wl_display_get_registry(dpy), &registry_events, NULL);
    wl_display_roundtrip(dpy);
    if (!seat || !keyboards || !pointers) { fprintf(stderr, "drive: the compositor lacks virtual input\n"); return 2; }

    const char *layout = getenv("VEIN_LAYOUT");
    struct xkb_rule_names names = { .layout = layout ? layout : "us" };
    keymap = xkb_keymap_new_from_names(xkb_context_new(0), &names, 0);
    char *map = xkb_keymap_get_as_string(keymap, XKB_KEYMAP_FORMAT_TEXT_V1);
    int fd = memfd_create("keymap", 0);
    if (write(fd, map, strlen(map) + 1) < 0) return 2;
    kb = zwp_virtual_keyboard_manager_v1_create_virtual_keyboard(keyboards, seat);
    zwp_virtual_keyboard_v1_keymap(kb, 1, fd, strlen(map) + 1);
    ptr = zwlr_virtual_pointer_manager_v1_create_virtual_pointer(pointers, seat);
    wl_display_roundtrip(dpy);
    // Programs can miss a key that comes together with the new keyboard.
    usleep(300000);
    setvbuf(stdout, NULL, _IOLBF, 0);

    char line[4096];
    while (fgets(line, sizeof line, stdin)) {
        line[strcspn(line, "\n")] = 0;
        char *rest = strchr(line, ' ');
        if (rest) *rest++ = 0; else rest = line + strlen(line);
        unsigned x = 0, y = 0;
        if (!strcmp(line, "type")) {
            wchar_t letters[sizeof line];
            size_t n = mbstowcs(letters, rest, sizeof line);
            for (size_t i = 0; n != (size_t)-1 && i < n; i++) press(xkb_utf32_to_keysym(letters[i]), 0, KEY_GAP_US);
        } else if (!strcmp(line, "key")) {
            chord(rest, KEY_GAP_US);
        } else if (!strcmp(line, "hold")) {
            chord(rest, 1000000);
        } else if (!strcmp(line, "press-mods") || !strcmp(line, "release-mods")) {
            hold_mods(mods_of(rest), line[0] == 'p');
        } else if (!strcmp(line, "move") && sscanf(rest, "%u %u", &x, &y) == 2) {
            zwlr_virtual_pointer_v1_motion_absolute(ptr, now(), x, y, WIDTH, HEIGHT);
            zwlr_virtual_pointer_v1_frame(ptr);
        } else if (!strcmp(line, "down") || !strcmp(line, "up")) {
            // BTN_LEFT, or BTN_RIGHT for "down right".
            zwlr_virtual_pointer_v1_button(ptr, now(), strcmp(rest, "right") ? 0x110 : 0x111, !strcmp(line, "down"));
            zwlr_virtual_pointer_v1_frame(ptr);
        } else if (!strcmp(line, "scroll")) {
            int steps = atoi(rest);
            zwlr_virtual_pointer_v1_axis_source(ptr, 0);
            zwlr_virtual_pointer_v1_axis_discrete(ptr, now(), 0, wl_fixed_from_int(15 * steps), steps);
            zwlr_virtual_pointer_v1_frame(ptr);
        } else if (!strcmp(line, "sleep")) {
            usleep(1000 * atoi(rest));
        } else {
            fprintf(stderr, "drive: unknown command %s\n", line);
            return 1;
        }
        wl_display_roundtrip(dpy);
        puts("ok");
    }
    return 0;
}
