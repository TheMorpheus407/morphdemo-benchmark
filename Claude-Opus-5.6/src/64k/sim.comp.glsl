layout(local_size_x=512) in;
//!include plate.glsl
//!include bodies.glsl
void main(){
  uint i=gl_GlobalInvocationID.x; if(i>=CNT) return; rs=i*7919u+13u; R(); vec3 h=vec3(R(),R(),R()),h2=vec3(R(),R(),R()); vec3 hd=sph(); rs+=uint(FR)*26699u+uint(pass)*7129u; R(); // pass = physics sub-step
  vec3 p=P[i].xyz,v=V[i].xyz; float br=1.,dt=min(DT,.033);
  Cam c=cam(0.); vec2 s=(h.xy-.5)*2.; vec3 scr=c.ro+c.fw*1.+(c.ri*s.x*1.80+c.up*s.y*1.02)/c.zm; // the screen of static
  if(V[i].w==0.){ p=scr; v=vec3(0); }
  if(B<5.2){
    float rel=T-2.4-2.4*(s.x*.5+.5)-.9*sin(s.y*3.+s.x*2.)-.5*h.z;
    if(rel<0.){ p=scr; v=vec3(0); // the word is already here : inside its strokes the static scrolls, outside it flickers
      vec2 g=floor(s*vec2(520,290)); float n=floor(T*50.); if(txt(vec2(s.x,s.y*.5625))<.036){ g.y-=n; n=0.; } br=hash1(vec3(g,n)); br*=br*1.8; }
    else { vec3 f=curl(p*1.7+vec3(T*.25,0,T*.1))*.75+vec3(.9*exp(-rel*.8),0,0)+cross(vec3(0,1,0),p)*.7; vec3 q=p-vec3(0,.8,0); f-=q*ss(1.2,1.9,length(q))*1.5; v+=(f-v)*min(dt*(1.+2.*h.z),1.); p+=v*dt; br=mix(1.6,1.,ss(0.,2.,rel)); }
  } else if(B<14.||B>=23.6&&h2.x<.16){
    // sand on the plate
    if(B<7.||B>23.){ v.xz*=1.-dt*2.; if(B>23.6&&p.y>.2&&dot(v,v)>9.)v*=.8; if(any(greaterThan(abs(p.xz),vec2(.995)))||dot(p,p)>4.){ p=vec3(R()*2.-1.,.25+1.5*R(),R()*2.-1.)*vec3(.99,1,.99); v=vec3(0,-1.5,0); } }
    float u=mode(p.xz),e=.004; vec2 g=(vec2(mode(p.xz+vec2(e,0)),mode(p.xz+vec2(0,e)))-u)/e;
    float amp=ampl();
    v.y-=7.*dt; p+=v*dt;
    if(p.y<=0.){ p.y=0.; float a=amp*min(abs(u),1.); if(a>.03){ float an=R()*TAU; v=vec3(vec2(cos(an),sin(an))*sqrt(R())*.35*a,a*(.3+.7*R())).xzy; v.xz-=sign(u)*g/(length(g)+4.)*a*(B>23.?.45:.75); } else v=vec3(0); }
    if(any(greaterThan(abs(p.xz),vec2(1)))){ p.xz=clamp(p.xz,-1.,1.); v.xz*=-.4; }
  } else {
    vec3 tg; float st=0.,k=42.,dm=9.; int m=int(floor((B-14.)));
    if(B<22.){ m=int((B-14.)); tg=body(h,m,B)+vec3(0,.95,0); tg.xz=(tg.xz)*rot(B*.35); float tr=fract(B); float w=ss(.02,.38,tr-.16*h2.y); if(B<15.) w=ss(.03,.7,tr-.35*h2.y); k*=(B<15.?1.:3.2)*w*w; dm*=.25+(B<15.?.75:1.35)*w; v+=curl(p*2.6+B)*(1.-w)*3.6*dt; if(tr<.06&&B>14.1) v+=(normalize(p-vec3(0,.95,0)+hd*.2)*2.+hd)*(5.+9.*h2.z)*dt*3.; }
    else if(B<23.6){ float x=B-22.; vec3 q=p-vec3(0,.9,0); tg=p; k=0.; dm=2.4; if(x<.1) v+=normalize(q+hd*.4)*(8.+22.*h.z*h.z)*dt*3.; // burst, then a tornado
      float r=length(p.xz)+1e-3,r0=(.05+.17*p.y*p.y+.16*h.z*h2.z*h2.z)*(1.2-.3*x)+.9*ss(.12,.0,p.y)*h.z; vec2 n=p.xz/r; float w=ss(.1,.5,x); v.xz+=(vec2(-n.y,n.x)*(6.+3./(r+.25))-n*(r-r0)*26.*w)*dt*(1.+w); v.y+=((h2.y-.42)*9.-(p.y-.95)*3.5)*dt*w; v+=curl(p*2.6+B)*mix(4.,1.4,w)*dt; }
    else { // letters lying in the garden : rejection sample the strokes
      vec2 q=vec2(0); float d=1.; uint keep=rs; rs=i*104729u+7u; for(int j=0;j<40&&d>0.;j++){ q=vec2(R()*1.4-.7,(R()*2.-1.)*.18); d=txt(q)-.036; } rs=keep;
      float y=h.z; vec2 e=vec2(.002,0); if(h2.y<.35){ vec2 g=vec2(txt(q+e)-txt(q-e),txt(q+e.yx)-txt(q-e.yx)); q-=normalize(g+1e-6)*d; } else if(h2.y<.75) y=1.; float dd=txt(q)-.036; y*=.105*(.8+.2*sqrt(clamp(-dd/.012,.0,1.))); tg=vec3(q.x,y,q.y); 
      float w=ss(0.,.55,B-23.85-.5*h.x-.25*h2.z); k=60.*w; dm=mix(1.5,11.,w); v+=curl(p*2.+B)*(1.-w)*3.*dt; v.y-=(1.-w)*1.*dt; }
    v+=(tg-p)*k*dt; v*=max(1.-dm*dt,0.); p+=v*dt; if(p.y<0.){p.y=0.;v.y=0.;}
  }
  P[i]=vec4(p,br); V[i]=vec4(v,1.);
}
