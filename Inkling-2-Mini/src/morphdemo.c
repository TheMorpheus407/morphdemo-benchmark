/*
 * MORPH — FROM NOISE TO ORDER
 * Shared engine for the three production tiers (64k / 16k / 4k).
 * A single continuous environment: first chaotic noise, then it condenses
 * into structured forms, then resolves into a glowing emblem.
 *
 * Production: Emergence (sparse noise) -> Transformation (noise condenses
 * into grids and waves) -> Resolution (clear form, word MORPH).
 *
 * Self-contained: procedural shaders and procedural audio, no assets.
 */

#define GL_GLEXT_PROTOTYPES
#include <SDL2/SDL.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef TIER_NAME
#define TIER_NAME "64k"
#endif

#define SR 48000.0f
#define DT (1.0f / SR)
#define PIECE_SECONDS 60.0f

/*  ---------- tier selection  ---------- */
#if defined(TIER_64K)
#define TIER_FBM 5
#define TIER_MAX_PAD 4
#define TIER_GLOW 1
#elif defined(TIER_16K)
#define TIER_FBM 3
#define TIER_MAX_PAD 3
#define TIER_GLOW 1
#else
#define TIER_FBM 2
#define TIER_MAX_PAD 2
#define TIER_GLOW 0
#endif

/*  ---------- timing / structure  ---------- */
static float smoothstepf(float a, float b, float x) {
    float t = (x - a) / (b - a);
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    return t * t * (3.0f - 2.0f * t);
}

/* order: 0.05 (emergence) -> 0.85 (transformation) -> 1.0 (resolution) */
static float orderAt(float t) {
    float b = smoothstepf(13.0f, 42.0f, t);
    float c = smoothstepf(45.0f, 52.0f, t);
    float o = 0.05f + 0.80f * b + 0.15f * c;
    return o > 1.0f ? 1.0f : o;
}

/* tempo map (beats per second) */
static float tempoAt(float t) {
    if (t < 13.0f) return 0.0f;
    if (t < 42.0f) {
        float u = (t - 13.0f) / 29.0f;
        return 1.2f + 0.8f * u;   /* 72 -> 120 bpm */
    }
    if (t < 45.0f) return 2.0f;
    return 1.5f;                  /* resolution: 90 bpm */
}

/* beat phase (units of beats) at time t */
static float beatPhase(float t) {
    if (t < 13.0f) return 0.0f;
    if (t < 42.0f) {
        float u = t - 13.0f;
        return 1.2f * u + (0.8f / 29.0f) * u * u * 0.5f;
    }
    if (t < 45.0f) {
        float u = t - 42.0f;
        return 47.6f + 2.0f * u;
    }
    float u = t - 45.0f;
    return 47.6f + 2.0f * 3.0f + 1.5f * u;
}

static float beatPulse(float t) {
    float bp = beatPhase(t);
    if (bp <= 0.0f) return 0.0f;
    float frac = bp - floorf(bp);
    float p = expf(-7.0f * frac);
    return p * smoothstepf(12.5f, 15.5f, t) * smoothstepf(0.05f, 0.12f, orderAt(t));
}

/*  ---------- audio engine  ---------- */
typedef struct {
    uint32_t rng;
    float    lp;
    float    kick_env;
    float    hat_env;
    float    arp_phase;
    float    arp_env;
    int      arp_step;
    int      kick_beat;
} Audio;

static Audio g_audio;

static Uint32 g_start_ticks = 0;

static float g_piece_seconds = PIECE_SECONDS;
static float pieceTime(void) {
    float t = ((float)SDL_GetTicks() - (float)g_start_ticks) / 1000.0f;
    return t < 0.0f ? 0.0f : (t > g_piece_seconds ? g_piece_seconds : t);
}

static uint32_t rng_next(Audio *a) {
    a->rng = a->rng * 1103515245u + 12345u;
    return a->rng;
}

