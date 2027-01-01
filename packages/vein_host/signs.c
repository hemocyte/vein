// Finds the signs that the font lacks in the other fonts of the system. `ui` looks in one more font only,
// and shows a box for what that one lacks too. On a Mac `ui` asks the system, which knows all fonts.
// Blood: hemocyte/.github#36.
#if defined(__linux__)
#define _GNU_SOURCE
#endif
#include <stdint.h>
#include <stddef.h>
#if defined(__linux__)
#include <dlfcn.h>
#include <fontconfig/fontconfig.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include <hb-ft.h>
#include <math.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

// A font has fewer glyphs than this. A higher number is a glyph of another font, and the part above says
// which. `ui` keeps 24 bits of it.
enum { GLYPHS = 0x10000, OTHERS = 254, EMOJI = 255 };

// In emoji.c.
FT_UInt vein_emoji_glyph(FT_ULong sign) __attribute__((visibility("hidden")));
const FT_Bitmap *vein_emoji_picture(FT_UInt glyph) __attribute__((visibility("hidden")));
bool vein_is_emoji_font(FT_Face face) __attribute__((visibility("hidden")));

static struct {
    FT_UInt (*glyph_of)(FT_Face, FT_ULong);
    FT_Error (*load)(FT_Face, FT_UInt, FT_Int32);
    void (*shape)(hb_font_t *, hb_buffer_t *, const hb_feature_t *, unsigned);
    FcBool (*substitute)(FcConfig *, FcPattern *, FcMatchKind);
    void (*defaults)(FcPattern *);
} real;

static void find_real(void) {
    *(void **)&real.glyph_of = dlsym(RTLD_NEXT, "FT_Get_Char_Index");
    *(void **)&real.load = dlsym(RTLD_NEXT, "FT_Load_Glyph");
    *(void **)&real.shape = dlsym(RTLD_NEXT, "hb_shape");
    // fast_start.c has its own versions of these two, which do nothing.
    *(void **)&real.substitute = dlsym(RTLD_NEXT, "FcConfigSubstitute");
    *(void **)&real.defaults = dlsym(RTLD_NEXT, "FcDefaultSubstitute");
}
static pthread_once_t once = PTHREAD_ONCE_INIT;

// Every font of the system, the best one for text in the user's language first. Read at the first missing
// sign, so that the start doesn't wait for it.
static FcFontSet *all;
static FT_Library library;
// The fonts that a sign was found in. `from` is the place in `all`.
static struct { int from; FT_Face face; hb_font_t *shaper; } others[OTHERS];
static int count;

static void find_fonts(void) {
    static bool tried;
    if (tried) return;
    tried = true;
    FcPattern *wanted = FcPatternCreate();
    if (!wanted || FT_Init_FreeType(&library) != 0) return;
    FcPatternAddString(wanted, FC_FAMILY, (const FcChar8 *)"monospace");
    real.substitute(NULL, wanted, FcMatchPattern);
    real.defaults(wanted);
    FcResult result;
    all = FcFontSort(NULL, wanted, FcFalse, NULL, &result);
    FcPatternDestroy(wanted);
}

// The number in `others` of a font, which is opened when it is new, or -1.
static int open_other(int from) {
    for (int i = 0; i < count; i++) if (others[i].from == from) return others[i].face ? i : -1;
    if (count == OTHERS) return -1;
    others[count].from = from;
    FcChar8 *file;
    int index = 0;
    FcPatternGetInteger(all->fonts[from], FC_INDEX, 0, &index);
    if (FcPatternGetString(all->fonts[from], FC_FILE, 0, &file) != FcResultMatch || FT_New_Face(library, (const char *)file, index, &others[count].face) != 0)
        others[count].face = NULL;
    return others[count++].face ? count - 1 : -1;
}

static bool is(const FcPattern *font, const char *what) {
    FcBool yes = FcFalse;
    return FcPatternGetBool(font, what, 0, &yes) == FcResultMatch && yes;
}

static bool is_icon_font(const FcPattern *font) {
    FcChar8 *name;
    return FcPatternGetString(font, FC_FAMILY, 0, &name) == FcResultMatch && strstr((const char *)name, "Nerd Font");
}

