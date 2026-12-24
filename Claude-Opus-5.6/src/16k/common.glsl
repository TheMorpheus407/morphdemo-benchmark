#version 460
layout(location=0) uniform float T; // seconds
layout(location=1) uniform vec2 RS; // target resolution
layout(location=3) uniform float SC; // internal resolution scale
layout(binding=0) uniform sampler2D PT; // pattern colour, edge distance
layout(binding=1) uniform sampler2D IT; // piece ids
layout(binding=2) uniform sampler2D LM; // light map atlas : 4 layers of transmittance + depth
layout(binding=3) uniform sampler2D HT; // hdr frame
layout(std430,binding=0) buffer BB{ivec4 bb[];}; // piece bounds
const float WR=3.6,PI=3.14159265; const vec3 WC=vec3(0,6.2,14);
float B=T/2.5; // bars
float r1(float x){ return fract(sin(x*12.9898)*43758.5453); }
float ss(float a,float b,float x){ return smoothstep(a,b,x); }
vec3 LD=normalize(vec3(mix(.32,.0,ss(4.,12.8,B))+.035*sin(B*.7)*ss(13.,14.,B),-mix(.62,.42,ss(2.,12.,B)),-1.)); // travel direction of the sunlight
float flash=exp(-max(B-18.,0.)*7.)*step(18.,B)+exp(-max(B-20.,0.)*5.)*step(20.,B);
vec3 SUN=mix(vec3(.10,.17,.34),vec3(1.,.93,.82),ss(3.,9.,B))*(1.+.35*ss(12.8,13.2,B))*(1.+3.*flash+.28*exp(-fract(B*2.)*5.)*step(13.,B)*step(B,18.))*ss(0.,1.2,B)*ss(24.,23.,B); // moonlight -> sun
void camera(out vec3 ro,out mat3 M,out float f){
  vec3 a,b,c,d; float t0,t1; f=1.5;
  if(B<1.9){ a=vec3(3.3,1.5,9.6); b=vec3(3.1,1.9,8.9); c=vec3(-1.6,5.0,10.6); d=vec3(-1.5,4.7,10.2); t0=0.; t1=1.9; f=1.45; }
  else if(B<4.){ a=vec3(2.2,2.2,2.); b=vec3(1.2,2.6,3.2); c=vec3(-.4,4.6,10.); d=vec3(-.2,4.9,11.); t0=0.; t1=4.; f=2.; }
  else if(B<8.){ a=vec3(-1.2,1.3,-8.); b=vec3(-.5,1.7,-4.5); c=vec3(.2,4.6,14.); d=vec3(0.,5.2,14.); t0=4.; t1=8.; f=1.35; }
  else if(B<10.){ a=vec3(.5,5.,2.); b=vec3(0.,6.,5.); c=d=WC; t0=8.; t1=10.; f=1.35; }
  else if(B<12.){ a=vec3(3.1,.8,-4.5); b=vec3(2.6,1.1,-2.); c=vec3(-1.4,3.,12.); d=vec3(-1.2,3.8,13.); t0=10.; t1=12.; f=1.25; }
  else if(B<13.){ a=vec3(-1.7,8.6,11.6); b=vec3(-.9,9.2,12.6); c=vec3(.3,.8,1.4); d=vec3(.1,.6,1.); t0=12.; t1=13.; f=1.12; }
  else if(B<16.){ a=vec3(0.,1.1,-8.); b=vec3(0.,4.4,.5); c=vec3(0.,4.6,14.); d=vec3(0.,6.,14.); t0=13.; t1=16.; f=1.4; }
  else if(B<18.){ a=vec3(-1.6,5.,4.5); b=vec3(1.4,6.4,6.); c=d=WC; t0=16.; t1=18.; f=1.3; }
  else { a=vec3(0.,5.4,6.); b=vec3(0.,3.6,2.3); c=vec3(0.,6.,14.); d=vec3(0.,5.55,14.); t0=18.; t1=21.; f=1.6; }
  float k=clamp((B-t0)/(t1-t0),0.,1.); if(B>=18.) k=1.-pow(1.-k,3.); f+=max(B-20.,0.)*.05;
  ro=mix(a,b,k); vec3 w=normalize(mix(c,d,k)-ro),u=normalize(cross(vec3(0,1,0),w)); M=mat3(u,cross(w,u),w); }
// 1 while the wall is open, 0 once a window is complete : then only glass passes light
float OP=1.-ss(12.6,13.,B)*step(B,18.)-ss(19.6,20.,B);
// light reaching p through the window and through every pane in front of it
vec3 sun(vec3 p,float l){
  float s=(WC.z-p.z)/-LD.z; vec2 q=((p-LD*s).xy-WC.xy)/WR; float m=smoothstep(1.,.99,length(q)); if(m<=0.)return vec3(0);
  vec3 c=m*SUN; float v=OP; for(int k=0;k<4;k++){ vec4 t=textureLod(LM,(q*.49+.5+vec2(k&1,k>>1))*.5,l); if(t.w<s+.02){ c*=t.xyz; v=1.; } else if(l>0.&&t.w<59.) v=max(v,1.-t.w/60.); } return c*v; }
vec3 sky(vec2 q){ float c=0.,a=.5; vec2 w=q*1.7+T*vec2(.03,.01); for(int i=0;i<5;i++){ c+=a*sin(w.x+1.7*sin(w.y*1.3+c*2.))*sin(w.y-c); w=w*mat2(1.5,1.1,-1.1,1.5)+3.; a*=.6; } return SUN*(1.+.5*c+.4*exp(-dot(q,q)*3.)); }
// mean colour of everything the window lets through
vec3 avg(){ vec3 a=SUN; for(int k=0;k<4;k++) a*=textureLod(LM,(vec2(k&1,k>>1)+.5)*.5,8.).xyz; return a; }
