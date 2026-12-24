/*
 * Test harness only (never linked into the demos).  LD_PRELOAD it into a demo
 * to capture frames, dump the generated audio, and optionally drive the demo
 * with a deterministic virtual clock so a whole run renders as fast as the GPU
 * allows.
 *
 *   SHIM_DIR=out        directory for captures
 *   SHIM_AT=1,5.5,20    capture the frame shown at these demo times (s)
 *   SHIM_EVERY=n        additionally capture every n-th frame
 *   SHIM_VCLOCK=60      virtual clock at this frame rate (vsync off)
 *   SHIM_AUDIO=a.raw    dump everything passed to SDL_QueueAudio
 *   SHIM_STATS=1        print frame timing statistics at exit (2: per 5 s)
 */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static double now(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec * 1e-9;
}

static int frame;
static double t_init;
static double vfps, t_start = -1, last_swap, worst, total;
static int nstat;
static double bworst[24], bsum[24];
static int bn[24];
static double caps[256];
static int ncaps, capi, every;
static const char *dir = ".";
static unsigned (*real_ticks)(void);
static unsigned tick0;
static int have_tick0;

__attribute__((constructor)) static void init(void) {
    const char *s;
    t_init = now();
    if ((s = getenv("SHIM_DIR"))) dir = s;
    if ((s = getenv("SHIM_VCLOCK"))) vfps = atof(s);
    if ((s = getenv("SHIM_EVERY"))) every = atoi(s);
    if ((s = getenv("SHIM_AT"))) {
        char *dup = strdup(s), *p = strtok(dup, ",");
        while (p && ncaps < 256) { caps[ncaps++] = atof(p); p = strtok(0, ","); }
    }
}

unsigned SDL_GetTicks(void) {
    if (!real_ticks) real_ticks = dlsym(RTLD_NEXT, "SDL_GetTicks");
    if (!have_tick0) { tick0 = real_ticks(); have_tick0 = 1; }
    if (vfps > 0) return tick0 + (unsigned)(frame * 1000.0 / vfps + 0.5);
    return real_ticks();
}

static void save(int w, int h, double t, int idx) {
    void *(*gpa)(const char *) = dlsym(RTLD_DEFAULT, "SDL_GL_GetProcAddress");
    void (*rp)(int, int, int, int, unsigned, unsigned, void *) = gpa("glReadPixels");
    void (*ps)(unsigned, int) = gpa("glPixelStorei");
    void (*bb)(unsigned, unsigned) = gpa("glBindBuffer");
    unsigned char *px = malloc((size_t)w * h * 3);
    if (bb) bb(0x88EB /* PIXEL_PACK */, 0);
    ps(0x0D05 /* PACK_ALIGNMENT */, 1);
    rp(0, 0, w, h, 0x1907 /* RGB */, 0x1401, px);
    char name[512];
    if (idx >= 0) snprintf(name, sizeof name, "%s/f%05d.ppm", dir, idx);
    else snprintf(name, sizeof name, "%s/t%06.2f.ppm", dir, t);
    FILE *f = fopen(name, "wb");
    if (f) {
        fprintf(f, "P6\n%d %d\n255\n", w, h);
        for (int y = h - 1; y >= 0; y--) fwrite(px + (size_t)y * w * 3, 1, (size_t)w * 3, f);
        fclose(f);
    }
    free(px);
}

void SDL_GL_SwapWindow(void *win) {
    static void (*real)(void *);
    if (!real) real = dlsym(RTLD_NEXT, "SDL_GL_SwapWindow");
    if (!real_ticks) SDL_GetTicks();
    if (vfps > 0 && frame == 0) {
        int (*si)(int) = dlsym(RTLD_DEFAULT, "SDL_GL_SetSwapInterval");
        if (si) si(0);
    }
    if (frame == 0 && getenv("SHIM_STATS"))
        fprintf(stderr, "shim: first frame after %.2fs\n", now() - t_init);
    double t = vfps > 0 ? frame / vfps : (t_start < 0 ? 0 : now() - t_start);
    if (t_start < 0) t_start = now();
    int w = 1920, h = 1080;
    void (*ds)(void *, int *, int *) = dlsym(RTLD_DEFAULT, "SDL_GL_GetDrawableSize");
    if (ds) ds(win, &w, &h);
    while (capi < ncaps && t >= caps[capi]) { save(w, h, caps[capi], -1); capi++; }
    if (every > 0 && frame % every == 0) save(w, h, t, frame / every);
    real(win);
    double n = now();
    if (last_swap > 0 && frame > 2) {
        double d = n - last_swap;
        total += d; nstat++;
        if (d > worst) worst = d;
        int b = (int)(t / 5) % 24;
        bsum[b] += d; bn[b]++;
        if (d > bworst[b]) bworst[b] = d;
    }
    last_swap = n;
    frame++;
}

