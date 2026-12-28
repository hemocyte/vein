// Finds the folder that the program in front of a terminal is in, so that a new tab or split can
// start there.
#if defined(__linux__)
#define _GNU_SOURCE
#endif
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <termios.h>
#include <unistd.h>
#if defined(__APPLE__)
#include <libproc.h>
#endif

static size_t folder_of(pid_t pid, char *out, size_t cap) {
    if (pid <= 0) return 0;
#if defined(__linux__)
    char link[32];
    snprintf(link, sizeof link, "/proc/%d/cwd", (int)pid);
    ssize_t n = readlink(link, out, cap - 1);
    if (n <= 0) return 0;
    out[n] = '\0';
#elif defined(__APPLE__)
    struct proc_vnodepathinfo info;
    if (proc_pidinfo(pid, PROC_PIDVNODEPATHINFO, 0, &info, sizeof info) != (int)sizeof info) return 0;
    if (strlcpy(out, info.pvi_cdir.vip_path, cap) >= cap) return 0;
#else
    return 0;
#endif
    // A deleted folder still has a name here, but nothing can start in it.
    struct stat st;
    return stat(out, &st) == 0 && S_ISDIR(st.st_mode) ? strlen(out) : 0;
}

// Returns the length of the path, or 0 when there is none. Falls back to the shell's own folder,
// because the folder of another user's program, such as sudo, can't be read.
int32_t vein_folder(int32_t fd, uint8_t *out, size_t cap) {
    if (fd < 0 || cap < 2) return 0;
    size_t n = folder_of(tcgetpgrp(fd), (char *)out, cap);
    return (int32_t)(n ? n : folder_of(tcgetsid(fd), (char *)out, cap));
}
