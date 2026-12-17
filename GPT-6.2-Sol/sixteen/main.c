#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "platform.h"
#include "score.h"
#include "shaders.h"

typedef struct {
    unsigned id;
    int resolution, timeline;
} Pass;
typedef struct {
    unsigned framebuffer, texture;
    int width, height;
} Target;

static unsigned shader(unsigned type, const char *body) {
    unsigned id=glCreateShader(type);
    const char *strings[]={
        type==GL_VERTEX_SHADER ? "#version 330 core\n" : "#version 330 core\n#define FRAGMENT\n",
        common_glsl, body
    };
    glShaderSource(id,3,strings,0);
    glCompileShader(id);
    int ok;
    glGetShaderiv(id,GL_COMPILE_STATUS,&ok);
    if(!ok) {
        char log[4096];
        glGetShaderInfoLog(id,sizeof(log),0,log);
        fprintf(stderr,"HELIOGRAM shader: %s\n",log);
        exit(1);
    }
    return id;
}

static Pass create_pass(const char *vertex,const char *fragment) {
    unsigned vs=shader(GL_VERTEX_SHADER,vertex),fs=shader(GL_FRAGMENT_SHADER,fragment);
    unsigned program=glCreateProgram();
    glAttachShader(program,vs);
    glAttachShader(program,fs);
    glLinkProgram(program);
    glDeleteShader(vs);
    glDeleteShader(fs);
    int ok;
    glGetProgramiv(program,GL_LINK_STATUS,&ok);
    if(!ok) {
        char log[4096];
        glGetProgramInfoLog(program,sizeof(log),0,log);
        fprintf(stderr,"HELIOGRAM link: %s\n",log);
        exit(1);
    }
    glUseProgram(program);
    glUniform1i(glGetUniformLocation(program,"bloom"),1);
    return (Pass){program,glGetUniformLocation(program,"res"),glGetUniformLocation(program,"timeline")};
}

static Target target(int w,int h,int depth) {
    Target result={.width=w,.height=h};
    glGenFramebuffers(1,&result.framebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER,result.framebuffer);
    glGenTextures(1,&result.texture);
    glBindTexture(GL_TEXTURE_2D,result.texture);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA16F,w,h,0,GL_RGBA,GL_FLOAT,0);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,result.texture,0);
    if(depth) {
        unsigned buffer;
        glGenRenderbuffers(1,&buffer);
        glBindRenderbuffer(GL_RENDERBUFFER,buffer);
        glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,w,h);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,buffer);
    }
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE) {
        fputs("HELIOGRAM framebuffer initialization failed\n",stderr);
        exit(1);
    }
    return result;
}

static void destination(Target output) {
    glBindFramebuffer(GL_FRAMEBUFFER,output.framebuffer);
    glViewport(0,0,output.width,output.height);
}

static void draw(Pass pass,Target output,const float timing[4],unsigned mode,int count) {
    glUseProgram(pass.id);
    glUniform2f(pass.resolution,output.width,output.height);
    glUniform4f(pass.timeline,timing[0],timing[1],timing[2],timing[3]);
    glDrawArrays(mode,0,count);
}

#ifdef MORPH_PREVIEW
static void save_frame(const char *path,int w,int h) {
    FILE *file=fopen(path,"wb");
    if(!file) exit(1);
    unsigned char *pixels=malloc(3*w*h);
    glPixelStorei(GL_PACK_ALIGNMENT,1);
    glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,pixels);
    fprintf(file,"P6\n%d %d\n255\n",w,h);
    for(int y=h-1;y>=0;y--) fwrite(pixels+y*3*w,1,3*w,file);
    free(pixels);
    fclose(file);
}
#endif

