/* Decoder for the adaptive range/LZ stream written by pack.py. */
#include <stdint.h>

typedef void *(*FindSymbol)(void *, const char *);
extern FindSymbol find_symbol;
extern uint8_t stream[], payload_length[];

static uint16_t *probabilities = (void *)0x401000;
static uint8_t *image = (void *)0x402000;

typedef struct {
    const uint8_t *source;
    uint32_t range, code;
} Decoder;

static __attribute__((noinline)) unsigned bit(Decoder *decoder, unsigned context) {
    uint32_t p = probabilities[context];
    uint32_t bound = (decoder->range >> 11) * p;
    unsigned value = decoder->code >= bound;
    if (value) {
        decoder->code -= bound;
        decoder->range -= bound;
        p -= p >> 5;
    } else {
        decoder->range = bound;
        p += (2048 - p) >> 5;
    }
    probabilities[context] = p;
    if (decoder->range < (1u << 24)) {
        decoder->range <<= 8;
        decoder->code = (decoder->code << 8) | *decoder->source++;
    }
    return value;
}

static unsigned number(Decoder *decoder, unsigned context) {
    unsigned width = 0, value = 1;
    while (bit(decoder, context + width)) width++;
    while (width) {
        value = 2 * value + bit(decoder, context + 15 + width);
        width--;
    }
    return value;
}

static __attribute__((used, noinline)) int unpack(void) {
    for (unsigned i = 0; i < 2048; i++) probabilities[i] = 1024;
    Decoder d = {stream + 4, (uint32_t)-1, __builtin_bswap32(*(uint32_t *)stream)};
    uint8_t *out = image;
    unsigned previous = 0;
    while (out < image + (uintptr_t)payload_length) {
        if (bit(&d, 0)) {
            unsigned length = number(&d, 1) + 1;
            unsigned distance = number(&d, 33);
            do {
                previous = out[-(intptr_t)distance];
                *out++ = previous;
            } while (--length);
        } else {
            unsigned start = 256 + (previous >> 6) * 256;
            unsigned prefix = 1;
            while (prefix < 256) prefix = 2 * prefix + bit(&d, start + prefix);
            *out++ = previous = (uint8_t)prefix;
        }
    }
    int (*demo)(FindSymbol) = (void *)image;
    return demo(find_symbol);
}

__asm__(
    ".section .start,\"ax\"\n"
    ".global _start\n"
    "_start:\n"
    "call unpack\n"
    "mov %eax,%edi\n"
    "push $60\n"
    "pop %rax\n"
    "syscall\n"
    ".previous\n"
);
