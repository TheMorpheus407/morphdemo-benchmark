/* tools/capture.c -- offline frame capture for verification.
 *
 * Renders the production off-screen through the very same demo_init() /
 * demo_frame() code that the real-time executable uses, on the real GPU
 * (EGL surfaceless context on the NVIDIA device), and writes PPM frames.
 *
 *   capture <out_prefix> <w> <h> <t0> <t1> <count> [soft|compat|compat41]
 *
 * Built with -DCAPTURE_NO_SDL for the 4k production, whose OpenGL entry
 * points are resolved through SDL_GL_GetProcAddress(): the shim below
 * answers that call from EGL, so no SDL2 window is needed.
 */
#include "../src/common/morph_gl.h"
#include "../src/common/morph_demo.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef void *EGLDisplay, *EGLContext;
typedef unsigned int EGLBoolean, EGLenum;
typedef int EGLint;
EGLDisplay eglGetPlatformDisplay(EGLenum platform, void *native_display, const EGLint *attrib_list);
EGLBoolean eglInitialize(EGLDisplay d, EGLint *maj, EGLint *min);
EGLBoolean eglBindAPI(EGLenum api);
EGLContext eglCreateContext(EGLDisplay d, void *cfg, EGLContext share, const EGLint *attribs);
EGLBoolean eglMakeCurrent(EGLDisplay d, void *draw, void *read, EGLContext ctx);
EGLBoolean eglTerminate(EGLDisplay d);
const unsigned char *glGetString(unsigned int name);
void (*eglGetProcAddress(const char *name))(void);

#ifdef CAPTURE_NO_SDL
#include <time.h>
#include <dlfcn.h>
int SDL_Init(u32 flags) { (void)flags; return 0; }
SDL_Window *SDL_CreateWindow(const char *t, int x, int y, int w, int h, u32 f)
{ (void)t; (void)x; (void)y; (void)w; (void)h; (void)f; return (SDL_Window *)1; }
int SDL_GL_SetAttribute(int a, int v) { (void)a; (void)v; return 0; }
SDL_GLContext SDL_GL_CreateContext(SDL_Window *w) { (void)w; return (SDL_GLContext)1; }
void SDL_Quit(void) { }
void *SDL_GL_GetProcAddress(const char *proc)
{
    void *p = (void *)eglGetProcAddress(proc);
    if (!p) p = dlsym(RTLD_DEFAULT, proc);
    return p;
}
u64 SDL_GetPerformanceCounter(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (u64)ts.tv_sec * 1000000000ull + (u64)ts.tv_nsec;
}
u64 SDL_GetPerformanceFrequency(void) { return 1000000000ull; }
#endif

static void die(const char *m) { fprintf(stderr, "capture: %s\n", m); exit(1); }

static int egl_gpu(int major, int minor, int compat)
{
    EGLDisplay d = eglGetPlatformDisplay(0x313F, 0, 0);
    EGLint maj, min;
    if (!d || !eglInitialize(d, &maj, &min)) return 0;
    eglBindAPI(0x30A2);
    /* 0x3098 = EGL_CONTEXT_MAJOR_VERSION, 0x30FB = EGL_CONTEXT_MINOR_VERSION,
       0x30FD = EGL_CONTEXT_OPENGL_PROFILE_MASK: 1 = core, 2 = compatibility */
    EGLint att[] = { 0x3098, major, 0x30FB, minor, 0x30FD, compat ? 2 : 1, 0x3038 };
    EGLContext c = eglCreateContext(d, 0, 0, att);
    if (!c) return 0;
    if (!eglMakeCurrent(d, 0, 0, c)) return 0;
    return 1;
}

int main(int argc, char **argv)
{
    const char *prefix;
    int w, h, count, soft = 0, compat = 0, major = 3, minor = 3, i;
    double t0, t1;
    unsigned char *buf, *row;
    SDL_Window *win = 0;
    GLuint fbo = 0, tex = 0;

    if (argc < 7) die("usage: capture <prefix> <w> <h> <t0> <t1> <count> [soft|compat|compat41]");
    prefix = argv[1];
    w = atoi(argv[2]); h = atoi(argv[3]);
    t0 = atof(argv[4]); t1 = atof(argv[5]); count = atoi(argv[6]);
    if (argc > 7 && !strcmp(argv[7], "soft")) soft = 1;
    if (argc > 7 && !strcmp(argv[7], "compat")) compat = 1;
    if (argc > 7 && !strcmp(argv[7], "compat41")) { compat = 1; major = 4; minor = 1; }

    if (!soft) {
        if (!egl_gpu(major, minor, compat)) die("no GPU EGL context (try 'soft')");
#ifndef CAPTURE_NO_SDL
        /* SDL2 needs a video driver before SDL_GL_GetProcAddress() works */
        if (SDL_Init(SDL_INIT_VIDEO) == 0)
            SDL_CreateWindow("capture", 0, 0, 4, 4, SDL_WINDOW_HIDDEN);
#endif
    } else {
#ifndef CAPTURE_NO_SDL
        if (SDL_Init(SDL_INIT_VIDEO) != 0) die("SDL init failed");
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
        win = SDL_CreateWindow("capture", 0, 0, w, h, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
        if (!win) die("window failed");
        if (!SDL_GL_CreateContext(win)) die("context failed");
#else
        die("the 4k production needs the GPU EGL path");
#endif
    }
    fprintf(stderr, "capture: GL_VERSION=%s GL_RENDERER=%s\n",
            (const char *)glGetString(0x1F02), (const char *)glGetString(0x1F01));

    if (!soft) {
        glGenFramebuffers(1, &fbo);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
        glViewport(0, 0, w, h);
        if (glGetError()) die("fbo setup failed");
        demo_target_fb = fbo;
    }

    demo_init(w, h);

    buf = malloc((size_t)w * h * 3);
    row = malloc((size_t)w * 3);
    if (!buf || !row) die("out of memory");

    demo_target_fb = soft ? 0 : fbo;

    for (i = 0; i < count; i++) {
        double t = count > 1 ? t0 + (t1 - t0) * i / (count - 1) : t0;
        char name[512];
        FILE *fp;
        u64 a, b;
        int y;

        a = SDL_GetPerformanceCounter();
        glBindFramebuffer(GL_FRAMEBUFFER, soft ? 0 : fbo);
        demo_frame((float)t, w, h);
        glFinish();
        b = SDL_GetPerformanceCounter();
        glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, buf);
        if (glGetError()) die("GL error during frame");

        snprintf(name, sizeof name, "%s_%03d.ppm", prefix, i);
        fp = fopen(name, "wb");
        if (!fp) die("cannot write frame");
        fprintf(fp, "P6\n%d %d\n255\n", w, h);
        for (y = h - 1; y >= 0; y--) fwrite(buf + (size_t)y * w * 3, 1, (size_t)w * 3, fp);
        fclose(fp);
        fprintf(stderr, "capture: t=%7.3f frame_ms=%.2f -> %s\n",
                t, 1000.0 * (double)(b - a) / (double)SDL_GetPerformanceFrequency(), name);
    }
#ifndef CAPTURE_NO_SDL
    if (soft) { SDL_Quit(); }
#endif
    return 0;
}
