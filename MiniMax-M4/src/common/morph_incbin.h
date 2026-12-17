/* morph_incbin.h -- embed a text file into the executable at compile time. */
#ifndef MORPH_INCBIN_H
#define MORPH_INCBIN_H

#define MORPH_INCBIN(sym, file)                                            \
    __asm__(".section .rodata\n"                                          \
            ".balign 8\n"                                                 \
            ".globl " #sym "\n"                                           \
            #sym ":\n"                                                    \
            ".incbin \"" file "\"\n"                                    \
            ".byte 0\n"                                                   \
            ".previous\n");

#endif
