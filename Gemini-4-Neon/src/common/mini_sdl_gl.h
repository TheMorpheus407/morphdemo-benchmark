#ifndef MORPH_MINI_SDL_GL_H
#define MORPH_MINI_SDL_GL_H

#include <stdint.h>
#include <stddef.h>

/* ================= SDL2 Minimal C ABI (x86-64 Linux) ================= */
#define SDL_INIT_AUDIO              0x00000010u
#define SDL_INIT_VIDEO              0x00000020u

#define SDL_WINDOW_OPENGL           0x00000002u
#define SDL_WINDOW_SHOWN            0x00000004u
#define SDL_WINDOW_RESIZABLE        0x00000020u
#define SDL_WINDOW_FULLSCREEN_DESK  0x00001001u

#define SDL_WINDOWPOS_CENTERED      0x2FFF0000

#define SDL_GL_DOUBLEBUFFER         5
#define SDL_GL_DEPTH_SIZE           6
#define SDL_GL_CONTEXT_MAJOR_VERSION 17
#define SDL_GL_CONTEXT_MINOR_VERSION 18
#define SDL_GL_CONTEXT_PROFILE_MASK 21
#define SDL_GL_CONTEXT_PROFILE_CORE 0x0001

#define SDL_QUIT                    0x100u
#define SDL_KEYDOWN                 0x300u
#define SDLK_ESCAPE                 27
#define SDL_SCANCODE_ESCAPE         41

#define AUDIO_F32LSB                0x8120u

typedef struct {
    int freq;
    uint16_t format;
    uint8_t channels;
    uint8_t silence;
    uint16_t samples;
    uint16_t padding;
    uint32_t size;
    void (*callback)(void *userdata, uint8_t *stream, int len);
    void *userdata;
} SDL_AudioSpec;

typedef union {
    uint32_t type;
    struct {
        uint32_t type;
        uint32_t timestamp;
        uint32_t windowID;
        uint8_t state;
        uint8_t repeat;
        uint8_t padding2;
        uint8_t padding3;
        struct {
            int32_t scancode;
            int32_t sym;
            uint16_t mod;
            uint32_t unused;
        } keysym;
    } key;
    uint8_t padding[56];
} SDL_Event;

extern int SDL_Init(uint32_t flags);
extern void SDL_Quit(void);
extern void *SDL_CreateWindow(const char *title, int x, int y, int w, int h, uint32_t flags);
extern void SDL_DestroyWindow(void *win);
extern void *SDL_GL_CreateContext(void *win);
extern void SDL_GL_DeleteContext(void *ctx);
extern int SDL_GL_SetAttribute(int attr, int value);
extern int SDL_GL_SetSwapInterval(int interval);
extern void SDL_GL_GetDrawableSize(void *win, int *w, int *h);
extern void *SDL_GL_GetProcAddress(const char *proc);
extern void SDL_GL_SwapWindow(void *win);
extern int SDL_PollEvent(SDL_Event *event);
extern int SDL_ShowCursor(int toggle);
extern uint32_t SDL_OpenAudioDevice(const char *device, int iscapture,
                                    const SDL_AudioSpec *desired,
                                    SDL_AudioSpec *obtained,
                                    int allowed_changes);
extern void SDL_PauseAudioDevice(uint32_t dev, int pause_on);
extern int SDL_QueueAudio(uint32_t dev, const void *data, uint32_t len);
extern uint32_t SDL_GetQueuedAudioSize(uint32_t dev);
extern void SDL_CloseAudioDevice(uint32_t dev);
extern uint64_t SDL_GetPerformanceCounter(void);
extern uint64_t SDL_GetPerformanceFrequency(void);
extern uint32_t SDL_GetTicks(void);
extern void SDL_Delay(uint32_t ms);

/* ================= OpenGL 4.5 Minimal Constants & ABI ================= */
typedef unsigned int GLenum;
typedef unsigned int GLuint;
typedef int GLint;
typedef int GLsizei;
typedef float GLfloat;
typedef unsigned char GLboolean;
typedef char GLchar;
typedef ptrdiff_t GLsizeiptr;
typedef ptrdiff_t GLintptr;
typedef unsigned int GLbitfield;

#define GL_FALSE                    0
#define GL_TRUE                     1
#define GL_POINTS                   0x0000
#define GL_TRIANGLES                0x0004
#define GL_TRIANGLE_STRIP           0x0005
#define GL_BLEND                    0x0BE2
#define GL_DEPTH_TEST               0x0B71
#define GL_PROGRAM_POINT_SIZE       0x8642
#define GL_SRC_ALPHA                0x0302
#define GL_ONE_MINUS_SRC_ALPHA      0x0303
#define GL_ONE                      1
#define GL_ZERO                     0
#define GL_COLOR_BUFFER_BIT         0x00004000
#define GL_DEPTH_BUFFER_BIT         0x00000100

#define GL_TEXTURE_2D               0x0DE1
#define GL_TEXTURE0                 0x84C0
#define GL_TEXTURE1                 0x84C1
#define GL_TEXTURE2                 0x84C2
#define GL_TEXTURE3                 0x84C3
#define GL_TEXTURE4                 0x84C4
#define GL_TEXTURE_MAG_FILTER       0x2800
#define GL_TEXTURE_MIN_FILTER       0x2801
#define GL_TEXTURE_WRAP_S           0x2802
#define GL_TEXTURE_WRAP_T           0x2803
#define GL_NEAREST                  0x2600
#define GL_LINEAR                   0x2601
#define GL_REPEAT                   0x2901
#define GL_CLAMP_TO_EDGE            0x812F
#define GL_RED                      0x1903
#define GL_R32F                     0x822E
#define GL_RG                       0x8227
#define GL_RG32F                    0x8230
#define GL_RGBA                     0x1908
#define GL_RGBA16F                  0x881A
#define GL_RGBA32F                  0x8814
#define GL_FLOAT                    0x1406
#define GL_UNSIGNED_BYTE            0x1401

