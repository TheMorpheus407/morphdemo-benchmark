#include <stddef.h>
#include <stdint.h>

/* The small part of the SDL 2 and desktop GL ABIs used by this executable. */
typedef struct SDL_Window SDL_Window;
typedef struct {
    int freq;
    uint16_t format;
    uint8_t channels, silence;
    uint16_t samples, padding;
    uint32_t size;
    void (*callback)(void *, uint8_t *, int);
    void *userdata;
} SDL_AudioSpec;
typedef union {
    uint64_t alignment;
    uint32_t type;
    struct { uint8_t before[20]; int32_t sym; } key;
    uint8_t bytes[56];
} SDL_Event;
int SDL_Init(uint32_t);
void SDL_Quit(void);
const char *SDL_GetError(void);
SDL_Window *SDL_CreateWindow(const char *, int, int, int, int, uint32_t);
void SDL_DestroyWindow(SDL_Window *);
int SDL_ShowCursor(int);
int SDL_GL_SetAttribute(int, int);
void *SDL_GL_CreateContext(SDL_Window *);
void SDL_GL_DeleteContext(void *);
void SDL_GL_GetDrawableSize(SDL_Window *, int *, int *);
int SDL_GL_SetSwapInterval(int);
void SDL_GL_SwapWindow(SDL_Window *);
uint64_t SDL_GetPerformanceCounter(void);
uint64_t SDL_GetPerformanceFrequency(void);
int SDL_PollEvent(SDL_Event *);
void SDL_Delay(uint32_t);
uint32_t SDL_OpenAudioDevice(const char *, int, const SDL_AudioSpec *, SDL_AudioSpec *, int);
void SDL_PauseAudioDevice(uint32_t, int);
void SDL_CloseAudioDevice(uint32_t);

enum {
    SDL_AUDIO = 0x10, SDL_VIDEO = 0x20, SDL_QUIT = 0x100, SDL_KEYDOWN = 0x300,
    SDL_OPENGL = 2, SDL_FULLSCREEN_DESKTOP = 0x1001, SDL_CENTERED = 0x2fff0000,
    SDL_GL_DOUBLEBUFFER = 5, SDL_GL_CONTEXT_MAJOR_VERSION = 17,
    SDL_GL_CONTEXT_MINOR_VERSION = 18, SDL_GL_CONTEXT_PROFILE_MASK = 21,
    SDL_GL_CONTEXT_PROFILE_CORE = 1, AUDIO_F32 = 0x8120
};

enum {
    GL_TRIANGLES=4, GL_POINTS=0, GL_DEPTH_TEST=0x0b71, GL_BLEND=0x0be2,
    GL_PROGRAM_POINT_SIZE=0x8642, GL_ONE=1, GL_TEXTURE_2D=0x0de1, GL_TEXTURE0=0x84c0,
    GL_TEXTURE_MIN_FILTER=0x2801, GL_TEXTURE_MAG_FILTER=0x2800, GL_LINEAR=0x2601,
    GL_TEXTURE_WRAP_S=0x2802, GL_TEXTURE_WRAP_T=0x2803, GL_CLAMP_TO_EDGE=0x812f,
    GL_RGBA=0x1908, GL_RGB=0x1907, GL_UNSIGNED_BYTE=0x1401, GL_FLOAT=0x1406,
    GL_RGBA16F=0x881a, GL_DEPTH_COMPONENT24=0x81a6, GL_FRAMEBUFFER=0x8d40,
    GL_RENDERBUFFER=0x8d41, GL_COLOR_ATTACHMENT0=0x8ce0, GL_DEPTH_ATTACHMENT=0x8d00,
    GL_FRAMEBUFFER_COMPLETE=0x8cd5, GL_COLOR_BUFFER_BIT=0x4000,
    GL_DEPTH_BUFFER_BIT=0x100, GL_VERTEX_SHADER=0x8b31, GL_FRAGMENT_SHADER=0x8b30,
    GL_COMPILE_STATUS=0x8b81, GL_LINK_STATUS=0x8b82, GL_RENDERER=0x1f01,
    GL_PACK_ALIGNMENT=0x0d05
};
const unsigned char *glGetString(unsigned);
void glGetShaderInfoLog(unsigned, int, int *, char *);
void glGetProgramInfoLog(unsigned, int, int *, char *);
void glGetShaderiv(unsigned, unsigned, int *);
void glGetProgramiv(unsigned, unsigned, int *);
unsigned glCreateShader(unsigned);
void glShaderSource(unsigned, int, const char *const *, const int *);
void glCompileShader(unsigned);
unsigned glCreateProgram(void);
void glAttachShader(unsigned, unsigned);
void glLinkProgram(unsigned);
void glDeleteShader(unsigned);
void glDeleteProgram(unsigned);
void glUseProgram(unsigned);
int glGetUniformLocation(unsigned, const char *);
void glUniform4f(int, float, float, float, float);
void glUniform2f(int, float, float);
void glUniform1i(int, int);
void glGenVertexArrays(int, unsigned *);
void glBindVertexArray(unsigned);
void glGenFramebuffers(int, unsigned *);
void glBindFramebuffer(unsigned, unsigned);
unsigned glCheckFramebufferStatus(unsigned);
void glFramebufferTexture2D(unsigned, unsigned, unsigned, unsigned, int);
void glGenRenderbuffers(int, unsigned *);
void glBindRenderbuffer(unsigned, unsigned);
void glRenderbufferStorage(unsigned, unsigned, int, int);
void glFramebufferRenderbuffer(unsigned, unsigned, unsigned, unsigned);
void glGenTextures(int, unsigned *);
void glBindTexture(unsigned, unsigned);
void glTexImage2D(unsigned, int, int, int, int, int, unsigned, unsigned, const void *);
void glTexParameteri(unsigned, unsigned, int);
void glActiveTexture(unsigned);
void glViewport(int, int, int, int);
void glClear(unsigned);
void glEnable(unsigned);
void glDisable(unsigned);
void glDepthMask(unsigned char);
void glBlendFunc(unsigned, unsigned);
void glDrawArrays(unsigned, int, int);
void glPixelStorei(unsigned, int);
void glReadPixels(int,int,int,int,unsigned,unsigned,void *);
