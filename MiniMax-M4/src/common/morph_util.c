/* morph_util.c -- tiny fatal-error helpers (no libc). */
#include "morph_util.h"

void morph_write(const char *s)
{
    long n = 0;
    while (s[n]) n++;
    __asm__ volatile("syscall" : : "a"(1), "D"(2), "S"(s), "d"(n) : "rcx", "r11", "memory");
}

void morph_die(const char *msg)
{
    morph_write("morphdemo: ");
    morph_write(msg);
    morph_write("\n");
    __asm__ volatile("syscall" : : "a"(60), "D"(2) : "rcx", "r11", "memory");
    __builtin_unreachable();
}
