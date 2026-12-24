// turbulence and the vibrating plate
float hash1(vec3 p){ return fract(sin(dot(p,vec3(12.9898,78.233,37.719)))*43758.5453); }
vec3 curl(vec3 p){ // cheap divergence-free turbulence : curl of a sum of rotated sine potentials
  vec3 v=vec3(0); float a=1.; for(int i=0;i<4;i++){ v+=a*vec3(cos(p.y)*1.1-sin(p.z*1.3),cos(p.z)*.9-sin(p.x*1.2),cos(p.x)*1.2-sin(p.y*.9)); p=p.yzx*1.93+vec3(1.7,9.2,3.1)*float(i+1)+v*.35; a*=.62; } return v; }
// plate resonances : one mode per bar
// vibration amplitude of the plate : a strike on every bar, later on every beat
float ampl(){ return B<6.?0.:B<14.?1.25*exp(-fract(B)*2.6)+.12:B<24.?.0:B<30.?.95*exp(-(B-24.)*.55)+.08+(B<28.?.30*exp(-fract(B*4.)*6.):0.):0.; }
vec4 md(int k){ return vec4[](vec4(1,2,1,0),vec4(2,3,-1,0),vec4(3,1,1,0),vec4(3,4,-1,.0),vec4(5,2,1,.0),vec4(4,5,1,.3),vec4(3,7,1,.0),vec4(6,5,-1,.4))[clamp(k,0,7)]; }
float mode(vec2 q){
  if(B>23.){ float d=txt(q)-.036; return d<.012?.6:cos((d-.026)*64.); }
  vec4 m=md(B>14.?int(B)-14:int(B)-6); q=(q*.5+.5)*PI; return cos(m.x*q.x)*cos(m.y*q.y)-m.z*cos(m.y*q.x)*cos(m.x*q.y)+m.w*cos(2.*q.x)*cos(2.*q.y); }
