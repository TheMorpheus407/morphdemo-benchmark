// MORPH/4k display: palettes by act, relief lighting of the trail map, wide
// glow, beat sparks, the glowing word and the fades.
out vec4 o;
vec4 S(vec2 q){
  ivec2 p=ivec2(floor(q));
  vec2 f=fract(q);
  return mix(mix(tr[I(p)],tr[I(p+ivec2(1,0))],f.x),mix(tr[I(p+ivec2(0,1))],tr[I(p+ivec2(1,1))],f.x),f.y);
}
vec3 E(vec3 x){return 1.-exp(-x*mix(.09,.13,ss(1.,15.,T)));}
vec3 pal(float k){
  // hue, spread, saturation: ice / life / crystal / gold
  vec3 p=mix(mix(mix(vec3(4,.2,.45),vec3(2.9,2,.95),ss(14.,18.,T)),vec3(2.3,.9,.8),ss(31.,33.,T)),vec3(6.6,.25,.85),ss(47.,51.,T));
  return mix(vec3(1),.5+.5*cos(p.x+k*p.y+vec3(0,4.2,2.1)),p.z);
}
void main(){
  float k=kick(T);
  vec2 uv=(gl_FragCoord.xy-.5*U.zw)/U.w;
  // camera: push in on the chaos, turn the mandala, settle on the word
  float zm=(mix(.45,.96,ss(0.,30.,T))-.14*(ss(32.,36.,T)-ss(44.,48.,T)))*(1.-.035*k-.1*ss(48.,62.,T));
  float an=ss(33.,45.,T)*(1.-ss(44.,45.9,T))*(T-33.)*.05;
  vec2 q=mat2(cos(an),sin(an),-sin(an),cos(an))*uv*1080.*zm+vec2(960,540);
  vec4 s=S(q);
  vec3 v=E(s.xyz);
  float h=v.x+v.y+v.z;
  vec3 n=normalize(vec3(-dFdx(h)*4.,-dFdy(h)*4.,1.));
  vec3 base=v.x*pal(0.)+v.y*pal(1.)+v.z*pal(2.);
  vec3 L=normalize(vec3(cos(T*.3),.7,.8));
  float dif=max(dot(n,L),0.);
  float spec=pow(max(reflect(-L,n).z,0.),24.)*ss(.05,.5,h);
  vec3 col=base*(.25+.95*dif*dif)+spec*.55*mix(vec3(1),base,.35);
  // glow gathered from a golden-angle disc
  float jit=R(uint(gl_FragCoord.x)+uint(gl_FragCoord.y)*7919u+uint(T*60.)*104729u);
  vec3 g=vec3(0);
  for(int i=0;i<14;i++){
    float r=sqrt(float(i)+jit)*9.,a=float(i)*2.4+jit*6.28;
    g+=E(tr[I(ivec2(q+r*vec2(cos(a),sin(a))))].xyz);
  }
  col+=(g.x*pal(0.)+g.y*pal(1.)+g.z*pal(2.))*(.035+.02*k);
  // every arpeggio note drops a ripple on the culture
  if(T>24.&&T<58.)for(int j=0;j<6;j++){
    int st=int(T*8.)-j;
    float age=T*8.-float(st);
    uint hh=uint(st)*31u+11u;
    float d=length(uv-(vec2(R(hh),R(hh+1u))-.5)*vec2(1.5,.8))-.025*age;
    col+=base*exp(-d*d*9000.-age*.6)*1.4;
  }
  // the word glows through once the organism has spelled it
  col+=exp(-s.w*s.w*30.)*ss(49.,55.,T)*vec3(1,.7,.3)*(.3+.5*k+.4*step(58.,T)*exp(58.-T));
  // shockwaves on the section boundaries
  for(int j=0;j<4;j++){
    float dt=T-float[](16.,32.,50.,58.)[j];
    if(dt>0.)col+=pal(2.)*.35*exp(-dt*4.-abs(length(uv)-dt*1.6)*9.);
  }
  col+=vec3(.01,.012,.022)*(1.2-dot(uv,uv));
  col*=(1.-.32*dot(uv,uv))*ss(0.,2.,T)*(1.-ss(60.,61.8,T));
  col=pow(col/(1.+col*.35),vec3(1.08));
  // grain: the noise everything starts from
  o=vec4(col+(jit-.5)*mix(.22,.025,ss(1.,15.,T))*ss(0.,2.,T),1);
}
