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
#include <fontconfig/fontconfig.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SELECT "VK_LOADER_DRIVERS_SELECT"
#define NO_LAYER "NODEVICE_SELECT"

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

static void *read_font_settings(void *unused) {
    FcInit();
    return unused;
}

static pthread_t fonts;
static bool reading, selected, no_layer;

// Call this right before the window opens. `every_driver` is for when the chosen ones didn't work.
void vein_start_begin(int32_t every_driver) {
    int cards;
    const char *files = fitting_drivers(&cards);
    if (every_driver || drivers_are_chosen()) files = NULL;
    // Before the thread, because no other thread may read the variables while they change.
    selected = files && setenv(SELECT, files, 1) == 0;
    // Mesa has a layer that picks one of several cards. It connects to the desktop four times for that.
    no_layer = files && cards == 1 && !getenv(NO_LAYER) && setenv(NO_LAYER, "1", 1) == 0;
    // This takes 5 ms, and the text needs it as soon as the graphics card is ready.
    reading = pthread_create(&fonts, NULL, read_font_settings, NULL) == 0;
}

// Call this once the window is open, so that programs started in Vein don't get the variables.
void vein_start_end(void) {
    if (reading) pthread_join(fonts, NULL);
    if (selected) unsetenv(SELECT);
    if (no_layer) unsetenv(NO_LAYER);
    reading = selected = no_layer = false;
}
#else
void vein_start_begin(int32_t every_driver) { (void)every_driver; }
void vein_start_end(void) {}
#endif
