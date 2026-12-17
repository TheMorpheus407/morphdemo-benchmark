/* main16k.c -- minimal SDL2 runtime of the 16k production.
 *
 * No libc: the entry point is a hand written _start, the monotonic clock is a
 * raw clock_gettime syscall and the only imported symbols are SDL2.
 *
 * One CLOCK_MONOTONIC reading is the master clock for both threads.  main16k()
 * stores the start time in t0 just before the audio device is unpaused, and
 * the audio callback locks its own position to that same clock the first time
 * it runs.  Sound and image therefore cannot drift apart, and no start-up
 * handshake (which would have to time out when there is no audio device) is
 * needed at all.
 */
#include "morph_gl.h"
#include "demo16k.h"

static double t0;        /* timeline origin, seconds */
static long   apos;      /* audio position, samples */
static SDL_AudioSpec sp;

/* CLOCK_MONOTONIC in seconds */
static double now(void)
{
    long ts[2];
    __asm__ volatile("push $228\n pop %%rax\n push $1\n pop %%rdi\n syscall"
                     : : "S"(ts) : "rax", "rdi", "rdx", "rcx", "r11", "memory");
    return (double)ts[0] + (double)ts[1] * 1e-9;
}

static void cb(void *u, u8 *s, int len)
{
    long a = apos;
    int n = len >> 3;
    (void)u;
    if (!a) a = (long)((now() - t0) * 48000.);   /* lock to the master clock */
    apos = a + n;
    demo16k_audio((float *)s, n, (int)a);
}

__asm__(".globl _start\n_start:\n call main16k\n"
        " mov %eax,%edi\n mov $231,%eax\n syscall\n");   /* exit_group */

/* reached only from the hand written _start above, which the LTO whole
   program analysis cannot see: keep the symbol alive */
__attribute__((used)) int main16k(void)
{
    SDL_Window *w;
    SDL_Event e;
    SDL_AudioDeviceID adev;
    int p = SDL_WINDOWPOS_CENTERED, dw, dh;

    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO);
    w = SDL_CreateWindow("MORPH", p, p, 1920, 1080,
                         SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN | SDL_WINDOW_BORDERLESS);
    SDL_GL_CreateContext(w);
    SDL_GL_SetSwapInterval(1);

    /* freq = 48000, format = AUDIO_F32LSB, channels = 2, silence = 0 */
    __builtin_memcpy(&sp, &(u64){ 0x281200000bb80ULL }, 8);
    /* samples = 1024, padding = 0 */
    __builtin_memcpy((char *)&sp + 8, &(u32){ 1024 }, 4);
    sp.callback = cb;
    adev = SDL_OpenAudioDevice(0, 0, &sp, 0, 0);

    SDL_GL_GetDrawableSize(w, &dw, &dh);
    demo16k_init(dw, dh, 0);
    SDL_PauseAudioDevice(adev, 0);      /* a no-op when adev failed to open */
    t0 = now();

    for (;;) {
        float t;
        while (SDL_PollEvent(&e))
            if (e.type == SDL_QUIT ||
                (e.type == SDL_KEYDOWN && e.sym == SDLK_ESCAPE)) return 0;
        t = (float)(now() - t0);
        if ((int)t >= 60) return 0;
        demo16k_frame(t);
        SDL_GL_SwapWindow(w);
    }
}