static FT_UInt look_everywhere(FT_ULong sign) {
    find_fonts();
    // The icons of prompts have no fixed meaning, and other fonts use the same numbers for other things.
    const bool icon = (sign >= 0xE000 && sign <= 0xF8FF) || sign >= 0xF0000;
    for (int pass = icon ? 0 : 1; all && pass < 2; pass++) {
        for (int i = 0; i < all->nfont; i++) {
            const FcPattern *font = all->fonts[i];
            FcCharSet *signs;
            if (FcPatternGetCharSet(font, FC_CHARSET, 0, &signs) != FcResultMatch || !FcCharSetHasChar(signs, (FcChar32)sign)) continue;
            if (is(font, FC_COLOR) || !is(font, FC_SCALABLE) || is(font, FC_VARIABLE) || (pass == 0 && !is_icon_font(font))) continue;
            const int other = open_other(i);
            const FT_UInt glyph = other < 0 ? 0 : real.glyph_of(others[other].face, sign);
            if (glyph && glyph < GLYPHS) return (FT_UInt)(other + 1) * GLYPHS + glyph;
        }
    }
    const FT_UInt glyph = vein_emoji_glyph(sign);
    return glyph && glyph < GLYPHS ? EMOJI * GLYPHS + glyph : 0;
}

static FT_UInt elsewhere(FT_ULong sign) {
    static struct { FT_ULong sign; FT_UInt glyph; } kept[2048];
    const size_t i = sign % (sizeof kept / sizeof kept[0]);
    if (sign < ' ') return 0;
    if (kept[i].sign != sign) {
        kept[i].glyph = look_everywhere(sign);
        kept[i].sign = sign;
    }
    return kept[i].glyph;
}

// 1 when `ui` draws this sign with the emoji font: one of its blocks of emoji, also when another font has
// it, or one that only the emoji font has.
int32_t vein_sign_is_emoji(uint32_t sign) {
    pthread_once(&once, find_real);
    const bool block = (sign >= 0x1F300 && sign <= 0x1FAFF) || (sign >= 0x1F1E6 && sign <= 0x1F1FF);
    return (block && vein_emoji_glyph(sign)) || elsewhere(sign) / GLYPHS == EMOJI;
}

// These replace the functions of FreeType and HarfBuzz for `ui` in Vein only.
#define INSTEAD_OF(name) __asm__(name) __attribute__((visibility("hidden")))
FT_UInt glyph_of(FT_Face, FT_ULong) INSTEAD_OF("FT_Get_Char_Index");
FT_Error load(FT_Face, FT_UInt, FT_Int32) INSTEAD_OF("FT_Load_Glyph");
void shape(hb_font_t *, hb_buffer_t *, const hb_feature_t *, unsigned) INSTEAD_OF("hb_shape");

FT_UInt glyph_of(FT_Face face, FT_ULong sign) {
    pthread_once(&once, find_real);
    const FT_UInt own = real.glyph_of(face, sign);
    // `load` can't put another picture in the place of one that a bitmap font owns.
    return own || !FT_IS_SCALABLE(face) ? own : elsewhere(sign);
}

static FT_F26Dot6 size_of(FT_Face face) { return FT_MulFix(face->units_per_EM, face->size->metrics.y_scale); }

// A letter can be several characters that the font joins, as in Hindi and Thai. `ui` would look for the
// first of them again and again. So when the font has none of a short text, the other font shapes it.
void shape(hb_font_t *font, hb_buffer_t *buffer, const hb_feature_t *features, unsigned feature_count) {
    enum { MOST = 16 };
    pthread_once(&once, find_real);
    unsigned length = hb_buffer_get_length(buffer);
    hb_glyph_info_t text[MOST];
    FT_Face face = hb_ft_font_get_face(font);
    // `ui` asks the emoji font for an older sign, such as ✔, before any other font. That would make it wider
    // than its cell. So when another font has a letter for it, the emoji font has nothing.
    hb_glyph_info_t *alone = length == 1 ? hb_buffer_get_glyph_infos(buffer, NULL) : NULL;
    const hb_codepoint_t sign = alone ? alone->codepoint : 0;
    const bool letter = sign && sign < 0x10000 && face && FT_HAS_COLOR(face) && vein_is_emoji_font(face) && elsewhere(sign) && elsewhere(sign) / GLYPHS != EMOJI;
    const bool one_letter = length > 1 && length <= MOST && face && FT_IS_SCALABLE(face);
    if (one_letter) memcpy(text, hb_buffer_get_glyph_infos(buffer, NULL), length * sizeof *text);
    real.shape(font, buffer, features, feature_count);
    if (!one_letter && !letter) return;
    unsigned drawn;
    hb_glyph_info_t *glyphs = hb_buffer_get_glyph_infos(buffer, &drawn);
    if (letter) {
        for (unsigned i = 0; i < drawn; i++) glyphs[i].codepoint = 0;
        return;
    }
    for (unsigned i = 0; i < drawn; i++) if (glyphs[i].codepoint) return;
    const FT_UInt number = elsewhere(text[0].codepoint) / GLYPHS;
    if (!number || number == EMOJI) return;
    FT_Face other = others[number - 1].face;
    hb_font_t **shaper = &others[number - 1].shaper;
    if (FT_Set_Char_Size(other, 0, size_of(face), 72, 72) != 0) return;
    if (!*shaper) *shaper = hb_ft_font_create_referenced(other);
    hb_ft_font_changed(*shaper);
    hb_buffer_clear_contents(buffer);
    for (unsigned i = 0; i < length; i++) hb_buffer_add(buffer, text[i].codepoint, text[i].cluster);
    hb_buffer_set_content_type(buffer, HB_BUFFER_CONTENT_TYPE_UNICODE);
    hb_buffer_guess_segment_properties(buffer);
    real.shape(*shaper, buffer, features, feature_count);
    glyphs = hb_buffer_get_glyph_infos(buffer, &drawn);
    for (unsigned i = 0; i < drawn; i++) if (glyphs[i].codepoint) glyphs[i].codepoint += number * GLYPHS;
}

