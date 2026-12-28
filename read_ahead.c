// Reads what programs print. While text pours in, a second thread reads the next part while Vein still
// works through the last one.
//
// The thread starts only once a program has filled eight reads in a row, and stops as soon as there is
// nothing left to read. So a letter that the shell answers with takes the short way, without a thread.
// One thread is enough: it helps one pane at a time, and the others read for themselves.
#if defined(__linux__)
#define _GNU_SOURCE
#endif
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <unistd.h>

enum { ENDED = 0, NOTHING = -1 };

// The number of bytes, ENDED, or NOTHING for now.
static int64_t read_now(int fd, uint8_t *out, size_t room) {
    for (;;) {
        ssize_t n = read(fd, out, room);
        if (n > 0) return n;
        if (n < 0 && errno == EINTR) continue;
        return n < 0 && errno == EAGAIN ? NOTHING : ENDED;
    }
}

#if defined(__linux__)
#include <poll.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

// The kernel hands out at most 4095 bytes of a terminal at a time, or a little more.
enum { FULL_READ = 4095, FLOOD_READS = 8, AHEAD = 256 * 1024, SMALLEST = 16 * 1024, PATIENCE_MS = 2 };

static struct {
    pthread_mutex_t mutex;
    pthread_cond_t work, room, data;
    uint8_t *bytes;
    // Bytes that went in and out so far. The place in `bytes` is what is left after dividing by AHEAD.
    size_t in, out;
    int fd;            // whose text this is, or -1
    bool active;       // the thread works for `fd`
    bool stop;         // it has to leave `fd` alone
    bool reading;      // it is inside read(), which never waits
    bool started, failed;
} ahead = { .mutex = PTHREAD_MUTEX_INITIALIZER, .work = PTHREAD_COND_INITIALIZER, .room = PTHREAD_COND_INITIALIZER,
            .data = PTHREAD_COND_INITIALIZER, .fd = -1 };

// Only the thread of the window uses these.
static int flood_fd = -1, full_reads;

static void read_until_told(void) {
    while (!ahead.stop) {
        const size_t at = ahead.in % AHEAD, left = AHEAD - (ahead.in - ahead.out);
        if (left < SMALLEST) { pthread_cond_wait(&ahead.room, &ahead.mutex); continue; }
        const int fd = ahead.fd;
        ahead.reading = true;
        pthread_mutex_unlock(&ahead.mutex);
        const int64_t n = read_now(fd, ahead.bytes + at, left < AHEAD - at ? left : AHEAD - at);
        pthread_mutex_lock(&ahead.mutex);
        ahead.reading = false;
        if (n > 0) ahead.in += (size_t)n;
        pthread_cond_signal(&ahead.data);
        if (n == ENDED) return;
        if (n > 0 || ahead.stop) continue;
        pthread_mutex_unlock(&ahead.mutex);
        struct pollfd p = { .fd = fd, .events = POLLIN };
        const int ready = poll(&p, 1, PATIENCE_MS);
        pthread_mutex_lock(&ahead.mutex);
        if (ready <= 0) return;
    }
}

static void *reader(void *unused) {
    pthread_mutex_lock(&ahead.mutex);
    for (;;) {
        while (!ahead.active) pthread_cond_wait(&ahead.work, &ahead.mutex);
        read_until_told();
        ahead.active = false;
        pthread_cond_signal(&ahead.data);
    }
    return unused;
}

static bool start_reader(void) {
    if (ahead.started || ahead.failed) return ahead.started;
    pthread_t thread;
    pthread_attr_t small;
    ahead.bytes = malloc(AHEAD);
    pthread_attr_init(&small);
    pthread_attr_setstacksize(&small, 64 * 1024);
    pthread_attr_setdetachstate(&small, PTHREAD_CREATE_DETACHED);
    ahead.started = ahead.bytes && pthread_create(&thread, &small, reader, NULL) == 0;
    ahead.failed = !ahead.started;
    pthread_attr_destroy(&small);
    return ahead.started;
}

// Takes what was read ahead for `fd`. NOTHING when Vein has to read for itself, and then the thread
// doesn't touch `fd` any more.
static int64_t take(int fd, uint8_t *out, size_t room) {
    if (ahead.fd != fd) return NOTHING;
    pthread_mutex_lock(&ahead.mutex);
    while (ahead.in == ahead.out && ahead.reading) pthread_cond_wait(&ahead.data, &ahead.mutex);
    size_t n = ahead.in - ahead.out;
    if (n == 0) {
        ahead.stop = true;
        if (!ahead.active) ahead.fd = -1;
        pthread_mutex_unlock(&ahead.mutex);
        return NOTHING;
    }
    const size_t at = ahead.out % AHEAD;
    if (n > AHEAD - at) n = AHEAD - at;
    if (n > room) n = room;
    pthread_mutex_unlock(&ahead.mutex);
    memcpy(out, ahead.bytes + at, n);
    pthread_mutex_lock(&ahead.mutex);
    ahead.out += n;
    pthread_cond_signal(&ahead.room);
    pthread_mutex_unlock(&ahead.mutex);
    return (int64_t)n;
}

static void read_ahead(int fd) {
    pthread_mutex_lock(&ahead.mutex);
    // The thread may still be on its way out, or busy with another pane.
    if ((ahead.fd == fd || !ahead.active) && ahead.in == ahead.out && start_reader()) {
        ahead.fd = fd;
        ahead.stop = false;
        ahead.active = true;
        pthread_cond_signal(&ahead.work);
    }
    pthread_mutex_unlock(&ahead.mutex);
}

// Reads what the program behind `fd` printed. Returns the number of bytes, 0 when it has ended, and -1
// when there is nothing now.
int64_t vein_read(int32_t fd, uint8_t *out, size_t room) {
    int64_t n = take(fd, out, room);
    if (n != NOTHING) return n;
    n = read_now(fd, out, room);
    if (fd != flood_fd || n < FULL_READ) { flood_fd = fd; full_reads = 0; }
    if (n >= FULL_READ && ++full_reads >= FLOOD_READS) read_ahead(fd);
    return n;
}

// 1 while text of `fd` may be here already, so that nothing will say that there is something to read.
int32_t vein_read_waits(int32_t fd) {
    if (ahead.fd != fd) return 0;
    pthread_mutex_lock(&ahead.mutex);
    const bool waits = ahead.in != ahead.out || (ahead.active && !ahead.stop);
    pthread_mutex_unlock(&ahead.mutex);
    return waits;
}

// Call this before `fd` is closed.
void vein_read_end(int32_t fd) {
    pthread_mutex_lock(&ahead.mutex);
    if (ahead.fd == fd) {
        ahead.stop = true;
        pthread_cond_signal(&ahead.room);
        while (ahead.active) pthread_cond_wait(&ahead.data, &ahead.mutex);
        ahead.out = ahead.in;
        ahead.fd = -1;
    }
    pthread_mutex_unlock(&ahead.mutex);
}
#else
int64_t vein_read(int32_t fd, uint8_t *out, size_t room) { return read_now(fd, out, room); }
int32_t vein_read_waits(int32_t fd) { (void)fd; return 0; }
void vein_read_end(int32_t fd) { (void)fd; }
#endif
