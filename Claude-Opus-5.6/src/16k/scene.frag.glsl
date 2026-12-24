out vec4 o;
uint S; float R(){ S=S*747796405u+2891336453u; uint w=((S>>((S>>28)+4u))^S)*277803737u; return float((w>>22)^w)/4294967296.; }
float nz(vec3 p){ return .5+.5*sin(p.x*1.3+sin(p.z*.9+T*.2)+T*.1)*sin(p.y*1.1+sin(p.x*.7)-T*.13)*sin(p.z*.8+T*.17); }
float hs(vec2 p){ return fract(sin(dot(p,vec2(12.9898,78.233)))*43758.5453); }
// candles in front of every column : they flicker nervously at first and burn steadily in the end
float flame(float z,float x){ return (1.-.55*ss(16.,4.,B)*r1(floor(T*13.)+z+x)*r1(floor(T*7.)+z*3.+x))*ss(.4,2.,B); }
vec3 glow(vec3 ro,vec3 rd,float t){ vec3 g=vec3(0); for(int i=0;i<12;i++){ vec3 c=vec3(float(i&1)*6.8-3.4,1.33,float(i/2)*4.-8.),q=c-ro; float h=dot(q,rd); if(h>0.&&h<t+.05){ q-=rd*h; q.y*=.42; q.x+=.012*sin(T*9.+c.z)*step(0.,q.y); float d=dot(q,q); g+=vec3(1.,.42,.11)*flame(c.z,c.x)*(exp(-d*1600.)*7.+.0011/(d+.0035)); } } return g; }
float sc(vec3 p){
  float d=p.y; vec3 q=p; q.x=abs(q.x); float zc=mod(q.z+2.,4.)-2.;
  vec3 c=vec3(q.x-4.2,q.y,zc); float an=atan(c.z,c.x),cr=length(c.xz);
  float col=cr-.36-.055*cos(an*8.)-.16*ss(.8,.1,c.y)-.05*ss(.06,.0,abs(c.y-.85))-.18*ss(5.4,6.1,c.y)-.05*ss(.06,.0,abs(c.y-5.35)); d=min(d,max(col*.75,c.y-6.3));
  d=min(d,min(max(length(vec2(q.x-3.4,zc))-.03,p.y-1.24),length(vec3(q.x-3.4,p.y*2.5,zc))-.17)); // candle sticks
  float op=(c.y<6.2?abs(zc):length(vec2(zc,c.y-6.2)))-1.6; // arcade
  d=min(d,max(abs(q.x-4.2)-.26,-op)); d=min(d,max(max(abs(q.x-4.2)-.34,abs(op-.05)-.07),6.-c.y)); 
  d=min(d,8.5-q.x);
  float rad=length(vec2(q.x,p.y-7.2)); if(p.y>7.2&&q.x<4.6) d=min(d,5.1-rad);
  float zr=abs(abs(zc)-2.); if(p.y>6.) d=min(d,max(abs(rad-5.)-.15,zr-.13)*.9); // ribs
  d=min(d,max(max(abs(q.x-4.05)-.1,zr-.1),6.-p.y));
  float wr=length(p.xy-WC.xy); d=min(d,max(abs(p.z-WC.z-.05)-.45,WR-wr)); d=min(d,length(vec2(wr-WR-.12,p.z-WC.z+.42))-.12); d=min(d,length(vec2(wr-WR-.42,p.z-WC.z+.42))-.06);
  return min(d,p.z+10.); }
