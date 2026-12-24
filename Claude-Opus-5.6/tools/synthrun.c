// synthrun - dev-only: run a synth compute shader headless and write a float WAV
//   synthrun shader.glsl out.wav seconds passes [halves]   (SSBO 0: vec2 s[]; uniform int location 0 = pass)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
typedef unsigned int u32; typedef unsigned short u16; typedef void*P;
extern int SDL_Init(u32); extern P SDL_CreateWindow(const char*,int,int,int,int,u32); extern P SDL_GL_CreateContext(P); extern u32 glCreateShaderProgramv(u32,int,const char**); extern void glUseProgram(u32); extern void glUniform1i(int,int);
extern void glGetProgramInfoLog(u32,int,int*,char*); extern void glGetProgramiv(u32,u32,int*); extern void glDispatchCompute(u32,u32,u32); extern void glMemoryBarrier(u32); extern void glCreateBuffers(int,u32*); extern void glNamedBufferStorage(u32,long,const void*,u32); extern void glBindBufferBase(u32,u32,u32); extern void glGetNamedBufferSubData(u32,long,long,void*); extern void glFinish(void);
static double now(){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
int main(int c,char**v){ static char b[1<<20]; FILE*f=fopen(v[1],"rb"); b[fread(b,1,sizeof b-1,f)]=0; fclose(f); const char*s=b; double sec=atof(v[3]); int np=atoi(v[4]); long N=(long)(sec*48000), M=(N+8191)/8192*8192; int half=c>5?atoi(v[5]):1;
 SDL_Init(0x30); P w=SDL_CreateWindow("",0,0,64,64,2); SDL_GL_CreateContext(w); double t0=now(); u32 p=glCreateShaderProgramv(0x91B9,1,&s); int ok; glGetProgramiv(p,0x8B82,&ok); static char l[65536]; glGetProgramInfoLog(p,65536,0,l); if(!ok){fprintf(stderr,"%s\n",l);return 1;} double t1=now();
 u32 o; glCreateBuffers(1,&o); glNamedBufferStorage(o,M*8L*half,0,0x100); glBindBufferBase(0x90D2,0,o); glUseProgram(p); int lx[3]; glGetProgramiv(p,0x8267,lx); for(int i=0;i<np;i++){ glUniform1i(0,i); glDispatchCompute(M/lx[0],1,1); glMemoryBarrier(~0u); glFinish(); fprintf(stderr,"pass %d at %.0f ms\n",i,(now()-t1)*1e3);} 
 float*d=malloc(M*8L); glGetNamedBufferSubData(o,(c>6?atoi(v[6]):0)*M*8L,M*8L,d); fprintf(stderr,"compile %.0f ms, synth %.0f ms\n",(t1-t0)*1e3,(now()-t1)*1e3);
 f=fopen(v[2],"wb"); u32 n=N*8,h[11]; memcpy(h,"RIFF",4);h[1]=36+n;memcpy(h+2,"WAVEfmt ",8);h[4]=16;((u16*)h)[10]=3;((u16*)h)[11]=2;h[6]=48000;h[7]=384000;((u16*)h)[16]=8;((u16*)h)[17]=32;memcpy(h+9,"data",4);h[10]=n; fwrite(h,1,44,f);fwrite(d,1,n,f);fclose(f); return 0; }
