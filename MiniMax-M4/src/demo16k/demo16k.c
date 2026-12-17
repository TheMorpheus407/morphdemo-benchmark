/* demo16k.c -- renderer of the 16k production "MORPH / SYNCHRONY".
 *
 * Passes per frame:
 *   1. dots.vert / dots.frag -> additive point sprites into an HDR target
 *   2. down.frag             -> bright pass + exact 4x4 box downsample
 *   3. blur.frag             -> 13 tap disc blur of the bright pass
 *   4. post.frag             -> background, bloom, tone map, grain, fade
 *
 * The five shaders are stored LZSS packed and unpacked into one static buffer
 * at start-up (see pack16k.py).  Every OpenGL entry point is resolved through
 * SDL_GL_GetProcAddress(), the context is the default compatibility profile
 * and the full screen passes are a single glRecti() -- no vertex shader for
 * them, no vertex buffers, no VAO and no libGL import at all.
 */
#include "morph_gl.h"
#include "demo16k.h"
#include "score16k.h"

/* The packed shaders live in their own byte aligned section so that the linker
   can place them last in .rodata without alignment padding.  SHADER16K_BIN is
   an absolute path because with -flto the assembler runs in a temporary
   directory and could not resolve a relative .incbin. */
#ifndef SHADER16K_BIN
#define SHADER16K_BIN "shader16k.bin"
#endif
__asm__(".section .rodata.shader\n"
        ".globl shader16k_src\n"
        "shader16k_src:\n"
        ".incbin \"" SHADER16K_BIN "\"\n"
        ".byte 0\n"
        ".previous\n");
extern const u8 shader16k_src[];

/* the entry points, in the order of the name table below */
enum {
    gCreateShader, gShaderSource, gCompileShader, gCreateProgram, gAttachShader,
    gLinkProgram, gGetUniformLocation, gUseProgram, gUniform4fv, gUniform1i,
    gBindTexture, gTexImage2D, gTexParameteri, gGenTextures, gGenFramebuffers,
    gFramebufferTexture2D, gViewport, gClear, gEnable, gDisable, gBlendFunc,
    gDrawArrays, gActiveTexture, gRecti, gBindFramebuffer, S16_NGL
};
static void (*G[S16_NGL])(void);
static const char gn[] =
    "glCreateShader\0glShaderSource\0glCompileShader\0glCreateProgram\0"
    "glAttachShader\0glLinkProgram\0glGetUniformLocation\0glUseProgram\0"
    "glUniform4fv\0glUniform1i\0glBindTexture\0glTexImage2D\0glTexParameteri\0"
    "glGenTextures\0glGenFramebuffers\0glFramebufferTexture2D\0glViewport\0"
    "glClear\0glEnable\0glDisable\0glBlendFunc\0glDrawArrays\0glActiveTexture\0"
    "glRecti\0glBindFramebuffer";

#define GL(n, t) ((t)G[n])

static u8 sh[4096];
static char *S[5];                    /* the five unpacked shaders */
static GLuint prog[4], fbo[3], tex[3];
static GLint loc[4], locA, locB;
static GLuint tgt;
static int tw, th;
static float K, SN, ORD, BEAT, FORM, FADE;

/* --------------------------------------------------------------- sync ----- */
static void sync_at(float t)
{
    int st = (int)(t * 8.5333333f), i;
    float k = 0.0f, s = 0.0f, age, v;

    ORD = s16_order(t);
    BEAT = t * 2.1333333f;
    BEAT -= (float)(int)BEAT;
    FORM = s16_smooth(44.6f, 47.6f, t);
    FADE = s16_master(t);
    /* the most recent kick and snare; a flash lasts about one and a half
       sixteenths, so the current and the previous step are all that matter */
    for (i = st; i >= 0 && i > st - 2; i--) {
        age = t - (float)i * S16_STEP_SEC;
        if (!k) { v = s16_kick(i); if (v > 0.0f) k = v * (1.0f - age * 6.0f); }
        if (!s) { v = s16_snare(i); if (v > 0.0f) s = v * (1.0f - age * 8.0f); }
    }
    K = k > 0.0f ? k : 0.0f;
    SN = s > 0.0f ? s : 0.0f;
}