#define GL_FRAMEBUFFER              0x8D40
#define GL_COLOR_ATTACHMENT0        0x8CE0
#define GL_COLOR_ATTACHMENT1        0x8CE1

#define GL_FRAGMENT_SHADER          0x8B30
#define GL_VERTEX_SHADER            0x8B31
#define GL_COMPUTE_SHADER           0x91B9
#define GL_COMPILE_STATUS           0x8B81
#define GL_LINK_STATUS              0x8B82

#define GL_SHADER_STORAGE_BUFFER    0x90D2
#define GL_DYNAMIC_DRAW             0x88E8
#define GL_SHADER_STORAGE_BARRIER_BIT 0x00002000
#define GL_VERTEX_ATTRIB_ARRAY_BARRIER_BIT 0x00000001

/* Direct libGL.so.1 functions */
extern void glViewport(GLint x, GLint y, GLsizei w, GLsizei h);
extern void glClearColor(GLfloat r, GLfloat g, GLfloat b, GLfloat a);
extern void glClear(GLbitfield mask);
extern void glEnable(GLenum cap);
extern void glDisable(GLenum cap);
extern void glBlendFunc(GLenum sfactor, GLenum dfactor);
extern void glDrawArrays(GLenum mode, GLint first, GLsizei count);
extern void glGenTextures(GLsizei n, GLuint *textures);
extern void glBindTexture(GLenum target, GLuint texture);
extern void glTexImage2D(GLenum target, GLint level, GLint internalformat,
                         GLsizei width, GLsizei height, GLint border,
                         GLenum format, GLenum type, const void *pixels);
extern void glTexParameteri(GLenum target, GLenum pname, GLint param);
extern void glActiveTexture(GLenum texture);
extern GLuint glCreateShaderProgramv(GLenum type, GLsizei count, const GLchar **strings);
extern void glUseProgram(GLuint program);
extern void glUniform4f(GLint location, GLfloat v0, GLfloat v1, GLfloat v2, GLfloat v3);
extern void glRects(short x1, short y1, short x2, short y2);
extern void glGenFramebuffers(GLsizei n, GLuint *fbs);
extern void glBindFramebuffer(GLenum target, GLuint fb);
extern void glFramebufferTexture2D(GLenum target, GLenum attachment, GLenum textarget, GLuint tex, GLint level);
extern void glReadPixels(GLint x, GLint y, GLsizei w, GLsizei h, GLenum fmt, GLenum type, void *data);

/* GL 2.0/3.0/4.3 function pointer typedefs */
typedef GLuint (*PFN_glCreateShader)(GLenum type);
typedef void (*PFN_glShaderSource)(GLuint shader, GLsizei count, const GLchar **string, const GLint *length);
typedef void (*PFN_glCompileShader)(GLuint shader);
typedef GLuint (*PFN_glCreateProgram)(void);
typedef void (*PFN_glAttachShader)(GLuint program, GLuint shader);
typedef void (*PFN_glLinkProgram)(GLuint program);
typedef void (*PFN_glUseProgram)(GLuint program);
typedef GLint (*PFN_glGetUniformLocation)(GLuint program, const GLchar *name);
typedef void (*PFN_glUniform1i)(GLint loc, GLint v0);
typedef void (*PFN_glUniform1f)(GLint loc, GLfloat v0);
typedef void (*PFN_glUniform2f)(GLint loc, GLfloat v0, GLfloat v1);
typedef void (*PFN_glUniform4f)(GLint loc, GLfloat v0, GLfloat v1, GLfloat v2, GLfloat v3);
typedef void (*PFN_glUniform4fv)(GLint loc, GLsizei count, const GLfloat *val);
typedef void (*PFN_glGenVertexArrays)(GLsizei n, GLuint *arrays);
typedef void (*PFN_glBindVertexArray)(GLuint array);
typedef void (*PFN_glGenFramebuffers)(GLsizei n, GLuint *fbs);
typedef void (*PFN_glBindFramebuffer)(GLenum target, GLuint fb);
typedef void (*PFN_glFramebufferTexture2D)(GLenum target, GLenum attachment, GLenum textarget, GLuint tex, GLint level);
typedef void (*PFN_glDrawBuffers)(GLsizei n, const GLenum *bufs);
typedef void (*PFN_glGenBuffers)(GLsizei n, GLuint *buffers);
typedef void (*PFN_glBindBuffer)(GLenum target, GLuint buffer);
typedef void (*PFN_glBufferData)(GLenum target, GLsizeiptr size, const void *data, GLenum usage);
typedef void (*PFN_glBindBufferBase)(GLenum target, GLuint index, GLuint buffer);
typedef void (*PFN_glDispatchCompute)(GLuint nx, GLuint ny, GLuint nz);
typedef void (*PFN_glMemoryBarrier)(GLbitfield barriers);
typedef void (*PFN_glGetShaderiv)(GLuint shader, GLenum pname, GLint *params);
typedef void (*PFN_glGetShaderInfoLog)(GLuint shader, GLsizei maxLen, GLsizei *len, GLchar *log);
typedef void (*PFN_glGetProgramiv)(GLuint prog, GLenum pname, GLint *params);
typedef void (*PFN_glGetProgramInfoLog)(GLuint prog, GLsizei maxLen, GLsizei *len, GLchar *log);

#endif /* MORPH_MINI_SDL_GL_H */
