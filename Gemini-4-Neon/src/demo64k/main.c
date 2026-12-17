#include "../common/mini_sdl_gl.h"
#include "shaders_64k.h"
#include "synth.h"

#define NUM_PARTICLES 262144

/* OpenGL 4.5 Core Compute + MRT + Multi-Pass FBO function pointers */
static PFN_glCreateShader           p_glCreateShader;
static PFN_glShaderSource           p_glShaderSource;
static PFN_glCompileShader          p_glCompileShader;
static PFN_glCreateProgram          p_glCreateProgram;
static PFN_glAttachShader           p_glAttachShader;
static PFN_glLinkProgram            p_glLinkProgram;
static PFN_glUseProgram             p_glUseProgram;
static PFN_glGetUniformLocation     p_glGetUniformLocation;
static PFN_glUniform1i              p_glUniform1i;
static PFN_glUniform4f              p_glUniform4f;
static PFN_glGenVertexArrays        p_glGenVertexArrays;
static PFN_glBindVertexArray        p_glBindVertexArray;
static PFN_glGenFramebuffers        p_glGenFramebuffers;
static PFN_glBindFramebuffer        p_glBindFramebuffer;
static PFN_glFramebufferTexture2D   p_glFramebufferTexture2D;
static PFN_glDrawBuffers            p_glDrawBuffers;
static PFN_glGenBuffers             p_glGenBuffers;
static PFN_glBindBuffer             p_glBindBuffer;
static PFN_glBufferData             p_glBufferData;
static PFN_glBindBufferBase         p_glBindBufferBase;
static PFN_glDispatchCompute        p_glDispatchCompute;
static PFN_glMemoryBarrier          p_glMemoryBarrier;

static void load_gl(void) {
    p_glCreateShader         = (PFN_glCreateShader)SDL_GL_GetProcAddress("glCreateShader");
    p_glShaderSource         = (PFN_glShaderSource)SDL_GL_GetProcAddress("glShaderSource");
    p_glCompileShader        = (PFN_glCompileShader)SDL_GL_GetProcAddress("glCompileShader");
    p_glCreateProgram        = (PFN_glCreateProgram)SDL_GL_GetProcAddress("glCreateProgram");
    p_glAttachShader         = (PFN_glAttachShader)SDL_GL_GetProcAddress("glAttachShader");
    p_glLinkProgram          = (PFN_glLinkProgram)SDL_GL_GetProcAddress("glLinkProgram");
    p_glUseProgram           = (PFN_glUseProgram)SDL_GL_GetProcAddress("glUseProgram");
    p_glGetUniformLocation   = (PFN_glGetUniformLocation)SDL_GL_GetProcAddress("glGetUniformLocation");
    p_glUniform1i            = (PFN_glUniform1i)SDL_GL_GetProcAddress("glUniform1i");
    p_glUniform4f            = (PFN_glUniform4f)SDL_GL_GetProcAddress("glUniform4f");
    p_glGenVertexArrays      = (PFN_glGenVertexArrays)SDL_GL_GetProcAddress("glGenVertexArrays");
    p_glBindVertexArray      = (PFN_glBindVertexArray)SDL_GL_GetProcAddress("glBindVertexArray");
    p_glGenFramebuffers      = (PFN_glGenFramebuffers)SDL_GL_GetProcAddress("glGenFramebuffers");
    p_glBindFramebuffer      = (PFN_glBindFramebuffer)SDL_GL_GetProcAddress("glBindFramebuffer");
    p_glFramebufferTexture2D = (PFN_glFramebufferTexture2D)SDL_GL_GetProcAddress("glFramebufferTexture2D");
    p_glDrawBuffers          = (PFN_glDrawBuffers)SDL_GL_GetProcAddress("glDrawBuffers");
    p_glGenBuffers           = (PFN_glGenBuffers)SDL_GL_GetProcAddress("glGenBuffers");
    p_glBindBuffer           = (PFN_glBindBuffer)SDL_GL_GetProcAddress("glBindBuffer");
    p_glBufferData           = (PFN_glBufferData)SDL_GL_GetProcAddress("glBufferData");
    p_glBindBufferBase       = (PFN_glBindBufferBase)SDL_GL_GetProcAddress("glBindBufferBase");
    p_glDispatchCompute      = (PFN_glDispatchCompute)SDL_GL_GetProcAddress("glDispatchCompute");
    p_glMemoryBarrier        = (PFN_glMemoryBarrier)SDL_GL_GetProcAddress("glMemoryBarrier");
}

