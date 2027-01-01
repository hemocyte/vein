// Saves about 40 ms at start on Linux, and 40 MB of memory. It also opens the graphics card early and finds
// the faces of fonts.
//
// The Vulkan loader loads every driver on the computer: nine with Ubuntu's Mesa, of which one or
// two fit. It reads a variable that says which ones to take, so Vein sets that while the window
// opens. The font settings are read on another thread in the same time.
#if defined(__linux__)
#define _GNU_SOURCE
#endif
#include <stddef.h>
#include <stdint.h>
#if defined(__linux__)
#include <dirent.h>
#include <dlfcn.h>
#include <fontconfig/fontconfig.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define SELECT "VK_LOADER_DRIVERS_SELECT"
#define NO_LAYER "NODEVICE_SELECT"
#define DRIVER_SETTINGS "ANV_DEBUG"
#define HIDDEN __attribute__((visibility("hidden")))

static unsigned long number_in(const char *device, const char *file) {
    char path[300], text[16] = "";
    snprintf(path, sizeof path, "/sys/bus/pci/devices/%s/%s", device, file);
    FILE *f = fopen(path, "re");
    if (!f) return 0;
    if (!fgets(text, sizeof text, f)) text[0] = '\0';
    fclose(f);
    return strtoul(text, NULL, 16);
}

// Intel cards before Skylake need Mesa's older driver, which is a separate file. The first two digits
// of the number say which. 0A is also in use for a newer card, so those get both.
static bool is_old_intel(unsigned long device) {
    switch (device >> 8) {
        case 0x01: case 0x04: case 0x0a: case 0x0c: case 0x0d: case 0x0f: case 0x16: case 0x22: return true;
        default: return false;
    }
}

// The names of the driver files that fit the graphics cards in this computer, or NULL when there is
// a card this doesn't know, or none on the PCI bus. The Vulkan loader then loads all of them.
// `count` gets the number of cards.
static const char *fitting_drivers(int *count) {
    enum { INTEL, OLD_INTEL, AMD, NVIDIA, KNOWN };
    static const char *const names[KNOWN] = { "intel_icd*", "*intel*", "*radeon*,*amd*", "*nvidia*,*nouveau*" };
    static char files[80];
    bool here[KNOWN] = { false };
    *count = 0;
    DIR *dir = opendir("/sys/bus/pci/devices");
    if (!dir) return NULL;
    bool unknown = false;
    for (struct dirent *e; (e = readdir(dir));) {
        // The class of a display controller starts with 03.
        if (e->d_name[0] == '.' || number_in(e->d_name, "class") >> 16 != 0x03) continue;
        ++*count;
        switch (number_in(e->d_name, "vendor")) {
            case 0x8086: here[is_old_intel(number_in(e->d_name, "device")) ? OLD_INTEL : INTEL] = true; break;
            case 0x1002: here[AMD] = true; break;
            case 0x10de: here[NVIDIA] = true; break;
            default: unknown = true;
        }
    }
    closedir(dir);
    files[0] = '\0';
    for (int i = 0; i < KNOWN; i++) {
        if (!here[i]) continue;
        if (files[0]) strcat(files, ",");
        strcat(files, names[i]);
    }
    return unknown || !files[0] ? NULL : files;
}

// Whoever sets one of these has chosen the drivers.
static bool drivers_are_chosen(void) {
    static const char *const names[] = { SELECT, "VK_LOADER_DRIVERS_DISABLE", "VK_DRIVER_FILES", "VK_ADD_DRIVER_FILES", "VK_ICD_FILENAMES" };
    for (size_t i = 0; i < sizeof names / sizeof names[0]; i++) if (getenv(names[i])) return true;
    return false;
}

// `ui` looks up 33 fonts one after the other while it opens the window, most of them twice, and each
// takes 0.2 ms. So the answers are kept, and the thread that reads the font settings asks for the
// usual ones before `ui` does. These three functions replace the ones in Fontconfig for Vein's own
// code. The first two do nothing, because their work is only needed for a font that isn't kept yet.
// A name from a font file is looked up without the settings, as `ui` wants it: those would add the usual
// font to the search, and that one wins from the name.
// Blood: hemocyte/.github#39.
// They are hidden, so that a library that draws text itself, such as Pango, gets the real ones.
static struct { FcPattern *wanted, *found; bool ready; } kept[64];
static size_t kept_count;
static pthread_mutex_t kept_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t kept_ready = PTHREAD_COND_INITIALIZER;
static struct {
    FcBool (*substitute)(FcConfig *, FcPattern *, FcMatchKind);
    void (*defaults)(FcPattern *);
    FcPattern *(*match)(FcConfig *, FcPattern *, FcResult *);
} real;

