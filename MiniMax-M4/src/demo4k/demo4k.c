/* demo4k.c -- picture side of the 4k production "MORPH / SYMMETRY".
 *
 * The fragment shader is stored LZSS packed and unpacked into a static buffer
 * at start-up (see pack4k.py for the stream format).  Four OpenGL entry
 * points are resolved through SDL_GL_GetProcAddress(); the program is created,
 * compiled and linked in one call with glCreateShaderProgramv() and the frame
 * is a single glRecti() of the whole window in the compatibility profile --
 * no vertex shader, no buffers, no libGL import.
 */
#include "morph_gl.h"
#include "demo4k.h"

/* the packed shader lives in its own byte aligned section so that the linker
   can place it last in .rodata without alignment padding.  SHADER4K_BIN is an
   absolute path because with -flto the assembler runs in a temporary
   directory and could not resolve a relative .incbin. */
#ifndef SHADER4K_BIN
#define SHADER4K_BIN "shader4k.bin"
#endif
__asm__(".section .rodata.shader\n"
        ".globl shader_src\n"
        "shader_src:\n"
        ".incbin \"" SHADER4K_BIN "\"\n"
        ".byte 0\n"
        ".previous\n");
extern const u8 shader_src[];

static void (*G[4])(void);
static const char gn[] =
    "glCreateShaderProgramv\0glUseProgram\0glUniform1f\0glRecti";
static GLuint prog;
static u8 sh[2048];

void demo4k_init(void)
{
    const char *n = gn, *src = (const char *)sh;
    const u8 *s = shader_src;
    u8 *d = sh;
    int i;
    while (*s) {
        int b = *s++;
        if (b & 128) {
            int m = ((b & 127) << 8) | *s++, l = (m & 15) + 3, o = (m >> 4) + 1;
            while (l--) { *d = d[-o]; d++; }
        } else *d++ = (u8)b;
    }
    *d = 0;
    for (i = 0; i < 4; i++) {
        G[i] = (void (*)(void))SDL_GL_GetProcAddress(n);
        while (*n) n++;
        n++;
    }
    prog = ((GLuint (*)(GLenum, GLsizei, const GLchar *const *))G[0])(GL_FRAGMENT_SHADER, 1, &src);
    ((void (*)(GLuint))G[1])(prog);
}

void demo4k_frame(float t)
{
    ((void (*)(GLint, GLfloat))G[2])(0, t);
    ((void (*)(GLint, GLint, GLint, GLint))G[3])(-1, -1, 1, 1);
}

#ifdef CAPTURE_NO_SDL
/* the shared interface of src/common/morph_demo.h, for the offline tools */
void demo_init(int w, int h) { (void)w; (void)h; demo4k_init(); }
void demo_frame(float t, int w, int h) { (void)w; (void)h; demo4k_frame(t); }
void demo_audio(float *o, int n, double t) { demo4k_audio(o, n, (int)(t * 48000.0 + .5)); }
double demo_duration(void) { return 60.0; }
const char *demo_title(void) { return "MORPH"; }
#endif
