// Lets a Vein built on a new Ubuntu start on Ubuntu 24.04 too. Blood's standard library compares the speeds of
// two terminal modes, and glibc 2.42 has new versions of these functions that no older glibc has.
// Blood: this isn't a mistake there. A program that is built with a new glibc gets the new versions.
#if defined(__linux__)
#include <termios.h>

// These replace the functions of the same name in glibc, for Vein only. They read the fields that the new
// versions read, and `tcgetattr` in an older glibc fills those as well. Signal handlers call them, so they
// can't look for the real ones as dead_keys.c does.
#define INSTEAD_OF(name) __asm__(name) __attribute__((visibility("hidden")))
speed_t speed_in(const struct termios *) INSTEAD_OF("cfgetispeed");
speed_t speed_out(const struct termios *) INSTEAD_OF("cfgetospeed");

speed_t speed_in(const struct termios *mode) { return mode->c_ispeed; }
speed_t speed_out(const struct termios *mode) { return mode->c_ospeed; }
#endif
