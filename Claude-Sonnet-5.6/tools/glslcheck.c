/* Test helper: compile GLSL on the NVIDIA device (headless EGL) and print logs.
 *
 *   glslcheck c|f|v file1 [file2 ...]   (files are concatenated strings)
 */
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef int EGLint;

int main(int argc, char **argv) {
    if (argc < 3) return fprintf(stderr, "usage: glslcheck c|f|v files...\n"), 1;
    void *egl = dlopen("libEGL.so.1", RTLD_NOW);
    if (!egl) return fprintf(stderr, "%s\n", dlerror()), 1;
    void *(*gpa)(const char *) = dlsym(egl, "eglGetProcAddress");
    unsigned (*qd)(EGLint, void **, EGLint *) = gpa("eglQueryDevicesEXT");
    void *(*gpd)(unsigned, void *, const EGLint *) = gpa("eglGetPlatformDisplayEXT");
    unsigned (*init)(void *, EGLint *, EGLint *) = dlsym(egl, "eglInitialize");
    unsigned (*bind)(unsigned) = dlsym(egl, "eglBindAPI");
    void *(*cc)(void *, void *, void *, const EGLint *) = dlsym(egl, "eglCreateContext");
    unsigned (*mc)(void *, void *, void *, void *) = dlsym(egl, "eglMakeCurrent");
    void *devs[8];
    EGLint n = 0, a, b;
    qd(8, devs, &n);
    void *dpy = gpd(0x313F, devs[0], 0);
    init(dpy, &a, &b);
    bind(0x30A2);
    void *ctx = cc(dpy, 0, 0, 0);
    if (!ctx || !mc(dpy, 0, 0, ctx)) return fprintf(stderr, "no context\n"), 1;

    const char *src[16];
    int ns = 0;
    for (int i = 2; i < argc && ns < 16; i++) {
        FILE *f = fopen(argv[i], "rb");
        if (!f) return perror(argv[i]), 1;
        char *buf = calloc(1, 1 << 20);
        size_t len = fread(buf, 1, (1 << 20) - 1, f);
        buf[len] = 0;
        fclose(f);
        src[ns++] = buf;
    }
    unsigned type = argv[1][0] == 'c' ? 0x91B9 : argv[1][0] == 'f' ? 0x8B30 : 0x8B31;
    unsigned (*csp)(unsigned, int, const char *const *) = gpa("glCreateShaderProgramv");
    void (*gpiv)(unsigned, unsigned, int *) = gpa("glGetProgramiv");
    void (*gpil)(unsigned, int, int *, char *) = gpa("glGetProgramInfoLog");
    unsigned p = csp(type, ns, src);
    int ok = 0, len = 0;
    static char log[1 << 16];
    gpiv(p, 0x8B82, &ok);
    gpil(p, sizeof log, &len, log);
    printf("%s\n%s", ok ? "OK" : "FAILED", log);
    return !ok;
}
