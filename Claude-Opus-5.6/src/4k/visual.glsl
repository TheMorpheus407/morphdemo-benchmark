#version 460
layout(local_size_x=8,local_size_y=8) in;
layout(location=0) uniform int m; // milliseconds + 65536 * block size (1 = full resolution, more on slow renderers)
buffer B{vec4 s[];}; // the audio memory doubles as the 1920x1080 frame history; w = exposure
uint S;
float n,b,g,W,K,tun;
float r(float x){ return fract(sin(x*12.9898)*43758.5453); }
float R(){ S=S*747796405u+2891336453u; uint w=((S>>((S>>28)+4u))^S)*277803737u; return float((w>>22)^w)/4294967296.; }
// the one equation : six plane waves
float F(vec3 p){ float f=0.; for(int i=0;i<3;i++){ f+=sin(p.x+g*p.y)+sin(p.x-g*p.y); p=p.yzx; } return f; }
float seg(vec2 p,vec2 a,vec2 q){ p-=a; return length(p-q*clamp(dot(p,q)/dot(q,q),0.,1.)); }
float D(vec3 p){
  float l=length(p),d,e;
  if(b<16.){ // cloud -> lantern
    if(l>1.6) return l-1.5;
    vec3 q=p+n*.3*sin(p.yzx*2.7+b);
    d=n<.5?abs(F(q*K))-W:0.;
    if(n>0.) d=mix(d,1.2+n*3.2-F(q*7.3+b*.5)-n*F(q.zxy*17.),smoothstep(0.,.5,n));
    l=length(q); return max(d*(.28-.3*min(n,.5))/K,max(l-1.,.62-l)); }
  d=(abs(F(p*K))-W)*.5/(1.+g*g)/K; // exact gradient bound : 2 sqrt(3) for g = 1
  if(b<24.) return max(d,.8-length(p.xy));
  // M O R P H
  vec2 q=p.xy; q.x+=2.4;
  e=min(seg(vec2(abs(q.x),q.y),vec2(.4,-.5),vec2(0,1)),seg(vec2(abs(q.x),q.y),vec2(.4,.5),vec2(-.4,-.5))); q.x-=1.25;
  e=min(e,abs(length(q)-.5)); q.x-=1.2;
  if(q.x<.6) e=min(e,seg(q,vec2(0),vec2(.35,-.5))); else q.x-=1.1;
  e=min(e,seg(q,vec2(-.35,-.5),vec2(0,1))); vec2 h=q-vec2(.1,.25); e=min(e,h.x>0.?abs(length(h)-.25):length(vec2(min(h.x+.45,0.),abs(h.y)-.25))); q.x-=1.15;
  if(q.x>-.7) e=min(e,min(seg(vec2(abs(q.x),q.y),vec2(.38,-.5),vec2(0,1)),seg(q,vec2(-.38,0),vec2(.76,0))));
  return max(d,max(e-.13,abs(p.z)-.2)-tun);
}
void main(){
  int q=m>>16,t0=m&65535; ivec2 px=ivec2(gl_GlobalInvocationID)*q; int x=px.y*1920+px.x; S=x*7919u+t0*26699u;
  vec3 c=vec3(0),I=vec3(0); const int N=12;
  b=t0/1875.; n=max(0.,1.-b/14.);
  // the same random clicks the synthesizer plays
  for(int k=0;k<10;k++){ float e=floor(b*16.)-k+2.,rn=r(e*.37),u=b*16.-e-n*(rn*7.-3.5); if(u>0.) I[int(mod(e,3.))]+=mix(.3+r(e+.2),.3+.7*step(.4,fract(e*.25)),1.-n)*exp(-u*.8)*4.; }
  I=I*(1.-.7*smoothstep(8.,12.,b))+smoothstep(2.,12.,b)+(b>8.&&b<28.?2.*exp(-fract(b*4.)*4.)+6.*exp(-fract(b/8.)*20.):0.);
  for(int i=0;i<N;i++){
    b=(t0+R()*12.)/1875.; float k4=floor(b/4.),a=.3+b*.23+k4*2.,d=mix(1.9,3.2,smoothstep(0.,7.,b))*(1.-smoothstep(14.,16.,b)),sp=.05+.3*n,H=-1.15; 
    n=1.-smoothstep(0.,14.,b); g=1.; W=b>8.?.5-.25*exp(-fract(b*4.)*4.):.5; K=10.; vec3 sky=vec3(.02,.035,.07);
    vec3 ro=vec3(sin(a)*d,(.34-.08*k4)*d,-cos(a)*d),w=normalize(vec3(0,-.2,0)-ro),L0=vec3(0);
    if(b>16.){ K=8.; W=.35; float z=b*2.; ro=vec3(.2*sin(z*.5),.2*cos(z*.4),z); w=normalize(vec3(.15*sin(z*.3),.12*cos(z*.25),1.)); L0=ro+vec3(0,0,(3.5+2.*sin(b*1.6))*(1.-smoothstep(23.,24.,b))+.1); g=float[](2.,1.618,.5,3.,1.,2.5,1.,0.)[int(b)&7]; sp=.045*(25.-b); }
    if(b>24.){ K=17.; g=1.; float z=smoothstep(28.,31.,b); W=.5+5.*z*z; tun=1.5*exp(-(b-24.)*3.); d=4.4-3.2*exp(-(b-24.)*1.4); ro=vec3(sin((31.-b)*.25)*d*.55,d*.07,-d); w=normalize(vec3(0,-.12,0)-ro);
       L0=vec3(-2.6*sin(b*1.57),.25,1.4*cos(b*1.57)-3.8*exp(-(b-24.)*2.)); H=-.7; sp=.12*(1.-z); sky=mix(sky,vec3(.9),z*z); }
    vec3 u=normalize(cross(vec3(b>16.&&b<24.?sin(b*.6):0.,1,0),w)),l3=.05*(vec3(R(),R(),R())-.5),rd=normalize(((px.x-960+R()*q)/972.*u+(px.y-540+R()*q)/972.*cross(w,u)+w)*max(d,2.5)-l3),th=vec3(1),col=vec3(0),v=col; ro+=l3;
    int k=i%3; col[k]=I[k]*4.; col*=vec3(1.,.62,.36); L0+=sp*sin(vec3(0,2,4)+k*2.1+b*2.4);
    for(int j=0;j<(b<16.?2:3);j++){
      float B=dot(ro,rd),te=-B+sqrt(B*B-dot(ro,ro)+64.),t=.01,l; vec3 p,N=vec3(0,1,0); 
      if(b>16.&&b<24.) te=16.; else { l=(H-ro.y)/rd.y; if(l>0.&&l<te) te=l; else N=-ro-rd*te; }
      for(int i=0;i<80;i++){ d=D(ro+rd*t); if(d<.0006*(1.+t)||t>te)break; t+=d; }
      if(j==0){ p=L0-ro; l=clamp(dot(p,rd),0.,min(t,te)); p-=rd*l; v+=col*.0012/(dot(p,p)+.0006); }
      if(t>te){ if(b>16.&&b<24.)break; p=ro+rd*te; if(N.y!=1.)v+=th*sky; N=normalize(N); th*=.5; }
      else { p=ro+rd*t; vec2 e=vec2(.0008,0); N=normalize(vec3(D(p+e.xyy),D(p+e.yxy),D(p+e.yyx))-D(p)); th*=vec3(.88,.84,.78); }
      vec3 L=L0-p; l=length(L); L/=l; float nl=dot(N,L);
      if(nl>0.){ t=.004; for(int i=0;i<50;i++){ d=D(p+N*.002+L*t); if(d<.0004||t>l)break; t+=d; } if(t>l)v+=th*nl*col/(l*l+.02); }
      ro=p+N*.002; float x=R()*6.2831,z=R()*2.-1.; 
      if(R()<.04+.96*pow(1.+dot(rd,N),5.)) rd=reflect(rd,N); else rd=normalize(N+vec3(sqrt(1.-z*z)*vec2(cos(x),sin(x)),z)*.999);
    }
    c+=min(v,5.); // no fireflies
  }
  c/=N; for(int i=0;i<40;i++) c+=.006*max(s[clamp(x+int(tan(R()*3.-1.5)*9.)+int(tan(R()*3.-1.5)*9.)*1920,0,2073599)].xyz-.9,0.); // bloom out of the last frame
  c=mix(s[x].xyz,c,.4); for(int i=0;i<q*q;i++) if(px.x+i%q<1920) s[x+i%q+i/q*1920]=vec4(c,(1.45-length(px/1920.-vec2(.5,.28)))*smoothstep(32.,31.,b));
}
