out vec4 o;
vec4 px(ivec2 c){ c=clamp(c,ivec2(0),ivec2(W-1,Hh-1)); uint b=uint(c.x+c.y*W)*4u; return vec4(A[b],A[b+1u],A[b+2u],A[b+3u])/2048.; }
vec3 bg(vec3 ro,vec3 rd){ float wm=ss(5.,9.,B); vec3 c=mix(vec3(.010,.014,.022),vec3(.012,.015,.026),wm)*(1.+rd.y*.6); c+=mix(vec3(.05,.07,.10),vec3(.12,.065,.03),wm)*pow(max(dot(rd,-LD),0.),4.)*.55; return c; }
//!include plate.glsl
const float FL=-.95; // floor height
vec3 room(vec3 ro,vec3 rd,vec3 c,float pl){
  float t=1e9; vec3 key=mix(vec3(.9,1.05,1.3),vec3(1.,.80,.55),ss(5.,9.,B)),col=c;
  float tf=(FL-ro.y)/rd.y; if(tf>0.){ vec3 p=ro+rd*tf; float r=length(p.xz),g=.9+.1*sin(p.x*9.+3.*sin(p.z*4.))*sin(p.z*7.+2.*sin(p.x*3.)); vec2 q=abs(p.xz-LD.xz*(FL/LD.y))-1.; float sh=ss(-.10,.16,max(q.x,q.y)); sh=min(sh,ss(.02,.10,length(p.xz)-.05));
    vec3 h=normalize(-rd-LD); col=mix(c,(key*.055*sh*exp(-r*r*.12)*g+vec3(.006,.008,.013))*(1.+8.*pow(max(h.y,0.),90.))+c*.35,exp(-r*.22)*pl); t=tf; }
  vec2 a=ro.xz,b=rd.xz; float A=dot(b,b),H=dot(a,b),D=H*H-A*(dot(a,a)-.0025); if(D>0.){ float tc=(-H-sqrt(D))/A; vec3 p=ro+rd*tc; if(tc>0.&&tc<t&&p.y<-.03&&p.y>FL){ vec3 n=normalize(vec3(p.x,0,p.z)); col=mix(c,key*(.02+.35*pow(max(dot(n,normalize(-rd-LD)),0.),24.)+.05*max(dot(n,-LD),0.))*ss(FL-.05,-.2,p.y)+vec3(.01),pl); t=tc; } }
  vec3 m=1./rd,k=vec3(1,.016,1),n=m*(ro+vec3(0,.016,0)),z=abs(m)*k,t1=-n-z,t2=-n+z; float tn=max(max(t1.x,t1.y),t1.z),tx=min(min(t2.x,t2.y),t2.z); if(tn<tx&&tn>0.&&tn<t){ vec3 p=ro+rd*tn,N=-sign(rd)*step(t1.yzx,t1)*step(t1.zxy,t1); vec3 h=normalize(-rd-LD); if(N.y<.5) col=mix(c,key*(.05+.25*max(dot(N,-LD),0.)+1.2*pow(max(dot(N,h),0.),40.))*(.8+.2*sin(p.y*900.))+c,pl); }
  return col; }
void main(){
  ivec2 c=ivec2(gl_FragCoord.xy); rs=uint(c.x*1973+c.y*9277)*91u+uint(FR)*26699u; R(); Cam k=cam(T); vec2 s=(vec2(c)+.5-.5*vec2(W,Hh))/HF/k.zm; vec3 rd=normalize(k.fw+k.ri*s.x+k.up*s.y),col;
  vec4 a=px(c),m1=vec4(0),m2=vec4(0); vec3 lo=vec3(1e9),hi=vec3(0); 
  float z=float(imageLoad(Z,c).x)*1e-8; float pl=ss(4.6,6.5,B); col=room(k.ro,rd,bg(k.ro,rd),pl); float tp=-k.ro.y/rd.y; vec3 p=k.ro+rd*tp; bool on=rd.y<0.&&all(lessThan(abs(p.xz),vec2(1)));
  if(on){ float f=.04+.96*pow(1.+rd.y,5.),u0=mode(p.xz),am=B>14.&&B<24.?.35*exp(-fract(B*4.)*5.):ampl(); vec2 gd=vec2(mode(p.xz+vec2(.01,0)),mode(p.xz+vec2(0,.01)))-u0; vec3 r=reflect(rd,normalize(vec3(-gd.x*am*(B>23.?.12:.5),1.,-gd.y*am*(B>23.?.12:.5)))); vec3 g=vox(p+vec3(0,.02,0)); float sh=textureLod(LT,g,0.).x; 
    float gl=pow(max(dot(r,-LD),0.),60.)*.5+pow(max(dot(r,-LD),0.),1500.)*9.; vec3 q=vec3(.006,.0065,.008)+bg(p,r)*(f*3.+.4)+vec3(1.,.8,.55)*gl*sh; q+=vec3(.35,.28,.2)*ss(.012,.0,1.-max(abs(p.x),abs(p.z)))*.5; col=mix(col,q,pl); }
  float cv=min(a.w,1.); col=mix(col,a.xyz/max(a.w,1e-4),cv);
  // airborne haze from the voxel grid
  float tm=min(z,on?tp:6.),hz=0.; int hn=LO>0?5:20; for(int i=0;i<hn;i++){ float t=tm*(float(i)+R())/float(hn); vec3 g=vox(k.ro+rd*t); if(all(greaterThan(g,vec3(0)))&&all(lessThan(g,vec3(1)))) hz+=min(textureLod(QT,g,3.).x,.25)*textureLod(LT,g,0.).x*20./float(hn); } 
  col+=mix(vec3(.5,.62,.8),vec3(1.,.72,.42),ss(5.,9.,B))*hz*tm*.05*(.25+1.6*pow(max(dot(rd,-LD),0.),3.));
  // temporal accumulation with camera reprojection
  for(int y=-1;y<2;y++)for(int x=-1;x<2;x++){ vec4 q=px(c+ivec2(x,y)); vec3 v=mix(col,q.xyz/max(q.w,1e-4),min(q.w,1.)); m1.xyz+=v; m2.xyz+=v*v; } m1/=9.; m2=sqrt(max(m2/9.-m1*m1,0.));
  vec3 w=k.ro+rd*(a.w>.02?z/dot(rd,k.fw):on?tp:9.); Cam h=cam(T-DT); vec3 d=w-h.ro; float hz2=dot(d,h.fw); vec2 u=vec2(dot(d,h.ri),dot(d,h.up))/hz2*h.zm*HF/vec2(W,Hh)+.5; 
  if(FR>1.&&all(greaterThan(u,vec2(0)))&&all(lessThan(u,vec2(1)))&&B>.9&&distance(k.ro,h.ro)<.15){ vec3 q=textureLod(OT,u/float(1+LO),0.).xyz; q=clamp(q,m1.xyz-m2.xyz*1.1,m1.xyz+m2.xyz*1.1); col=mix(col,q,.80); }
  o=vec4(min(col,vec3(60)),1);
}
