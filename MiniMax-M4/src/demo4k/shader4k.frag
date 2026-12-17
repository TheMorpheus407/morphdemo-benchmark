#version 130
// MORPH / SYMMETRY -- the whole picture of the 4k production.
// The score (kick, snare, impact, order, fade) is derived from T alone, so
// sound and image cannot drift apart.
uniform float T;
// 5x5 font, five columns per letter, bit r of a column is row r (0 = bottom).
// M O R P H.  Small decimal columns compress far better than one packed int
// per letter, which is why the font is not bit packed.
const int F[25]=int[25](31,8,4,8,31,14,17,17,17,14,31,20,20,22,9,31,20,20,20,8,31,4,4,4,31);
float h(vec2 p){vec3 q=fract(vec3(p.xyx)*.1031);q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);}
float n(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(h(i),h(i+1.),f.x),mix(h(i+vec2(0,1)),h(i+vec2(1,1)),f.x),f.y);}
float fb(vec2 p){float a=.5,s=0.;for(int i=0;i<5;i++){s+=a*n(p);p=mat2(1.6,1.2,-1.2,1.6)*p+17.;a*=.5;}return s;}
void main(){
  vec2 p=gl_FragCoord.xy/1080.-vec2(.889,.5);
  float t=T,r=length(p);
  float bp=t/1.875,b=floor(bp);bp-=b;
  float q=bp*16.,ph=fract(q);
  float k=step(4.,b)*step(b,29.)*exp(-fract(q*4.)*5.);
  float sn=step(12.,b)*step(b,28.)*step(abs(mod(q,8.)-4.),.5)*exp(-ph*4.);
  float im=step(8.,b)*step(b,29.)*step(mod(b,4.),.5)*exp(-bp*4.);
  float d=clamp((b-8.)/16.,0.,1.);
  float f=min(min(t*1.7,19.75-t*.33),1.);
  float v=0.;
  for(int i=0;i<5;i++){
    float a=max(1.-abs(d*4.-float(i)),0.);
    vec2 u=p;
    if(i>0){float g=6.2832/exp2(float(i-1)),an=atan(p.y,p.x);an=abs(mod(an+g*.5,g)-g*.5);u=r*vec2(cos(an),sin(an));}
    vec2 w=vec2(fb(u*2.+t*.1),fb(u*2.+5.2-t*.08));
    v+=a*fb(u*3.5+.9*w+t*.05);
  }
  float rg=pow(.5+.5*sin(r*34.-t*2.4+v*9.),12.);
  vec3 c=mix(vec3(.05,.02,.18),vec3(.72,.62,1.),smoothstep(.25,.8,v))*v*v*2.6;
  c+=vec3(.7,.75,1.)*rg*(.25+.75*d)*(.6+.8*k);
  c+=vec3(.35,.2,.7)*k*exp(-r*3.)+vec3(.24,.16,.4)*sn*exp(-r*5.);
  c+=vec3(.5,.45,.5)*im*exp(-r*2.);
  vec2 W=p/.04+vec2(12.5,2.5);
  if(W.x>0.&&W.x<25.&&W.y>0.&&W.y<5.){
    vec2 g=floor(W);
    float bl=step(h(g),t*.6-26.76);
    c=c*(1.-.95*bl)+vec3(.6,.45,1.)*float((F[int(g.x)]>>int(g.y))&1)*bl*max(5.-2.*(t-45.),3.);
  }
  c*=1.-.77*dot(p,p);
  c=c/(1.+c);
  gl_FragColor=vec4(sqrt(c)*f,1.);
}
