// Saves about a third of the time that Vein needs to show its window on Linux, and 40 MB of memory.
//
// `ui` asks wgpu-native for every graphics system it knows. That loads OpenGL, which `ui` never
// uses, and all Vulkan drivers on the computer: nine with Ubuntu's Mesa, of which one or two fit.
// `ui` has no setting for this, so the function below takes the place of the one in wgpu-native
// inside this program, and passes the call on with narrower wishes.
#if defined(__linux__)
#define _GNU_SOURCE
#include <dirent.h>
#include <dlfcn.h>
#include <fontconfig/fontconfig.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <webgpu/webgpu.h>
#include <webgpu/wgpu.h>

#define SELECT "VK_LOADER_DRIVERS_SELECT"

static bool every_driver;

// Lets the next window try every driver, for when the chosen ones don't work.
void vein_use_every_driver(void) { every_driver = true; }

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

__attribute__((visibility("default")))
WGPUInstance wgpuCreateInstance(const WGPUInstanceDescriptor *wanted) {
    WGPUInstance (*create)(const WGPUInstanceDescriptor *) = dlsym(RTLD_NEXT, "wgpuCreateInstance");
    if (!create) return NULL;
    WGPUInstanceExtras extras = { .chain = { .sType = (WGPUSType)WGPUSType_InstanceExtras }, .backends = WGPUInstanceBackend_Vulkan };
    WGPUInstanceDescriptor narrow = *wanted;
    if (!narrow.nextInChain) narrow.nextInChain = &extras.chain;

    const char *files = every_driver || drivers_are_chosen() ? NULL : fitting_drivers();
    if (files) setenv(SELECT, files, 1);
    // Reading the font settings takes 5 ms, and the text needs them right after this.
    pthread_t fonts;
    bool reading = pthread_create(&fonts, NULL, read_font_settings, NULL) == 0;
    WGPUInstance instance = create(&narrow);
    if (reading) pthread_join(fonts, NULL);
    // Programs started in Vein must not get this. No other thread reads the variables by now.
    if (files) unsetenv(SELECT);
    return instance;
}
#else
void vein_use_every_driver(void) {}
#endif
