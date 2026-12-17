/* CALIPER. No production content is read after startup. */
#include "shaders.h"
typedef unsigned int uint;
extern int SDL_Init(uint), SDL_ShowCursor(int), SDL_PollEvent(void *);
extern uint SDL_GetTicks(void);
extern void *SDL_CreateWindow(const char *,int,int,int,int,uint);
extern void *SDL_GL_CreateContext(void *);
extern void SDL_GL_GetDrawableSize(void *,int *,int *), SDL_GL_SwapWindow(void *);
extern int SDL_GL_SetSwapInterval(int), SDL_GetDesktopDisplayMode(int,void *);
extern void SDL_PauseAudio(int),SDL_Quit(void);
extern void glDrawArrays(uint,int,int),glClear(uint),glEnable(uint);
extern uint glCreateShader(uint),glCreateProgram(void);
extern void glShaderSource(uint,int,const char **,const int *),glCompileShader(uint);
extern void glAttachShader(uint,uint),glLinkProgram(uint),glUseProgram(uint),glUniform1f(int,float);
extern int glGetUniformLocation(uint,const char *);
extern float sinf(float),expf(float);
extern int setenv(const char *,const char *,int);

static uint sample,seed=187;
static float delay[32768];
static void synth(void *unused, unsigned char *stream,int len) {
    short *out=(short *)stream;
    while(len>0) {
        uint n=sample++,tick=n/12000,beat=tick/2;
        float time=n/48000.f;
        float e=(n%12000)/48000.f,b=(n%24000)/48000.f;
        const unsigned short tones[]={220,330,494,262,392,330,523,294};
        const float ratio[]={1,1.4983,1.1892,1.3348};
        float shift=beat<104?ratio[(beat/8)%4]:1;
        float base=110*shift;
        float hz=shift*tones[(tick+tick/16)%8];
        float a=6.283185f*hz*e;
        float key=sinf(a+2.2f*sinf(2.01f*a)*expf(-e*18))*expf(-e*12);
        float signal=.20f*key*(tick%4==0 || (beat>11 && tick%3!=1) || beat>67);
        // Two struck partials fade into a soft four-bar ostinato.
        signal+=.12f*sinf(6.283185f*base*.5f*b)*expf(-7*b)*(beat>19);
        signal+=.26f*sinf(313*b-2.4f*expf(-41*b))*expf(-13*b)*(beat>35 && beat%4!=3);
        seed=1664525*seed+1013904223;
        float noise=(int)seed/2147483648.f;
        signal+=noise*expf(-e*67)*(.035f+.09f*(tick%4==2))*(beat>26);
        if(beat>=112)signal=0;
        if(beat>=64){
            float c=(n%192000)/48000.f;
            float phase=6.283185f*base*c;
            signal+=.088f*(sinf(phase)+sinf(1.5f*phase)+sinf(2.379f*phase))*(1-expf(-2*c));
        }
        uint i=n&32767;
        float echo=delay[(n-18000)&32767], wide=delay[(n-27000)&32767];
        delay[i]=signal+.36f*echo;
        float fade=time<2?time*.5f:time>55?(60-time)*.2f:1;
        if (fade<0) fade=0;
        *out++=(signal+.4f*echo)*fade*28000;
        *out++=(signal+.4f*wide)*fade*28000;
        len-=4;
    }
}
struct Audio {
    int freq; unsigned short format; unsigned char channels,silence;
    unsigned short samples,padding; uint size;
    void (*callback)(void *,unsigned char *,int); void *userdata;
};
extern int SDL_OpenAudio(struct Audio *,void *);
static struct Audio audio={48000,0x8010,2,0,512,0,0,synth,0};
static void attach(uint program,uint kind,const char *source){
    uint s=glCreateShader(kind);
    glShaderSource(s,1,&source,0);
    glCompileShader(s);
    glAttachShader(program,s);
}
int run(void){
    setenv("DBUS_SESSION_BUS_ADDRESS","disabled:",0);
    SDL_Init(0x30);
    int mode[8];
    if(SDL_GetDesktopDisplayMode(0,mode))return 1;
    void *window=SDL_CreateWindow("MORPH / CALIPER",0x2fff0000,0x2fff0000,mode[1],mode[2],0x1003);
    if(!window||!SDL_GL_CreateContext(window))return 1;
    SDL_ShowCursor(0);
    SDL_GL_SetSwapInterval(1);
    uint prog=glCreateProgram();
    attach(prog,0x8b31,vert);
    attach(prog,0x8b30,frag);
    glLinkProgram(prog);
    glUseProgram(prog);
    int w,h;
    SDL_GL_GetDrawableSize(window,&w,&h);
    glUniform1f(glGetUniformLocation(prog,"A"),(float)w/h);
    int clock=glGetUniformLocation(prog,"T");
    glEnable(0x0b71);
    if(SDL_OpenAudio(&audio,0))return 2;
    uint start=SDL_GetTicks();
    SDL_PauseAudio(0);
    for(;;){
        uint event[16];
        while(SDL_PollEvent(event))
            if(event[0]==0x100 || (event[0]==0x300 && event[5]==27))goto end;
        float t=(SDL_GetTicks()-start)*.001f;
        if(t>=60)break;
        glUniform1f(clock,t);
        glClear(0x100);
        glDrawArrays(4,0,6+24*256*6);
        SDL_GL_SwapWindow(window);
    }
end:
    SDL_Quit();
    return 0;
}
__asm__(".global _start\n_start: andq $-16,%rsp\ncall run\nmov %eax,%edi\nmov $60,%eax\nsyscall");