/* report shader compile/link logs from any binary (whether it asks
 * SDL_GL_GetProcAddress or looks the symbol up itself) */
unsigned glCreateShaderProgramv(unsigned type, int n, const char *const *src) {
    void *gl = dlopen("libGL.so.1", RTLD_NOW);
    unsigned (*csp)(unsigned, int, const char *const *) = dlsym(gl, "glCreateShaderProgramv");
    void (*gpiv)(unsigned, unsigned, int *) = dlsym(gl, "glGetProgramiv");
    void (*gpil)(unsigned, int, int *, char *) = dlsym(gl, "glGetProgramInfoLog");
    unsigned p = csp(type, n, src);
    int ok = 0, len = 0;
    static char log[1 << 16];
    gpiv(p, 0x8B82, &ok);
    gpil(p, sizeof log, &len, log);
    if (!ok || len > 1) fprintf(stderr, "shim: program 0x%x %s:\n%s\n", type, ok ? "log" : "FAILED", log);
    return p;
}

void *SDL_GL_GetProcAddress(const char *name) {
    static void *(*real_gpa)(const char *);
    if (!real_gpa) real_gpa = dlsym(RTLD_NEXT, "SDL_GL_GetProcAddress");
    if (!strcmp(name, "glCreateShaderProgramv")) return (void *)glCreateShaderProgramv;
    return real_gpa(name);
}

int SDL_QueueAudio(unsigned dev, const void *data, unsigned len) {
    static int (*real)(unsigned, const void *, unsigned);
    if (!real) real = dlsym(RTLD_NEXT, "SDL_QueueAudio");
    const char *p = getenv("SHIM_AUDIO");
    if (p) {
        FILE *f = fopen(p, "ab");
        if (f) { fwrite(data, 1, len, f); fclose(f); }
    }
    return real(dev, data, len);
}

#include <signal.h>
#include <ucontext.h>
static void crash(int sig, siginfo_t *si, void *uc) {
    greg_t *r = ((ucontext_t *)uc)->uc_mcontext.gregs;
    fprintf(stderr, "shim: signal %d at rip=%llx addr=%p rax=%llx rbx=%llx rcx=%llx rdx=%llx rsi=%llx rdi=%llx rsp=%llx r13=%llx r14=%llx\n",
            sig, (unsigned long long)r[REG_RIP], si->si_addr, (unsigned long long)r[REG_RAX],
            (unsigned long long)r[REG_RBX], (unsigned long long)r[REG_RCX], (unsigned long long)r[REG_RDX],
            (unsigned long long)r[REG_RSI], (unsigned long long)r[REG_RDI], (unsigned long long)r[REG_RSP],
            (unsigned long long)r[REG_R13], (unsigned long long)r[REG_R14]);
    fprintf(stderr, "shim: r8=%llx r9=%llx r10=%llx\n", (unsigned long long)r[REG_R8],
            (unsigned long long)r[REG_R9], (unsigned long long)r[REG_R10]);
    char **lm = (char **)r[REG_R8];
    if (r[REG_R8] > 0x1000000) fprintf(stderr, "shim: link map %s base %p dyn %p\n", lm[1], (void *)lm[0], (void *)lm[2]);
    _exit(99);
}
__attribute__((constructor)) static void trap(void) {
    if (!getenv("SHIM_TRAP")) return;
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_sigaction = crash;
    sa.sa_flags = SA_SIGINFO;
    sigaction(SIGSEGV, &sa, 0);
    sigaction(SIGILL, &sa, 0);
    sigaction(SIGBUS, &sa, 0);
}

void SDL_Quit(void) {
    void *(*gpa)(const char *) = dlsym(RTLD_DEFAULT, "SDL_GL_GetProcAddress");
    unsigned (*ge)(void) = gpa ? gpa("glGetError") : 0;
    if (ge) {
        unsigned e = ge();
        if (e) fprintf(stderr, "shim: glGetError 0x%x\n", e);
    }
    static void (*real)(void);
    if (!real) real = dlsym(RTLD_NEXT, "SDL_Quit");
    if (getenv("SHIM_STATS") && nstat)
        fprintf(stderr, "shim: frames=%d avg=%.2fms worst=%.2fms wall=%.2fs\n", frame,
                total / nstat * 1e3, worst * 1e3, now() - t_start);
    if (getenv("SHIM_STATS") && atoi(getenv("SHIM_STATS")) > 1)
        for (int b = 0; b < 24; b++)
            if (bn[b]) fprintf(stderr, "shim: %2d-%2ds avg=%.2fms worst=%.2fms\n", b * 5, b * 5 + 5,
                               bsum[b] / bn[b] * 1e3, bworst[b] * 1e3);
    real();
}
