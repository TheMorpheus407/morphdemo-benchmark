/* Heliotaxis. This payload is linked as a position-independent flat image. */
#include <stdint.h>

typedef struct {
    int frequency;
    uint16_t format;
    uint8_t channels, silence;
    uint16_t samples, padding;
    uint32_t size;
    void (*callback)(void *, float *, int);
    void *userdata;
} AudioSpec;

typedef void *(*FindSymbol)(void *, const char *);

typedef struct {
    int (*Init)(uint32_t);
    void *(*CreateWindow)(const char *, int, int, int, int, uint32_t);
    void *(*GL_CreateContext)(void *);
    void *(*GL_GetProcAddress)(const char *);
    int (*GL_SetSwapInterval)(int);
    void (*GL_GetDrawableSize)(void *, int *, int *);
    int (*OpenAudio)(AudioSpec *, AudioSpec *);
    void (*PauseAudio)(int);
    int (*PollEvent)(void *);
    void (*GL_SwapWindow)(void *);
    uint32_t (*GetTicks)(void);
    void (*Quit)(void);
    int (*ShowCursor)(int);
} SDL;

typedef struct {
    unsigned (*CreateShaderProgramv)(unsigned, int, const char **);
    void (*UseProgram)(unsigned);
    void (*Uniform4f)(int, float, float, float, float);
    void (*Rectf)(float, float, float, float);
    void (*Viewport)(int, int, int, int);
} GL;

static const char sdl_names[] =
    "SDL_Init\0SDL_CreateWindow\0SDL_GL_CreateContext\0SDL_GL_GetProcAddress\0"
    "SDL_GL_SetSwapInterval\0SDL_GL_GetDrawableSize\0SDL_OpenAudio\0SDL_PauseAudio\0"
    "SDL_PollEvent\0SDL_GL_SwapWindow\0SDL_GetTicks\0SDL_Quit\0SDL_ShowCursor";
static const char gl_names[] = "glCreateShaderProgramv\0glUseProgram\0"
    "glUniform4f\0glRectf\0glViewport";
static const char shader[] =
#include "shader.inc"
;

static uint32_t sample, entropy = 5831;

static inline float oscillator(float phase) {
    float result;
    float rad = phase * 6.2831853f;
    __asm__("fsin" : "=t"(result) : "0"(rad));
    return result;
}

static inline float decay(float x) {
    return 1.f / (1.f + x * x);
}

static inline float unit(float x) {
    return x < 0 ? 0 : x > 1 ? 1 : x;
}

