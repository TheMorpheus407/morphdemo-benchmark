layout(location=2) uniform int pass;
layout(location=0) in vec2 uv; layout(location=1) in vec3 wp; layout(location=2) in vec3 nn; layout(location=3) flat in vec4 inf; layout(location=4) in vec2 lq; layout(location=5) flat in vec3 pc;
layout(location=0,index=0) out vec4 o; layout(location=0,index=1) out vec4 k;
void main(){
  int id=int(inf.x); bool st=id==2047; vec4 c=texture(PT,uv*.5+.5); bool own=int(texelFetch(IT,ivec2((uv+1.)*1024.),0).x)==id;
  if(st&&(!own||B<18.&&length(uv)>(B-8.)*.2)) discard;
  // a random polygon in flight that morphs into the exact shape of its pane
  float e=9.; for(int i=0;i<5;i++){ float a=(float(i)+.7*r1(inf.x*.37+float(i)))*1.2566; e=min(e,.42+.5*r1(inf.x*.91+float(i)*3.1)-dot(lq,vec2(cos(a),sin(a)))); }
  e=mix(e*.06,own?c.w:-.02,ss(.55,.98,inf.y)); if(!st&&e<0.) discard;
  float a=st?0.:ss(.0004,mix(.0012,.0035,inf.y),e); vec3 g=pc*(.75+.5*r1(inf.x*.77)); vec2 w=mix(lq*.1+inf.x,uv,inf.y);
  g*=.8+.2*sin(w.x*90.+3.*sin(w.y*37.+inf.x))*sin(w.y*70.+inf.x); // streaks in the glass
  if(id>1023&&B>20.) g*=1.+2.2*exp(-pow((uv.x+1.3-fract(B)*3.4)*5.,2.)); // a glint runs over the word on every bell
  if(pass==0){ if(any(greaterThan(abs(nn.xy),vec2(1.01))))discard; o=vec4(mix(vec3(.02),g*1.3,a),nn.z); k=vec4(0); return; }
  vec3 ro; mat3 M; float f; camera(ro,M,f); vec3 v=normalize(ro-wp),n=normalize(nn); float d=length(ro-wp); gl_FragDepth=d/100.;
  if(st){ o=vec4(avg()*.01+.002,1); k=vec4(0); return; }
  n=normalize(n+.12*sin(vec3(lq*5.+inf.x,lq.x*7.))*(1.-inf.y)); // slightly wavy surface
  vec3 L=sun(wp-LD*.05,0.); float ph=.07+1.3*pow(max(dot(v,LD),0.),5.),x=1.-inf.y;
  vec3 h=normalize(v-LD); float s=abs(dot(n,h)),sp=pow(s,600.)*60.+pow(s,40.)*.5,fr=.04+.9*pow(1.-abs(dot(n,v)),5.),rim=ss(.007,.0,e)*x;
  o=vec4(g*L*ph*(1.+inf.z*4.)*a+L*sp*x+rim*(L*.5+g*.05)+(g*inf.z+g*g*sky(uv)*1.9*(1.-OP)*inf.y)*a+fr*x*(avg()*.10+vec3(.01,.014,.025)),1.); k=vec4(mix(vec3(0.),g*mix(1.3,1.9,inf.y),a),1.); k.xyz=mix(k.xyz,vec3(.5),rim*.5)*(1.-fr*x*.7);
}
