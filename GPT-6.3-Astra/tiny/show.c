/* Corona. ABI declarations avoid a build-time dependency on header packages. */
typedef unsigned U;
typedef void *P;
typedef unsigned char B;
typedef struct {U flags; P format; int w,h,pitch; P pixels;} Surface;
extern int SDL_Init(int), SDL_ShowCursor(int), SDL_SetHint(char *,char *);
extern P SDL_CreateWindow(char *,int,int,int,int,U);
extern Surface *SDL_GetWindowSurface(P);
extern void SDL_Quit(void), SDL_Delay(U);
extern int SDL_UpdateWindowSurface(P);
extern int SDL_PollEvent(P);
extern U SDL_GetTicks(void);
extern U (*eglGetProcAddress(char*))(int,P,P);
extern P eglGetPlatformDisplay(U,P,P),eglCreateContext(P,P,P,P),eglCreatePbufferSurface(P,P,P);
extern const char *eglQueryString(P,U);
extern int eglInitialize(P,P,P),eglBindAPI(U),eglMakeCurrent(P,P,P,P),eglChooseConfig(P,P,P,int,P);
extern void glUniform1f(U,float),glUseProgram(U),glRects(int,int,int,int),glReadPixels(int,int,int,int,U,U,P);
extern U glCreateShaderProgramv(U,U,P);
extern int setenv(char*,char*,int);
extern _Noreturn void exit(int);

#include "score.c"
extern P pa_simple_new(P,P,U,P,P,P,P,P,P);
extern int pa_simple_write(P,P,unsigned long,P);
extern unsigned long pa_simple_get_latency(P,P);
extern int pthread_create(P,P,P (*)(P),P);
static U spec[]={5,32768,2};
static U buffering[]={-1,196608,65536,8192,-1};
static float block[4096];
extern __attribute__((visibility("hidden"))) P audioThread(P);
P sound(P unused){
    P a=pa_simple_new(0,"MORPH",1,0,"MORPH",spec,0,buffering,0);
    for(int i=1;i<=1024;i++){
        play(block,sizeof block);
        pa_simple_write(a,block,sizeof block,0);
        progress=i*125/2-pa_simple_get_latency(a,0)/1000;
    }
    return 0;
}
P devices[8],config;
int count;
U event[16];
#define W 1920
#define H 1080
#define STR_(n) #n
#define STR(n) STR_(n)
#define SIZES STR(W) "," STR(H)
char *shader=
#include "shader.h"
;
int size[]={0x3057,W,0x3056,H,0x3038};
int cfg[]={0x3033,1,0x3040,8,0x3024,8,0x3023,8,0x3022,8,0x3038};

void show(void){
    setenv("DBUS_SESSION_BUS_ADDRESS","disabled:",0);
    setenv("__GL_SHADER_DISK_CACHE","0",1);
    SDL_Init(32);
    SDL_ShowCursor(0);
    SDL_SetHint("SDL_FRAMEBUFFER_ACCELERATION","0");
    P window=SDL_CreateWindow("MORPH",0x2fff0000,0x2fff0000,W,H,16);
    P pixels=SDL_GetWindowSurface(window)->pixels;

    // A window-system GL context may only provide software rendering.
    // Bind the NVIDIA device directly and use a BGRA pbuffer for presentation.
    eglGetProcAddress("eglQueryDevicesEXT")(8,devices,&count);
    P d=0;
    for(int i=0;i<count;i++){
        P attempt=eglGetPlatformDisplay(0x313f,devices[i],0);
        if(eglInitialize(attempt,0,0)){
            d=attempt;
            if(*eglQueryString(d,0x3053)=='N')break;
        }
    }
    eglBindAPI(0x30a2);
    eglChooseConfig(d,cfg,&config,1,&count);
    P s=eglCreatePbufferSurface(d,config,size);
    eglMakeCurrent(d,s,s,eglCreateContext(d,config,0,0));
    U prg=glCreateShaderProgramv(0x8b30,1,&shader);
    glUseProgram(prg);

    long thread;
    pthread_create(&thread,0,audioThread,0);
    U origin=SDL_GetTicks(),previous=origin;
    int m=0;
    for(;;){
        while(SDL_PollEvent(event)){
            if(*event==0x100||(*event==0x300&&event[4]==41)) goto done;
        }
        U now=SDL_GetTicks();
        int dt=now-previous;
        previous=now;
        m+=dt;
        // Interpolate the audio clock continuously across buffer boundaries.
        // Steer gently toward the reported playback position. Clamp the lower correction
        // so an underrun can never reverse the animation. In case of a
        // prolonged stall, bound the total performance to 67 seconds.
        int heard=progress;
        if(heard>0&&heard<63000){
            int correction=(heard+31-m)/16;
            if(correction < -dt/2)correction=-dt/2;
            if(correction > dt/4)correction=dt/4;
            m+=correction;
        }
        int limit=(int)(now-origin)-3000;
        if(m<limit)m=limit;
        if(m>=64000)break;
        float t=(int)m*.002f;
        glUniform1f(0,t);
        glRects(-1,-1,1,1);
        glReadPixels(0,0,W,H,0x80e1,0x1401,pixels);
        SDL_UpdateWindowSurface(window);
        while(SDL_GetTicks()-now<15)SDL_Delay(1);
    }
done:
    SDL_Quit();
    exit(0);
}