/* -------------------------------------------------------------- set-up ---- */
static GLuint shd(const char *src, GLenum type)
{
    GLuint s = GL(gCreateShader, GLuint (*)(GLenum))(type);
    GL(gShaderSource, void (*)(GLuint, GLsizei, const GLchar *const *, const GLint *))(s, 1, &src, 0);
    GL(gCompileShader, void (*)(GLuint))(s);
    return s;
}

static GLuint lnk(GLuint a, GLuint b)
{
    GLuint p = GL(gCreateProgram, GLuint (*)(void))();
    GL(gAttachShader, void (*)(GLuint, GLuint))(p, a);
    if (b) GL(gAttachShader, void (*)(GLuint, GLuint))(p, b);
    GL(gLinkProgram, void (*)(GLuint))(p);
    return p;
}

static void fsq(void)
{
    GL(gRecti, void (*)(GLint, GLint, GLint, GLint))(-1, -1, 1, 1);
}

void demo16k_init(int w, int h, unsigned int target)
{
    const char *n = gn, *nm = "U\0A\0B";
    const u8 *s = shader16k_src;
    u8 *d = sh;
    int i;

    tw = w;
    th = h;
    tgt = target;

    while (*s) {
        int b = *s++;
        if (b & 128) {
            int m = ((b & 127) << 8) | *s++, l = (m & 15) + 3, o = (m >> 4) + 1;
            while (l--) { *d = d[-o]; d++; }
        } else *d++ = (u8)b;
    }
    *d = 0;
    S[0] = (char *)sh;
    for (i = 1, d = sh; *d; d++)
        if (*d == 1) { *d = 0; S[i++] = (char *)(d + 1); }

    for (i = 0; i < S16_NGL; i++) {
        G[i] = (void (*)(void))SDL_GL_GetProcAddress(n);
        while (*n) n++;
        n++;
    }

    prog[0] = lnk(shd(S[0], GL_VERTEX_SHADER), shd(S[1], GL_FRAGMENT_SHADER));
    for (i = 1; i < 4; i++) prog[i] = lnk(shd(S[i + 1], GL_FRAGMENT_SHADER), 0);
    for (i = 0; i < 4; i++)
        loc[i] = GL(gGetUniformLocation, GLint (*)(GLuint, const GLchar *))(prog[i], nm);
    locA = GL(gGetUniformLocation, GLint (*)(GLuint, const GLchar *))(prog[3], nm + 2);
    locB = GL(gGetUniformLocation, GLint (*)(GLuint, const GLchar *))(prog[3], nm + 4);

    GL(gGenTextures, void (*)(GLsizei, GLuint *))(3, tex);
    GL(gGenFramebuffers, void (*)(GLsizei, GLuint *))(3, fbo);
    for (i = 0; i < 3; i++) {
        int rw = i ? tw / 4 : tw, rh = i ? th / 4 : th;
        GL(gBindTexture, void (*)(GLenum, GLuint))(GL_TEXTURE_2D, tex[i]);
        GL(gTexImage2D, void (*)(GLenum, GLint, GLenum, GLsizei, GLsizei, GLint,
                                 GLenum, GLenum, const void *))
            (GL_TEXTURE_2D, 0, GL_RGBA16F, rw, rh, 0, GL_RGBA, GL_FLOAT, 0);
        GL(gTexParameteri, void (*)(GLenum, GLenum, GLint))(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        GL(gTexParameteri, void (*)(GLenum, GLenum, GLint))(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        GL(gTexParameteri, void (*)(GLenum, GLenum, GLint))(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        GL(gTexParameteri, void (*)(GLenum, GLenum, GLint))(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        GL(gBindFramebuffer, void (*)(GLenum, GLuint))(GL_FRAMEBUFFER, fbo[i]);
        GL(gFramebufferTexture2D, void (*)(GLenum, GLenum, GLenum, GLuint, GLint))
            (GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex[i], 0);
    }
    /* gl_PointCoord is only defined in the compatibility profile once point
       sprites are on, and without it every sprite evaluates to black */
    GL(gEnable, void (*)(GLenum))(GL_PROGRAM_POINT_SIZE);
    GL(gEnable, void (*)(GLenum))(GL_POINT_SPRITE);
}

/* ---------------------------------------------------------------- frame ---- */
void demo16k_frame(float t)
{
    float u[8];

    sync_at(t);

    /* 1. the oscillator field, additive */
    GL(gBindFramebuffer, void (*)(GLenum, GLuint))(GL_FRAMEBUFFER, fbo[0]);
    GL(gViewport, void (*)(GLint, GLint, GLsizei, GLsizei))(0, 0, tw, th);
    GL(gClear, void (*)(GLbitfield))(GL_COLOR_BUFFER_BIT);
    GL(gEnable, void (*)(GLenum))(GL_BLEND);
    GL(gBlendFunc, void (*)(GLenum, GLenum))(GL_ONE, GL_ONE);
    GL(gUseProgram, void (*)(GLuint))(prog[0]);
    u[0] = (float)tw; u[1] = (float)th; u[2] = t;  u[3] = ORD;
    u[4] = K;        u[5] = SN;        u[6] = BEAT; u[7] = FORM;
    GL(gUniform4fv, void (*)(GLint, GLsizei, const GLfloat *))(loc[0], 2, u);
    GL(gDrawArrays, void (*)(GLenum, GLint, GLsizei))(GL_POINTS, 0, 5184);
    GL(gDisable, void (*)(GLenum))(GL_BLEND);

    /* 2. bright pass and exact 4x4 box downsample */
    GL(gBindFramebuffer, void (*)(GLenum, GLuint))(GL_FRAMEBUFFER, fbo[1]);
    GL(gViewport, void (*)(GLint, GLint, GLsizei, GLsizei))(0, 0, tw / 4, th / 4);
    GL(gBindTexture, void (*)(GLenum, GLuint))(GL_TEXTURE_2D, tex[0]);
    GL(gUseProgram, void (*)(GLuint))(prog[1]);
    u[0] = 4.0f / (float)tw; u[1] = 4.0f / (float)th;
    u[2] = 1.0f / (float)tw; u[3] = 1.0f / (float)th;
    GL(gUniform4fv, void (*)(GLint, GLsizei, const GLfloat *))(loc[1], 1, u);
    fsq();

    /* 3. disc blur of the bright pass */
    GL(gBindFramebuffer, void (*)(GLenum, GLuint))(GL_FRAMEBUFFER, fbo[2]);
    GL(gBindTexture, void (*)(GLenum, GLuint))(GL_TEXTURE_2D, tex[1]);
    GL(gUseProgram, void (*)(GLuint))(prog[2]);
    u[2] = 6.0f / (float)tw;
    GL(gUniform4fv, void (*)(GLint, GLsizei, const GLfloat *))(loc[2], 1, u);
    fsq();

    /* 4. composite */
    GL(gBindFramebuffer, void (*)(GLenum, GLuint))(GL_FRAMEBUFFER, tgt);
    GL(gViewport, void (*)(GLint, GLint, GLsizei, GLsizei))(0, 0, tw, th);
    GL(gActiveTexture, void (*)(GLenum))(GL_TEXTURE0);
    GL(gBindTexture, void (*)(GLenum, GLuint))(GL_TEXTURE_2D, tex[0]);
    GL(gActiveTexture, void (*)(GLenum))(GL_TEXTURE1);
    GL(gBindTexture, void (*)(GLenum, GLuint))(GL_TEXTURE_2D, tex[2]);
    GL(gUseProgram, void (*)(GLuint))(prog[3]);
    GL(gUniform1i, void (*)(GLint, GLint))(locA, 0);
    GL(gUniform1i, void (*)(GLint, GLint))(locB, 1);
    u[0] = (float)tw; u[1] = (float)th; u[2] = t;
    u[4] = K;        u[5] = ORD;       u[6] = FADE;
    GL(gUniform4fv, void (*)(GLint, GLsizei, const GLfloat *))(loc[3], 2, u);
    fsq();
    GL(gActiveTexture, void (*)(GLenum))(GL_TEXTURE0);
}

#ifdef CAPTURE_NO_SDL
/* the shared interface of src/common/morph_demo.h, for the offline tools */
#include "morph_demo.h"
void demo_init(int w, int h) { demo16k_init(w, h, demo_target_fb); }
void demo_frame(float t, int w, int h) { (void)w; (void)h; demo16k_frame(t); }
void demo_audio(float *o, int n, double t) { demo16k_audio(o, n, (int)(t * 48000.0 + .5)); }
double demo_duration(void) { return 60.0; }
const char *demo_title(void) { return "MORPH"; }
#endif
