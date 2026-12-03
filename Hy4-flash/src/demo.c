/* MorphDemo - procedural audiovisual intro
 * Shared engine: SDL2 (window/audio/events) + OpenGL 4.1 core, one fullscreen shader.
 * Build with -DVARIANT=0|1|2 to select the three distinct productions.
 */
#include <math.h>
#include <string.h>

typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32;
typedef struct SDL_Window SDL_Window; typedef struct SDL_GLContextState *SDL_GL;

extern int SDL_Init(u32); extern void SDL_Quit(void);
extern SDL_Window *SDL_CreateWindow(const char*,int,int,int,int,u32);
extern SDL_GL SDL_GL_CreateContext(SDL_Window*);
extern int SDL_GL_SetAttribute(int,int); extern int SDL_GL_SwapWindow(SDL_Window*);
extern int SDL_PollEvent(void*); extern u32 SDL_GetTicks(void); extern void SDL_Delay(u32);
extern void SDL_GL_GetDrawableSize(SDL_Window*,int*,int*);
extern const u8 *SDL_GetKeyboardState(int*);
extern int SDL_OpenAudioDevice(const char*,int,void*,void*,int);
extern void SDL_PauseAudioDevice(u32,int);

#define SDL_INIT_VIDEO 0x20u
#define SDL_INIT_AUDIO 0x10u
#define SDL_WINDOW_OPENGL 0x2u
#define SDL_WINDOW_SHOWN 0x4u
#define SDL_WINDOW_FULLSCREEN_DESKTOP 0x1001u
#define SDL_GL_CONTEXT_MAJOR_VERSION 8
#define SDL_GL_CONTEXT_MINOR_VERSION 9
#define SDL_GL_CONTEXT_PROFILE_MASK 13
#define SDL_GL_CONTEXT_PROFILE_CORE 1
#define SDL_QUIT 0x100u
typedef struct { int freq; u16 format; u8 channels, silence; u16 samples, padding; u32 size;
                 void (*cb)(void*,u8*,int); void *ud; } AudioSpec;

typedef unsigned int GLuint; typedef int GLint;
extern GLuint glCreateShader(int);
extern void glShaderSource(GLuint,int,const char*const*,const int*);
extern void glCompileShader(GLuint);
extern void glLinkProgram(GLuint);
extern GLuint glCreateProgram(void);
extern void glAttachShader(GLuint,GLuint);
extern void glUseProgram(GLuint);
extern GLint glGetUniformLocation(GLuint,const char*);
extern void glUniform1f(GLint,float);
extern void glUniform2f(GLint,float,float);
extern void glGenVertexArrays(int,GLuint*);
extern void glBindVertexArray(GLuint);
extern void glDrawArrays(int,int,int);
extern void glViewport(int,int,int,int);

/* ---------- audio ---------- */
static unsigned int rseed=0x9e3779b9u;
static float rnd(void){ rseed=rseed*1664525u+1013904223u; return (float)(rseed>>8)/8388608.f-1.f; }
static double asmp;
static const int bass[16]={0,-1,-1,3,0,-1,5,-1,0,-1,-1,7,5,-1,3,-1};
static const int arp[16]={12,15,19,22,19,15,12,15,17,20,24,20,17,15,12,10};

