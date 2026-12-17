#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <SDL.h>
#include <math.h>
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>
#include "score.h"
#include "shaders.h"

typedef struct { float x,y,z; } Vec3;
typedef struct {
    float time;
    float x,y,z;
    float target_y,target_z,roll;
} CameraKey;
typedef struct {
    GLuint id;
    GLint time, viewport, camera, right, up, forward;
} Program;

static const CameraKey camera_path[] = {
    { 0, 11.1f,  2.9f,17.4f, .15f,-3.5f,-.042f},
    { 8,  8.7f,  4.4f,20.0f, .72f,-4.3f,-.018f},
    {18,  6.1f,  8.4f,24.4f,1.05f,-3.8f, .014f},
    {29, -7.3f,  9.0f,25.6f,1.60f,-3.7f, .010f},
    {38, -8.4f,  8.4f,26.3f,2.90f,-5.3f,-.010f},
    {48, -1.8f,  5.4f,22.2f,4.25f,-5.8f,-.007f},
    {54,  0.0f,  4.9f,20.5f,4.55f,-5.8f, 0},
    {60,  0.0f,  4.9f,19.0f,4.80f,-6.0f, 0}
};
static _Atomic uint64_t first_sample;

static void audio_callback(void *data, uint8_t *stream, int bytes)
{
    if (atomic_load_explicit(&first_sample,memory_order_relaxed) == 0)
        atomic_store_explicit(&first_sample,SDL_GetPerformanceCounter(),memory_order_relaxed);
    play_score(data,stream,bytes);
}

static Vec3 cross(Vec3 a, Vec3 b)
{
    return (Vec3){a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x};
}

static Vec3 unit(Vec3 a)
{
    float m = 1.0f/sqrtf(a.x*a.x+a.y*a.y+a.z*a.z);
    return (Vec3){a.x*m,a.y*m,a.z*m};
}

static Vec3 rotate_pair(Vec3 a, Vec3 b, float angle)
{
    float c = cosf(angle), s = sinf(angle);
    return (Vec3){a.x*c+b.x*s, a.y*c+b.y*s, a.z*c+b.z*s};
}

static float cubic(float a,float b,float c,float d,float x)
{
    return b + x*.5f*(c-a + x*(2*a-5*b+4*c-d + x*(3*(b-c)-a+d)));
}

static CameraKey camera_at(float time)
{
    const int last = sizeof(camera_path)/sizeof(camera_path[0])-1;
    int i = 0;
    while (i < last-1 && time >= camera_path[i+1].time) ++i;
    CameraKey a = camera_path[i>0 ? i-1 : i], b = camera_path[i];
    CameraKey c = camera_path[i+1], d = camera_path[i+2<=last ? i+2 : last];
    float x = (time-b.time)/(c.time-b.time);
    return (CameraKey){
        time,
        cubic(a.x,b.x,c.x,d.x,x),
        cubic(a.y,b.y,c.y,d.y,x),
        cubic(a.z,b.z,c.z,d.z,x),
        cubic(a.target_y,b.target_y,c.target_y,d.target_y,x),
        cubic(a.target_z,b.target_z,c.target_z,d.target_z,x),
        cubic(a.roll,b.roll,c.roll,d.roll,x)
    };
}

static GLuint shader(GLenum type, const char *source)
{
    GLuint id = glCreateShader(type);
    const char *parts[] = {"#version 330 core\n",world_glsl,source};
    glShaderSource(id,3,parts,NULL);
    glCompileShader(id);
    GLint ok;
    glGetShaderiv(id,GL_COMPILE_STATUS,&ok);
    if (!ok) {
        char log[4096];
        glGetShaderInfoLog(id,sizeof(log),NULL,log);
        fprintf(stderr,"MORPH shader: %s\n",log);
        glDeleteShader(id);
        return 0;
    }
    return id;
}

