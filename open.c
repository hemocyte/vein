// Starts the system's opener for a link, and tells how that went without ever waiting for it.
#if defined(__linux__)
#define _GNU_SOURCE
#endif
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/wait.h>
#include <unistd.h>
#if defined(__APPLE__)
#include <crt_externs.h>
#define environ (*_NSGetEnviron())
#endif

static pid_t start(char *const argv[]) {
    posix_spawn_file_actions_t files;
    posix_spawnattr_t attr;
    if (posix_spawn_file_actions_init(&files) != 0) return 0;
    if (posix_spawnattr_init(&attr) != 0) {
        posix_spawn_file_actions_destroy(&files);
        return 0;
    }
    int bad = 0;
    bad |= posix_spawn_file_actions_addopen(&files, 0, "/dev/null", O_RDONLY, 0);
    bad |= posix_spawn_file_actions_addopen(&files, 1, "/dev/null", O_WRONLY, 0);
    bad |= posix_spawn_file_actions_addopen(&files, 2, "/dev/null", O_WRONLY, 0);
    // The opened program must outlive Vein and get none of its files. Vein ignores SIGPIPE, which
    // a new program would inherit.
    short flags = POSIX_SPAWN_SETSID | POSIX_SPAWN_SETSIGMASK | POSIX_SPAWN_SETSIGDEF;
#if defined(__APPLE__)
    flags |= POSIX_SPAWN_CLOEXEC_DEFAULT;
#else
    bad |= posix_spawn_file_actions_addclosefrom_np(&files, 3);
#endif
    sigset_t none, pipe_only;
    sigemptyset(&none);
    sigemptyset(&pipe_only);
    sigaddset(&pipe_only, SIGPIPE);
    bad |= posix_spawnattr_setsigmask(&attr, &none);
    bad |= posix_spawnattr_setsigdefault(&attr, &pipe_only);
    bad |= posix_spawnattr_setflags(&attr, flags);
    pid_t pid = 0;
    if (bad || posix_spawnp(&pid, argv[0], &files, &attr, argv, environ) != 0) pid = 0;
    posix_spawnattr_destroy(&attr);
    posix_spawn_file_actions_destroy(&files);
    return pid;
}

// Opens the address or path in `text`. `how` only matters on a Mac: 1 opens a file in the text
// editor and 2 shows it in the Finder. Returns the opener's process, or 0 when there is none.
int32_t vein_open(int32_t how, const uint8_t *text, size_t len) {
    char *what = strndup((const char *)text, len);
    if (!what) return 0;
#if defined(__APPLE__)
    char *flag = how == 1 ? "-t" : "-R";
    char *plain[] = { "/usr/bin/open", what, NULL };
    char *file[] = { "/usr/bin/open", flag, what, NULL };
    pid_t pid = start(how == 0 ? plain : file);
#else
    (void)how;
    char *xdg[] = { "xdg-open", what, NULL };
    char *gio[] = { "gio", "open", what, NULL };
    pid_t pid = start(xdg);
    if (!pid) pid = start(gio);
#endif
    free(what);
    return (int32_t)pid;
}

// -1 while the opener runs, else its exit code. A signal counts as 128 and up, as in a shell.
int32_t vein_opened(int32_t pid) {
    int status = 0;
    pid_t got = waitpid(pid, &status, WNOHANG);
    if (got == 0 || (got < 0 && errno == EINTR)) return -1;
    if (got < 0) return 0;
    return WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
}

// 1 when `name` is what this computer is called.
int32_t vein_is_this_host(const uint8_t *name, size_t len) {
    char own[256];
    if (gethostname(own, sizeof own) != 0) return 0;
    own[sizeof own - 1] = '\0';
    return strlen(own) == len && strncasecmp(own, (const char *)name, len) == 0;
}