static GLuint compile_sh(GLenum type, const char *src) {
    GLuint s = p_glCreateShader(type);
    p_glShaderSource(s, 1, &src, 0);
    p_glCompileShader(s);
    return s;
}

static GLuint link_vf(GLuint vs, const char *fsrc) {
    GLuint fs = compile_sh(GL_FRAGMENT_SHADER, fsrc);
    GLuint p = p_glCreateProgram();
    p_glAttachShader(p, vs);
    p_glAttachShader(p, fs);
    p_glLinkProgram(p);
    return p;
}

static GLuint link_comp(const char *csrc) {
    GLuint cs = compile_sh(GL_COMPUTE_SHADER, csrc);
    GLuint p = p_glCreateProgram();
    p_glAttachShader(p, cs);
    p_glLinkProgram(p);
    return p;
}

typedef struct {
    GLuint fb;
    GLuint tex;
    GLuint depth_tex;
    int w, h;
} FBO;

static GLuint make_tex(int w, int h, GLint ifmt, GLenum fmt, GLint filt) {
    GLuint tx = 0;
    glGenTextures(1, &tx);
    glBindTexture(GL_TEXTURE_2D, tx);
    glTexImage2D(GL_TEXTURE_2D, 0, ifmt, w, h, 0, fmt, GL_FLOAT, 0);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filt);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filt);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    return tx;
}

static void init_fbo(FBO *f, int w, int h, int with_depth) {
    f->w = w; f->h = h;
    f->tex = make_tex(w, h, GL_RGBA16F, GL_RGBA, GL_LINEAR);
    f->depth_tex = with_depth ? make_tex(w, h, GL_R32F, GL_RED, GL_NEAREST) : 0;
    p_glGenFramebuffers(1, &f->fb);
    p_glBindFramebuffer(GL_FRAMEBUFFER, f->fb);
    p_glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, f->tex, 0);
    if (with_depth) {
        p_glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, f->depth_tex, 0);
    }
}

static void resize_fbo(FBO *f, int w, int h) {
    if (f->w == w && f->h == h) return;
    f->w = w; f->h = h;
    glBindTexture(GL_TEXTURE_2D, f->tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, w, h, 0, GL_RGBA, GL_FLOAT, 0);
    if (f->depth_tex) {
        glBindTexture(GL_TEXTURE_2D, f->depth_tex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R32F, w, h, 0, GL_RED, GL_FLOAT, 0);
    }
}

