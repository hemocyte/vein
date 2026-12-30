// Finds the program in front of a terminal and the folder it is in. A new tab or split starts in that
// folder. Also hangs up.
#if defined(__linux__)
#define _GNU_SOURCE
#endif
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <termios.h>
#include <unistd.h>
#if defined(__APPLE__)
#include <libproc.h>
#endif

// Closes Vein's side of a terminal, so that the system tells the shell and the program in front that it is
// gone, as when any other terminal closes. The shell saves its history then. `fd` stays taken until the
// session closes it, so no other file gets its number meanwhile.
void vein_hang_up(int32_t fd) {
    const int nothing = open("/dev/null", O_RDWR | O_CLOEXEC);
    if (nothing < 0) return;
    if (dup2(nothing, fd) >= 0) fcntl(fd, F_SETFD, FD_CLOEXEC);
    close(nothing);
}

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

// The file of the program in front of a terminal, which can be the shell. 0 when it can't be read.
int32_t vein_program_file(int32_t fd, uint8_t *out, size_t cap) {
    if (fd < 0 || cap < 2) return 0;
    const pid_t front = tcgetpgrp(fd);
    if (front <= 0) return 0;
#if defined(__linux__)
    char link[32];
    snprintf(link, sizeof link, "/proc/%d/exe", (int)front);
    const ssize_t n = readlink(link, (char *)out, cap);
    return n > 0 && (size_t)n < cap ? (int32_t)n : 0;
#elif defined(__APPLE__)
    const int n = proc_pidpath(front, out, (uint32_t)cap);
    return n > 0 ? n : 0;
#else
    return 0;
#endif
}

// The name of the program that the shell of a terminal is running, or -1 while the shell itself is in
// front. 0 when the name can't be read.
int32_t vein_program(int32_t fd, uint8_t *out, size_t cap) {
    if (fd < 0 || cap < 2) return -1;
    const pid_t front = tcgetpgrp(fd), shell = tcgetsid(fd);
    if (front <= 0 || shell <= 0 || front == shell) return -1;
    char *name = (char *)out;
    name[0] = '\0';
#if defined(__linux__)
    char path[32];
    snprintf(path, sizeof path, "/proc/%d/comm", (int)front);
    FILE *f = fopen(path, "re");
    if (!f) return 0;
    if (!fgets(name, (int)cap, f)) name[0] = '\0';
    fclose(f);
    name[strcspn(name, "\n")] = '\0';
#elif defined(__APPLE__)
    if (proc_name(front, name, (uint32_t)cap) <= 0) name[0] = '\0';
#endif
    return (int32_t)strlen(name);
}