int main(int argc,char **argv) {
#ifndef MORPH_PREVIEW
    (void)argc;
    (void)argv;
#endif
    SDL_Window *window=0;
    void *context=0;
    uint32_t audio=0;
    int status=1;
    if(SDL_Init(SDL_AUDIO|SDL_VIDEO)) goto close;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
    window=SDL_CreateWindow("HELIOGRAM · MORPH",SDL_CENTERED,SDL_CENTERED,1920,1080,
                            SDL_OPENGL|SDL_FULLSCREEN_DESKTOP);
    if(!window) goto close;
    context=SDL_GL_CreateContext(window);
    if(!context) goto close;
    SDL_ShowCursor(0);
    int sync=SDL_GL_SetSwapInterval(1);
    int width,height;
    SDL_GL_GetDrawableSize(window,&width,&height);

    const char *renderer=(const char *)glGetString(GL_RENDERER);
    int software=renderer && (strstr(renderer,"llvmpipe") || strstr(renderer,"softpipe"));
    int work_height=software? 540:1080;
    if(work_height>height) work_height=height;
    int work_width=width*work_height/height;
    Target display={.width=width,.height=height};
    Target scene=target(work_width,work_height,1);
    Target halo=target(work_width/4,work_height/4,0);

    Target spread=target(halo.width,halo.height,0);

    unsigned vao;
    glGenVertexArrays(1,&vao);
    glBindVertexArray(vao);
    Pass night=create_pass(full_vert,night_frag);
    Pass panels=create_pass(panels_vert,panels_frag);
    Pass quanta=create_pass(quanta_vert,quanta_frag);
    Pass bloomPass=create_pass(full_vert,bloom_frag);
    Pass spreadPass=create_pass(full_vert,spread_frag);
    Pass finish=create_pass(full_vert,finish_frag);
    glEnable(GL_PROGRAM_POINT_SIZE);
    glBlendFunc(GL_ONE,GL_ONE);

    initialize_score();
    SDL_AudioSpec spec={.freq=RATE,.format=AUDIO_F32,.channels=2,.samples=1024,.callback=score};
    audio=SDL_OpenAudioDevice(0,0,&spec,0,0);
    if(!audio) goto close;
    uint64_t origin=SDL_GetPerformanceCounter(), frequency=SDL_GetPerformanceFrequency();
    SDL_PauseAudioDevice(audio,0);
    status=0;
    for(;;) {
        SDL_Event event;
        while(SDL_PollEvent(&event)) {
            if(event.type==SDL_QUIT || (event.type==SDL_KEYDOWN && event.key.sym==27))
                goto close;
        }
        float elapsed=(float)((double)(SDL_GetPerformanceCounter()-origin)/(double)frequency);
        if(elapsed>=60.14f) break;
#ifdef MORPH_PREVIEW
        if(argc>=3) elapsed=(float)atof(argv[1]);
#endif
        float timing[]={
            elapsed,
            render_pulse(elapsed,2,6.7f)*percussion(elapsed),
            render_pulse(elapsed,8,4.4f)*(.28f+.72f*swell(8,17,elapsed)),
            swell(31,41.5f,elapsed)*(1-swell(44,51,elapsed))
        };

        destination(scene);
        glClear(GL_DEPTH_BUFFER_BIT);
        draw(night,scene,timing,GL_TRIANGLES,3);
        glEnable(GL_DEPTH_TEST);
        draw(panels,scene,timing,GL_TRIANGLES,132*8*3*6);
        glEnable(GL_BLEND);
        glDepthMask(0);
        draw(quanta,scene,timing,GL_POINTS,16384);
        glDepthMask(1);
        glDisable(GL_BLEND);
        glDisable(GL_DEPTH_TEST);

        destination(halo);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D,scene.texture);
        draw(bloomPass,halo,timing,GL_TRIANGLES,3);
        destination(spread);
        glBindTexture(GL_TEXTURE_2D,halo.texture);
        draw(spreadPass,spread,timing,GL_TRIANGLES,3);
        destination(display);
        glBindTexture(GL_TEXTURE_2D,scene.texture);
        glActiveTexture(GL_TEXTURE0+1);
        glBindTexture(GL_TEXTURE_2D,spread.texture);
        draw(finish,display,timing,GL_TRIANGLES,3);
#ifdef MORPH_PREVIEW
        if(argc>=3) {
            save_frame(argv[2],width,height);
            goto close;
        }
#endif
        SDL_GL_SwapWindow(window);
        if(sync) {
            double delta=(double)(SDL_GetPerformanceCounter()-origin)/(double)frequency-elapsed;
            if(delta<.0155) SDL_Delay((uint32_t)(16.5-delta*1000));
        }
    }
close:
    if(status) fprintf(stderr,"HELIOGRAM: %s\n",SDL_GetError());
    if(audio) SDL_CloseAudioDevice(audio);
    if(context) SDL_GL_DeleteContext(context);
    if(window) SDL_DestroyWindow(window);
    SDL_Quit();
    return status;
}
