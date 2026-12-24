#version 430
// ---- shared by simulation, synthesiser and display ----
layout(std430,binding=0) buffer A{vec4 ag[];};     // agents: x,y,heading,species
layout(std430,binding=1) buffer B{vec4 tr[];};     // trail rgb + text distance
layout(std430,binding=2) buffer C{vec4 tn[];};     // diffusion scratch
layout(std430,binding=3) buffer D{vec2 au[];};     // soundtrack
layout(location=0) uniform vec4 U;                 // time, mode, width, height
#define T U.x
const ivec2 Z=ivec2(1920,1080);
int I(ivec2 p){p=(p+Z)%Z;return p.y*Z.x+p.x;}
uint H(uint x){x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;return x^x>>16;}
float R(uint x){return float(H(x))/4294967296.;}
float ss(float a,float b,float x){return smoothstep(a,b,x);}
// score: kick drum is active in these bars (120 bpm, 2 s bars)
bool kickOn(int bar){return bar>=8&&bar<23||bar>=25&&bar<29;}
float kick(float t){return kickOn(int(t/2.))?exp(-mod(t,.5)*7.):0.;}
