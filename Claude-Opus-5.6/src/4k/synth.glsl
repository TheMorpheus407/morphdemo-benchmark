#version 460
layout(local_size_x=64) in;
buffer B{vec2 s[];}; // dry mix -> master | reverb send | diffused send
layout(location=0) uniform int m;
float r(float x){ return fract(sin(x*12.9898)*43758.5453); }
vec2 z(float x){ return vec2(r(x),r(x*1.1))-.5; } // stereo noise
const float S=6.2831853; const int N=2883584;
// one chord root per two bars, D - Bb - F - C and home again through Bb and C
float R(float b){ return 73.42*exp2(float[](0,0,0,0, 0,-4,-9,-2, 0,-4,-9,-2, -4,-2,0,0)[int(b/2.)&15]/12.); }
void main(){
  int i=int(gl_GlobalInvocationID.x);
  vec2 o=vec2(0),w=o;
  if(m>0){ // velvet-noise reverb : pass 1 smears the send, pass 2 spreads it over four seconds and masters
    for(int k=1;k<400;k++) if(m>1||k<48){ ivec2 d=max(i-ivec2((k+fract(k*vec2(.754877,.569840)))*(m>1?480.:90.)),0)+N*m; w+=vec2(s[d.x].x,s[d.y].y)*((k*k>>2&1)*2-1)*(m>1?exp(-k*.015):.17); }
    if(m<2) s[i+N*2]=w+s[i+N]*.3; else s[i]=tanh(s[i]*.9+w*.13); return; }
  float t=i/48000.,b=t/1.875,n=max(0.,1.-b/14.),st=b*16.,f=R(b),u,e,h=fract(b*4.)*.46875,side=b>8.?1.-.8*exp(-h*8.):1.,on=step(8.,b)*step(b,28.)*step(.25,abs(b-15.75))*step(.25,abs(b-23.75));
  // [pad] stacked fifths whose partials glide from random to harmonic
  for(int k=0;k<5;k++) for(int j=1;j<25;j++) w+=.11*side*exp(-j*mix(.55,.09,smoothstep(4.,22.,b)))/j*smoothstep(k*4.-4.,k*4.+1.,b)*sin(S*(f*2.*pow(1.5,k)*j*(vec2(.998,1.002)*t-(r(k*87.+j)*1.6-.8)*3.06*n*n*n)+vec2(k*j,k+j*j)));
  // [grains] random clicks that lock onto the sixteenth grid,
  for(int k=0;k<10;k++){ e=floor(st)-k+2.; u=(st-e-n*(r(e*.37)*7.-3.5))*.1171875; if(u>0.&&u<t) w+=(.5+.45*sin(vec2(e*2.4,e*2.4+2.)))*mix(.3+r(e+.2),.3+.7*step(.4,fract(e*.25)),1.-n)*.25*exp(-u*(70.-45.*n*r(e*.37)))*(z(t+e)*2.+2.*n*sin(S*u*(600.+5000.*r(e+.7)))); }
  // [arp]
  for(int k=0;k<7;k++){ e=floor(st)-k; u=(st-e)*.1171875; w+=(.5+.45*sin(vec2(e*1.9,e*1.9+3.)))*smoothstep(5.,13.,b)*.33*exp(-u*8.)*sin(S*R(e/16.)*4.*float[](1.,1.5,2.,2.25,3.)[int(mod(e*3.,5.))]*u*vec2(1.,1.002)+(1.+2.*smoothstep(10.,24.,b))*exp(-u*12.)*sin(S*R(e/16.)*8.*float[](1.,1.5,2.,2.25,3.)[int(mod(e*3.,5.))]*u)); }
  // [lead] two notes per bar
  if(b>16.&&b<30.){ e=floor(b*2.); u=(b*2.-e)*.9375; f=587.3*exp2(float[](7,7,2,0, 0,3,5,3, -2,0,3,7, 5,2,-2,2, 3,5,3,10, 7,5,2,5, 7,7,12,12)[int(e)-32]/12.); u+=.0008*sin(u*35.)*u; w+=.085*min(u*30.,1.)*smoothstep(.94,.85,u)*(sin(S*f*u*vec2(1.,1.002)+.8*sin(S*f*2.*u))+.4*sin(S*f*2.*u)); f=R(b); }
  // [bass]
  u=S*f*t; o+=tanh(2.*(sin(u)+.5*sin(2.*u+.5)+.35*sin(3.*u)+.2*sin(5.*u)))*.25*(b>16.&&b<28.?.35+.65*exp(-fract(st/2.)*2.):1.)*side*(b<8.?.3*smoothstep(0.,8.,b):smoothstep(30.,28.,b));
  // [kick]
  o+=on*.72*sin(S*(47.*h+6.5*(1.-exp(-h*32.))))*exp(-h*6.);
  // [hats] and clap
  h=fract(b*4.+.5)*.46875; w+=on*step(12.,b)*z(t)*.35*exp(-h*18.); h=fract(b*2.+.5)*.9375; w+=on*step(16.,b)*z(t+9.)*.8*exp(-h*19.);
  // [fx] noise bed, risers, impacts
  u=max(smoothstep(12.,16.,b)*step(b,16.),max(smoothstep(20.,24.,b)*step(b,24.),smoothstep(5.,8.,b)*step(b,8.))); w+=z(t+3.)*(.35*u*u*u+.12*n*(1.+.6*sin(t*1.7)*sin(t*.61)));
  if(b>8.){ u=fract(b/8.)*15.; w+=z(t+5.)*.7*exp(-u*2.); o+=.4*sin(S*(36.*u+5.*(1.-exp(-u*7.))))*exp(-u*1.5); }
  // [end]
  o+=w; e=smoothstep(32.,31.,b); s[i]=o*e; s[i+N]=w*e;
}
