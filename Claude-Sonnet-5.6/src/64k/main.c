/* MORPH/64k "COSMOGONY" - host.
 *
 * The GPU synthesises the score (dry and reverb-send buses), traces a strange
 * attractor, then every frame splats eight million particles, renders the
 * background, builds a bloom pyramid and composes the picture.  The CPU adds a
 * feedback-delay-network reverb and a limiter to the sound. */
#include "rt.h"
#include "shaders.h"

#define NSAMP (11813 * 256)         /* 63 s of stereo at 48 kHz */
#define LENGTH_MS 63000u
#define COUNT 8388608u              /* must match common.glsl */

static float bus[NSAMP * 4];        /* dry left/right, send left/right */
static float mix[NSAMP * 2];
static float now;
static int width = 1920, height = 1080;

/* ---------------------------------------------------------------- audio -- */
static void master(void) {
    static float line[8][4096];
    static const int len[8] = {1433, 1601, 1867, 2053, 2251, 2399, 2617, 3001};
    float gain[8], low[8] = {0}, envelope = 0;
    int pos[8] = {0};
    for (int i = 0; i < 8; i++) {
        gain[i] = 1;
        for (int j = 0; j < len[i]; j++) gain[i] *= 0.999952f; /* RT60 3 s */
    }
    for (int n = 0; n < NSAMP; n++) {
        float in[2] = {0, 0}, v[8], wet[2] = {0, 0};
        if (n >= 1100) { /* pre-delay */
            in[0] = bus[(n - 1100) * 4 + 2];
            in[1] = bus[(n - 1100) * 4 + 3];
        }
        for (int i = 0; i < 8; i++) {
            float y = line[i][pos[i]];
            wet[i & 1] += (i & 2) ? -y : y;
            low[i] += 0.55f * (y - low[i]); /* air absorption */
            v[i] = low[i] * gain[i];
        }
        for (int s = 1; s < 8; s += s) /* Hadamard feedback matrix */
            for (int i = 0; i < 8; i++)
                if (!(i & s)) {
                    float a = v[i], b = v[i + s];
                    v[i] = a + b;
                    v[i + s] = a - b;
                }
        for (int i = 0; i < 8; i++) {
            line[i][pos[i]] = v[i] * 0.35355f + in[i & 1];
            if (++pos[i] == len[i]) pos[i] = 0;
        }
        float out[2], peak = 0;
        for (int c = 0; c < 2; c++) {
            out[c] = bus[n * 4 + c] + wet[c] * 0.22f;
            float a = out[c] < 0 ? -out[c] : out[c];
            if (a > peak) peak = a;
        }
        /* gentle bus compression, then a soft clipper */
        envelope = peak > envelope ? envelope + 0.004f * (peak - envelope) : envelope * 0.99992f;
        float g = envelope > 0.7f ? (0.7f + (envelope - 0.7f) * 0.4f) / envelope : 1;
        for (int c = 0; c < 2; c++) {
            float x = out[c] * g * 1.1f;
            x = x > 3 ? 3 : x < -3 ? -3 : x;
            mix[n * 2 + c] = 0.98f * x * (27 + x * x) / (27 + 9 * x * x);
        }
    }
}

/* -------------------------------------------------------------- picture -- */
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
    unsigned particles = program(GL_COMPUTE_SHADER, SH_PARTICLES);
    unsigned sky = program(GL_COMPUTE_SHADER, SH_SKY);
    unsigned post = program(GL_COMPUTE_SHADER, SH_POST);
    unsigned present = program(GL_FRAGMENT_SHADER, SH_PRESENT);
    storage(0, 1920 * 1080 * 16);   /* particle light */
    storage(1, 722820 * 16);        /* bloom and streaks */
    storage(2, 960 * 540 * 16);     /* sky */
    storage(4, 262144 * 16);        /* attractor */
    storage(3, (long)NSAMP * 16);   /* last bound: the generic binding reads it back */

    glUseProgram(synth);
    compute(0, NSAMP / 256, 1);
    glGetBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, sizeof bus, bus);
    glUseProgram(particles);
    compute(2, 1, 1);
    master();

    AudioSpec spec = {.freq = 48000, .format = AUDIO_F32, .channels = 2, .samples = 1024};
    unsigned dev = SDL_OpenAudioDevice(0, 0, &spec, 0, 0);
    SDL_QueueAudio(dev, mix, sizeof mix);
    SDL_PauseAudioDevice(dev, 0);

    unsigned t0 = SDL_GetTicks();
    for (;;) {
        Event ev;
        while (SDL_PollEvent(&ev))
            if (ev.type == SDL_QUIT_EV || (ev.type == SDL_KEYDOWN_EV && ev.key.sym == 27)) goto done;
        unsigned ms = SDL_GetTicks() - t0;
        if (ms > LENGTH_MS) break;
        now = ms > 30 ? (ms - 30) * .001f : 0; /* roughly the audio latency */

        glUseProgram(particles);
        compute(0, 1920 * 1080 / 256, 1);
        compute(1, COUNT / 256, 1);
        glUseProgram(sky);
        compute(0, 120, 68);
        glUseProgram(post);
        for (int level = 1; level <= 6; level++) compute(level, 120, 68);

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