static const float PENTA[6] = { 220.00f, 261.63f, 293.66f, 329.63f, 392.00f, 440.00f };
static const float PAD[4]   = { 220.00f, 261.63f, 329.63f, 440.00f };

static void synthesize(Audio *a, float t, int n, int16_t *out) {
    for (int i = 0; i < n; i++) {
        float tt = t + i * DT;
        float o = orderAt(tt);
        float bp = beatPhase(tt);
        float tempo = tempoAt(tt);

        int bfloor = (int)floorf(bp);
        if (tempo > 0.0f && bfloor != a->kick_beat) {
            a->kick_beat = bfloor;
            a->kick_env = 1.0f;
            a->hat_env = 0.60f;
        }
        a->kick_env *= expf(-DT / 0.09f);
        a->hat_env  *= expf(-DT / 0.018f);

        a->arp_phase += tempo * 2.0f * DT;
        if (a->arp_phase >= 1.0f) {
            a->arp_phase -= 1.0f;
            a->arp_step = (a->arp_step + 1) % 6;
            a->arp_env = 1.0f;
        }
        a->arp_env *= expf(-DT / 0.16f);

        float n0 = (float)(rng_next(a) >> 16) / 16384.0f - 1.0f;
        a->lp += 0.05f * (n0 - a->lp);

        float padGain = smoothstepf(0.72f, 0.92f, o) * 0.20f;
        float pad = 0.0f;
        for (int v = 0; v < TIER_MAX_PAD; v++) {
            float f = PAD[v];
            float det = (v == 0) ? 1.0000f : (v == 1) ? 1.0007f : (v == 2) ? 0.9993f : 1.0012f;
            float amp = padGain * (v == 3 ? 0.5f : 1.0f);
            pad += amp * (0.82f + 0.18f * sinf(6.28318530718f * 0.55f * tt)) * sinf(6.28318530718f * f * det * tt);
        }

        float arpGain = smoothstepf(0.10f, 0.45f, o) * (1.0f - 0.65f * smoothstepf(0.86f, 0.96f, o)) * 0.22f;
        float arpNote = PENTA[a->arp_step % 6];
        float arp = a->arp_env * arpGain * (sinf(6.28318530718f * arpNote * tt) + 0.35f * sinf(6.28318530718f * 2.0f * arpNote * tt));

        float kickGain = smoothstepf(0.15f, 0.40f, o) * 0.85f;
        float kick = a->kick_env * kickGain * (sinf(6.28318530718f * 72.0f * tt) * 0.55f + 0.50f * sinf(6.28318530718f * 38.0f * tt));

        float hat = a->hat_env * smoothstepf(0.25f, 0.55f, o) * 0.20f * n0 * 0.9f;

        float droneGain = (1.0f - smoothstepf(0.10f, 0.42f, o)) * 0.30f;
        float drone = droneGain * (sinf(6.28318530718f * 109.3f * tt) + 0.6f * sinf(6.28318530718f * 109.9f * tt));

        float noiseGain = 0.55f * (1.0f - smoothstepf(0.18f, 0.55f, o)) + 0.11f * (1.0f - smoothstepf(0.80f, 0.97f, o)) + 0.04f;
        float bed = a->lp * noiseGain;

        float master = pad + arp + kick + hat + drone + bed;
        master = tanhf(master * 1.35f);

        int s = (int)(master * 15500.0f);
        if (s > 32767) s = 32767;
        if (s < -32768) s = -32768;
        float decor = (float)(rng_next(a) >> 16) / 65536.0f - 0.5f;
        int sL = s + (int)(decor * 1800.0f);
        int sR = s - (int)(decor * 1800.0f);
        out[2 * i + 0] = (int16_t)sL;
        out[2 * i + 1] = (int16_t)sR;
    }
}

