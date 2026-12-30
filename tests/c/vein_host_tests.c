// Tests of the C files that need no window: reading ahead, asking a program for something, which rows a
// frame draws, and the speed of a terminal.
// scripts/test.sh builds and runs it.
#include "../../packages/vein_host/read_ahead.c"
#include "../../packages/vein_host/open.c"
#include "../../packages/vein_host/changed_area.c"
#include "../../packages/vein_host/terminal_speed.c"
#include <stdio.h>

static int failed;
static void check(const char *what, int right) {
    printf("%s  %s\n", right ? "ok  " : "FAIL", what);
    if (!right) failed = 1;
}

static void rest(int ms) { nanosleep(&(struct timespec){ ms / 1000, ms % 1000 * 1000000L }, NULL); }

static double now_ms(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec * 1e3 + (double)t.tv_nsec / 1e6;
}

// Byte `i` of what the writers print. 251 is no divisor of any buffer, so a part in the wrong place shows.
static uint8_t byte_at(size_t i, int who) { return (uint8_t)((i % 251) ^ (i >> 13) ^ (size_t)who); }

// A program that prints `size` bytes and ends.
static int writer(size_t size, int who) {
    int ends[2];
    if (pipe(ends) != 0) exit(2);
    if (fork() == 0) {
        close(ends[0]);
        uint8_t part[8192];
        for (size_t at = 0; at < size;) {
            size_t n = size - at < sizeof part ? size - at : sizeof part;
            for (size_t i = 0; i < n; i++) part[i] = byte_at(at + i, who);
            ssize_t wrote = write(ends[1], part, n);
            if (wrote <= 0) _exit(1);
            at += (size_t)wrote;
        }
        _exit(0);
    }
    close(ends[1]);
    fcntl(ends[0], F_SETFL, O_NONBLOCK);
    return ends[0];
}

static void reads_everything(void) {
    enum { SIZE = 20 * 1000 * 1000, PANES = 2 };
    static uint8_t out[65536];
    int fd[PANES];
    size_t at[PANES] = { 0 };
    int bad = 0, open_ones = PANES, ahead_seen = 0;
    for (int p = 0; p < PANES; p++) fd[p] = writer(SIZE, p);
    for (double end = now_ms() + 30000; open_ones && now_ms() < end;) {
        int idle = 1;
        for (int p = 0; p < PANES; p++) {
            if (fd[p] < 0) continue;
            // As the window does: one pane gets several turns in a row.
            for (int turn = 0; turn < 40; turn++) {
                const int64_t n = vein_read(fd[p], out, sizeof out);
                if (n < 0) break;
                idle = 0;
                if (n == 0) {
                    vein_read_end(fd[p]);
                    close(fd[p]);
                    fd[p] = -1;
                    open_ones--;
                    break;
                }
                for (int64_t i = 0; i < n; i++) bad += out[i] != byte_at(at[p] + (size_t)i, p);
                at[p] += (size_t)n;
                ahead_seen |= vein_read_waits(fd[p]);
            }
        }
        if (idle) rest(1);
    }
    check("every byte of two programs arrives once and in order", !bad && at[0] == SIZE && at[1] == SIZE);
#if defined(__linux__)
    check("some of it by the second thread", ahead_seen);
#else
    (void)ahead_seen;
#endif
    while (waitpid(-1, NULL, WNOHANG) > 0) {}
}

static void closes_in_a_flood(void) {
    static uint8_t out[65536];
    int bad = 0;
    for (int round = 0; round < 30; round++) {
        const int fd = writer(1u << 30, round);
        size_t at = 0;
        for (int reads = 0; reads < 20 + round;) {
            const int64_t n = vein_read(fd, out, sizeof out);
            if (n <= 0) { rest(0); continue; }
            for (int64_t i = 0; i < n; i++) bad += out[i] != byte_at(at + (size_t)i, round);
            at += (size_t)n;
            reads++;
        }
        // The next pipe gets the same number, so what is left of this one would show there.
        vein_read_end(fd);
        close(fd);
    }
    check("a pane that closes in a flood leaves nothing for the next one", !bad);
    while (waitpid(-1, NULL, 0) > 0) {}
}

static int ask(const char *command) {
    return vein_ask((const uint8_t *)"/bin/sh", 7, (const uint8_t *)"-c", 2, (const uint8_t *)command, strlen(command), (const uint8_t *)"/", 1);
}

static int32_t answer(char *out, size_t cap) {
    int32_t n;
    while ((n = vein_answer((uint8_t *)out, cap - 1)) < 0) rest(5);
    out[n] = '\0';
    return n;
}

static int alive(pid_t pid) { return pid > 0 && kill(pid, 0) == 0; }

static pid_t pid_in(const char *file) {
    int pid = 0;
    for (int i = 0; i < 200 && pid <= 0; i++) {
        FILE *f = fopen(file, "r");
        if (f) { if (fscanf(f, "%d", &pid) != 1) pid = 0; fclose(f); }
        if (pid <= 0) rest(10);
    }
    return pid;
}

