/* morph_gl.h -- minimal hand-written declarations for the SDL2 + OpenGL 3.3 core
 * subset used by the MorphDemo productions.
 *
 * No system development headers are required: the build only needs the shared
 * libraries themselves (libSDL2-2.0.so.0, libGL.so.1, libc.so.6).
 */
#ifndef MORPH_GL_H
#define MORPH_GL_H

typedef unsigned char      u8;
typedef unsigned short     u16;
typedef unsigned int       u32;
typedef unsigned long long u64;
typedef long long          s64;
typedef int                s32;

/* ---------------------------------------------------------------- SDL2 ---- */
typedef struct SDL_Window SDL_Window;
typedef void *SDL_GLContext;
typedef u32 SDL_AudioDeviceID;
typedef u16 SDL_AudioFormat;
typedef void (*SDL_AudioCallback)(void *userdata, u8 *stream, int len);

typedef struct SDL_AudioSpec {
    int freq;
    SDL_AudioFormat format;
    u8 channels;
    u8 silence;
    u16 samples;
    u16 padding;
    u32 size;
    SDL_AudioCallback callback;
    void *userdata;
} SDL_AudioSpec;

/* SDL_Event is a 56 byte union; only the fields we need are named. */
typedef struct SDL_Event {
    u32 type;
    u32 timestamp;
    u32 windowID;
    u8  state;
    u8  repeat;
    u8  pad0;
    u8  pad1;
    s32 scancode;
    s32 sym;        /* SDL_Keycode */
    u16 mod;
    u16 pad2;
    u32 unused;
    u8  tail[24];   /* pad to sizeof(SDL_Event) == 56 */
} SDL_Event;

#define SDL_INIT_AUDIO            0x00000010u
#define SDL_INIT_VIDEO            0x00000020u
#define SDL_WINDOW_OPENGL         0x00000002u
#define SDL_WINDOW_SHOWN          0x00000004u
#define SDL_WINDOW_HIDDEN         0x00000008u
#define SDL_WINDOW_BORDERLESS     0x00000010u
#define SDL_WINDOWPOS_CENTERED    0x2FFF0000u
#define SDL_WINDOWEVENT           0x00000200u
#define SDL_WINDOWEVENT_CLOSE     14
#define SDL_QUIT                  0x00000100u
#define SDL_KEYDOWN               0x00000300u
#define SDLK_ESCAPE               27
#define AUDIO_F32LSB              0x8120
#define SDL_GL_RED_SIZE           0
#define SDL_GL_GREEN_SIZE         1
#define SDL_GL_BLUE_SIZE          2
#define SDL_GL_ALPHA_SIZE         3
#define SDL_GL_DOUBLEBUFFER       5
#define SDL_GL_CONTEXT_MAJOR_VERSION 17
#define SDL_GL_CONTEXT_MINOR_VERSION 18
#define SDL_GL_CONTEXT_PROFILE_MASK  21
#define SDL_GL_CONTEXT_PROFILE_CORE  1

int  SDL_Init(u32 flags);
u32  SDL_WasInit(u32 flags);
void SDL_Quit(void);
const char *SDL_GetError(void);
SDL_Window *SDL_CreateWindow(const char *title, int x, int y, int w, int h, u32 flags);
void SDL_DestroyWindow(SDL_Window *w);
SDL_GLContext SDL_GL_CreateContext(SDL_Window *w);
void SDL_GL_DeleteContext(SDL_GLContext c);
int  SDL_GL_SetAttribute(int attr, int value);
int  SDL_GL_SetSwapInterval(int interval);
void SDL_GL_SwapWindow(SDL_Window *w);
void SDL_GL_GetDrawableSize(SDL_Window *w, int *pw, int *ph);
void *SDL_GL_GetProcAddress(const char *proc);
SDL_AudioDeviceID SDL_OpenAudioDevice(const char *device, int iscapture,
                                      const SDL_AudioSpec *desired,
                                      SDL_AudioSpec *obtained, int allowed_changes);
void SDL_PauseAudioDevice(SDL_AudioDeviceID dev, int pause_on);
void SDL_CloseAudioDevice(SDL_AudioDeviceID dev);
int  SDL_PollEvent(SDL_Event *e);
u64  SDL_GetPerformanceCounter(void);
u64  SDL_GetPerformanceFrequency(void);
void SDL_Delay(u32 ms);

/* -------------------------------------------------------------- OpenGL ---- */
typedef u32 GLenum;
typedef u32 GLuint;
typedef u32 GLbitfield;
typedef int GLint;
typedef int GLsizei;
typedef float GLfloat;
typedef char GLchar;
typedef unsigned char GLboolean;

