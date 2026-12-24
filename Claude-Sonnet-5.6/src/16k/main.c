/* MORPH/16k "ANNEAL" - host.
 *
 * All sound and pictures are computed by the GPU: the soundtrack is rendered
 * up front by two compute passes, every frame is ray-marched by a compute
 * shader, filtered into a bloom pyramid and composed by a fragment shader. */
#include "rt.h"
#include "shaders.h"

#define NSAMP (11532 * 256)         /* 61.5 s of stereo at 48 kHz */
#define LENGTH_MS 61300u

static float audio[NSAMP * 2];
static float now;
static int width = 1920, height = 1080;

static unsigned program(unsigned type, const char *src) {
    const char *parts[2] = {SH_COMMON, src};
    return glCreateShaderProgramv(type, 2, parts);
}

static void storage(unsigned binding, long size) {
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, binding, binding + 1);
    glBufferData(GL_SHADER_STORAGE_BUFFER, size, 0, GL_DYNAMIC_COPY);
}

static void uniforms(unsigned mode) { glUniform4f(0, now, (float)mode, (float)width, (float)height); }

static void compute(unsigned mode, unsigned gx, unsigned gy) {
    uniforms(mode);
    glDispatchCompute(gx, gy, 1);
    glMemoryBarrier(GL_ALL_BARRIER_BITS);
}

static void demo_main(void) {
    SDL_SetHint("SDL_VIDEODRIVER", "x11,wayland");
    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO);
    void *window = SDL_CreateWindow("MORPH", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN_DESKTOP);
    SDL_GL_CreateContext(window);
    rt_load(); /* GL */
    SDL_GL_SetSwapInterval(1);
    SDL_ShowCursor(0);

    unsigned synth = program(GL_COMPUTE_SHADER, SH_SYNTH);
    unsigned render = program(GL_COMPUTE_SHADER, SH_RENDER);
    unsigned post = program(GL_COMPUTE_SHADER, SH_POST);
    unsigned present = program(GL_FRAGMENT_SHADER, SH_PRESENT);
    storage(0, 1920 * 1080 * 16);
    storage(1, 690420 * 16);
    storage(2, (long)NSAMP * 16);
    storage(3, (long)NSAMP * 8); /* last bound: the generic binding reads it back */

    glUseProgram(synth);
    compute(0, NSAMP / 256, 1);
    compute(1, NSAMP / 256, 1);
    glGetBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, sizeof audio, audio);

    AudioSpec spec = {.freq = 48000, .format = AUDIO_F32, .channels = 2, .samples = 1024};
    unsigned dev = SDL_OpenAudioDevice(0, 0, &spec, 0, 0);
    SDL_QueueAudio(dev, audio, sizeof audio);
    SDL_PauseAudioDevice(dev, 0);

    unsigned t0 = SDL_GetTicks();
    for (;;) {
        Event ev;
        while (SDL_PollEvent(&ev))
            if (ev.type == SDL_QUIT_EV || (ev.type == SDL_KEYDOWN_EV && ev.key.sym == 27)) goto done;
        unsigned ms = SDL_GetTicks() - t0;
        if (ms > LENGTH_MS) break;
        now = ms * .001f;

        glUseProgram(render);
        compute(0, 240, 135);
        glUseProgram(post);
        for (int level = 1; level <= 5; level++) compute(level, 120, 68);

        SDL_GL_GetDrawableSize(window, &width, &height);
        glViewport(0, 0, width, height);
        glUseProgram(present);
        uniforms(0);
        glRecti(-1, -1, 1, 1);
        SDL_GL_SwapWindow(window);
    }
done:
    SDL_Quit();
}
