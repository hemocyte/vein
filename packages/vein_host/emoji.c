// Draws an emoji from the colour font of the system. `ui` can do that too, but in a pane an emoji of one cell
// covers the next letter, and ⚡ is a letter when the font has one.
// Blood: hemocyte/.github#34.
#include <stdint.h>
#include <stddef.h>
#if defined(__linux__)
#include <fontconfig/fontconfig.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include <hb-ft.h>
#include <math.h>
#include <stdbool.h>
#include <string.h>

static FT_Face face;
static hb_font_t *shaper;

// Opens the font the first time. The start of Vein must not wait for it.
static bool open_font(void) {
    static bool tried;
    if (tried) return shaper != NULL;
    tried = true;
    FT_Library library;
    FcPattern *wanted = FcPatternCreate();
    if (!wanted || FT_Init_FreeType(&library) != 0) return false;
    FcPatternAddString(wanted, FC_FAMILY, (const FcChar8 *)"emoji");
    FcPatternAddBool(wanted, FC_COLOR, FcTrue);
    FcResult result;
    FcPattern *found = FcFontMatch(NULL, wanted, &result);
    FcPatternDestroy(wanted);
    if (!found) return false;
    FcChar8 *file;
    FcBool colour = FcFalse;
    int index = 0;
    FcPatternGetBool(found, FC_COLOR, 0, &colour);
    FcPatternGetInteger(found, FC_INDEX, 0, &index);
    if (colour && FcPatternGetString(found, FC_FILE, 0, &file) == FcResultMatch && FT_New_Face(library, (const char *)file, index, &face) == 0) {
        // Most of these fonts hold pictures of one size.
        int largest = 0;
        for (int i = 1; i < face->num_fixed_sizes; i++) if (face->available_sizes[i].height > face->available_sizes[largest].height) largest = i;
        const bool sized = face->num_fixed_sizes ? FT_Select_Size(face, largest) == 0 : FT_Set_Pixel_Sizes(face, 0, 128) == 0;
        if (sized) shaper = hb_ft_font_create(face, NULL);
    }
    FcPatternDestroy(found);
    return shaper != NULL;
}

// For signs.c, which draws one of them among letters. The glyph of a sign, or 0.
__attribute__((visibility("hidden"))) FT_UInt vein_emoji_glyph(FT_ULong sign) {
    hb_codepoint_t glyph;
    return open_font() && hb_font_get_nominal_glyph(shaper, (hb_codepoint_t)sign, &glyph) ? glyph : 0;
}

// Whether this is the same font, opened by `ui`. It asks Fontconfig the same question.
__attribute__((visibility("hidden"))) bool vein_is_emoji_font(FT_Face other) {
    return open_font() && other != face && face->family_name && other->family_name && strcmp(face->family_name, other->family_name) == 0;
}

// The picture of a glyph, or NULL.
__attribute__((visibility("hidden"))) const FT_Bitmap *vein_emoji_picture(FT_UInt glyph) {
    if (!glyph || FT_Load_Glyph(face, glyph, FT_LOAD_COLOR) != 0) return NULL;
    if (face->glyph->format != FT_GLYPH_FORMAT_BITMAP && FT_Render_Glyph(face->glyph, FT_RENDER_MODE_NORMAL) != 0) return NULL;
    const FT_Bitmap *b = &face->glyph->bitmap;
    return b->pixel_mode == FT_PIXEL_MODE_BGRA && b->width && b->rows && b->pitch > 0 ? b : NULL;
}

// The picture of an emoji, which can be several characters that the font joins into one, or NULL.
static const FT_Bitmap *picture_of(const uint8_t *text, size_t len) {
    hb_buffer_t *buffer = hb_buffer_create();
    hb_buffer_add_utf8(buffer, (const char *)text, (int)len, 0, (int)len);
    hb_buffer_set_flags(buffer, HB_BUFFER_FLAG_REMOVE_DEFAULT_IGNORABLES);
    hb_buffer_guess_segment_properties(buffer);
    hb_shape(shaper, buffer, NULL, 0);
    unsigned count;
    const hb_glyph_info_t *glyphs = hb_buffer_get_glyph_infos(buffer, &count);
    // When the font doesn't know how to join them, the first one has to do.
    const unsigned glyph = count ? glyphs[0].codepoint : 0;
    hb_buffer_destroy(buffer);
    return vein_emoji_picture(glyph);
}

// Makes the picture `w` by `h` pixels large at `out`, in rows of `across`. Each new pixel is the
// average of what it covers.
static void shrink(const FT_Bitmap *from, int w, int h, uint8_t *out, size_t across) {
    const float step_x = (float)from->width / (float)w, step_y = (float)from->rows / (float)h;
    for (int y = 0; y < h; y++) {
        const float top = (float)y * step_y, bottom = top + step_y;
        for (int x = 0; x < w; x++) {
            const float left = (float)x * step_x, right = left + step_x;
            float sum[4] = { 0 }, area = 0;
            for (int row = (int)top; row < (int)from->rows && (float)row < bottom; row++) {
                const float high = fminf(bottom, (float)row + 1) - fmaxf(top, (float)row);
                const uint8_t *line = from->buffer + (ptrdiff_t)row * from->pitch;
                for (int column = (int)left; column < (int)from->width && (float)column < right; column++) {
                    const float part = high * (fminf(right, (float)column + 1) - fmaxf(left, (float)column));
                    for (int c = 0; c < 4; c++) sum[c] += part * (float)line[4 * column + c];
                    area += part;
                }
            }
            // FreeType has blue first and the colours multiplied by the opacity. `ui` wants neither.
            uint8_t *pixel = out + 4 * ((size_t)y * across + (size_t)x);
            if (!(area > 0) || !(sum[3] > 0)) continue;
            for (int c = 0; c < 3; c++) pixel[c] = (uint8_t)fminf(255.0f, 255.0f * sum[2 - c] / sum[3] + 0.5f);
            pixel[3] = (uint8_t)(sum[3] / area + 0.5f);
        }
    }
}

// Draws an emoji into a square of `side` pixels at `x`, `y` in `pixels`, which has rows of `across`
// empty pixels. Returns 0 when the computer has no colour picture of it.
int32_t vein_draw_emoji(const uint8_t *text, size_t len, uint8_t *pixels, size_t bytes, int32_t across, int32_t x, int32_t y, int32_t side) {
    if (!len || len > 256 || side < 1 || x < 0 || y < 0 || x + side > across) return 0;
    if (((size_t)y + (size_t)side) * (size_t)across * 4 > bytes || !open_font()) return 0;
    const FT_Bitmap *picture = picture_of(text, len);
    if (!picture) return 0;
    const float scale = (float)side / fmaxf((float)picture->width, (float)picture->rows);
    int w = (int)lroundf((float)picture->width * scale), h = (int)lroundf((float)picture->rows * scale);
    if (w < 1) w = 1;
    if (h < 1) h = 1;
    const size_t start = (size_t)(y + (side - h) / 2) * (size_t)across + (size_t)(x + (side - w) / 2);
    shrink(picture, w, h, pixels + 4 * start, (size_t)across);
    return 1;
}
#else
int32_t vein_draw_emoji(const uint8_t *text, size_t len, uint8_t *pixels, size_t bytes, int32_t across, int32_t x, int32_t y, int32_t side) {
    (void)text; (void)len; (void)pixels; (void)bytes; (void)across; (void)x; (void)y; (void)side;
    return 0;
}
#endif