static void find_real(void) {
    *(void **)&real.substitute = dlsym(RTLD_NEXT, "FcConfigSubstitute");
    *(void **)&real.defaults = dlsym(RTLD_NEXT, "FcDefaultSubstitute");
    *(void **)&real.match = dlsym(RTLD_NEXT, "FcFontMatch");
}

HIDDEN FcBool FcConfigSubstitute(FcConfig *config, FcPattern *p, FcMatchKind kind) { (void)config; (void)p; (void)kind; return FcTrue; }
HIDDEN void FcDefaultSubstitute(FcPattern *p) { (void)p; }
HIDDEN FcPattern *FcFontMatch(FcConfig *config, FcPattern *p, FcResult *result) {
    static pthread_once_t once = PTHREAD_ONCE_INIT;
    const size_t room = sizeof kept / sizeof kept[0];
    size_t i = 0;
    pthread_once(&once, find_real);
    pthread_mutex_lock(&kept_mutex);
    while (i < kept_count && !FcPatternEqual(kept[i].wanted, p)) i++;
    const bool asked = i < kept_count;
    if (!asked && i < room && (kept[i].wanted = FcPatternDuplicate(p))) kept_count++;
    const bool keep = i < kept_count;
    // Another thread may still be looking for the same one.
    while (asked && !kept[i].ready) pthread_cond_wait(&kept_ready, &kept_mutex);
    FcPattern *found = asked ? kept[i].found : NULL;
    if (found) FcPatternReference(found);
    pthread_mutex_unlock(&kept_mutex);
    if (asked) {
        *result = found ? FcResultMatch : FcResultNoMatch;
        return found;
    }
    FcChar8 *family;
    if (FcPatternGetString(p, FC_FAMILY, 0, &family) == FcResultMatch) real.substitute(config, p, FcMatchPattern);
    real.defaults(p);
    found = real.match(config, p, result);
    if (keep) {
        if (found) FcPatternReference(found);
        pthread_mutex_lock(&kept_mutex);
        kept[i].found = found;
        kept[i].ready = true;
        pthread_cond_broadcast(&kept_ready);
        pthread_mutex_unlock(&kept_mutex);
    }
    return found;
}

// Keeps an answer that is known already. `found` may be NULL, for no font. This frees `p`, which has to be
// the question that `ui` asks: see `ui_fc_find_family` and `ui_fc_find_postscript` in its linux/fc_linux.h.
static void keep(FcPattern *p, FcPattern *found) {
    if (!p) return;
    pthread_mutex_lock(&kept_mutex);
    size_t i = 0;
    while (i < kept_count && !FcPatternEqual(kept[i].wanted, p)) i++;
    if (i == kept_count && i < sizeof kept / sizeof kept[0]) {
        if (found) FcPatternReference(found);
        kept[i].wanted = p;
        kept[i].found = found;
        kept[i].ready = true;
        kept_count++;
        p = NULL;
    }
    pthread_mutex_unlock(&kept_mutex);
    if (p) FcPatternDestroy(p);
}

static FcPattern *family_question(const char *family, int weight) {
    return FcPatternBuild(NULL, FC_FAMILY, FcTypeString, (const FcChar8 *)family, FC_WEIGHT, FcTypeInteger, weight, (char *)NULL);
}

// Forgets the answers, for a font that was installed after the start. Not while a thread still looks.
void vein_fonts_again(void) {
    pthread_mutex_lock(&kept_mutex);
    bool busy = false;
    for (size_t i = 0; i < kept_count; i++) busy |= !kept[i].ready;
    if (!busy) {
        for (size_t i = 0; i < kept_count; i++) {
            FcPatternDestroy(kept[i].wanted);
            if (kept[i].found) FcPatternDestroy(kept[i].found);
        }
        memset(kept, 0, sizeof kept);
        kept_count = 0;
        FcInitReinitialize();
    }
    pthread_mutex_unlock(&kept_mutex);
}

static FcPattern *match(const char *family, int weight) {
    FcPattern *p = family_question(family, weight);
    if (!p) return NULL;
    FcResult result;
    FcPattern *found = FcFontMatch(NULL, p, &result);
    FcPatternDestroy(p);
    return found;
}

static void look_up(const char *family, int weight) {
    FcPattern *found = match(family, weight);
    if (found) FcPatternDestroy(found);
}

// The colour font for emoji. Without one, `ui` asks for five of them by name as well.
static void look_up_emoji(void) {
    FcPattern *p = FcPatternBuild(NULL, FC_FAMILY, FcTypeString, (const FcChar8 *)"emoji", FC_COLOR, FcTypeBool, FcTrue, (char *)NULL);
    if (!p) return;
    FcResult result;
    FcPattern *found = FcFontMatch(NULL, p, &result);
    if (found) FcPatternDestroy(found);
    FcPatternDestroy(p);
}