static void audio(void *u,u8 *buf,int len){
  short *s=(short*)buf; int n=len>>1;
  for(int i=0;i<n;i++,asmp++){
    double st=asmp/44100.0;
    double sp=st/(0.125)-floor(st/(0.125));
    int step=((int)(st/0.125))&15;
    float g1=(float)fmin(1.,fmax(0.,(st-14.)/6.));
    float g2=(float)fmin(1.,fmax(0.,(st-38.)/6.));
    float v=0;
    float noise=rnd();
    v += noise*0.28f*(1.f-g1)*(0.4f+0.6f*(float)sin(st*2.1));
    if(g1>0.f){
      if(step==0||step==8){
        float f=(float)(50.+110.*exp(-sp*18.));
        v += g1*0.45f*(float)sin(6.2831853*f*st)*expf((float)(-sp*11.));
      }
      if(step==4||step==12) v += g1*0.3f*noise*expf((float)(-sp*22.));
      v += g1*0.07f*noise*expf((float)(-sp*(step&1?70.:34.)));
      int b=bass[step];
      if(b>=0){
        double f=55.*pow(2.,b/12.);
        float sw=2.f*(float)(f*st-floor(f*st))-1.f;
        v += g1*0.2f*sw*expf((float)(-sp*5.));
      }
    }
    if(g2>0.f){
      double f=55.*pow(2.,arp[step]/12.);
      v += g2*0.13f*(float)sin(6.2831853*f*st)*expf((float)(-sp*7.));
      v += g2*0.06f*(float)(sin(6.2831853*110.*st)+sin(6.2831853*164.81*st));
      v += g2*0.05f*(float)sin(6.2831853*220.*st)*(0.5f+0.5f*rnd());
    }
    if(v>1.f)v=1.f; if(v<-1.f)v=-1.f;
    s[i]=(short)(v*11500.f);
  }
}

/* ---------- shaders ---------- */
static const char *VS=
"#version 410 core\n"
"void main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);gl_Position=vec4(p*2.-1.,0.,1.);}";

#define FONT "int FR(int c,int y){int d[35]=int[35](17,27,21,21,17,17,17,14,17,17,17,17,17,14,30,17,17,30,20,18,17,30,17,17,30,16,16,16,17,17,17,31,17,17,17);return d[c*7+y];}" \
"float FG(int c,vec2 p){ivec2 q=ivec2(floor(p*vec2(5.,7.)));if(q.x<0||q.x>4||q.y<0||q.y>6)return 0.;return float((FR(c,6-q.y)>>(4-q.x))&1);}"

static const char *FS=
"#version 410 core\n"
"out vec4 O;uniform vec2 R;uniform float T,A,V;\n"
"float h(vec2 p){return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453);}\n"
"float n(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(h(i),h(i+vec2(1,0)),f.x),mix(h(i+vec2(0,1)),h(i+vec2(1,1)),f.x),f.y);}\n"
"float f(vec2 p){float s=0.,a=.5;for(int i=0;i<5;i++){s+=a*n(p);p=p*2.03+vec2(3.1,1.7);a*=.5;}return s;}\n"
"mat2 ro(float a){float c=cos(a),s=sin(a);return mat2(c,-s,s,c);}\n"
FONT
"void main(){\n"
"vec2 uv=(gl_FragCoord.xy-.5*R)/R.y;float t=T;\n"
"float w1=1.-smoothstep(13.,21.,t),w3=smoothstep(37.,45.,t),w2=1.-w1-w3;\n"
"vec3 c=vec3(0.);\n"
"{\n"
"float z=f(uv*5.+vec2(t*.35,-t*.22));\n"
"float st=h(floor(gl_FragCoord.xy*.6)+floor(t*22.));\n"
"float sp=step(.988,st)*(.5+.5*sin(t*13.));\n"
"c+=w1*(vec3(.05,.11,.2)*z*2.4+vec3(.35,.75,1.)*sp*2.+vec3(.16,.4,.7)*pow(z,3.)*3.);\n"
"}\n"
"if(w2>0.){\n"
"vec2 q=uv*ro(t*.13+V*.4);float r=length(q),a=atan(q.y,q.x);\n"
"float k=abs(sin(a*(9.+V*3.)+t*1.4))*abs(sin(r*(20.+V*4.)-t*2.2));\n"
"float cells=smoothstep(.55,.93,k);float glow=.018/(r+.07);\n"
"float fz=f(q*8.+t*.2);\n"
"c+=w2*(vec3(.15,.6,.9)*cells*2.2+vec3(.95,.35,.8)*glow*.6+vec3(.25,.95,.75)*pow(fz,4.)*2.4);\n"
"}\n"
"if(w3>0.){\n"
"vec2 q=uv;float r=length(q),a=atan(q.y,q.x);\n"
"float petals=sin(a*(10.+V*4.)+sin(r*14.-t*1.7)*2.+t*.6);\n"
"float ring=sin(r*30.-t*3.+petals*2.);\n"
"float m=pow(max(0.,petals),4.)*exp(-r*2.)+max(0.,ring)*.16*exp(-r);\n"
"float rays=pow(max(0.,sin(a*(40.+V*10.))),16.)*exp(-r*1.6);\n"
"c+=w3*(vec3(1.,.6,.25)*m*1.8+vec3(.25,.85,1.)*rays*.7+vec3(.65,.35,1.)*exp(-r*4.)*.7);\n"
"}\n"
"vec3 tint=V<.5?vec3(1.):(V<1.5?vec3(.75,1.15,1.25):vec3(1.25,.85,1.15));\n"
"c*=tint*(.82+.4*A);c*=exp(-dot(uv,uv)*.55);c=1.-exp(-c*1.35);\n"
"vec2 tp=(uv-vec2(-.255,-.068))/vec2(.102,.136);\n"
"float inb=step(0.,tp.x)*step(tp.x,5.)*step(0.,tp.y)*step(tp.y,1.);\n"
"float txt=inb*FG(int(tp.x),vec2(fract(tp.x),fract(tp.y)));\n"
"float tv=smoothstep(46.,49.,t)+.7*smoothstep(1.5,2.5,t)*(1.-smoothstep(3.5,4.5,t));\n"
"if(tv>0.){c=mix(c,c*.18,inb*tv*.85);c+=tv*txt*vec3(1.,.93,.78)*(1.+.4*A);}\n"
"O=vec4(c,1.);\n"
"}";

