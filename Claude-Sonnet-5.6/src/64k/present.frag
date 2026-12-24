// Composite: particles, background, bloom, streaks, lens and grade.
out vec4 o;

ivec2 dim(int k){return ivec2(1920>>k,1080>>k);}
int base(int k){int b=0;for(int i=1;i<k;i++)b+=(1920>>i)*(1080>>i);return b;}
vec3 tex(int k,ivec2 p){
  ivec2 n=dim(k<0?1:k==6?3:k);
  p=clamp(p,ivec2(0),n-1);
  if(k<0)return skb[p.y*960+p.x].rgb;
  if(k==0)return vec3(acc[p.y*1920+p.x].rgb)*LIGHT;
  return blm[base(k)+p.y*n.x+p.x].rgb;
}
vec3 lin(int k,vec2 uv){        // bilinear fetch (k=-1: the sky)
  vec2 q=uv*vec2(dim(k<0?1:k==6?3:k))-.5,f=fract(q);
  ivec2 i=ivec2(floor(q));
  return mix(mix(tex(k,i),tex(k,i+ivec2(1,0)),f.x),mix(tex(k,i+ivec2(0,1)),tex(k,i+1),f.x),f.y);
}
float hit(float t0,float k){return T>t0?exp(-(T-t0)*k):0.;}

void main(){
  vec2 uv=gl_FragCoord.xy/U.zw;
  float big=hit(A_DUST+BAR,2.6)+hit(A_GALAXY,4.)+hit(A_HOLE,3.)*.3+hit(A_WORD,3.2)*1.3+hit(A_ORDER,4.)*.5+hit(A_ONE,3.)*.3;
  float small=0.;
  if(T>=A_FORMS&&T<A_HOLE)small=exp(-mod(T-A_FORMS,BAR)*9.);
  if(T>=A_WORD&&T<A_WORD+6.*BEAT)small=exp(-mod(T-A_WORD,BEAT)*10.);
  // analogue faults while there is only noise
  vec2 x=uv;
  if(T<A_DUST+1.){
    float line=floor(uv.y*90.);
    x.x+=(step(.985,h13(ivec3(line,int(T*14.),3)))*(h13(ivec3(line,int(T*30.),7))-.5))*.06*(1.-ss(A_DUST,A_DUST+1.,T));
  }
  vec2 off=(x-.5)*(.0012+.016*big+.004*small);
  vec3 c=vec3(lin(0,x+off).r,lin(0,x).g,lin(0,x-off).b)+lin(-1,x);
  c+=(lin(1,x)*.3+lin(2,x)*.3+lin(3,x)*.28+lin(4,x)*.26+lin(5,x)*.3)*(.55+.2*big);
  c+=lin(6,x)*vec3(.2,.42,1.)*.03;                  // anamorphic streaks
  // a flash that is strongest in the middle
  c+=vec3(1.,.86,.8)*(big*big*.16*max(.75-length(uv-.5),0.)+small*small*.02);
  // filmic curve
  c=max(c,0.);
  c=clamp(c*(2.51*c+.03)/(c*(2.43*c+.59)+.14),0.,1.);
  vec2 v=uv-.5;
  c*=1.-.6*dot(v,v);
  c=pow(c,vec3(1./2.2));
  c+=(hf(uint(gl_FragCoord.x)+uint(gl_FragCoord.y)*4099u+uint(T*60.)*1299721u)-.5)*(T<A_DUST?.06:.028);
  c*=ss(0.,.15,T)*(1.-ss(61.6,62.9,T));
  o=vec4(c,1);
}
