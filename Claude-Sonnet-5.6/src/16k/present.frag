// MORPH/16k composite: bloom, light shafts, flashes and grade.
out vec4 o;

ivec2 dim(int k){return ivec2(1920>>k,1080>>k);}
int base(int k){int b=0;for(int i=1;i<k;i++)b+=(1920>>i)*(1080>>i);return b;}
vec4 tex(int k,ivec2 p){
  ivec2 d=dim(k);
  p=clamp(p,ivec2(0),d-1);
  return k==0?col[p.y*1920+p.x]:blm[base(k)+p.y*d.x+p.x];
}
vec4 lin(int k,vec2 uv){     // bilinear fetch from a storage-buffer image
  vec2 q=uv*vec2(dim(k))-.5,f=fract(q);
  ivec2 i=ivec2(floor(q));
  return mix(mix(tex(k,i),tex(k,i+ivec2(1,0)),f.x),mix(tex(k,i+ivec2(0,1)),tex(k,i+1),f.x),f.y);
}
vec3 aces(vec3 x){return clamp(x*(2.51*x+.03)/(x*(2.43*x+.59)+.14),0.,1.);}
void main(){
  vec2 uv=gl_FragCoord.xy/U.zw;
  float flash=hit(QUENCH,4.5)+hit(DIVE,4.)*.6+hit(37.5,4.)*.3+hit(WORD,6.)*.3+hit(57.5,3.)*.12;
  // depth of field: gather over the circle of confusion
  vec4 c0=lin(0,uv);
  vec3 c=c0.rgb;
  float n=1.;
  if(c0.a>.6)for(int i=1;i<40;i++){
    float r=sqrt(float(i)/40.)*c0.a,a=float(i)*2.39996;
    vec4 s=lin(0,uv+r*vec2(cos(a),sin(a))/vec2(1920,1080));
    float w=clamp(s.a-r+1.5,.15,1.);
    c+=s.rgb*w;
    n+=w;
  }
  c/=n;
  // lens fringe, stronger on impacts
  vec2 off=(uv-.5)*(.0015+.014*flash+.004*hit(QUENCH,1.));
  c.r+=lin(0,uv+off).r-c0.r;
  c.b+=lin(0,uv-off).b-c0.b;
  vec3 bloom=lin(1,uv).rgb*.25+lin(2,uv).rgb*.3+lin(3,uv).rgb*.3+lin(4,uv).rgb*.3+lin(5,uv).rgb*.35;
  c+=bloom*(.16+.3*flash);
  // light shafts from behind the word
  if(T>ANNEALED){
    vec2 p=uv,d=(vec2(.5,.6)-uv)/40.;
    vec3 rays=vec3(0);
    for(int i=0;i<36;i++){p+=d;rays+=lin(2,p).rgb*(1.-float(i)/36.);}
    c+=rays*.016*ss(ANNEALED,WORD,T);
  }
  c=aces(c*.95);
  c+=vec3(1.,.92,.82)*flash*flash*.8;
  vec2 v=uv-.5;
  // the diamond is born in a burst of light
  c+=vec3(1.,.95,.9)*hit(ANNEALED,4.)*1.5*exp(-dot(v,v)*9.);
  c*=1.-.55*dot(v,v);
  c=pow(c,vec3(1./2.2));
  c+=(hf(uint(gl_FragCoord.x)+uint(gl_FragCoord.y)*4099u+uint(T*60.)*1299721u)-.5)*.035;
  c*=ss(0.,.5,T)*(1.-ss(59.3,61.,T));
  o=vec4(c,1);
}