static GLuint shader(int type,const char *src){
  GLuint s=glCreateShader(type); glShaderSource(s,1,&src,0); glCompileShader(s); return s;
}

int main(void){
  SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO);
  SDL_Window *w=SDL_CreateWindow("MORPH",0,0,1920,1080,
        SDL_WINDOW_OPENGL|SDL_WINDOW_SHOWN|SDL_WINDOW_FULLSCREEN_DESKTOP);
  if(!w) return 1;
  SDL_GL glc=SDL_GL_CreateContext(w); if(!glc) return 2;
  GLuint p=glCreateProgram();
  glAttachShader(p,shader(0x8B31,VS)); glAttachShader(p,shader(0x8B30,FS));
  glLinkProgram(p); glUseProgram(p);
  GLuint vao; glGenVertexArrays(1,&vao); glBindVertexArray(vao);
  GLint uR=glGetUniformLocation(p,"R"),uT=glGetUniformLocation(p,"T"),
        uA=glGetUniformLocation(p,"A"),uV=glGetUniformLocation(p,"V");
  glUniform1f(uV,(float)VARIANT);
  int iw=1920,ih=1080; SDL_GL_GetDrawableSize(w,&iw,&ih);
  glViewport(0,0,iw,ih);

  AudioSpec want={44100,0x8010,2,0,512,0,0,audio,0},got;
  u32 dev=SDL_OpenAudioDevice(0,0,&want,&got,0);
  if(dev) SDL_PauseAudioDevice(dev,0);

  u32 t0=SDL_GetTicks();
  for(;;){
    u32 e; while(SDL_PollEvent(&e)) if(e==SDL_QUIT) goto done;
    if(SDL_GetKeyboardState(0)[41]) goto done;
    double t=(SDL_GetTicks()-t0)/1000.0;
    if(t>60.0) break;
    double ph=t/0.125-floor(t/0.125);
    glUniform2f(uR,(float)iw,(float)ih);
    glUniform1f(uT,(float)t);
    glUniform1f(uA,(float)exp(-ph*8.));
    glDrawArrays(0x4,0,3);
    SDL_GL_SwapWindow(w);
  }
done:
  if(dev) SDL_PauseAudioDevice(dev,1);
  SDL_Quit();
  return 0;
}