static void music(void *unused, float *data, int bytes) {
    /* Progression every two measures, then a final tonic pedal. */
    const float roots[] = {55.f, 43.6535f, 65.4064f, 48.9994f};
    const float notes[] = {1.f, 1.189207f, 1.33484f, 1.498307f, 1.681793f, 2.f};
    uint32_t n = __atomic_load_n(&sample, __ATOMIC_RELAXED);
    for (int i = 0; i < bytes / 4; i += 2, n++) {
        float t = (float)n * (1.f / 48000.f);
        unsigned beat = n / 24000u;
        unsigned step = n / 6000u;
        float q = (n % 24000u) * (1.f / 48000.f);
        float v = (n % 6000u) * (1.f / 48000.f);
        float build = unit((t - 10.f) * .08f);
        float peak = unit((t - 27.f) * .22f);
        float coda = unit((49.f - t) * .14f);
        float root = roots[(beat >> 3) & 3u];
        if (beat >= 96) root = 55.f;
        float key = root * (n % 192000u) * (1.f / 48000.f);
        float envelope = unit((float)(n % 192000u) * (1.f / 9600.f))
                       * unit((float)(192000u - n % 192000u) * (1.f / 9600.f));
        entropy = entropy * 1664525u + 1013904223u;
        float noise = (int32_t)entropy * (1.f / 2147483648.f);
        /* Kick sweep and short bursts of filtered-by-envelope noise. */
        float kick = oscillator(48.f*q + 9.f * q / (.03f + q)) * decay(26.f*q);
        float drum = coda * (.13f + .06f*peak) * build * kick * ((beat & 1u) ? peak : 1.f);
        drum += coda * noise * (.014f + .035f*build*peak) * decay(v * 220.f)
              * ((step & 3u) == 2u ? 1.f : .2f);
        /* Rolling eighth-note FM bells with emerging sixteenths. */
        float note = root * (step & 4u ? 8.f : 4.f) * notes[(step ^ (step >> 3)) % 6u];
        float chime = oscillator(note * v + .44f * oscillator(note * v * 2.f) * decay(v * 20.f))
                    * decay(v * 12.f) * unit(v * 320.f);
        chime *= (.014f + .076f * build) * (step & 1u ? peak * coda : 1.f);
        float tension = oscillator(key * 2.f + .25f*oscillator(t * .31f));
        float wide = oscillator(key * 2.997f) + oscillator(key * 4.756f + t*.037f);
        float pad = envelope * (.063f * tension + .029f * wide) * (.38f + .62f * build);
        float air = (.016f + .028f * (1.f-build)) * noise * (.6f + .4f*oscillator(t * .24f));
        float stereo = .42f * chime * oscillator(step * .117f) + .012f * envelope * wide;
        float gain = unit(t*.52f) * unit((60.f-t)*.4f);
        float out = gain * (drum + chime + pad + air);
        data[i] = out + gain*stereo;
        data[i+1] = out - gain*stereo;
    }
    __atomic_store_n(&sample, n, __ATOMIC_RELAXED);
}

__attribute__((section(".entry")))
int demo(FindSymbol symbol) {
    SDL sdl;
    GL gl;
    const char *name = sdl_names;
    for (unsigned i = 0; i < sizeof(sdl)/8; i++) {
        ((void **)&sdl)[i] = symbol(0, name);
        while (*name++) {}
    }
    if (sdl.Init(0x30) < 0) return 2;
    void *window = sdl.CreateWindow("MORPH / Heliotaxis", 0x2fff0000, 0x2fff0000,
                                    1920, 1080, 0x1003);
    if (!window || !sdl.GL_CreateContext(window)) return 3;
    sdl.ShowCursor(0);
    name = gl_names;
    for (unsigned i = 0; i < sizeof(gl)/8; i++) {
        ((void **)&gl)[i] = sdl.GL_GetProcAddress(name);
        while (*name++) {}
    }
    const char *source = shader;
    gl.UseProgram(gl.CreateShaderProgramv(0x8b30, 1, &source));
    int width, height;
    sdl.GL_GetDrawableSize(window, &width, &height);
    gl.Viewport(0, 0, width, height);
    sdl.GL_SetSwapInterval(1);
    AudioSpec audio = {48000, 0x8120, 2, 0, 512, 0, 0, music, 0};
    int silent = sdl.OpenAudio(&audio, 0);
    sdl.PauseAudio(0);
    uint32_t start = sdl.GetTicks();
    for (;;) {
        uint32_t event[14];
        while (sdl.PollEvent(event)) {
            if (event[0] == 0x100 || (event[0] == 0x300 && event[5] == 27)) goto done;
        }
        float t = (float)(sdl.GetTicks() - start) * .001f;
        if (t >= 60.f) break;
        if (!silent) {
            float audio_time = (float)__atomic_load_n(&sample, __ATOMIC_RELAXED) * (1.f / 48000.f);
            t = audio_time > .015f ? audio_time - .015f : 0;
        }
        gl.Uniform4f(0, (float)width, (float)height, t, .5f + .5f*oscillator(t * .5f));
        gl.Rectf(-1.f, -1.f, 1.f, 1.f);
        sdl.GL_SwapWindow(window);
    }
done:
    sdl.Quit();
    return 0;
}