/* Shared 5-act camera choreography (exact match between scene.frag & part.vert!) */
static void eval_camera(float t, float kick, float camPos[4], float camTgt[4]) {
    float s1 = s64_sm(10.0f, 14.5f, t);
    float s2 = s64_sm(23.0f, 27.5f, t);
    float s3 = s64_sm(37.0f, 41.0f, t);
    float s4 = s64_sm(50.0f, 54.0f, t);
    float a1 = 1.0f - s1;
    float a2 = s1 * (1.0f - s2);
    float a3 = s2 * (1.0f - s3);
    float a4 = s3 * (1.0f - s4);
    float a5 = s4;

    /* Subtle kinetic impact micro-shake on drops & kick hits */
    float shake = (0.04f * kick * (a2 + a3 + a4 * 0.7f))
                + expf(-powf((t - 39.0f) * 2.5f, 2.0f)) * 0.25f;

    float ro[3] = {
        (sinf(t * 0.35f) * 1.4f) * a1
      + (sinf(t * 0.55f) * 1.1f) * a2
      + (sinf(t * 0.26f) * 2.4f) * a3
      + (sinf(t * 0.22f) * 1.1f) * a4
      + (sinf((t - 52.0f) * 0.18f) * 3.8f) * a5
      + sinf(t * 47.0f) * shake,

        (cosf(t * 0.28f) * 0.6f) * a1
      + (-0.45f + sinf(t * 0.4f) * 0.35f) * a2
      + (0.75f + sinf(t * 0.3f) * 0.75f) * a3
      + (0.25f + sinf(t * 0.28f) * 0.18f) * a4
      + (0.85f + 2.85f * s64_sm(51.5f, 59.0f, t)) * a5
      + cosf(t * 53.0f) * shake,

        (-7.5f + sinf(t * 0.25f) * 0.8f) * a1
      + (-6.5f) * a2
      + (-7.6f + cosf(t * 0.22f) * 0.8f) * a3
      + (-11.4f + sinf(t * 0.2f) * 0.45f) * a4
      + (-12.8f - 3.6f * s64_sm(51.5f, 59.5f, t)) * a5
    };

    float ta[3] = {
        sinf(t * 0.25f) * 0.5f * a2,
        (-0.35f) * a2 + (0.35f) * a3 + (0.12f) * a4 + (-0.25f) * a5,
        (6.0f) * a2 + (0.2f) * (a3 + a4 + a5)
    };

    camPos[0] = ro[0]; camPos[1] = ro[1]; camPos[2] = ro[2];
    camPos[3] = 1.48f - 0.12f * a2; /* dynamic wide-angle fov during canyon dive */
    camTgt[0] = ta[0]; camTgt[1] = ta[1]; camTgt[2] = ta[2];
    camTgt[3] = sinf(t * 0.42f) * 0.18f * a2 + sinf(t * 0.2f) * 0.06f * a3; /* roll */
}

static Synth64k g_synth64;
static float g_abuf64[2048];