// The faces of a font. `ui` finds a bold one by its weight, but an italic one only by the name in the
// font file, and it gives up when the monospaced font of the system has neither.
// Blood: hemocyte/.github#38.
enum { BOLD = 1, ITALIC = 2 };

// A face of `family`, or NULL when it has none like that. Fontconfig always answers something.
static FcPattern *find_face(const char *family, int style) {
    FcPattern *p = FcPatternCreate(), *found = NULL;
    if (!p) return NULL;
    FcPatternAddString(p, FC_FAMILY, (const FcChar8 *)family);
    FcPatternAddInteger(p, FC_WEIGHT, style & BOLD ? FC_WEIGHT_BOLD : FC_WEIGHT_REGULAR);
    FcPatternAddInteger(p, FC_SLANT, style & ITALIC ? FC_SLANT_ITALIC : FC_SLANT_ROMAN);
    // Some fonts have all their weights in one file. `ui` can open the named ones, but not set one.
    FcPatternAddBool(p, FC_VARIABLE, FcFalse);
    FcResult result;
    found = FcFontMatch(NULL, p, &result);
    FcPatternDestroy(p);
    if (!found) return NULL;
    int weight = 0, slant = 0;
    FcPatternGetInteger(found, FC_WEIGHT, 0, &weight);
    FcPatternGetInteger(found, FC_SLANT, 0, &slant);
    bool named = false;
    FcChar8 *name;
    for (int i = 0; !named && FcPatternGetString(found, FC_FAMILY, i, &name) == FcResultMatch; i++)
        named = FcStrCmpIgnoreCase(name, (const FcChar8 *)family) == 0;
    // Fontconfig can ask for a plain face to be drawn thicker or slanted, and `ui` doesn't do that.
    FcBool thicker = FcFalse;
    FcPatternGetBool(found, FC_EMBOLDEN, 0, &thicker);
    FcMatrix *slanted;
    const bool faked = (style & BOLD && thicker) || (style & ITALIC && FcPatternGetMatrix(found, FC_MATRIX, 0, &slanted) == FcResultMatch);
    if (named && !faked && (weight >= FC_WEIGHT_DEMIBOLD) == !!(style & BOLD) && (slant != FC_SLANT_ROMAN) == !!(style & ITALIC)) return found;
    FcPatternDestroy(found);
    return NULL;
}

static bool has_face(const char *family, int style) {
    FcPattern *found = find_face(family, style);
    if (found) FcPatternDestroy(found);
    return found != NULL;
}

// The font for someone who chose none: the monospaced font of the system. When that has no bold face,
// it is the first of these that has all four.
static const char *usual_family(void) {
    static const char *const known[] = { "DejaVu Sans Mono", "Ubuntu Sans Mono", "Ubuntu Mono", "JetBrains Mono", "Liberation Mono", "FreeMono" };
    static char chosen[128];
    static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
    pthread_mutex_lock(&mutex);
    if (!chosen[0]) {
        FcPattern *found = match("monospace", FC_WEIGHT_REGULAR);
        FcChar8 *name;
        if (found && FcPatternGetString(found, FC_FAMILY, 0, &name) == FcResultMatch) snprintf(chosen, sizeof chosen, "%s", (const char *)name);
        if (found) FcPatternDestroy(found);
        for (size_t i = 0; !has_face(chosen, BOLD) && i < sizeof known / sizeof known[0]; i++) {
            bool all = true;
            for (int style = 0; all && style < 4; style++) all = has_face(known[i], style);
            if (all) snprintf(chosen, sizeof chosen, "%s", known[i]);
        }
    }
    pthread_mutex_unlock(&mutex);
    return chosen;
}

static int face_name(const char *family, int style, char *out, size_t cap) {
    if (!family[0]) family = usual_family();
    FcPattern *found = find_face(family, style);
    if (!found) return 0;
    FcChar8 *name;
    int n = 0;
    if (FcPatternGetString(found, FC_POSTSCRIPT_NAME, 0, &name) == FcResultMatch) n = snprintf(out, cap, "%s", (const char *)name);
    if (n <= 0 || (size_t)n >= cap) n = 0;
    if (n) {
        // `ui` asks for this name next, as a family first. Without these it would search all fonts twice more.
        const int weight = style & BOLD ? FC_WEIGHT_BOLD : FC_WEIGHT_REGULAR;
        keep(family_question(out, weight), NULL);
        keep(FcPatternBuild(NULL, FC_POSTSCRIPT_NAME, FcTypeString, (const FcChar8 *)out, FC_VARIABLE, FcTypeBool, FcFalse, (char *)NULL), found);
    }
    FcPatternDestroy(found);
    return n;
}

// The name of a face in its font file, for `ui`. An empty `family` is the usual font. Returns the
// length, or 0 when the font has no such face.
int32_t vein_font_face(const uint8_t *family, size_t len, int32_t style, uint8_t *out, size_t cap) {
    char name[128];
    if (len >= sizeof name) return 0;
    memcpy(name, family, len);
    name[len] = '\0';
    return face_name(name, style, (char *)out, cap);
}

