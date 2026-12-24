#version 450
// ---- shared by every program of MORPH/16k "ANNEAL" ----
layout(std430,binding=0) buffer B0{vec4 col[];};    // HDR colour + depth, 1920x1080
layout(std430,binding=1) buffer B1{vec4 blm[];};    // bloom pyramid, levels 1..5
layout(std430,binding=2) buffer B2{vec4 dry[];};    // synth: dry stereo + reverb send
layout(std430,binding=3) buffer B3{vec2 snd[];};    // final soundtrack
layout(location=0) uniform vec4 U;                  // time, mode, width, height
#define T U.x

const float PI=3.14159265, TAU=6.28318531, PHI=1.61803399;
const float BT=.625, BAR=2.5;                       // 96 bpm, 4/4
// section starts (seconds)
const float QUENCH=15., DIVE=30., ANNEALED=45., WORD=50., END=60.;

uint hu(uint x){x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;return x^x>>16;}
float hf(uint x){return float(hu(x))/4294967296.;}
float ss(float a,float b,float x){return smoothstep(a,b,x);}
mat2 rot(float a){float c=cos(a),s=sin(a);return mat2(c,s,-s,c);}
// exponential pulse that starts at time t0
float hit(float t0,float k){return T<t0?0.:exp(-(T-t0)*k);}
