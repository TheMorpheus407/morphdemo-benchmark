#version 450
// Shared by every shader: buffers, timeline (128 BPM), noise and camera.
layout(std430,binding=0)buffer A0{uvec4 acc[];};   // particle light, fixed point
layout(std430,binding=1)buffer A1{vec4 blm[];};    // bloom pyramid
layout(std430,binding=2)buffer A2{vec4 skb[];};    // half-resolution background
layout(std430,binding=3)buffer A3{vec4 snd[];};    // synthesiser output
layout(std430,binding=4)buffer A4{vec4 att[];};    // strange attractor path
layout(location=0)uniform vec4 U;                  // time, mode, width, height
#define T U.x
#define PI 3.14159265
#define TAU 6.2831853
#define BEAT .46875
#define BAR 1.875
// act boundaries, on bar lines
#define A_DUST 7.5
#define A_GALAXY 15.
#define A_FORMS 22.5
#define A_HOLE 33.75
#define A_WORD 41.25
#define A_ORDER 48.75
#define A_ONE 56.25
#define LIGHT (1./2200.)         // particle buffer units to radiance
#define COUNT 8388608u           // particles (main.c must agree)
// signals heard in the static; each one briefly draws a more complex figure
const float BLIP[8]=float[](1.875,3.28125,4.21875,4.6875,5.625,6.09375,6.5625,7.03125);

uint hu(uint x){
  x=x*747796405u+2891336453u;
  x=((x>>((x>>28)+4u))^x)*277803737u;
  return (x>>22)^x;
}
float hf(uint x){return float(hu(x)>>8)/16777216.;}
float ss(float a,float b,float x){return smoothstep(a,b,x);}
mat2 rot(float a){float c=cos(a),s=sin(a);return mat2(c,s,-s,c);}
float h13(ivec3 p){return hf(uint(p.x)*1597334673u^uint(p.y)*3812015801u^uint(p.z)*2798796415u);}
float noise(vec3 p){
  ivec3 i=ivec3(floor(p));
  vec3 f=fract(p);
  f*=f*(3.-2.*f);
  return mix(mix(mix(h13(i),h13(i+ivec3(1,0,0)),f.x),mix(h13(i+ivec3(0,1,0)),h13(i+ivec3(1,1,0)),f.x),f.y),
             mix(mix(h13(i+ivec3(0,0,1)),h13(i+ivec3(1,0,1)),f.x),mix(h13(i+ivec3(0,1,1)),h13(i+1),f.x),f.y),f.z);
}
float fbm(vec3 p){
  float a=.5,s=0.;
  for(int i=0;i<5;i++){s+=a*noise(p);p=p*2.03+1.7;a*=.5;}
  return s;
}

struct Cam{vec3 o;mat3 m;float fl,fc,ap;};       // origin, basis, zoom, focus, aperture
vec3 orbit(float az,float el,float d){return d*vec3(sin(az)*cos(el),sin(el),cos(az)*cos(el));}
Cam camera(float t){
  vec3 o=vec3(0,0,4),at=vec3(0);
  float fl=1.8,fc=4.,ap=0.,roll=0.,u;
  if(t<A_DUST){
  }else if(t<A_GALAXY){
    u=t-A_DUST;
    o=orbit(.05*u*u/(1.+u*.12),.1*ss(0.,5.,u),4.-.22*u*ss(0.,2.,u));
    ap=20.*ss(0.,2.5,u);fc=length(o)*.82;
  }else if(t<A_FORMS){
    u=t-A_GALAXY;
    o=orbit(1.1+.19*u,.8-.52*ss(0.,7.5,u),4.7-.15*u);
    roll=.28-.045*u;fc=length(o)*.92;ap=8.;
  }else if(t<A_HOLE){
    u=t-A_FORMS;
    o=orbit(2.2+.4*u,.2+.16*sin(u*.7),4.5);
    fl=1.8*(1.+.1*exp(-mod(u,BAR)*5.));fc=4.3;ap=11.;
  }else if(t<A_WORD){
    u=t-A_HOLE;
    o=orbit(-.5+.09*u,.17-.008*u,4.9-.25*u);
    roll=.2;fc=length(o);ap=5.;fl=2.;
  }else if(t<A_ORDER){
    u=t-A_WORD;
    float az=.33*sin(u*.4-.9);
    o=orbit(az,-.12+.025*u,5.45-.08*u);
    at.x=1.7*sin(az);                                  // keep the word centred
    fc=4.9;ap=9.;
  }else if(t<A_ONE){
    u=t-A_ORDER;
    float sway=1.-ss(5.5,7.5,u);
    o=orbit(.38*sin(u*.55)*ss(0.,2.,u)*sway,.75*exp(-u*.5)+.24*sin(u*.8)*ss(1.5,3.5,u)*sway,5.5-.18*u);
    roll=.06*u*sway;fc=length(o);ap=6.;
  }else{
    u=t-A_ONE;
    o=vec3(0,0,4.2+u*.35);fc=length(o);ap=6.;
  }
  // every impact shakes the camera
  float sh=0.;
  const float IM[5]=float[](A_DUST+BAR,A_GALAXY,A_HOLE,A_WORD,A_ONE);
  for(int i=0;i<5;i++)if(t>IM[i])sh+=exp(-(t-IM[i])*5.);
  at+=vec3(sin(t*71.),cos(t*83.),sin(t*97.))*.035*sh;
  vec3 f=normalize(at-o),r=normalize(cross(f,vec3(sin(roll),cos(roll),0))),v=cross(r,f);
  return Cam(o,mat3(r,v,f),fl,fc,ap);
}
