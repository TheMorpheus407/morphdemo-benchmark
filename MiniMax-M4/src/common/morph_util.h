/* morph_util.h -- tiny fatal-error helpers (no libc). */
#ifndef MORPH_UTIL_H
#define MORPH_UTIL_H

/* write a NUL terminated string to stderr (raw write syscall) */
void morph_write(const char *s);

/* print a message and terminate the process with status 2 */
void morph_die(const char *msg);

#endif
