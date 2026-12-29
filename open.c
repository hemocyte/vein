// Starts the system's opener for a link, and asks a program for something. Vein never waits for either.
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
#include <time.h>
#include <unistd.h>
#if defined(__APPLE__)
#include <crt_externs.h>
#define environ (*_NSGetEnviron())
#endif

// It reads from `in`, and `out` gets what it prints. -1 for nothing. `folder` may be NULL.
static pid_t start(char *const argv[], int in, int out, const char *folder) {
    posix_spawn_file_actions_t files;
    posix_spawnattr_t attr;
    if (posix_spawn_file_actions_init(&files) != 0) return 0;
    if (posix_spawnattr_init(&attr) != 0) {
        posix_spawn_file_actions_destroy(&files);
        return 0;
    }
    int bad = 0;
    if (in >= 0) bad |= posix_spawn_file_actions_adddup2(&files, in, 0);
    else bad |= posix_spawn_file_actions_addopen(&files, 0, "/dev/null", O_RDONLY, 0);
    if (out >= 0) bad |= posix_spawn_file_actions_adddup2(&files, out, 1);
    else bad |= posix_spawn_file_actions_addopen(&files, 1, "/dev/null", O_WRONLY, 0);
    if (folder) bad |= posix_spawn_file_actions_addchdir_np(&files, folder);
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
    pid_t pid = start(how == 0 ? plain : file, -1, -1, NULL);
#else
    (void)how;
    char *xdg[] = { "xdg-open", what, NULL };
    char *gio[] = { "gio", "open", what, NULL };
    pid_t pid = start(xdg, -1, -1, NULL);
    if (!pid) pid = start(gio, -1, -1, NULL);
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

// The program that is being asked, and the end of what it printed. One at a time.
static struct { pid_t pid; int fd, alive; time_t since; size_t len; uint8_t printed[4096]; } asked;
enum { PATIENCE = 10 };

// Input 0 is a pipe that only Vein holds open. A line on it says that all is well. When it closes without
// one, Vein crashed or got killed, and the watcher ends the whole group. So an engine that hangs never stays,
// and what the user's settings started in the background does, as after any other shell.
static char WATCHED[] = "exec 3<&0; { read -r x || kill -9 0; } <&3 3<&- >/dev/null & exec \"$@\" </dev/null 3<&-";

static time_t seconds(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec;
}

// Starts a program with one or two arguments in a folder. 1, or 0 when that doesn't work.
int32_t vein_ask(const uint8_t *program, size_t program_len, const uint8_t *first, size_t first_len, const uint8_t *second, size_t second_len, const uint8_t *folder, size_t folder_len) {
    if (asked.pid) return 0;
    int ends[2], life[2];
    if (pipe(ends) != 0) return 0;
    if (pipe(life) != 0) {
        close(ends[0]);
        close(ends[1]);
        return 0;
    }
    for (int i = 0; i < 2; i++) {
        fcntl(ends[i], F_SETFD, FD_CLOEXEC);
        fcntl(life[i], F_SETFD, FD_CLOEXEC);
    }
    fcntl(ends[0], F_SETFL, O_NONBLOCK);
    char *argv[] = { "/bin/sh", "-c", WATCHED, "vein", strndup((const char *)program, program_len), strndup((const char *)first, first_len), second_len ? strndup((const char *)second, second_len) : NULL, NULL };
    char *in = strndup((const char *)folder, folder_len);
    if (argv[4] && argv[5] && in) asked.pid = start(argv, life[0], ends[1], in);
    for (int i = 4; i < 7; i++) free(argv[i]);
    free(in);
    close(ends[1]);
    close(life[0]);
    if (!asked.pid) {
        close(ends[0]);
        close(life[1]);
        return 0;
    }
    asked.fd = ends[0];
    asked.alive = life[1];
    asked.len = 0;
    asked.since = seconds();
    return 1;
}

// Keeps the end when it is a lot. The limit is more than a pipe holds, so the end is never missed, but a
// program that never stops printing can't keep the window waiting.
static void listen_to_it(void) {
    for (int i = 0; i < 64; i++) {
        if (asked.len == sizeof asked.printed) {
            asked.len /= 2;
            memmove(asked.printed, asked.printed + asked.len, asked.len);
        }
        const ssize_t n = read(asked.fd, asked.printed + asked.len, sizeof asked.printed - asked.len);
        if (n <= 0) return;
        asked.len += (size_t)n;
    }
}

// Ends the program that is being asked, if there is one.
void vein_give_up(void) {
    if (!asked.pid) return;
    // It started a session, so this reaches what it started too, except jobs in a group of their own.
    kill(-asked.pid, SIGKILL);
    waitpid(asked.pid, NULL, 0);
    close(asked.fd);
    close(asked.alive);
    asked.pid = 0;
}

// What the program printed, once it has ended. -1 until then. One that takes too long gets ended.
int32_t vein_answer(uint8_t *out, size_t cap) {
    if (!asked.pid) return 0;
    listen_to_it();
    const pid_t got = waitpid(asked.pid, NULL, WNOHANG);
    if (got == 0 || (got < 0 && errno == EINTR)) {
        if (seconds() - asked.since < PATIENCE) return -1;
        vein_give_up();
        return 0;
    }
    listen_to_it();
    if (write(asked.alive, "\n", 1) < 0) { /* The watcher is gone too, so nobody needs to know. */ }
    close(asked.fd);
    close(asked.alive);
    asked.pid = 0;
    const size_t n = asked.len < cap ? asked.len : cap;
    memcpy(out, asked.printed, n);
    return (int32_t)n;
}