#define GL_FALSE                   0
#define GL_TRUE                    1
#define GL_TRIANGLES               0x0004
#define GL_POINTS                  0x0000
#define GL_TEXTURE_2D              0x0DE1
#define GL_UNSIGNED_BYTE           0x1401
#define GL_FLOAT                   0x1406
#define GL_RGB                     0x1907
#define GL_RGBA                    0x1908
#define GL_RGBA8                   0x8058
#define GL_RGBA16F                 0x881A
#define GL_R32F                     0x822E
#define GL_RED                     0x1903
#define GL_NEAREST                 0x2600
#define GL_LINEAR                  0x2601
#define GL_LINEAR_MIPMAP_LINEAR    0x2703
#define GL_TEXTURE_MAG_FILTER      0x2800
#define GL_TEXTURE_MIN_FILTER      0x2801
#define GL_TEXTURE_WRAP_S          0x2802
#define GL_TEXTURE_WRAP_T          0x2803
#define GL_REPEAT                  0x2901
#define GL_CLAMP_TO_EDGE           0x812F
#define GL_TEXTURE0                0x84C0
#define GL_TEXTURE1                0x84C1
#define GL_TEXTURE2                0x84C2
#define GL_FRAMEBUFFER             0x8D40
#define GL_COLOR_ATTACHMENT0       0x8CE0
#define GL_COLOR_BUFFER_BIT        0x00004000
#define GL_VERTEX_SHADER           0x8B31
#define GL_FRAGMENT_SHADER         0x8B30
#define GL_COMPILE_STATUS          0x8B81
#define GL_LINK_STATUS             0x8B82
#define GL_BLEND                   0x0BE2
#define GL_PROGRAM_POINT_SIZE      0x8642
#define GL_POINT_SPRITE            0x8861
#define GL_ONE                     1
#define GL_ZERO                    0
#define GL_SRC_ALPHA               0x0302
#define GL_ONE_MINUS_SRC_ALPHA     0x0303
#define GL_ARRAY_BUFFER            0x8892
#define GL_STATIC_DRAW             0x88E4
#define GL_DYNAMIC_DRAW            0x88E8
#define GL_PACK_ALIGNMENT          0x0D05
#define GL_UNPACK_ALIGNMENT        0x0CF5

GLuint glCreateShader(GLenum type);
void   glShaderSource(GLuint shader, GLsizei count, const GLchar *const *string, const GLint *length);
void   glCompileShader(GLuint shader);
void   glGetShaderiv(GLuint shader, GLenum pname, GLint *params);
void   glGetShaderInfoLog(GLuint shader, GLsizei maxLength, GLsizei *length, GLchar *infoLog);
void   glDeleteShader(GLuint shader);
GLuint glCreateProgram(void);
void   glAttachShader(GLuint program, GLuint shader);
void   glLinkProgram(GLuint program);
void   glGetProgramiv(GLuint program, GLenum pname, GLint *params);
void   glGetProgramInfoLog(GLuint program, GLsizei maxLength, GLsizei *length, GLchar *infoLog);
void   glUseProgram(GLuint program);
GLint  glGetUniformLocation(GLuint program, const GLchar *name);
void   glUniform1i(GLint location, GLint v0);
void   glUniform1f(GLint location, GLfloat v0);
void   glUniform2f(GLint location, GLfloat v0, GLfloat v1);
void   glUniform3f(GLint location, GLfloat v0, GLfloat v1, GLfloat v2);
void   glUniform4f(GLint location, GLfloat v0, GLfloat v1, GLfloat v2, GLfloat v3);
void   glUniform1fv(GLint location, GLsizei count, const GLfloat *value);
void   glUniform4fv(GLint location, GLsizei count, const GLfloat *value);
void   glViewport(GLint x, GLint y, GLsizei w, GLsizei h);
void   glDrawArrays(GLenum mode, GLint first, GLsizei count);
void   glGenVertexArrays(GLsizei n, GLuint *arrays);
void   glBindVertexArray(GLuint array);
void   glGenTextures(GLsizei n, GLuint *textures);
void   glBindTexture(GLenum target, GLuint texture);
void   glTexImage2D(GLenum target, GLint level, GLint internalformat, GLsizei w, GLsizei h,
                    GLint border, GLenum format, GLenum type, const void *pixels);
void   glTexParameteri(GLenum target, GLenum pname, GLint param);
void   glActiveTexture(GLenum texture);
void   glGenFramebuffers(GLsizei n, GLuint *framebuffers);
void   glBindFramebuffer(GLenum target, GLuint framebuffer);
void   glFramebufferTexture2D(GLenum target, GLenum attachment, GLenum textarget,
                              GLuint texture, GLint level);
void   glReadPixels(GLint x, GLint y, GLsizei w, GLsizei h, GLenum format, GLenum type, void *pixels);
void   glClear(GLbitfield mask);
void   glClearColor(GLfloat r, GLfloat g, GLfloat b, GLfloat a);
void   glEnable(GLenum cap);
void   glDisable(GLenum cap);
void   glBlendFunc(GLenum sfactor, GLenum dfactor);
void   glGenBuffers(GLsizei n, GLuint *buffers);
void   glBindBuffer(GLenum target, GLuint buffer);
void   glBufferData(GLenum target, s64 size, const void *data, GLenum usage);
void   glEnableVertexAttribArray(GLuint index);
void   glVertexAttribPointer(GLuint index, GLint size, GLenum type, GLboolean normalized,
                             GLsizei stride, const void *pointer);
void   glPixelStorei(GLenum pname, GLint param);
GLenum glGetError(void);
void   glFinish(void);

#endif /* MORPH_GL_H */