__attribute__((used))
int demo_main(void) {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) return 1;
    int audio_ok = (SDL_Init(SDL_INIT_AUDIO) == 0);

    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 5);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

    void *win = SDL_CreateWindow("MORPH", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN_DESK);
    if (!win) return 1;
    void *ctx = SDL_GL_CreateContext(win);
    if (!ctx) return 1;
    SDL_GL_SetSwapInterval(1);
    SDL_ShowCursor(0);
    load_gl();

    GLuint vao = 0;
    p_glGenVertexArrays(1, &vao);
    p_glBindVertexArray(vao);

    GLuint vs_quad = compile_sh(GL_VERTEX_SHADER, SHADER_QUAD_64K);
    GLuint vs_part = compile_sh(GL_VERTEX_SHADER, SHADER_PVERT_64K);

    GLuint p_comp  = link_comp(SHADER_COMP_64K);
    GLuint p_scene = link_vf(vs_quad, SHADER_SCENE_64K);
    GLuint p_part  = link_vf(vs_part, SHADER_PFRAG_64K);
    GLuint p_flare = link_vf(vs_quad, SHADER_FLARE_64K);
    GLuint p_bloom = link_vf(vs_quad, SHADER_BLOOM_64K);
    GLuint p_post  = link_vf(vs_quad, SHADER_POST_64K);

    /* Allocate 262,144-particle GPU SSBO (12 MiB) */
    GLuint ssbo = 0;
    p_glGenBuffers(1, &ssbo);
    p_glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssbo);
    p_glBufferData(GL_SHADER_STORAGE_BUFFER, (GLsizeiptr)NUM_PARTICLES * 48, 0, GL_DYNAMIC_DRAW);
    p_glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, ssbo);

    int w = 1920, h = 1080;
    SDL_GL_GetDrawableSize(win, &w, &h);
    if (w < 64) w = 1920;
    if (h < 64) h = 1080;

    FBO scene, flare, bl1, bl2, bl3;
    init_fbo(&scene, w, h, 1); /* MRT: RGBA16F color + R32F linear depth */
    init_fbo(&flare, w / 2, h / 2, 0);
    init_fbo(&bl1,   w / 2, h / 2, 0);
    init_fbo(&bl2,   w / 4, h / 4, 0);
    init_fbo(&bl3,   w / 8, h / 8, 0);

    /* Uniform locations */
    GLint uc_time = p_glGetUniformLocation(p_comp, "uTime");
    GLint uc_s1   = p_glGetUniformLocation(p_comp, "uSync1");
    GLint uc_s2   = p_glGetUniformLocation(p_comp, "uSync2");

    GLint us_tr   = p_glGetUniformLocation(p_scene, "uTimeRes");
    GLint us_s1   = p_glGetUniformLocation(p_scene, "uSync1");
    GLint us_s2   = p_glGetUniformLocation(p_scene, "uSync2");
    GLint us_cp   = p_glGetUniformLocation(p_scene, "uCamPos");
    GLint us_ct   = p_glGetUniformLocation(p_scene, "uCamTgt");

    GLint up_tr   = p_glGetUniformLocation(p_part, "uTimeRes");
    GLint up_cp   = p_glGetUniformLocation(p_part, "uCamPos");
    GLint up_ct   = p_glGetUniformLocation(p_part, "uCamTgt");
    GLint up_dep  = p_glGetUniformLocation(p_part, "uDepth");

    GLint uf_sc   = p_glGetUniformLocation(p_flare, "uScene");
    GLint uf_par  = p_glGetUniformLocation(p_flare, "uFlare");

    GLint ub_tex  = p_glGetUniformLocation(p_bloom, "uTex");
    GLint ub_par  = p_glGetUniformLocation(p_bloom, "uBloom");

    GLint uo_sc   = p_glGetUniformLocation(p_post, "uScene");
    GLint uo_b1   = p_glGetUniformLocation(p_post, "uBloom1");
    GLint uo_b2   = p_glGetUniformLocation(p_post, "uBloom2");
    GLint uo_b3   = p_glGetUniformLocation(p_post, "uBloom3");
    GLint uo_fl   = p_glGetUniformLocation(p_post, "uFlare");
    GLint uo_par  = p_glGetUniformLocation(p_post, "uPost");

    /* Seed 262,144 particles on GPU */
    p_glUseProgram(p_comp);
    p_glUniform4f(uc_time, 0.0f, 0.016f, 1.0f, 0.0f);
    p_glUniform4f(uc_s1, 0, 0, 0, 0);
    p_glUniform4f(uc_s2, 0, 0, 0, 0);
    p_glDispatchCompute(NUM_PARTICLES / 256, 1, 1);
    p_glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);

    /* Start procedural 9-instrument symphonic soundtrack */
    synth64k_init(&g_synth64);
    SDL_AudioSpec want = {SR64K, AUDIO_F32LSB, 2, 0, 1024, 0, 0, 0, 0}, have;
    uint32_t dev = audio_ok ? SDL_OpenAudioDevice(0, 0, &want, &have, 0) : 0;
    if (dev) {
        for (int k = 0; k < 4; k++) {
            synth64k_render(&g_synth64, g_abuf64, 1024);
            SDL_QueueAudio(dev, g_abuf64, sizeof(g_abuf64));
        }
        SDL_PauseAudioDevice(dev, 0);
    }

    glEnable(GL_PROGRAM_POINT_SIZE);

    uint64_t freq = SDL_GetPerformanceFrequency();
    uint64_t t0 = SDL_GetPerformanceCounter();
    uint64_t prev = t0;
    float sm[8] = {0};
    int run = 1;
    static const GLenum bufs2[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
    static const GLenum bufs1[1] = {GL_COLOR_ATTACHMENT0};

    while (run) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT || (ev.type == SDL_KEYDOWN &&
                (ev.key.keysym.sym == SDLK_ESCAPE || ev.key.keysym.scancode == SDL_SCANCODE_ESCAPE))) {
                run = 0;
            }
        }
        if (!run) break;

        uint64_t now = SDL_GetPerformanceCounter();
        float t = (float)((double)(now - t0) / (double)freq);
        float dt = (float)((double)(now - prev) / (double)freq);
        prev = now;
        if (dt > 0.05f) dt = 0.05f;
        if (dt < 0.001f) dt = 0.001f;
        if (t >= DUR64K) break;

        /* Refill real-time audio buffer */
        if (dev) {
            while (SDL_GetQueuedAudioSize(dev) < 4096u * 8u &&
                   g_synth64.pos < (uint64_t)(DUR64K * SR64K) + 4096u) {
                synth64k_render(&g_synth64, g_abuf64, 1024);
                SDL_QueueAudio(dev, g_abuf64, sizeof(g_abuf64));
            }
        } else {
            uint64_t target = (uint64_t)(t * (float)SR64K) + 2048u;
            while (g_synth64.pos < target) synth64k_render(&g_synth64, g_abuf64, 1024);
        }

        /* Sample-accurate 8-stem envelope lookup */
        int eidx = (int)(t * (float)ENV64K_HZ);
        if (eidx < 0) eidx = 0;
        if (eidx >= ENV64K_MAX) eidx = ENV64K_MAX - 1;
        for (int k = 0; k < 8; k++) {
            float v = g_env64[eidx][k];
            sm[k] += (v - sm[k]) * (v > sm[k] ? 0.55f : 0.16f);
        }

        SDL_GL_GetDrawableSize(win, &w, &h);
        if (w < 64) w = 1920;
        if (h < 64) h = 1080;
        resize_fbo(&scene, w, h);
        resize_fbo(&flare, w / 2, h / 2);
        resize_fbo(&bl1,   w / 2, h / 2);
        resize_fbo(&bl2,   w / 4, h / 4);
        resize_fbo(&bl3,   w / 8, h / 8);

        float camPos[4], camTgt[4];
        eval_camera(t, sm[0], camPos, camTgt);
        float beat = t * (126.0f / 60.0f);
        float act45 = s64_sm(37.5f, 41.5f, t);

        /* Pass 1: Update 262,144 GPU Particles via Compute Shader */
        p_glUseProgram(p_comp);
        p_glUniform4f(uc_time, t, dt, 0.0f, beat);
        p_glUniform4f(uc_s1, sm[0], sm[1], sm[2], sm[3]);
        p_glUniform4f(uc_s2, sm[4], sm[5], sm[6], sm[7]);
        p_glDispatchCompute(NUM_PARTICLES / 256, 1, 1);
        p_glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT | GL_VERTEX_ATTRIB_ARRAY_BARRIER_BIT);

        /* Pass 2: Volumetric HDR 3D Raymarched Megastructure + Linear Depth MRT */
        p_glBindFramebuffer(GL_FRAMEBUFFER, scene.fb);
        p_glDrawBuffers(2, bufs2);
        glViewport(0, 0, w, h);
        glDisable(GL_BLEND);
        p_glUseProgram(p_scene);
        p_glUniform4f(us_tr, t, (float)w, (float)h, beat);
        p_glUniform4f(us_s1, sm[0], sm[1], sm[2], sm[3]);
        p_glUniform4f(us_s2, sm[4], sm[5], sm[6], sm[7]);
        p_glUniform4f(us_cp, camPos[0], camPos[1], camPos[2], camPos[3]);
        p_glUniform4f(us_ct, camTgt[0], camTgt[1], camTgt[2], camTgt[3]);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        /* Pass 3: Additive Depth-Occluded 262,144 GPU Bokeh Particles onto HDR Scene! */
        p_glDrawBuffers(1, bufs1);
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE, GL_ONE);
        p_glUseProgram(p_part);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, scene.depth_tex);
        p_glUniform1i(up_dep, 0);
        p_glUniform4f(up_tr, t, (float)w, (float)h, beat);
        p_glUniform4f(up_cp, camPos[0], camPos[1], camPos[2], camPos[3]);
        p_glUniform4f(up_ct, camTgt[0], camTgt[1], camTgt[2], camTgt[3]);
        glDrawArrays(GL_POINTS, 0, NUM_PARTICLES);
        glDisable(GL_BLEND);

        /* Pass 4: Volumetric Radial God-Rays + Anamorphic Lens Flare */
        p_glBindFramebuffer(GL_FRAMEBUFFER, flare.fb);
        glViewport(0, 0, flare.w, flare.h);
        p_glUseProgram(p_flare);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, scene.tex);
        p_glUniform1i(uf_sc, 0);
        p_glUniform4f(uf_par, t, sm[0], sm[5], act45);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        /* Pass 5-7: 3-Tier Dual-Kawase HDR Bloom */
        p_glUseProgram(p_bloom);
        p_glUniform1i(ub_tex, 0);

        p_glBindFramebuffer(GL_FRAMEBUFFER, bl1.fb);
        glViewport(0, 0, bl1.w, bl1.h);
        glBindTexture(GL_TEXTURE_2D, scene.tex);
        p_glUniform4f(ub_par, 1.0f / (float)w, 1.0f / (float)h, 0.80f, 2.0f);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        p_glBindFramebuffer(GL_FRAMEBUFFER, bl2.fb);
        glViewport(0, 0, bl2.w, bl2.h);
        glBindTexture(GL_TEXTURE_2D, bl1.tex);
        p_glUniform4f(ub_par, 1.0f / (float)bl1.w, 1.0f / (float)bl1.h, 0.0f, 2.8f);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        p_glBindFramebuffer(GL_FRAMEBUFFER, bl3.fb);
        glViewport(0, 0, bl3.w, bl3.h);
        glBindTexture(GL_TEXTURE_2D, bl2.tex);
        p_glUniform4f(ub_par, 1.0f / (float)bl2.w, 1.0f / (float)bl2.h, 0.0f, 3.6f);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        /* Pass 8: Final IMAX ACES Filmic Composite */
        p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, w, h);
        p_glUseProgram(p_post);
        glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, scene.tex); p_glUniform1i(uo_sc, 0);
        glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, bl1.tex);   p_glUniform1i(uo_b1, 1);
        glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, bl2.tex);   p_glUniform1i(uo_b2, 2);
        glActiveTexture(GL_TEXTURE3); glBindTexture(GL_TEXTURE_2D, bl3.tex);   p_glUniform1i(uo_b3, 3);
        glActiveTexture(GL_TEXTURE4); glBindTexture(GL_TEXTURE_2D, flare.tex); p_glUniform1i(uo_fl, 4);
        p_glUniform4f(uo_par, t, sm[0], sm[7], act45);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        SDL_GL_SwapWindow(win);

        uint64_t after = SDL_GetPerformanceCounter();
        if ((double)(after - now) * 1000.0 / (double)freq < 8.0) SDL_Delay(1);
    }

    if (dev) SDL_CloseAudioDevice(dev);
    SDL_GL_DeleteContext(ctx);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}

__attribute__((naked, used))
void _start(void) {
    __asm__ volatile (
        "xor %%ebp, %%ebp\n"
        "and $-16, %%rsp\n"
        "call demo_main\n"
        "mov %%eax, %%edi\n"
        "mov $231, %%eax\n"
        "syscall\n"
        ::: "memory"
    );
}