static void reset_engine(Audio *a) {
    a->rng = 0x12345678u;
    a->lp = 0.0f;
    a->kick_env = 0.0f;
    a->hat_env = 0.0f;
    a->arp_phase = 0.0f;
    a->arp_env = 0.0f;
    a->arp_step = 0;
    a->kick_beat = -1;
}

static void audio_callback(void *ud, Uint8 *stream, int len) {
    Audio *a = (Audio *)ud;
    if (a->rng == 0) reset_engine(a);
    float t = pieceTime();
    synthesize(a, t, len >> 2, (int16_t *)stream);
}

/* offline audio test: render the piece to a stereo 16-bit WAV */
static uint32_t wav_write_u32(FILE *f, uint32_t v) { (void)fwrite(&v, 1, 4, f); return v; }

static int testRenderWav(const char *path) {
    uint32_t total = (uint32_t)(PIECE_SECONDS * SR);
    int16_t *buf = malloc((size_t)total * 4u);
    if (!buf) { fprintf(stderr, "alloc fail\n"); return 1; }
    Audio a;
    reset_engine(&a);
    float t = 0.0f;
    while (t < PIECE_SECONDS) {
        float frac = PIECE_SECONDS - t;
        int n = (int)(0.05f * SR);
        if (frac < 0.05f) n = (int)(frac * SR);
        synthesize(&a, t, n, buf + (size_t)(uint32_t)(t * SR) * 2u);
        t += 0.05f;
    }
    FILE *f = fopen(path, "wb");
    if (!f) { fprintf(stderr, "open %s fail\n", path); free(buf); return 1; }
    uint32_t dataSize = total * 4u;
    uint32_t riffSize = 36u + dataSize;
    uint16_t fmt = 1, ch = 2, blockAlign = 4, bits = 16;
    uint32_t byteRate = (uint32_t)SR * 4u;
    fwrite("RIFF", 1, 4, f);
    wav_write_u32(f, riffSize);
    fwrite("WAVE", 1, 4, f);
    fwrite("fmt ", 1, 4, f);
    wav_write_u32(f, 16u);
    fwrite(&fmt, 1, 2, f);
    fwrite(&ch, 1, 2, f);
    wav_write_u32(f, (uint32_t)SR);
    wav_write_u32(f, byteRate);
    fwrite(&blockAlign, 1, 2, f);
    fwrite(&bits, 1, 2, f);
    fwrite("data", 1, 4, f);
    wav_write_u32(f, dataSize);
    fwrite(buf, 1, (size_t)dataSize, f);
    fclose(f);
    free(buf);
    return 0;
}

#include "shaders.h"

/*  ---------- tiny GL helper  ---------- */
static GLuint compileShader(GLenum type, const char *src) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, (const GLchar *const *)&src, NULL);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048] = {0};
        glGetShaderInfoLog(s, sizeof(log), NULL, log);
        fprintf(stderr, "shader %s failed:\n%s\n", type == GL_VERTEX_SHADER ? "vert" : "frag", log);
        exit(1);
    }
    return s;
}

static GLuint makeProgram(const char *vertSrc, const char *fragSrc, GLuint *posLocOut, GLuint *uRes, GLuint *uTime, GLuint *uOrder, GLuint *uPulse) {
    GLuint v = compileShader(GL_VERTEX_SHADER, vertSrc);
    GLuint f = compileShader(GL_FRAGMENT_SHADER, fragSrc);
    GLuint p = glCreateProgram();
    glAttachShader(p, v);
    glAttachShader(p, f);
    glLinkProgram(p);
    GLint ok = 0;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048] = {0};
        glGetProgramInfoLog(p, sizeof(log), NULL, log);
        fprintf(stderr, "link failed:\n%s\n", log);
        exit(1);
    }
    glDeleteShader(v);
    glDeleteShader(f);
    *posLocOut = (GLuint)glGetAttribLocation(p, "a_pos");
    *uRes = (GLuint)glGetUniformLocation(p, "u_res");
    *uTime = (GLuint)glGetUniformLocation(p, "u_time");
    *uOrder = (GLuint)glGetUniformLocation(p, "u_order");
    *uPulse = (GLuint)glGetUniformLocation(p, "u_pulse");
    return p;
}