// Finds the four faces of `family`. Returns whether it has a regular one.
static bool look_up_faces(const char *family) {
    char name[128];
    if (!face_name(family, 0, name, sizeof name)) return false;
    for (int style = 1; style < 4; style++) face_name(family, style, name, sizeof name);
    return true;
}

// The font from the settings, or nothing for the usual one.
static char wanted_family[128];

static void *read_font_settings(void *unused) {
    FcInit();
    // What `ui_text_create` and fonts.blood ask for, in that order.
    static const int weights[] = { FC_WEIGHT_REGULAR, FC_WEIGHT_MEDIUM, FC_WEIGHT_SEMIBOLD, FC_WEIGHT_BOLD };
    for (int i = 0; i < 4; i++) look_up("sans-serif", weights[i]);
    look_up("monospace", FC_WEIGHT_REGULAR);
    look_up("sans-serif", FC_WEIGHT_LIGHT);
    look_up("DejaVu Sans", FC_WEIGHT_REGULAR);
    look_up_emoji();
    if (!wanted_family[0] || !look_up_faces(wanted_family)) look_up_faces("");
    return unused;
}

// In vulkan_open.c. Opens the graphics card on another thread, and waits until that is done.
HIDDEN void vulkan_open(void);
HIDDEN void vulkan_opened(void);

static pthread_t fonts;
static bool reading, selected, no_layer, no_slab;
static bool with_next_program, begun;

// The font that the text will have. Call this before `vein_start_begin`.
void vein_start_font(const uint8_t *family, size_t len) {
    if (len >= sizeof wanted_family) return;
    memcpy(wanted_family, family, len);
    wanted_family[len] = '\0';
}

// Call this as early as possible, and before the window opens. `every_driver` is for when the chosen
// ones didn't work.
void vein_start_begin(int32_t every_driver) {
    // The next program that starts has done this already.
    if (begun && !every_driver) return;
    begun = true;
    with_next_program = false;
    int cards;
    const char *files = fitting_drivers(&cards);
    if (every_driver || drivers_are_chosen()) files = NULL;
    // Before the thread, because no other thread may read the variables while they change.
    selected = files && setenv(SELECT, files, 1) == 0;
    // Mesa has a layer that picks one of several cards. It connects to the desktop four times for that.
    no_layer = files && cards == 1 && !getenv(NO_LAYER) && setenv(NO_LAYER, "1", 1) == 0;
    // Mesa's driver for Intel cards takes 2 MB blocks of graphics memory and hands out small parts of
    // them. Vein needs so little that the five blocks stay almost empty. This saves 10 MB. Only that
    // driver reads the variable.
    no_slab = !getenv(DRIVER_SETTINGS) && setenv(DRIVER_SETTINGS, "no-slab", 1) == 0;
    // This takes 5 ms, and the text needs it as soon as the graphics card is ready.
    reading = pthread_create(&fonts, NULL, read_font_settings, NULL) == 0;
    vulkan_open();
}

// Lets the next program start before everything else, without holding the rest up. The start of a program
// ends by waiting for it, so `vein_start_begin` happens before that wait. It can't happen before the program
// itself: that would get Vein's variables, and files that the Vulkan loader leaves open.
void vein_start_after_program(void) { with_next_program = true; }

// This one replaces the function of the C library for Vein's own code.
HIDDEN pid_t fork(void) {
    static pid_t (*_Atomic real_fork)(void);
    if (!real_fork) real_fork = (pid_t (*)(void))dlsym(RTLD_NEXT, "fork");
    const pid_t child = real_fork();
    if (child > 0 && with_next_program) vein_start_begin(0);
    return child;
}

// Call this once the window is open, so that programs started in Vein don't get the variables.
void vein_start_end(void) {
    vulkan_opened();
    if (reading) pthread_join(fonts, NULL);
    // The pipelines are still being made, and Mesa reads variables for that. glibc never frees what it
    // reads, so at worst it misses one for a moment, and those are only for debugging.
    if (selected) unsetenv(SELECT);
    if (no_layer) unsetenv(NO_LAYER);
    if (no_slab) unsetenv(DRIVER_SETTINGS);
    reading = selected = no_layer = no_slab = false;
}
#else
void vein_start_begin(int32_t every_driver) { (void)every_driver; }
void vein_start_after_program(void) {}
void vein_start_font(const uint8_t *family, size_t len) { (void)family; (void)len; }
void vein_start_end(void) {}
void vein_fonts_again(void) {}
int32_t vein_font_face(const uint8_t *family, size_t len, int32_t style, uint8_t *out, size_t cap) { (void)family; (void)len; (void)style; (void)out; (void)cap; return 0; }
#endif
