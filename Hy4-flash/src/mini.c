/* MorphDemo 4K - compact standalone production: "Noise -> Lattice -> Bloom" */
extern float sinf(float);extern float expf(float);extern double floor(double);
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32;
typedef struct W W; typedef struct C *C;
extern int SDL_Init(u32); extern void SDL_Quit(void);
extern W *SDL_CreateWindow(const char*,int,int,int,int,u32);
extern C SDL_GL_CreateContext(W*); extern int SDL_GL_SwapWindow(W*);
extern int SDL_PollEvent(void*); extern u32 SDL_GetTicks(void);
extern const u8 *SDL_GetKeyboardState(int*);
extern int SDL_OpenAudioDevice(const char*,int,void*,void*,int);
extern void SDL_PauseAudioDevice(u32,int);
extern void SDL_GL_GetDrawableSize(W*,int*,int*);
#define VI 32
#define VO 2
#define WO 0x1001
typedef struct { int f;u16 t;u8 c,s;u16 n,p;u32 z;void(*cb)(void*,u8*,int);void*u;} A;
typedef unsigned int G; typedef int I;
extern G glCreateShader(int); extern void glShaderSource(G,int,const char*const*,const int*);
extern void glCompileShader(G); extern G glCreateProgram(void);
extern void glAttachShader(G,G); extern void glLinkProgram(G); extern void glUseProgram(G);
extern I glGetUniformLocation(G,const char*); extern void glUniform1f(I,float);
extern void glUniform2f(I,float,float); extern void glGenVertexArrays(int,G*);
extern void glBindVertexArray(G); extern void glDrawArrays(int,int,int);
extern void glViewport(int,int,int,int);

static u32 sd=12345;
static float R(void){sd=sd*1664525u+1013904223u;return (float)(sd>>8)/8388608.f-1.f;}
static double ap;
static void au(void*x,u8*b,int n){
  short*s=(short*)b;
  for(int i=0;i<n;i+=2,ap++){
    float t=(float)ap/44100.f, p=(float)(ap/5512.5-floor(ap/5512.5)), v=0.f;
    int q=((int)(ap/5512.5))&15;
    float g=(t<18.f?0.f:t>44.f?1.f:(t-18.f)/26.f);
    v+=R()*.24f*(1.f-g)*(.5f+.5f*sinf(t*2.f));
    if(q==0||q==8){float f=60.f+100.f*expf(-p*18.f);v+=g*.4f*sinf(6.283f*f*t)*expf(-p*10.f);}
    if(q==4||q==12)v+=g*.25f*R()*expf(-p*20.f);
    float f=110.f*(1.f+(q&3)*.25f);
    v+=g*.16f*sinf(6.283f*f*t)*expf(-p*4.f)+g*.1f*sinf(6.283f*220.f*t);
    if(v>1.f)v=1.f;if(v<-1.f)v=-1.f;
    s[i/2]=(short)(v*11000.f);
  }
}

