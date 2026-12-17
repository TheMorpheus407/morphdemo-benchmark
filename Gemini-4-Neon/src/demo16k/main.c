#include "../common/mini_sdl_gl.h"
#include "shaders_16k.h"
#include "synth.h"

/* Compact GL 4.5 Core function pointers loaded via SDL_GL_GetProcAddress */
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
}

static GLuint build_prog(GLuint vs, const char *fsrc) {
    GLuint fs = p_glCreateShader(GL_FRAGMENT_SHADER);
    p_glShaderSource(fs, 1, &fsrc, 0);
    p_glCompileShader(fs);
    GLuint p = p_glCreateProgram();
    p_glAttachShader(p, vs);
    p_glAttachShader(p, fs);
    p_glLinkProgram(p);
    return p;
}

typedef struct {
    GLuint fb;
    GLuint tex;
    int w, h;
} FBO;

static void init_fbo(FBO *f, int w, int h, GLint wrap) {
    f->w = w; f->h = h;
    glGenTextures(1, &f->tex);
    glBindTexture(GL_TEXTURE_2D, f->tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, w, h, 0, GL_RGBA, GL_FLOAT, 0);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
    p_glGenFramebuffers(1, &f->fb);
    p_glBindFramebuffer(GL_FRAMEBUFFER, f->fb);
    p_glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, f->tex, 0);
}

static void resize_fbo(FBO *f, int w, int h) {
    if (f->w == w && f->h == h) return;
    f->w = w; f->h = h;
    glBindTexture(GL_TEXTURE_2D, f->tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, w, h, 0, GL_RGBA, GL_FLOAT, 0);
}

