#include "api.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define W 1920
#define H 1080
#define TEX 0xDE1
#define FB 0x8D40
#define F16 0x881A
#define U8 0x8058
#define TIMEBASE (128.f/60000)
#define SAMPLES (60*48000)
static void setup(void);
static void frame(float beat);
static U fbo, textures[16], screen[W*H];
static int widths[16],heights[16];

static U linkShaders(const char *vert,const char *frag) {
    U program=glCreateProgram();
    for(int k=0;k<2;k++){
        U shader=glCreateShader(0x8B30+k);
        glShaderSource(shader,1,k?&vert:&frag,0);
        glCompileShader(shader);
#ifdef PREVIEW
        char msg[65536]={};
        glGetShaderInfoLog(shader,sizeof msg,0,msg);
        if(*msg)fprintf(stderr,"%s\n%s\n",k?vert:frag,msg);
#endif
        glAttachShader(program,shader);
    }
    glLinkProgram(program);
#ifdef PREVIEW
    char msg[65536]={};
    glGetProgramInfoLog(program,sizeof msg,0,msg);
    if(*msg)fprintf(stderr,"%s\n",msg);
#endif
    return program;
}
static U pass(const char *source){
    return linkShaders("#version 450\nvoid main(){gl_Position=vec4((gl_VertexID<<1&2)*2-1,(gl_VertexID&2)*2-1,0,1);}",source);
}
static void texture(int n,int width,int height,int format,int mips){
    glActiveTexture(0x84C0+n);
    glBindTexture(TEX,textures[n]);
    widths[n]=width;heights[n]=height;
    glTexImage2D(TEX,0,format,width,height,0,0x1908,0x1401,0);
    glTexParameteri(TEX,0x2801,mips?0x2703:0x2601);
    glTexParameteri(TEX,0x2802,0x812F);
    glTexParameteri(TEX,0x2803,0x812F);
}
static void target(int n){
    glViewport(0,0,widths[n],heights[n]);
    glFramebufferTexture2D(FB,0x8CE0,TEX,textures[n],0);
}
static void mip(int n){
    glActiveTexture(0x84C0+n);
    glGenerateMipmap(TEX);
}
static void render(int n, U program, float beat){
    target(n);
    glUseProgram(program);
    glUniform1f(0,beat);
    glDrawArrays(4,0,3);
}
static void gpu(void){
    void *devices[16], *display=0;
    int count=0;
    ((int(*)(int,void**,int*))eglGetProcAddress("eglQueryDevicesEXT"))(16,devices,&count);
    while(count--){
        void *d=eglGetPlatformDisplay(0x313F,devices[count],0);
        if(eglInitialize(d,0,0)){
            display=d;
            if(*eglQueryString(d,0x3053)=='N')break;
        }
    }
    eglBindAPI(0x30A2);
    eglMakeCurrent(display,0,0,eglCreateContext(display,0,0,0));
#ifdef PREVIEW
    fprintf(stderr,"%s\n",glGetString(0x1f01));
#endif
    glGenFramebuffers(1,&fbo);
    glBindFramebuffer(FB,fbo);
    glGenTextures(16,textures);
    texture(0,W,H,U8,0);
    setup();
}

#ifdef PREVIEW
void show(void){
    gpu();
    char *spec=getenv("BEATS");
    if(!spec)spec="0,32,64,96,120";
    for(;;){
        float t=strtof(spec,&spec);
        U start=SDL_GetTicks();
        frame(t);
        glReadPixels(0,0,W,H,0x80e1,0x1401,screen);
        fprintf(stderr,"%g beat %u ms GL %x\n",t,SDL_GetTicks()-start,glGetError());
        fwrite(screen,1,sizeof screen,stdout);
        if(*spec!=',')break;
        spec++;
    }
}
#else
extern void compose(float*);
#include <pthread.h>
#include <stdatomic.h>
static float music[SAMPLES*2];
// Stream with enough headroom for scheduling stalls on a loaded host.
// The cursor is in milliseconds at the output, accounting for both
// sound server buffering and sink latency.
extern void *pa_simple_new(const char*,const char*,int,const char*,const char*,const void*,void*,const void*,int*);
extern int pa_simple_write(void*,const void*,size_t,int*), pa_simple_drain(void*,int*),pa_simple_flush(void*,int*);
extern void pa_simple_free(void*);
extern unsigned long pa_simple_get_latency(void*,int*);
static atomic_int cursor,stop;
static void *play(void *unused){
    U format[]={5,48000,2};
    U attrs[]={-1,288000,96000,7680,-1};
    void *s=pa_simple_new(0,"MORPH",1,0,"MORPH",format,0,attrs,0);
    if(!s)return 0;
    for(int i=0;i<60000&&!stop;i+=20){
        if(pa_simple_write(s,music+96*i,7680,0)<0)break;
        unsigned long latency=pa_simple_get_latency(s,0);
        if(latency<3000000)cursor=(i+20)-(int)(latency/1000);
    }
    if(stop)pa_simple_flush(s,0);
    else pa_simple_drain(s,0);
    pa_simple_free(s);
    return 0;
}
static void *score(void *unused){
    compose(music);
    return 0;
}
void show(void){
    setenv("DBUS_SESSION_BUS_ADDRESS","disabled:",0);
    setenv("__GL_SHADER_DISK_CACHE","0",1);
    SDL_SetHint("SDL_FRAMEBUFFER_ACCELERATION","0");
    SDL_Init(0x20);
    pthread_t composer;
    int async=pthread_create(&composer,0,score,0);
    gpu();
    // Pay the shader driver's lazy compilation costs before the first note.
    frame(0);
    glFinish();
    if(async)compose(music);
    else pthread_join(composer,0);
    void *window=SDL_CreateWindow("MORPH",0x2FFF0000,0x2FFF0000,W,H,0x1001);
    SDL_ShowCursor(0);
    Surface *surface=SDL_GetWindowSurface(window);
    Surface *buffer=SDL_CreateRGBSurfaceFrom(screen,W,H,32,W*4,0xff0000,0xff00,0xff,0);
    glReadPixels(0,0,W,H,0x80e1,0x1401,screen);
    SDL_UpperBlitScaled(buffer,0,surface,0);
    SDL_UpdateWindowSurface(window);
    pthread_t audio;
    int thread=pthread_create(&audio,0,play,0);
    U start=SDL_GetTicks(),event[16],origin=start;
    int running=0;
    for(;;){
        while(SDL_PollEvent(event)){
            if(event[0]==256||(event[0]==768&&event[5]==27))goto out;
        }
        U tick=SDL_GetTicks(),now=tick-start;
        // A sleeping audio server can delay the first buffers. After
        // startup interpolate the device clock between its reports.
        int heard=cursor;
        if(!running){
            if(heard<=0 && now<2400){SDL_Delay(1);continue;}
            now=heard>0?heard:0;
            start=tick-now;
            running=1;
        }
        if(heard>0 && heard<59000 && now>10){
            int correction=(heard+12-(int)now)/16;
            if(correction>3)correction=3;
            if(correction< -4)correction=-4;
            start-=correction;
            now+=correction;
        }
        if(now>=60000||tick-origin>65000)break;
        frame(now*TIMEBASE);
        glReadPixels(0,0,W,H,0x80e1,0x1401,screen);
        SDL_UpperBlitScaled(buffer,0,surface,0);
        SDL_UpdateWindowSurface(window);
        while(SDL_GetTicks()-tick<14)SDL_Delay(1);
    }
out:
    stop=1;
    if(!thread)pthread_join(audio,0);
    SDL_DestroyWindow(window);
    SDL_Quit();
}
#endif