#define FONT "int D(int c,int y){int d[35]=int[35](17,27,21,21,17,17,17,14,17,17,17,17,17,14,30,17,17,30,20,18,17,30,17,17,30,16,16,16,17,17,17,31,17,17,17);return d[c*7+y];}" \
"float G(int c,vec2 p){ivec2 q=ivec2(floor(p*vec2(5.,7.)));return q.x<0||q.x>4||q.y<0||q.y>6?0.:float((D(c,6-q.y)>>(4-q.x))&1);}"
static const char *VS="#version 410 core\nvoid main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);gl_Position=vec4(p*2.-1.,0.,1.);}";
static const char *FS=
"#version 410 core\nout vec4 O;uniform vec2 R;uniform float T,A;\n"
"float h(vec2 p){return fract(sin(dot(p,vec2(12.99,78.23)))*43758.5);}\n"
"float n(vec2 p){vec2 i=floor(p),f=fract(p);f*=f*(3.-2.*f);return mix(mix(h(i),h(i+vec2(1,0)),f.x),mix(h(i+vec2(0,1)),h(i+vec2(1,1)),f.x),f.y);}\n"
"float f(vec2 p){return n(p)+n(p*2.)*.5+n(p*4.)*.25;}\n"
FONT
"void main(){vec2 u=(gl_FragCoord.xy-.5*R)/R.y;float t=T;\n"
"float a=1.-smoothstep(13.,21.,t),c=smoothstep(37.,45.,t),b=1.-a-c;vec3 o=vec3(0.);\n"
"float z=f(u*5.+vec2(t*.35,-t*.2));\n"
"o+=a*(vec3(.05,.12,.22)*z*2.5+vec3(.2,.6,1.)*pow(z,4.)*4.);\n"
"if(b>0.){vec2 q=u;float r=length(q),d=atan(q.y,q.x);\n"
"float k=abs(sin(d*10.+t)) *abs(sin(r*22.-t*2.));\n"
"o+=b*(vec3(.1,.7,1.)*smoothstep(.6,.95,k)*2.+vec3(1.,.3,.7)*.02/(r+.08));}\n"
"if(c>0.){vec2 q=u;float r=length(q),d=atan(q.y,q.x);\n"
"float p=sin(d*12.+sin(r*14.-t*1.6)*2.),g=sin(r*30.-t*3.+p*2.);\n"
"o+=c*(vec3(1.,.55,.2)*(pow(max(p,0.),4.)*exp(-r*2.)+max(g,0.)*.18*exp(-r)*1.5)\n"
"+vec3(.2,.8,1.)*pow(max(sin(d*48.),0.),16.)*exp(-r*1.5)*.8);}\n"
"o*=.85+.35*A;o=1.-exp(-o*1.4);\n"
"vec2 w=(u-vec2(-.255,-.068))/vec2(.102,.136);\n"
"float q=step(0.,w.x)*step(w.x,5.)*step(0.,w.y)*step(w.y,1.);\n"
"float v=smoothstep(46.,49.,t)+.7*smoothstep(1.5,2.5,t)*(1.-smoothstep(3.5,4.5,t));\n"
"if(v>0.){o=mix(o,o*.18,q*v*.85);o+=v*q*G(int(w.x),vec2(fract(w.x),fract(w.y)))*vec3(1.,.93,.8)*(1.+A);}\n"
"O=vec4(o,1.);}";

static G sh(int t,const char*s){G g=glCreateShader(t);glShaderSource(g,1,&s,0);glCompileShader(g);return g;}
int main(void){
  SDL_Init(VI|VO);
  W*w=SDL_CreateWindow("MORPH",0,0,1920,1080,VO|4|WO);if(!w)return 1;
  C x=SDL_GL_CreateContext(w);if(!x)return 2;
  G p=glCreateProgram();glAttachShader(p,sh(0x8B31,VS));glAttachShader(p,sh(0x8B30,FS));
  glLinkProgram(p);glUseProgram(p);G va;glGenVertexArrays(1,&va);glBindVertexArray(va);
  I r=glGetUniformLocation(p,"R"),tt=glGetUniformLocation(p,"T"),aa=glGetUniformLocation(p,"A");
  int iw=1920,ih=1080;SDL_GL_GetDrawableSize(w,&iw,&ih);glViewport(0,0,iw,ih);
  A want={44100,0x8010,2,0,512,0,0,au,0},got;u32 d=SDL_OpenAudioDevice(0,0,&want,&got,0);
  if(d)SDL_PauseAudioDevice(d,0);
  u32 t0=SDL_GetTicks();
  for(;;){u32 e;while(SDL_PollEvent(&e))if(e==0x100)goto z;
    if(SDL_GetKeyboardState(0)[41])goto z;
    float t=(SDL_GetTicks()-t0)/1000.f;if(t>60.f)break;
    glUniform2f(r,iw,ih);glUniform1f(tt,t);glUniform1f(aa,expf(-(t/0.125-(int)(t/0.125))*8.f));
    glDrawArrays(4,0,3);SDL_GL_SwapWindow(w);}
z: if(d)SDL_PauseAudioDevice(d,1);SDL_Quit();return 0;}
