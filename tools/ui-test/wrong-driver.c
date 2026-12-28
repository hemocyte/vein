// Makes Vein pick a graphics driver that doesn't exist, to see whether it then tries the others.
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdlib.h>
#include <string.h>

int setenv(const char *name, const char *value, int replace) {
    int (*real)(const char *, const char *, int) = dlsym(RTLD_NEXT, "setenv");
    return real(name, strcmp(name, "VK_LOADER_DRIVERS_SELECT") ? value : "*no-such-driver*", replace);
}