static Synth16k g_synth16;
static float g_abuf16[2048];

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

    GLuint vs = p_glCreateShader(GL_VERTEX_SHADER);
    const char *vsrc = SHADER_VERT_16K;
    p_glShaderSource(vs, 1, &vsrc, 0);
    p_glCompileShader(vs);

    GLuint p_sim   = build_prog(vs, SHADER_SIM_16K);
    GLuint p_scene = build_prog(vs, SHADER_SCENE_16K);
    GLuint p_bloom = build_prog(vs, SHADER_BLOOM_16K);
    GLuint p_post  = build_prog(vs, SHADER_POST_16K);

    int w = 1920, h = 1080;
    SDL_GL_GetDrawableSize(win, &w, &h);
    if (w < 64) w = 1920;
    if (h < 64) h = 1080;

    /* Ping-pong 512x512 GPU reaction-diffusion / Chladni simulation FBOs */
    FBO sim[2], scene, bl1, bl2;
    init_fbo(&sim[0], 512, 512, GL_REPEAT);
    init_fbo(&sim[1], 512, 512, GL_REPEAT);
    init_fbo(&scene, w, h, GL_CLAMP_TO_EDGE);
    init_fbo(&bl1, w / 2, h / 2, GL_CLAMP_TO_EDGE);
    init_fbo(&bl2, w / 4, h / 4, GL_CLAMP_TO_EDGE);

    /* Uniform locations */
    GLint u_sim_prev  = p_glGetUniformLocation(p_sim, "uPrev");
    GLint u_sim_par   = p_glGetUniformLocation(p_sim, "uParam");
    GLint u_sc_sim    = p_glGetUniformLocation(p_scene, "uSim");
    GLint u_sc_tr     = p_glGetUniformLocation(p_scene, "uTimeRes");
    GLint u_sc_sy     = p_glGetUniformLocation(p_scene, "uSync");
    GLint u_bl_tex    = p_glGetUniformLocation(p_bloom, "uTex");
    GLint u_bl_par    = p_glGetUniformLocation(p_bloom, "uBloom");
    GLint u_po_sc     = p_glGetUniformLocation(p_post, "uScene");
    GLint u_po_b1     = p_glGetUniformLocation(p_post, "uBloom1");
    GLint u_po_b2     = p_glGetUniformLocation(p_post, "uBloom2");
    GLint u_po_par    = p_glGetUniformLocation(p_post, "uPost");

    /* Seed initial primordial noise state into sim[0] */
    p_glBindFramebuffer(GL_FRAMEBUFFER, sim[0].fb);
    glViewport(0, 0, 512, 512);
    p_glUseProgram(p_sim);
    p_glUniform4f(u_sim_par, 0.0f, 1.0f, 0.0f, 0.0f);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    int sim_cur = 0;

    /* Start procedural audio with ~100ms pre-queued buffer */
    synth16k_init(&g_synth16);
    SDL_AudioSpec want = {SR16K, AUDIO_F32LSB, 2, 0, 1024, 0, 0, 0, 0}, have;
    uint32_t dev = audio_ok ? SDL_OpenAudioDevice(0, 0, &want, &have, 0) : 0;
    if (dev) {
        for (int k = 0; k < 4; k++) {
            synth16k_render(&g_synth16, g_abuf16, 1024);
            SDL_QueueAudio(dev, g_abuf16, sizeof(g_abuf16));
        }
        SDL_PauseAudioDevice(dev, 0);
    }

    uint64_t freq = SDL_GetPerformanceFrequency();
    uint64_t t0 = SDL_GetPerformanceCounter();
    uint64_t last_f = t0;
    float sm[4] = {0, 0, 0, 0};
    int run = 1;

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
        if (t >= DUR16K) break;

        /* Refill real-time audio queue */
        if (dev) {
            while (SDL_GetQueuedAudioSize(dev) < 4096u * 8u &&
                   g_synth16.pos < (uint64_t)(DUR16K * SR16K) + 4096u) {
                synth16k_render(&g_synth16, g_abuf16, 1024);
                SDL_QueueAudio(dev, g_abuf16, sizeof(g_abuf16));
            }
        } else {
            uint64_t target = (uint64_t)(t * (float)SR16K) + 2048u;
            while (g_synth16.pos < target) synth16k_render(&g_synth16, g_abuf16, 1024);
        }

        /* Sample-accurate envelope read at current audible playback time */
        int eidx = (int)(t * (float)ENV16K_HZ);
        if (eidx < 0) eidx = 0;
        if (eidx >= ENV16K_MAX) eidx = ENV16K_MAX - 1;
        for (int k = 0; k < 4; k++) {
            float v = g_env16[eidx][k];
            sm[k] += (v - sm[k]) * (v > sm[k] ? 0.52f : 0.16f);
        }

        SDL_GL_GetDrawableSize(win, &w, &h);
        if (w < 64) w = 1920;
        if (h < 64) h = 1080;
        resize_fbo(&scene, w, h);
        resize_fbo(&bl1, w / 2, h / 2);
        resize_fbo(&bl2, w / 4, h / 4);

        /* Pass 1: 4 substeps of live GPU Gray-Scott + Chladni PDE simulation */
        p_glUseProgram(p_sim);
        glViewport(0, 0, 512, 512);
        glActiveTexture(GL_TEXTURE0);
        p_glUniform1i(u_sim_prev, 0);
        for (int st = 0; st < 4; st++) {
            int nxt = 1 - sim_cur;
            p_glBindFramebuffer(GL_FRAMEBUFFER, sim[nxt].fb);
            glBindTexture(GL_TEXTURE_2D, sim[sim_cur].tex);
            p_glUniform4f(u_sim_par, t, 0.0f, sm[0], sm[2]);
            glDrawArrays(GL_TRIANGLES, 0, 3);
            sim_cur = nxt;
        }

        /* Pass 2: HDR 3D Raymarched Acoustic Sanctuary + Liquid-Crystal MORPH */
        p_glBindFramebuffer(GL_FRAMEBUFFER, scene.fb);
        glViewport(0, 0, w, h);
        p_glUseProgram(p_scene);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, sim[sim_cur].tex);
        p_glUniform1i(u_sc_sim, 0);
        p_glUniform4f(u_sc_tr, t, (float)w, (float)h, t * (110.0f / 60.0f));
        p_glUniform4f(u_sc_sy, sm[0], sm[1], sm[2], sm[3]);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        /* Pass 3: Kawase Bloom Threshold + Downsample to Half-Res */
        p_glBindFramebuffer(GL_FRAMEBUFFER, bl1.fb);
        glViewport(0, 0, bl1.w, bl1.h);
        p_glUseProgram(p_bloom);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, scene.tex);
        p_glUniform1i(u_bl_tex, 0);
        p_glUniform4f(u_bl_par, 1.0f / (float)w, 1.0f / (float)h, 0.72f, 2.2f);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        /* Pass 4: Wide Kawase Blur to Quarter-Res */
        p_glBindFramebuffer(GL_FRAMEBUFFER, bl2.fb);
        glViewport(0, 0, bl2.w, bl2.h);
        glBindTexture(GL_TEXTURE_2D, bl1.tex);
        p_glUniform4f(u_bl_par, 1.0f / (float)bl1.w, 1.0f / (float)bl1.h, 0.0f, 3.2f);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        /* Pass 5: Final HDR Composite + Chromatic Dispersion + ACES Filmic Tonemap */
        p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, w, h);
        p_glUseProgram(p_post);
        glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, scene.tex); p_glUniform1i(u_po_sc, 0);
        glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, bl1.tex);   p_glUniform1i(u_po_b1, 1);
        glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, bl2.tex);   p_glUniform1i(u_po_b2, 2);
        p_glUniform4f(u_po_par, t, sm[0], sm[3], (float)w / (float)h);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        SDL_GL_SwapWindow(win);

        uint64_t after = SDL_GetPerformanceCounter();
        if ((double)(after - last_f) * 1000.0 / (double)freq < 8.0) SDL_Delay(1);
        last_f = after;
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
