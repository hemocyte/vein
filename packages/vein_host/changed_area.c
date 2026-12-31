// Knows which rows of the window changed, and which are out of date in each of its images. So a frame
// draws only those, and the graphics driver hears about them. The window has a few images that take
// turns, and the one that comes next was last on the screen some frames ago. It misses what changed
// since then. vulkan_window.c and vulkan_draw.c ask here.
// Blood: hemocyte/.github#39. `ui` marks the whole window as changed.
#include <stddef.h>
#include <stdint.h>
#if defined(__linux__)
#include "changed_area.h"
#include <stdlib.h>
#include <string.h>

#define IMAGES 16
#define BANDS 256
// What changed since an image was drawn. Not known means all of it.
static struct { bool known; struct Rows rows; } stale[IMAGES];
// A top and a height for each stretch that changes with the next frame. None is the whole window.
static int32_t bands[2 * BANDS];
static size_t band_count;
static bool used, promised;

// One stretch that holds both.
static struct Rows join(struct Rows a, struct Rows b) {
    if (a.top >= a.bottom) return b;
    if (b.top >= b.bottom) return a;
    return (struct Rows){ a.top < b.top ? a.top : b.top, a.bottom > b.bottom ? a.bottom : b.bottom };
}

static bool all_changed(struct Rows *rows) {
    *rows = (struct Rows){ 0, 0 };
    for (size_t i = 0; i < band_count; i++) *rows = join(*rows, (struct Rows){ bands[2 * i], bands[2 * i] + bands[2 * i + 1] });
    return rows->top >= rows->bottom;
}

void rows_new_images(void) { memset(stale, 0, sizeof stale); }

// The rows to draw in this image for the next frame. False when that is the whole window.
bool rows_to_draw(int image, struct Rows *rows) {
    // For changed.sh, which compares with a Vein that draws everything.
    static int draw_all = -1;
    if (draw_all < 0) draw_all = getenv("VEIN_DRAW_ALL") != NULL;
    if (draw_all || !stale[image].known || all_changed(rows)) return false;
    *rows = join(*rows, stale[image].rows);
    return true;
}

// From here on the image has no picture that can be kept, until it is shown.
void rows_drawing(int image) { stale[image].known = false; }

// The image is on its way to the screen, so all others miss what changed with it.
void rows_shown(int image) {
    struct Rows rows;
    const bool all = all_changed(&rows);
    for (int i = 0; i < IMAGES; i++) {
        stale[i].known = stale[i].known && !all;
        stale[i].rows = join(stale[i].rows, rows);
    }
    stale[image].known = true;
    stale[image].rows = (struct Rows){ 0, 0 };
}

const int32_t *rows_changed(size_t *count) { *count = band_count; return bands; }
void rows_were_used(void) { used = true; }
bool rows_promised(void) { return promised; }

// The rows for the next frame: a top and a height in pixels for each band. None is the whole window.
void vein_changed_rows(const int32_t *rows, size_t len) {
    band_count = len / 2 <= BANDS ? len / 2 : 0;
    memcpy(bands, rows, band_count * 2 * sizeof *bands);
    promised = used = false;
}

// Forgets the rows. Returns 1 when the driver got them.
int32_t vein_changed_rows_done(void) {
    const bool were = used;
    vein_changed_rows(bands, 0);
    return were;
}

// Gets the image for the next frame as soon as the last one is on its way, so that a key press doesn't
// wait for that.
void vein_next_image(void) { vulkan_next_image(); }

// A frame frees what the ones before it left behind, such as the memory that a large picture came in.
// While nothing is drawn, this does it.
void vein_free_old(void) { vulkan_free_old(); }

// Which rows the next frame draws, after `vein_changed_rows`: a top and a bottom in pixels. Returns 0 when
// that is the whole window. After another answer the frame only fits the image that waits for it. When
// that one goes away, `ui` gets none, and Vein makes a whole frame.
int32_t vein_rows_to_draw(int32_t *rows, size_t len) {
    const int image = vulkan_waiting_image();
    struct Rows found;
    promised = len == 2 && image >= 0 && rows_to_draw(image, &found);
    if (!promised) return 0;
    rows[0] = found.top;
    rows[1] = found.bottom;
    return 1;
}
#else
void vein_next_image(void) {}
void vein_free_old(void) {}
int32_t vein_rows_to_draw(int32_t *rows, size_t len) { (void)rows; (void)len; return 0; }
void vein_changed_rows(const int32_t *rows, size_t len) { (void)rows; (void)len; }
int32_t vein_changed_rows_done(void) { return 0; }
#endif