static Program program(const char *vertex, const char *fragment)
{
    Program p = {0};
    GLuint v = shader(GL_VERTEX_SHADER,vertex), f = shader(GL_FRAGMENT_SHADER,fragment);
    if (v && f) {
        GLuint id = glCreateProgram();
        glAttachShader(id,v);
        glAttachShader(id,f);
        glLinkProgram(id);
        GLint ok;
        glGetProgramiv(id,GL_LINK_STATUS,&ok);
        if (!ok) {
            char log[4096];
            glGetProgramInfoLog(id,sizeof(log),NULL,log);
            fprintf(stderr,"MORPH program: %s\n",log);
            glDeleteProgram(id);
        } else {
            p = (Program){id,
                glGetUniformLocation(id,"uTime"), glGetUniformLocation(id,"uViewport"),
                glGetUniformLocation(id,"uCamera"), glGetUniformLocation(id,"uRight"),
                glGetUniformLocation(id,"uUp"), glGetUniformLocation(id,"uForward")};
        }
    }
    glDeleteShader(v);
    glDeleteShader(f);
    return p;
}

static void use(Program p, float t, int width, int height, Vec3 eye, Vec3 right, Vec3 up, Vec3 forward)
{
    glUseProgram(p.id);
    glUniform1f(p.time,t);
    glUniform2f(p.viewport,width,height);
    glUniform3f(p.camera,eye.x,eye.y,eye.z);
    glUniform3f(p.right,right.x,right.y,right.z);
    glUniform3f(p.up,up.x,up.y,up.z);
    glUniform3f(p.forward,forward.x,forward.y,forward.z);
}

static void render(const Program programs[5], GLuint fbo, GLuint picture,
                   int width, int height, int output_width, int output_height, float time)
{
    CameraKey camera = camera_at(time);
    Vec3 eye = {camera.x,camera.y,camera.z};
    Vec3 forward = unit((Vec3){-eye.x,camera.target_y-eye.y,camera.target_z-eye.z});
    Vec3 flat_right = unit(cross(forward,(Vec3){0,1,0}));
    Vec3 flat_up = cross(flat_right,forward);
    Vec3 right = rotate_pair(flat_right,flat_up,camera.roll);
    Vec3 up = rotate_pair(flat_up,flat_right,-camera.roll);
    glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glViewport(0,0,width,height);
    glClear(GL_DEPTH_BUFFER_BIT);

    glDisable(GL_DEPTH_TEST);
    use(programs[0],time,width,height,eye,right,up,forward);
    glDrawArrays(GL_TRIANGLES,0,3);

    glEnable(GL_DEPTH_TEST);
    use(programs[1],time,width,height,eye,right,up,forward);
    glDrawArrays(GL_TRIANGLES,0,6);

    use(programs[2],time,width,height,eye,right,up,forward);
    glDrawArraysInstanced(GL_TRIANGLES,0,36,53*47+60);

    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);
    use(programs[3],time,width,height,eye,right,up,forward);
    glDrawArrays(GL_POINTS,0,9400);
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);

    glDisable(GL_DEPTH_TEST);
    glBindFramebuffer(GL_FRAMEBUFFER,0);
    glBindTexture(GL_TEXTURE_2D,picture);
    glGenerateMipmap(GL_TEXTURE_2D);
    glViewport(0,0,output_width,output_height);
    use(programs[4],time,output_width,output_height,eye,right,up,forward);
    glDrawArrays(GL_TRIANGLES,0,3);
}

static int wants_exit(void)
{
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT || (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE))
            return 1;
    }
    return 0;
}

