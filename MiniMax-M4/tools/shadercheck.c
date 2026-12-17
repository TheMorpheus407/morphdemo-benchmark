/* tools/shadercheck.c -- compile and link the packed 16k shaders and report
 * every diagnostic the driver produces.
 *
 *   shadercheck <packed.bin> [compat41|compat]
 *
 * The blob is unpacked with the same decoder that demo16k.c uses, so this
 * checks exactly the source the production feeds to OpenGL.
 */
#include "../src/common/morph_gl.h"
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
const unsigned char *glGetString(unsigned int name);

static void log_of(const char *what, GLuint obj, GLenum pname)
{
    char buf[4096];
    GLint n = 0;
    if (pname == GL_COMPILE_STATUS) glGetShaderInfoLog(obj, sizeof buf, &n, buf);
    else glGetProgramInfoLog(obj, sizeof buf, &n, buf);
    if (n > 0) printf("  %s log: %s\n", what, buf);
}

static GLuint compile(const char *src, GLenum type, const char *name)
{
    GLuint s = glCreateShader(type);
    GLint ok = 0;
    glShaderSource(s, 1, &src, 0);
    glCompileShader(s);
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    printf("%-12s %s\n", name, ok ? "compiled" : "FAILED");
    log_of(name, s, GL_COMPILE_STATUS);
    return s;
}

int main(int argc, char **argv)
{
    static u8 sh[8192];
    char *S[8];
    const u8 *s;
    u8 *d = sh;
    FILE *fp;
    long n;
    int i, nsh = 0, major = 4, minor = 1, compat = 1;
    GLuint vs = 0;
    EGLDisplay disp;
    EGLint maj, min;
    EGLContext ctx;
    EGLint att[8];

    if (argc < 2) { fprintf(stderr, "usage: shadercheck <packed.bin> [compat41|compat]\n"); return 2; }
    if (argc > 2 && !strcmp(argv[2], "compat")) { major = 3; minor = 0; }

    fp = fopen(argv[1], "rb");
    if (!fp) { fprintf(stderr, "shadercheck: cannot open %s\n", argv[1]); return 1; }
    n = (long)fread(sh, 1, sizeof sh, fp);
    fclose(fp);
    s = sh;
    d = sh + n + 1;
    memmove(d, sh, (size_t)n);
    s = d;
    {
        u8 *w = sh;
        while (*s) {
            int b = *s++;
            if (b & 128) {
                int m = ((b & 127) << 8) | *s++, l = (m & 15) + 3, o = (m >> 4) + 1;
                while (l--) { *w = w[-o]; w++; }
            } else *w++ = (u8)b;
        }
        *w = 0;
        S[nsh++] = (char *)sh;
        for (w = sh; *w; w++)
            if (*w == 1) { *w = 0; S[nsh++] = (char *)(w + 1); }
    }
    printf("unpacked %ld bytes into %d shaders\n", (long)(d - sh), nsh);

    disp = eglGetPlatformDisplay(0x313F, 0, 0);
    if (!disp || !eglInitialize(disp, &maj, &min)) { fprintf(stderr, "shadercheck: no EGL display\n"); return 1; }
    eglBindAPI(0x30A2);
    att[0] = 0x3098; att[1] = major;
    att[2] = 0x30FB; att[3] = minor;
    att[4] = 0x30FD; att[5] = compat ? 2 : 1;
    att[6] = 0x3038;
    ctx = eglCreateContext(disp, 0, 0, att);
    if (!ctx || !eglMakeCurrent(disp, 0, 0, ctx)) { fprintf(stderr, "shadercheck: no context\n"); return 1; }
    printf("GL_VERSION=%s\n", (const char *)glGetString(0x1F02));

    for (i = 0; i < nsh; i++) {
        GLuint fs, p;
        GLint ok = 0;
        char nm[32];
        snprintf(nm, sizeof nm, "shader %d", i);
        fs = compile(S[i], i == 0 ? GL_VERTEX_SHADER : GL_FRAGMENT_SHADER, nm);
        if (i == 0) { vs = fs; continue; }
        p = glCreateProgram();
        if (i == 1) glAttachShader(p, vs);      /* the dot field needs both */
        glAttachShader(p, fs);
        glLinkProgram(p);
        glGetProgramiv(p, GL_LINK_STATUS, &ok);
        printf("program %d   %s\n", i == 1 ? 0 : i - 1, ok ? "linked" : "FAILED");
        log_of("program", p, GL_LINK_STATUS);
    }
    return 0;
}
