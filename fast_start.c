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

static unsigned long number_in(const char *device, const char *file) {
    char path[300], text[16] = "";
    snprintf(path, sizeof path, "/sys/bus/pci/devices/%s/%s", device, file);
    FILE *f = fopen(path, "re");
    if (!f) return 0;
    if (!fgets(text, sizeof text, f)) text[0] = '\0';
    fclose(f);
    return strtoul(text, NULL, 16);
}

// The names of the driver files that fit the graphics cards in this computer, or NULL when there is
// a card this doesn't know, or none on the PCI bus. The Vulkan loader then loads all of them.
static const char *fitting_drivers(void) {
    static const struct { unsigned long vendor; const char *files; } known[] = {
        { 0x8086, "*intel*" }, { 0x1002, "*radeon*,*amd*" }, { 0x10de, "*nvidia*,*nouveau*" },
    };
    enum { KNOWN = sizeof known / sizeof known[0] };
    static char files[80];
    bool here[KNOWN] = { false };
    DIR *dir = opendir("/sys/bus/pci/devices");
    if (!dir) return NULL;
    bool unknown = false;
    for (struct dirent *e; !unknown && (e = readdir(dir));) {
        // The class of a display controller starts with 03.
        if (e->d_name[0] == '.' || number_in(e->d_name, "class") >> 16 != 0x03) continue;
        unsigned long vendor = number_in(e->d_name, "vendor");
        unknown = true;
        for (int i = 0; i < KNOWN; i++) if (known[i].vendor == vendor) { here[i] = true; unknown = false; }
    }
    closedir(dir);
    files[0] = '\0';
    for (int i = 0; i < KNOWN; i++) {
        if (!here[i]) continue;
        if (files[0]) strcat(files, ",");
        strcat(files, known[i].files);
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
static bool reading, selected;

// Call this right before the window opens. `every_driver` is for when the chosen ones didn't work.
void vein_start_begin(int32_t every_driver) {
    const char *files = every_driver || drivers_are_chosen() ? NULL : fitting_drivers();
    // Before the thread, because no other thread may read the variables while they change.
    selected = files && setenv(SELECT, files, 1) == 0;
    // This takes 5 ms, and the text needs it as soon as the graphics card is ready.
    reading = pthread_create(&fonts, NULL, read_font_settings, NULL) == 0;
}

// Call this once the window is open, so that programs started in Vein don't get the variable.
void vein_start_end(void) {
    if (reading) pthread_join(fonts, NULL);
    if (selected) unsetenv(SELECT);
    reading = selected = false;
}
#else
void vein_start_begin(int32_t every_driver) { (void)every_driver; }
void vein_start_end(void) {}
#endif
