// Lets Vein choose the colour that `ui` clears the window to. Clearing costs the graphics card nothing,
// while filling the whole window takes about half a millisecond on a slow one. `ui` always clears to its
// own light or dark grey, and vulkan_draw.c takes this colour instead. On a Mac, Vein fills the window
// itself.
// Blood: hemocyte/.github#39.
#include <stdint.h>
#if defined(__linux__)
#include <math.h>
#include <stdbool.h>
#include <string.h>

__attribute__((visibility("hidden"))) bool chosen_clear_color(float out[4]);

static int32_t chosen = -1;
static float color[4];

static float linear(int32_t c) {
    double s = (c & 255) / 255.0;
    return (float)(s <= 0.04045 ? s / 12.92 : pow((s + 0.055) / 1.055, 2.4));
}

// In linear light. False, and nothing changed, when Vein chose none.
bool chosen_clear_color(float out[4]) {
    if (chosen < 0) return false;
    memcpy(out, color, sizeof color);
    return true;
}

// The colour as 0xrrggbb. Returns 1 when the next frames start with it, and 0 when that isn't possible.
int32_t vein_clear_to(int32_t rgb) {
    if (rgb != chosen) {
        color[0] = linear(rgb >> 16);
        color[1] = linear(rgb >> 8);
        color[2] = linear(rgb);
        color[3] = 1;
    }
    chosen = rgb;
    return 1;
}
#else
int32_t vein_clear_to(int32_t rgb) { (void)rgb; return 0; }
#endif