vec3 nor(vec3 p){ vec2 e=vec2(.002,0); return normalize(vec3(sc(p+e.xyy)-sc(p-e.xyy),sc(p+e.yxy)-sc(p-e.yxy),sc(p+e.yyx)-sc(p-e.yyx))); }
float march(vec3 ro,vec3 rd,int n){ float t=.02; for(int i=0;i<n;i++){ float d=sc(ro+rd*t); if(d<.0008*(1.+t)||t>50.)break; t+=d*.92; } return t; }
vec3 av;
vec3 shade(vec3 p,vec3 n){
  float ao=0.,s=1.; for(int i=1;i<6;i++){ float h=.06*float(i*i); ao+=(h-sc(p+n*h))*s; s*=.6; } ao=clamp(1.-ao,0.,1.); ao*=ao;
  vec3 alb=vec3(.30,.255,.21); 
  if(p.y<.01){ vec2 q=p.xz*.9; vec2 c=floor(q),f=abs(fract(q)-.5); alb=mix(vec3(.05,.045,.045),vec3(.27,.24,.20),mod(c.x+c.y,2.))*(.8+.4*hs(c)); alb*=ss(.5,.485,max(f.x,f.y)); }
  else { vec2 q=abs(n.z)>.7?p.xy:p.zy; q*=vec2(1.1,2.); q.x+=.5*mod(floor(q.y),2.); vec2 f=abs(fract(q)-.5); alb*=(.82+.3*hs(floor(q)))*mix(.7,1.,ss(.5,.47,max(f.x*.98,f.y))); }
  vec3 l=vec3(0); float nl=dot(n,-LD); if(nl>0.){ l=sun(p+n*.02,p.y<.01?1.:1.); if(l.x+l.y+l.z>0.){ float tm=(WC.z-p.z)/-LD.z,t=.05; for(int i=0;i<40;i++){ float d=sc(p-LD*t); if(d<.002){l*=0.;break;} t+=max(d,.03); if(t>tm-.6)break; } } l*=nl*7.*ss(0.,.2,nl); }
  // bounce from the bright patch on the floor and from the window itself
  vec3 pf=WC+LD*(WC.y/-LD.y); pf.z=max(pf.z,-7.); vec3 dl=pf-p; float d2=dot(dl,dl); l+=av*ao*(1.1*(.2+.8*max(dot(n,normalize(dl)),0.))/(1.+d2*.06)); dl=WC-p; d2=dot(dl,dl); l+=av*ao*.35*max(dot(n,normalize(dl)),0.)/(1.+d2*.03);
  float cz=round(p.z/4.)*4.; dl=vec3(p.x<0.?-3.4:3.4,1.36,cz)-p; d2=dot(dl,dl); l+=vec3(1.,.40,.11)*flame(cz,p.x<0.?-3.4:3.4)*.55*ao*max(dot(n,normalize(dl))*.85+.15,0.)*pow(max(1.-abs(p.z-cz)*.5,0.),1.5)*step(-9.,cz)*step(cz,13.)/(.06+d2);
  l+=vec3(.012,.016,.028)*ao*(.7+.3*n.y);
  return alb*l; }
vec3 vol(vec3 ro,vec3 rd,float t1,int N){ vec3 s=vec3(0); float dt=t1/float(N),t=dt*R(); float ph=.20+1.5*pow(max(dot(rd,-LD),0.),5.); for(int i=0;i<N;i++){ vec3 p=ro+rd*t; vec3 c=sun(p,2.); s+=max(mix(vec3(dot(c,vec3(.33))),c,1.35),0.)*(.25+nz(p*1.4)); t+=dt; } return s*ph*.055*dt; }
void main(){
  S=uint(gl_FragCoord.x)*1973u+uint(gl_FragCoord.y)*9277u*2048u+uint(T*1000.)*26699u; R();
  av=avg();
  vec3 ro; mat3 M; float f; camera(ro,M,f); vec2 uv=(gl_FragCoord.xy-.5*RS)/(.5*RS.y); vec3 rd=normalize(M*vec3(uv,f));
  float t=march(ro,rd,170); vec3 p=ro+rd*t,c; float tw=(WC.z-ro.z)/rd.z; vec2 q=(ro+rd*tw).xy-WC.xy; 
  if(tw>0.&&tw<t+.6&&length(q)<WR){ t=tw+.1; c=sky(q/WR)*OP; }
  else { vec3 n=nor(p); c=shade(p,n);
    if(p.y<.01){ vec3 r=reflect(rd,normalize(n+(vec3(R(),R(),R())-.5)*.014)); float t2=march(p+n*.01,r,90); vec3 h=p+r*t2,rc; float w2=(WC.z-p.z)/r.z; vec3 pq=p+r*w2;
      if(w2>0.&&w2<t2+.6&&length(pq.xy-WC.xy)<WR){ vec2 u=(pq.xy-WC.xy)/WR; rc=sky(u); float v=OP; for(int k=0;k<4;k++){ vec4 l=textureLod(LM,(u*.49+.5+vec2(k&1,k>>1))*.5,1.5); if(l.w<9.){ rc*=l.xyz; v=1.; } } rc*=v;  t2=w2; } else rc=shade(h,nor(h)); 
      rc+=vol(p,r,min(t2,26.),24)+glow(p,r,t2); float fr=.05+.95*pow(1.-max(dot(-rd,n),0.),5.); c=mix(c,rc,fr); } }
  c+=vol(ro,rd,min(t,30.),80)+glow(ro,rd,t);
  o=vec4(c,1); gl_FragDepth=t/100.;
}