int main(void)
{
    SDL_Window *window = NULL;
    SDL_GLContext context = NULL;
    SDL_AudioDeviceID audio = 0;
    GLuint vao = 0, framebuffer = 0, picture = 0, depth = 0;
    Program programs[5] = {0};
    int status = 1;

    if (SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO) < 0) goto done;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
    window = SDL_CreateWindow("MORPH · Faultline",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,
        1920,1080,SDL_WINDOW_OPENGL|SDL_WINDOW_FULLSCREEN_DESKTOP);
    if (!window) goto done;
    context = SDL_GL_CreateContext(window);
    if (!context) goto done;
    SDL_GL_SetSwapInterval(1);
    SDL_ShowCursor(SDL_DISABLE);

    programs[0] = program(full_vert,sky_frag);
    programs[1] = program(ground_vert,ground_frag);
    programs[2] = program(pillars_vert,pillars_frag);
    programs[3] = program(dust_vert,dust_frag);
    programs[4] = program(full_vert,finish_frag);
    for (int i=0; i<5; ++i) if (!programs[i].id) goto done;
    glGenVertexArrays(1,&vao);
    glBindVertexArray(vao);
    glEnable(GL_PROGRAM_POINT_SIZE);
    glBlendFunc(GL_ONE,GL_ONE);

    int output_width, output_height;
    SDL_GL_GetDrawableSize(window,&output_width,&output_height);
    const char *renderer = (const char *)glGetString(GL_RENDERER);
    float resolution = renderer && (strstr(renderer,"llvmpipe") || strstr(renderer,"softpipe")) ? .58f : 1.0f;
    if (output_width > 1920) resolution = fminf(resolution,1920.0f/output_width);
    int width = (int)(output_width * resolution);
    int height = (int)(output_height * resolution);
    glGenTextures(1,&picture);
    glBindTexture(GL_TEXTURE_2D,picture);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA16F,width,height,0,GL_RGBA,GL_FLOAT,NULL);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glGenerateMipmap(GL_TEXTURE_2D);

    glGenRenderbuffers(1,&depth);
    glBindRenderbuffer(GL_RENDERBUFFER,depth);
    glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,width,height);
    glGenFramebuffers(1,&framebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER,framebuffer);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,picture,0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) goto done;

    // Warm the shader pipelines before starting the shared audiovisual clock.
    render(programs,framebuffer,picture,width,height,output_width,output_height,0);
    SDL_GL_SwapWindow(window);
    if (wants_exit()) {
        status = 0;
        goto done;
    }
    prepare_score();
    SDL_AudioSpec requested = {0};
    requested.freq = SAMPLE_RATE;
    requested.format = AUDIO_F32SYS;
    requested.channels = 2;
    requested.samples = 512;
    requested.callback = audio_callback;
    audio = SDL_OpenAudioDevice(NULL,0,&requested,NULL,0);
    if (!audio) goto done;

    uint64_t start = SDL_GetPerformanceCounter();
    double ticks_per_second = (double)SDL_GetPerformanceFrequency();
    SDL_PauseAudioDevice(audio,0);
    for (;;) {
        if (wants_exit()) break;
        uint64_t now = SDL_GetPerformanceCounter();
        uint64_t epoch = atomic_load_explicit(&first_sample,memory_order_relaxed);
        double time = epoch && now >= epoch ? (now-epoch)/ticks_per_second : 0;
        if (!epoch && (now-start)/ticks_per_second > .25) time = (now-start)/ticks_per_second;
        if (time >= DURATION_SECONDS) break;
        render(programs,framebuffer,picture,width,height,output_width,output_height,(float)time);
        SDL_GL_SwapWindow(window);
        double work = (SDL_GetPerformanceCounter()-now)/ticks_per_second;
        if (work < .015) SDL_Delay((unsigned)((.016-work)*1000));
    }
    status = 0;

done:
    if (status) fprintf(stderr,"MORPH: %s\n",SDL_GetError());
    if (audio) SDL_CloseAudioDevice(audio);
    if (context) {
        for (int i=0; i<5; ++i) if (programs[i].id) glDeleteProgram(programs[i].id);
        glDeleteFramebuffers(1,&framebuffer);
        glDeleteRenderbuffers(1,&depth);
        glDeleteTextures(1,&picture);
        glDeleteVertexArrays(1,&vao);
        SDL_GL_DeleteContext(context);
    }
    SDL_ShowCursor(SDL_ENABLE);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    return status;
}
