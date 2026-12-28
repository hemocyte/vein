// Passes the rows that changed to our wgpu-native, which draws only those and hands them to the
// graphics driver with the frame. See tools/wgpu-native.patch and tools/wgpu-partial-draw.patch.
#include <stddef.h>
#include <stdint.h>
#if defined(__linux__)
// Weak, so that Vein still builds with the official wgpu-native. The whole window counts as changed
// then.
__attribute__((weak)) int32_t veinSetChangedRows(const int32_t *rows, size_t count);

// The rows for the next present: a top and a height in pixels for each band. None is the whole window.
void vein_changed_rows(const int32_t *rows, size_t len) {
    if (veinSetChangedRows) veinSetChangedRows(rows, len);
}

// Forgets the rows. Returns 1 when the driver got them.
int32_t vein_changed_rows_done(void) {
    return veinSetChangedRows ? veinSetChangedRows(NULL, 0) : 0;
}

__attribute__((weak)) void veinNextImage(void);

// Gets the image for the next frame ready. See tools/wgpu-waiting-image.patch.
void vein_next_image(void) {
    if (veinNextImage) veinNextImage();
}

__attribute__((weak)) int32_t veinRowsToDraw(int32_t *top, int32_t *bottom);

// Which rows the next present draws, after vein_changed_rows: a top and a bottom in pixels. Returns 0
// when that is the whole window.
int32_t vein_rows_to_draw(int32_t *rows, size_t len) {
    return veinRowsToDraw && len == 2 ? veinRowsToDraw(&rows[0], &rows[1]) : 0;
}
#else
void vein_next_image(void) {}
int32_t vein_rows_to_draw(int32_t *rows, size_t len) { (void)rows; (void)len; return 0; }
void vein_changed_rows(const int32_t *rows, size_t len) { (void)rows; (void)len; }
int32_t vein_changed_rows_done(void) { return 0; }
#endif