// An emoji among letters, in shades of one colour: the light parts of the picture show more of it.
static FT_Error load_emoji(FT_GlyphSlot slot, FT_UInt glyph, float em) {
    static uint8_t *shades;
    const FT_Bitmap *from = vein_emoji_picture(glyph);
    const int side = (int)lroundf(em * 1.15f);
    uint8_t *room = from && side > 0 && side < 1024 ? realloc(shades, (size_t)side * (size_t)side) : NULL;
    if (!room) return FT_Err_Invalid_Glyph_Index;
    shades = room;
    const float step = (float)(from->width > from->rows ? from->width : from->rows) / (float)side;
    for (int y = 0; y < side; y++) {
        for (int x = 0; x < side; x++) {
            float sum = 0, seen = 0;
            for (int row = (int)((float)y * step); (float)row < (float)(y + 1) * step; row++) {
                for (int column = (int)((float)x * step); (float)column < (float)(x + 1) * step; column++) {
                    seen++;
                    if (row >= (int)from->rows || column >= (int)from->width) continue;
                    const uint8_t *p = from->buffer + (ptrdiff_t)row * from->pitch + 4 * column;
                    sum += 0.3f * p[3] + 0.7f * (0.07f * p[0] + 0.72f * p[1] + 0.21f * p[2]);
                }
            }
            shades[y * side + x] = (uint8_t)(seen > 0 ? sum / seen : 0);
        }
    }
    slot->bitmap = (FT_Bitmap){ .rows = (unsigned)side, .width = (unsigned)side, .pitch = side, .buffer = shades, .num_grays = 256, .pixel_mode = FT_PIXEL_MODE_GRAY };
    slot->bitmap_left = 0;
    slot->bitmap_top = (int)lroundf(em * 0.95f);
    slot->advance.x = side * 64;
    return 0;
}

FT_Error load(FT_Face face, FT_UInt glyph, FT_Int32 flags) {
    pthread_once(&once, find_real);
    if (glyph < GLYPHS) return real.load(face, glyph, flags);
    // `ui` reads the answer from its own font. So that gets any glyph first, which also frees the last
    // picture, and then the picture of the other font.
    FT_Error error = real.load(face, 0, FT_LOAD_NO_BITMAP | FT_LOAD_NO_HINTING);
    if (error) return error;
    FT_GlyphSlot slot = face->glyph;
    const FT_F26Dot6 em = size_of(face);
    const FT_UInt font = glyph / GLYPHS;
    slot->advance.y = 0;
    if (font == EMOJI) {
        error = load_emoji(slot, glyph % GLYPHS, (float)em / 64);
    } else {
        if (font > (FT_UInt)count) return FT_Err_Invalid_Glyph_Index;
        FT_Face other = others[font - 1].face;
        FT_Vector moved;
        FT_Get_Transform(face, NULL, &moved);
        FT_Set_Transform(other, NULL, &moved);
        error = FT_Set_Char_Size(other, 0, em, 72, 72);
        if (!error) error = real.load(other, glyph % GLYPHS, flags);
        if (!error) error = FT_Render_Glyph(other->glyph, FT_RENDER_MODE_NORMAL);
        if (error) return error;
        slot->bitmap = other->glyph->bitmap;
        slot->bitmap_left = other->glyph->bitmap_left;
        slot->bitmap_top = other->glyph->bitmap_top;
        slot->advance = other->glyph->advance;
        slot->metrics = other->glyph->metrics;
    }
    // Then drawing it again does nothing.
    slot->format = FT_GLYPH_FORMAT_BITMAP;
    return error;
}
#else
int32_t vein_sign_is_emoji(uint32_t sign) { (void)sign; return 0; }
#endif