/*  ---------- main  ---------- */
int main(void) {
    { const char *wav = getenv("MORPH_WAV_OUT"); if (wav && wav[0]) return testRenderWav(wav); }
    { const char *ev = getenv("MORPH_SECONDS"); if (ev && atof(ev) > 0.5f) g_piece_seconds = atof(ev); }
    float g_force_order = -1.0f;
    { const char *ev = getenv("MORPH_FORCE_ORDER"); if (ev) g_force_order = atof(ev); }
    float g_force_time = -1.0f;
    { const char *ev = getenv("MORPH_FORCE_TIME"); if (ev) g_force_time = atof(ev); }
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 6);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

    SDL_Window *win = SDL_CreateWindow("MORPH",
                                       SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                       1920, 1080, SDL_WINDOW_SHOWN | SDL_WINDOW_OPENGL);
    if (!win) {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        return 1;
    }
    SDL_GLContext wgl = SDL_GL_CreateContext(win);
    if (!wgl) {
        fprintf(stderr, "GL context failed: %s\n", SDL_GetError());
        return 1;
    }

    GLuint posLoc, uRes, uTime, uOrder, uPulse;
    GLuint prog = makeProgram(VERT, getFrag(), &posLoc, &uRes, &uTime, &uOrder, &uPulse);

    static const GLfloat V[8] = { -1.f, -1.f,  1.f, -1.f,  -1.f, 1.f,  1.f, 1.f };
    GLuint vao = 0;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glDisableVertexAttribArray(0);
    GLuint vbo = 0;
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(V), V, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), 0);
    glEnableVertexAttribArray(0);

    SDL_AudioSpec want;
    SDL_zero(want);
    want.freq = (int)SR;
    want.format = AUDIO_S16SYS;
    want.channels = 2;
    want.samples = 1024;
    want.callback = audio_callback;
    want.userdata = &g_audio;
    SDL_AudioSpec got;
    g_start_ticks = SDL_GetTicks();
    SDL_AudioDeviceID dev = SDL_OpenAudioDevice(NULL, 0, &want, &got, SDL_AUDIO_ALLOW_ANY_CHANGE);
    if (dev == 0) {
        fprintf(stderr, "audio open failed: %s\n", SDL_GetError());
        return 1;
    }
    SDL_PauseAudioDevice(dev, 0);

    g_audio.rng = 0;
    g_audio.kick_beat = -1;
    g_audio.kick_env = 0.0f;
    g_audio.hat_env = 0.0f;
    g_audio.arp_phase = 0.0f;
    g_audio.arp_env = 0.0f;
    g_audio.arp_step = 0;
    g_audio.lp = 0.0f;

    int quit = 0;
    while (!quit) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) quit = 1;
            if (ev.type == SDL_KEYDOWN && ev.key.keysym.sym == SDLK_ESCAPE) quit = 1;
        }

        float t = pieceTime();
        if (g_force_time >= 0.0f) t = g_force_time;
        if (t >= g_piece_seconds && g_force_time < 0.0f) break;

        float o = orderAt(t);
        if (g_force_order >= 0.0f) o = g_force_order;
        float pulse = beatPulse(t);

        glViewport(0, 0, 1920, 1080);
        glUseProgram(prog);
        glUniform2f(uRes, 1920.0f, 1080.0f);
        glUniform1f(uTime, t);
        glUniform1f(uOrder, o);
        glUniform1f(uPulse, pulse);

        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

        SDL_GL_SwapWindow(win);

        SDL_Delay(16);
    }

    SDL_GL_DeleteContext(wgl);
    SDL_DestroyWindow(win);
    SDL_CloseAudioDevice(dev);
    SDL_Quit();
    return 0;
}
