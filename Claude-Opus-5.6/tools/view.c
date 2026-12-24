// view - dev-only fragment shader viewer: view shader.glsl  (uniform int m = milliseconds; sampler2D 0 = previous frame)
#include <stdio.h>
#include <stdlib.h>
typedef unsigned int u32; typedef void*P;
extern int SDL_Init(u32); extern P SDL_CreateWindow(const char*,int,int,int,int,u32); extern P SDL_GL_CreateContext(P); extern u32 SDL_GetTicks(void); extern void SDL_GL_SwapWindow(P);
extern u32 glCreateShaderProgramv(u32,int,const char**); extern void glUseProgram(u32); extern void glUniform1i(int,int); extern void glRects(short,short,short,short);
extern void glGetProgramInfoLog(u32,int,int*,char*); extern void glCopyTexImage2D(u32,int,u32,int,int,int,int,int); extern void glTexParameteri(u32,u32,int); extern void glGetProgramiv(u32,u32,int*);
int main(int c,char**v){ FILE*f=fopen(v[1],"rb"); static char b[1<<20]; b[fread(b,1,sizeof b-1,f)]=0; const char*s=b;
 SDL_Init(0x30); P w=SDL_CreateWindow("",0,0,1920,1080,3); SDL_GL_CreateContext(w); u32 p=glCreateShaderProgramv(0x8B30,1,&s); static char l[65536]; glGetProgramInfoLog(p,65536,0,l); if(*l)fprintf(stderr,"%s\n",l); int ok; glGetProgramiv(p,0x8B82,&ok); if(!ok)return 1;
 glUseProgram(p); glTexParameteri(0xDE1,0x2801,0x2601);
 for(;;){ glUniform1i(0,SDL_GetTicks()); glRects(-1,-1,1,1); glCopyTexImage2D(0xDE1,0,0x8058,0,0,1920,1080,0); SDL_GL_SwapWindow(w);} }
