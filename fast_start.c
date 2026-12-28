// Saves about 40 ms at start on Linux, and 40 MB of memory.
//
// The Vulkan loader loads every driver on the computer: nine with Ubuntu's Mesa, of which one or
// two fit. It reads a variable that says which ones to take, so Vein sets that while the window
// opens. The font settings are read on another thread in the same time.
#if defined(__linux__)
#define _GNU_SOURCE
#endif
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
    real.substitute(config, p, FcMatchPattern);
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

static void look_up(const char *kind, const char *name, int weight) {
    FcPattern *p = FcPatternCreate();
    if (!p) return;
    FcPatternAddString(p, kind, (const FcChar8 *)name);
    FcPatternAddInteger(p, FC_WEIGHT, weight);
    FcResult result;
    FcPattern *found = FcFontMatch(NULL, p, &result);
    if (found) FcPatternDestroy(found);
    FcPatternDestroy(p);
}

static void *read_font_settings(void *unused) {
    FcInit();
    // What `ui_text_create` and fonts.blood ask for, in that order.
    static const int weights[] = { FC_WEIGHT_REGULAR, FC_WEIGHT_MEDIUM, FC_WEIGHT_SEMIBOLD, FC_WEIGHT_BOLD };
    for (int i = 0; i < 4; i++) look_up(FC_FAMILY, "sans-serif", weights[i]);
    look_up(FC_FAMILY, "monospace", FC_WEIGHT_REGULAR);
    look_up(FC_FAMILY, "sans-serif", FC_WEIGHT_LIGHT);
    look_up(FC_FAMILY, "DejaVu Sans", FC_WEIGHT_REGULAR);
    static const struct { const char *name; int weight; } faces[] = {
        { "SF Mono", FC_WEIGHT_BOLD }, { "Menlo", FC_WEIGHT_BOLD }, { "DejaVu Sans Mono", FC_WEIGHT_BOLD },
        { "SFMono-RegularItalic", FC_WEIGHT_REGULAR }, { "Menlo-Italic", FC_WEIGHT_REGULAR }, { "DejaVuSansMono-Oblique", FC_WEIGHT_REGULAR },
        { "SFMono-BoldItalic", FC_WEIGHT_REGULAR }, { "Menlo-BoldItalic", FC_WEIGHT_REGULAR }, { "DejaVuSansMono-BoldOblique", FC_WEIGHT_REGULAR },
    };
    for (size_t i = 0; i < sizeof faces / sizeof faces[0]; i++) {
        look_up(FC_FAMILY, faces[i].name, faces[i].weight);
        look_up(FC_POSTSCRIPT_NAME, faces[i].name, faces[i].weight);
    }
    return unused;
}

// Opens the graphics card on other threads, see tools/wgpu-early.patch. Weak, so that Vein still builds
// with the official wgpu-native.
__attribute__((weak)) void veinOpenEarly(const char *text, size_t len);
__attribute__((weak)) void veinCloseEarly(void);
// A copy of the shader in `ui` (libs/ui/linux/shaders.wgsl.inc in Blood 0.0.25, MIT, Copyright (c) 2026
// Anomaly). Blood doesn't let Vein read the original. When the two differ, `ui`'s own is used, and the
// window opens 5 ms later. start.sh checks that they are the same.
static const char shader[] = {
#embed "ui_shader.wgsl"
};

static pthread_t fonts;
static bool reading, selected, no_layer, no_slab;

// Call this as early as possible, and before the window opens. `every_driver` is for when the chosen
// ones didn't work.
void vein_start_begin(int32_t every_driver) {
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
    if (veinOpenEarly) veinOpenEarly(shader, sizeof shader);
}

// Call this once the window is open, so that programs started in Vein don't get the variables.
void vein_start_end(void) {
    if (veinCloseEarly) veinCloseEarly();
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
void vein_start_end(void) {}
#endif
