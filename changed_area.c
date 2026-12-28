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
#else
void vein_changed_rows(const int32_t *rows, size_t len) { (void)rows; (void)len; }
int32_t vein_changed_rows_done(void) { return 0; }
#endif
