// What changed_area.c and the graphics layer know of each other.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#pragma GCC visibility push(hidden)
// A stretch of rows, from a top to a bottom in pixels.
struct Rows { int32_t top, bottom; };
void rows_new_images(void);
bool rows_to_draw(int image, struct Rows *rows);
void rows_drawing(int image);
void rows_shown(int image);
const int32_t *rows_changed(size_t *bands);
void rows_were_used(void);
bool rows_promised(void);

// In vulkan_window.c. The image that waits for the next frame, or -1, and a request to get one ready.
int vulkan_waiting_image(void);
void vulkan_next_image(void);
// In vulkan_draw.c.
void vulkan_free_old(void);
#pragma GCC visibility pop
