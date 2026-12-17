/* morph_rt.c -- real-time runtime: SDL2 window + OpenGL 3.3 core context +
 * SDL2 audio device + master clock + main loop.
 *
 * Built without the C runtime startup files (-nostdlib): _start() below is the
 * ELF entry point.
 */
#include "morph_rt.h"

/* ------------------------------------------------------------------ entry -- */
__asm__(
    ".text\n"
    ".globl _start\n"
    "_start:\n"
    "  xor %ebp,%ebp\n"
    "  and $-16,%rsp\n"
    "  call morph_main\n"
    "  mov %eax,%edi\n"
    "  mov $231,%eax\n"          /* exit_group: the SDL audio thread must die too */
    "  syscall\n"
);

/* ---------------------------------------------------------------- audio --- */
static SDL_AudioDeviceID rt_adev;
static volatile u64 rt_audio_first;   /* performance counter of first callback */
static volatile u64 rt_t0;            /* timeline origin (0 = not started) */
static u64 rt_freq;
static long rt_audio_pos;             /* samples synthesized since stream start */
static double rt_audio_off;           /* timeline time of stream sample 0 */

static void rt_audio_cb(void *userdata, u8 *stream, int len)
{
    u64 pc = SDL_GetPerformanceCounter();
    int n = len >> 3;                 /* stereo float32 */
    float *f = (float *)stream;
    if (!rt_audio_first) rt_audio_first = pc;
    if (!rt_t0) {                     /* pre-roll: the production has not started */
        for (int i = 0; i < n * 2; i++) f[i] = 0.0f;
        return;
    }
    if (rt_audio_pos == 0)
        rt_audio_off = (double)(long long)(rt_audio_first - rt_t0) / (double)rt_freq;
    else {
        /* Safety net: if the device stalled, skip ahead instead of drifting
         * away from the picture. */
        double now = (double)(long long)(pc - rt_t0) / (double)rt_freq;
        double drift = now - (rt_audio_off + (double)rt_audio_pos / MORPH_SAMPLE_RATE);
        if (drift > 0.08) rt_audio_off += drift;
    }
    demo_audio(f, n, rt_audio_off + (double)rt_audio_pos / MORPH_SAMPLE_RATE);
    rt_audio_pos += n;
}

/* ----------------------------------------------------------------- main --- */
int morph_main(void)
{
    SDL_Window *win;
    SDL_GLContext ctx;
    u64 wait0;

    if (SDL_Init(SDL_INIT_VIDEO) != 0) morph_die("SDL video init failed");
    SDL_Init(SDL_INIT_AUDIO);          /* picture only if this fails */

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);

    win = SDL_CreateWindow(demo_title(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                           MORPH_WIDTH, MORPH_HEIGHT,
                           SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN | SDL_WINDOW_BORDERLESS);
    if (!win) morph_die("window creation failed");
    ctx = SDL_GL_CreateContext(win);
    if (!ctx) morph_die("OpenGL context creation failed");
    SDL_GL_SetSwapInterval(1);

    if (SDL_WasInit(SDL_INIT_AUDIO)) {
        SDL_AudioSpec want, have;
        want.freq = MORPH_SAMPLE_RATE;
        want.format = AUDIO_F32LSB;
        want.channels = 2;
        want.silence = 0;
        want.samples = 1024;
        want.padding = 0;
        want.size = 0;
        want.callback = rt_audio_cb;
        want.userdata = 0;
        rt_adev = SDL_OpenAudioDevice(0, 0, &want, &have, 0);
    }

    {
        int w, h;
        SDL_GL_GetDrawableSize(win, &w, &h);
        demo_init(w, h);
    }

    rt_freq = SDL_GetPerformanceFrequency();
    if (rt_adev) SDL_PauseAudioDevice(rt_adev, 0);

    /* Give the audio device a moment to start so that the production begins
     * with sound and picture aligned; never wait longer than 1.5 s. */
    wait0 = SDL_GetPerformanceCounter();
    while (!rt_audio_first &&
           (SDL_GetPerformanceCounter() - wait0) < (u64)(rt_freq * 3 / 2))
        SDL_Delay(4);
    rt_t0 = rt_audio_first ? rt_audio_first : SDL_GetPerformanceCounter();

    for (;;) {
        SDL_Event e;
        double t;
        int w, h;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) goto finish;
            if (e.type == SDL_KEYDOWN && e.sym == SDLK_ESCAPE) goto finish;
            if (e.type == SDL_WINDOWEVENT && e.state == SDL_WINDOWEVENT_CLOSE) goto finish;
        }
        t = (double)(SDL_GetPerformanceCounter() - rt_t0) / (double)rt_freq;
        if (t >= demo_duration()) break;
        SDL_GL_GetDrawableSize(win, &w, &h);
        demo_frame((float)t, w, h);
        SDL_GL_SwapWindow(win);
    }

finish:
    if (rt_adev) SDL_CloseAudioDevice(rt_adev);
    SDL_Quit();
    return 0;
}
