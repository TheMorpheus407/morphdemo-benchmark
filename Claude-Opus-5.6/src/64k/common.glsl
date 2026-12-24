#version 460
layout(location=0) uniform float T;   // seconds
layout(location=1) uniform float DT;  // frame time
layout(location=2) uniform int pass;
layout(location=3) uniform uint CNT;  // active grains
layout(location=4) uniform vec2 RS;   // drawable size (post)
layout(location=5) uniform float FR;  // frame number
layout(location=6) uniform int LO;    // 1 on slow (software) renderers
layout(std430,binding=0) buffer PB{vec4 P[];};  // position, brightness
layout(std430,binding=1) buffer VB{vec4 V[];};  // velocity, state
layout(std430,binding=2) buffer AB{uint A[];};  // colour accumulators
layout(std430,binding=3) buffer DB{uint D[];};  // plate density
layout(binding=0,r32ui) coherent uniform uimage2D Z;     // depth
layout(binding=1,r32ui) coherent uniform uimage2D S;     // shadow map
layout(binding=2,r32ui) uniform uimage3D G;     // voxel counts
layout(binding=3,r16f) uniform image2D HI;      // plate height
layout(binding=4,r16f) uniform image3D QI;      // voxel density
layout(binding=5,r16f) uniform image3D LI;      // light transmittance
layout(binding=6,rgba16f) uniform image2D CI;   // hdr frame
layout(binding=0) uniform sampler2D HM; layout(binding=1) uniform sampler3D QT; layout(binding=2) uniform sampler3D LT; layout(binding=3) uniform sampler2D CT; layout(binding=4) uniform sampler2D OT;
const float PI=3.14159265,TAU=6.2831853; const int SM=4096; int W=1920>>LO,Hh=1080>>LO; float HF=float(Hh)*.5;
float B=T/2.; // bars
uint rs;
float R(){ rs=rs*747796405u+2891336453u; uint w=((rs>>((rs>>28)+4u))^rs)*277803737u; return float((w>>22)^w)/4294967296.; }
float r1(float x){ return fract(sin(x*12.9898)*43758.5453); }
float ss(float a,float b,float x){ return smoothstep(a,b,x); }
float win(float a,float b,float x,float w){ return ss(a-w,a+w,x)*ss(b+w,b-w,x); }
vec3 sph(){ float a=R()*TAU,z=R()*2.-1.; return vec3(sqrt(1.-z*z)*vec2(cos(a),sin(a)),z); }
mat2 rot(float a){ return mat2(cos(a),sin(a),-sin(a),cos(a)); }
float seg(vec2 p,vec2 a,vec2 b){ p-=a; b-=a; return length(p-b*clamp(dot(p,b)/dot(b,b),0.,1.)); }
// M O R P H, stroke centre lines, 1.9 units wide
float txt(vec2 p){
  p/=.84; p.x+=.68; float d=min(seg(vec2(abs(p.x),p.y),vec2(.115,-.15),vec2(.115,.15)),seg(vec2(abs(p.x),p.y),vec2(.115,.15),vec2(.001,-.02))); p.x-=.36;
  d=min(d,abs(length(p)-.15)); p.x-=.335;
  for(int i=0;i<2;i++){ d=min(d,seg(p,vec2(-.1,-.15),vec2(-.1,.15))); vec2 h=p-vec2(.02,.075); d=min(d,h.x>0.?abs(length(h)-.075):length(vec2(min(h.x+.12,0.),abs(h.y)-.075))); if(i==0)d=min(d,seg(p,vec2(.01,-.01),vec2(.1,-.15))); p.x-=.31; }
  return min(d,min(seg(vec2(abs(p.x),p.y),vec2(.11,-.15),vec2(.11,.15)),seg(p,vec2(-.11,.001),vec2(.11,0))))*.84; }
// key light : travel direction, swings slowly
vec3 LD=normalize(B<14.?vec3(.8*cos(B*.13+.4),-.42,.8*sin(B*.13+.4)):B<24.?vec3(-sin(B*.42-1.05),-.8,cos(B*.42-1.05)):vec3(.85,-mix(.65,.42,ss(24.,28.,B)),.30));
vec3 LX=normalize(cross(LD,vec3(.01,1,0))),LY=cross(LX,LD);
vec3 lpos(vec3 p){ p.y-=.5; return vec3(vec2(dot(p,LX),dot(p,LY))*.3+.5,dot(p,LD)*.2+.5); }
vec3 vox(vec3 p){ return vec3(p.x*.390625+.5,(p.y+.1)*.390625,p.z*.390625+.5); } // 2.56 units cube
// camera
struct Cam{vec3 ro,ri,up,fw; float zm,fd,ap;};
Cam cam(float t){
  float b=t/2.; vec3 o,a; float z=1.7,fd=0.,ap=.004;
  if(b<6.){ float k=ss(1.5,6.,b); o=vec3(.9*sin(b*.25)*k,.75+.25*k,-2.3); a=vec3(0,.75-.15*k,0); ap=.012*k; fd=2.1; }
  else if(b<10.){ float w=.35+b*.12; float r=mix(1.75,1.0,ss(6.,10.,b)); o=vec3(sin(w)*r,mix(.62,1.55,ss(6.,9.5,b)),-cos(w)*r); a=vec3(0); ap=.006; }
  else if(b<12.){ float w=2.1+b*.06; o=vec3(sin(w)*.92,.17,-cos(w)*.92); a=vec3(-.25,.0,.1); fd=.55; ap=.010; z=1.5; }
  else if(b<14.){ float w=.8+b*.2; o=vec3(sin(w)*.7,1.95,-cos(w)*.7); a=vec3(0); z=1.7; }
  else if(b<24.){ float w=b*.42; float r=2.15-.3*sin(b*.7); o=vec3(sin(w)*r,.95+.4*sin(b*.5),-cos(w)*r); a=vec3(0,.88,0); ap=.007; }
  else { float k=1.-exp(-(b-24.)*.6); o=vec3(mix(-1.05,.06,k),mix(.30,1.42,k),mix(-.95,-.98,k)); a=vec3(mix(-.45,0.,k),.03,mix(0.,.06,k)); z=1.95; ap=.006; }
  Cam c; c.ro=o; c.fw=normalize(a-o); c.ri=normalize(cross(vec3(0,1,0),c.fw)); c.up=cross(c.fw,c.ri); c.zm=z; c.fd=fd>0.?fd:length(a-o); c.ap=ap; return c; }
