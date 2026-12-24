/* Minimal hand-written declarations for the few SDL2 / GL entry points the
 * demos use.  No system headers are needed, so the build depends only on
 * gcc, binutils and python3. */
#ifndef API_H
#define API_H

typedef unsigned int u32;
typedef unsigned long u64;

#define SDL_INIT_AUDIO 0x10
#define SDL_INIT_VIDEO 0x20
#define SDL_WINDOW_OPENGL 0x2
#define SDL_WINDOW_FULLSCREEN_DESKTOP 0x1001
#define SDL_QUIT_EV 0x100
#define SDL_KEYDOWN_EV 0x300
#define AUDIO_F32 0x8120

#define GL_SHADER_STORAGE_BUFFER 0x90D2
#define GL_DYNAMIC_COPY 0x88EA
#define GL_COMPUTE_SHADER 0x91B9
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_VERTEX_SHADER 0x8B31
#define GL_ALL_BARRIER_BITS 0xFFFFFFFF

typedef struct {
    int freq;
    unsigned short format;
    unsigned char channels, silence;
    unsigned short samples, padding;
    u32 size;
    void *callback, *userdata;
} AudioSpec;

/* SDL_Event is 56 bytes; we only look at the type and the keycode. */
typedef union {
    u32 type;
    struct {
        u32 type, timestamp, windowID;
        unsigned char state, repeat, pad2, pad3;
        int scancode, sym;
    } key;
    unsigned char raw[64];
} Event;

typedef void *(*DlsymFn)(void *, const char *);

__attribute__((noreturn)) static inline void sys_exit(int code) {
    __asm__ volatile("syscall" ::"a"(231), "D"(code));
    __builtin_unreachable();
}

#endif
