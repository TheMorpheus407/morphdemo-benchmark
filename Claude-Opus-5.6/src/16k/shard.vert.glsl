layout(location=2) uniform int pass;
out gl_PerVertex{vec4 gl_Position;};
layout(location=0) out vec2 uv; layout(location=1) out vec3 wp; layout(location=2) out vec3 nn; layout(location=3) flat out vec4 inf; layout(location=4) out vec2 lq; layout(location=5) flat out vec3 pc;
mat3 rod(vec3 a,float t){ float c=cos(t),s=sin(t); vec3 k=a*(1.-c); return mat3(k.x*a+vec3(c,a.z*s,-a.y*s),k.y*a+vec3(-a.z*s,c,a.x*s),k.z*a+vec3(a.y*s,-a.x*s,c)); }
void main(){
  int i=gl_InstanceID; vec4 b=vec4(bb[i])/1024.-1.; vec2 c=(b.xy+b.zw)*.5,h=(b.zw-b.xy)*.5+.003; float fi=float(i);
  if(b.z<b.x||i==2046){ gl_Position=vec4(9); return; }
  vec2 v=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.,l; lq=v; pc=intBitsToFloat(bb[2048+i].xyz); int g=i<20?0:i<420?1:i<640?2:i<1060?3:i<1100?4:i<1800?5:6; float ring=float[](0.,1.,2.,2.,3.,3.,4.)[g]; 
  vec3 h3=vec3(r1(fi*.731+.1),r1(fi*.317+.2),r1(fi*.553+.3));
  // order of this piece : 0 = drifting, 1 = in place.  each ring lands on a bar line
  float o=0.,land; 
  if(B<18.2){ land=9.+ring; float k=clamp((B-land+1.1-.4*h3.x)/(1.1-.4*h3.x),0.,1.); o=k*k*k*(1.-ss(18.,18.6,B)); if(i==2047) o=1.; }
  else { land=20.; float k=clamp((B-18.6-.5*h3.x)/(1.4-.5*h3.x),0.,1.); o=k*k*k; if(i==2047) o=1.; }
  float show=i==2047?1.:step(h3.y*h3.z*1.3,.004+.10*ss(.5,3.5,B)+1.4*ss(3.5,7.5,B)*ss(3.5,7.5,B)); if(show<1.){ gl_Position=vec4(9); return; }
  h=mix(vec2(.045+.05*h3.x*h3.x),h,o); l=v*h;
  // ring rotation in the full window
  float x=max((min(B,18.)-14.)*4.,0.),st=floor(x)+ss(0.,.45,fract(x)); float al=B<18.2?st*float[](PI/3.,-PI/6.,0.,PI/12.,0.,-PI/12.,0.)[g]:0.; if(i==2047)al=0.; mat2 ra=mat2(cos(al),sin(al),-sin(al),cos(al));
  c=ra*c; l=ra*l;
  float f=1.-o; vec3 X=normalize(cross(LD,vec3(0,1,0))),Y=cross(X,LD); float rho=.5+4.2*sqrt(h3.y),ph=6.2832*h3.z+(T*.12+3.*ss(4.,9.,B)*(B-4.)*.35)/(.6+rho*.3),s=mix(1.2,12.5,fract(h3.x+.02*T*(1.-ss(7.,9.,B))));
  vec3 fp=WC+LD*s+(X*cos(ph)+Y*sin(ph))*rho*min(1.,.25+s*.2)+.35*sin(T*(.2+h3)+h3.zxy*9.); fp.x=clamp(fp.x,-3.7,3.7); fp.y=max(fp.y,.15);
  if(B>18.) fp=mix(vec3(c*WR*(1.2+2.*h3.x),0.)+WC-vec3(0,0,1.+8.*h3.y*h3.y),fp,ss(18.2,20.,B)*.5);
  vec3 ax=normalize(h3-.5); mat3 R=rod(ax,f*(T*(.6+2.2*h3.z)+h3.x*40.));
  vec3 home=WC+vec3(c*WR,0.); wp=mix(fp,home,o)+R*vec3(l*WR,0.); if(i==2047)wp.z+=.02; nn=R*vec3(0,0,1); uv=(b.xy+b.zw)*.5+v*h; 
  inf=vec4(fi,o,exp(-max(B-land,0.)*4.)*step(land,B)*step(i,2046),0.);
  // the glass pings of the soundtrack : the same events make a few panes flash
  float od=ss(6.,12.,B); for(int j=0;j<14;j++){ float e=floor(B*16.)-float(j)+2.,q=(B*16.-e-(r1(e*.713)*3.-1.5)*(1.-od))*.15625; if(q>0.&&B<18.&&i<2046&&r1(e*.291)<mix(.18,1.,ss(0.,7.,B))*mix(1.,.6,od)&&fract(h3.z*7.+e*.618)<.05) inf.z+=1.6*exp(-q*5.); }
  if(pass==0){ // into the light map atlas
    float t=(WC.z-wp.z)/-LD.z; vec2 q=((wp-LD*t).xy-WC.xy)/WR; int k=i==2047?0:1+i%3; inf.w=float(k); gl_Position=vec4(q*.49+vec2(k&1,k>>1)-.5,clamp(t/30.,0.,1.)*2.-1.,1.); nn=vec3(q,t); }
  else { vec3 ro; mat3 M; float z; camera(ro,M,z); vec3 d=(wp-ro)*M; gl_Position=vec4(d.x*z*.5625,d.y*z,d.z*.5,d.z); }
}