static void asks(void) {
    char out[4097], folder[] = "/tmp/vein-test-XXXXXX", file[64], command[256];
    if (!mkdtemp(folder)) exit(2);
    snprintf(file, sizeof file, "%s/pid", folder);

    check("a program is asked", ask("echo 1.2.3; pwd") == 1);
    check("one at a time", ask("echo no") == 0);
    answer(out, sizeof out);
    check("and answers from its folder", strcmp(out, "1.2.3\n/\n") == 0);
    ask("i=0; while [ $i -lt 20000 ]; do echo line $i; i=$((i + 1)); done; echo last");
    const int32_t n = answer(out, sizeof out);
    check("the end of a long answer is there", n > 5 && strcmp(out + n - 5, "last\n") == 0);

    snprintf(command, sizeof command, "sleep 30 >/dev/null 2>&1 & echo $! > %s; echo 1", file);
    ask(command);
    const pid_t group = asked.pid;
    answer(out, sizeof out);
    const pid_t job = pid_in(file);
    rest(200);
    check("what the user's settings started goes on after the answer", alive(job));
    kill(job, SIGKILL);
    rest(100);
    check("and nothing else is left", kill(-group, 0) != 0);

    unlink(file);
    ask("cat /dev/zero");
    double longest = 0;
    for (double end = now_ms() + 1000; now_ms() < end; rest(5)) {
        const double before = now_ms();
        vein_answer((uint8_t *)out, sizeof out);
        if (now_ms() - before > longest) longest = now_ms() - before;
    }
    check("a program that never stops printing doesn't hold the window up", longest < 100);
    vein_give_up();

    snprintf(command, sizeof command, "sleep 30 & echo $! > %s; wait", file);
    ask(command);
    const pid_t hangs = pid_in(file);
    vein_give_up();
    rest(100);
    check("giving up ends the program and what it started", !alive(hangs));

    unlink(file);
    const pid_t vein = fork();
    if (vein == 0) {
        ask(command);
        pause();
    }
    const pid_t left = pid_in(file);
    const int there = alive(left);
    kill(vein, SIGKILL);
    waitpid(vein, NULL, 0);
    for (int i = 0; i < 100 && alive(left); i++) rest(10);
    check("and so does killing Vein", there && !alive(left));
    unlink(file);
    rmdir(folder);
}

#if defined(__linux__)
// Stands in for vulkan_window.c.
static int waiting = -1;
int vulkan_waiting_image(void) { return waiting; }
void vulkan_next_image(void) {}
void vulkan_free_old(void) {}

// Draws a frame in `image` in which only these rows change, and says whether that was from `top` to
// `bottom`. A top of -1 means the whole window.
static bool draws(int image, int from, int height, int top, int bottom) {
    struct Rows rows;
    vein_changed_rows((int32_t[]){ from, height }, from < 0 ? 0 : 2);
    const bool part = rows_to_draw(image, &rows);
    rows_drawing(image);
    rows_shown(image);
    return part ? rows.top == top && rows.bottom == bottom : top == -1;
}

static void draws_what_changed(void) {
    rows_new_images();
    check("a new image is drawn whole", draws(0, 10, 5, -1, 0) && draws(1, 10, 5, -1, 0) && draws(2, 10, 5, -1, 0));
    check("an image misses what the others showed", draws(0, 40, 5, 10, 45));
    check("and all of that, however long ago", draws(1, 80, 5, 10, 85) && draws(2, 0, 1, 0, 85));
    check("one that was just shown misses nothing", draws(2, 7, 2, 7, 9));
    check("a change of everything makes all of them old", draws(2, -1, 0, -1, 0) && draws(0, 3, 1, -1, 0) && draws(1, 3, 1, -1, 0));
    struct Rows rows;
    vein_changed_rows((int32_t[]){ 3, 1 }, 2);
    rows_drawing(1);
    check("an image whose frame got lost has no picture", !rows_to_draw(1, &rows));
    int32_t told[2] = { -1, -1 };
    check("nothing is promised without an image that waits", !vein_rows_to_draw(told, 2) && !rows_promised());
    waiting = 0;
    check("one that waits tells its rows early", vein_rows_to_draw(told, 2) && told[0] == 3 && told[1] == 4 && rows_promised());
    vein_changed_rows(told, 0);
    check("and the promise ends with the frame", !rows_promised());
}
#endif

#if defined(__linux__)
// Sets a speed and reads the mode back. The bytes that nobody fills in then stay 0xAA, and don't fit the speed.
static struct termios mode_at(int fd, speed_t speed) {
    struct termios mode;
    tcgetattr(fd, &mode);
    cfsetispeed(&mode, speed);
    cfsetospeed(&mode, speed);
    tcsetattr(fd, TCSANOW, &mode);
    memset(&mode, 0xAA, sizeof mode);
    tcgetattr(fd, &mode);
    return mode;
}

static void reads_the_speed(void) {
    const int fd = posix_openpt(O_RDWR | O_NOCTTY);
    const struct termios slow = mode_at(fd, B9600), fast = mode_at(fd, B38400), again = mode_at(fd, B9600);
    check("the speed of a terminal is the one that was set", speed_in(&slow) == B9600 && speed_out(&slow) == B9600);
    check("another speed is not the same", speed_in(&slow) != speed_in(&fast) && speed_out(&slow) != speed_out(&fast));
    check("and the first one is again", speed_in(&slow) == speed_in(&again) && speed_out(&slow) == speed_out(&again));
    close(fd);
}
#endif

int main(void) {
    signal(SIGPIPE, SIG_IGN);   // as in Vein
    setvbuf(stdout, NULL, _IOLBF, 0);
    alarm(60);
    asks();
    reads_everything();
    closes_in_a_flood();
#if defined(__linux__)
    draws_what_changed();
    reads_the_speed();
#endif
    return failed;
}
