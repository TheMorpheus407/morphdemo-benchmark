#version 120
uniform float T;
uniform float M;
uniform sampler2D TX;
const float W=6.28318530718;
const vec4 GLY[28]=vec4[28](
  vec4(0.00,0.00,0.00,3.00),
  vec4(0.00,3.00,1.00,1.50),
  vec4(1.00,1.50,2.00,3.00),
  vec4(2.00,3.00,2.00,0.00),
  vec4(3.00,0.00,4.00,0.00),
  vec4(4.00,0.00,4.50,0.60),
  vec4(4.50,0.60,4.50,2.40),
  vec4(4.50,2.40,4.00,3.00),
  vec4(4.00,3.00,3.00,3.00),
  vec4(3.00,3.00,2.50,2.40),
  vec4(2.50,2.40,2.50,0.60),
  vec4(2.50,0.60,3.00,0.00),
  vec4(5.00,0.00,5.00,3.00),
  vec4(5.00,3.00,6.40,3.00),
  vec4(6.40,3.00,7.00,2.50),
  vec4(7.00,2.50,7.00,1.70),
  vec4(7.00,1.70,6.40,1.20),
  vec4(6.40,1.20,5.00,1.20),
  vec4(6.10,1.20,7.00,0.00),
  vec4(7.50,0.00,7.50,3.00),
  vec4(7.50,3.00,8.90,3.00),
  vec4(8.90,3.00,9.50,2.50),
  vec4(9.50,2.50,9.50,1.70),
  vec4(9.50,1.70,8.90,1.10),
  vec4(8.90,1.10,7.50,1.10),
  vec4(10.00,0.00,10.00,3.00),
  vec4(12.00,0.00,12.00,3.00),
  vec4(10.00,1.50,12.00,1.50)
);
float h21(vec2 p){return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453123);}
float vn(vec2 p){
  vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);
  return mix(mix(h21(i),h21(i+vec2(1.,0.)),f.x),mix(h21(i+vec2(0.,1.)),h21(i+vec2(1.,1.)),f.x),f.y);
}
float fbm(vec2 p){
  float v=0.,a=.55;
  for(int i=0;i<4;i++){v+=a*vn(p);p=mat2(.8,.6,-.6,.8)*p*2.03+vec2(3.1,1.7);a*=.5;}
  return v;
}
float ss(float x){x=clamp(x,0.,1.);return x*x*(3.-2.*x);}
float kick(float t){
  if(t<20.)return 0.;
  float f=fract(t*1.6);
  float e=max(0.,1.-f*3.2);
  return e*e;
}
float segd(vec2 p,vec4 g){
  vec2 pa=p-g.xy,ba=g.zw-g.xy;
  float h=clamp(dot(pa,ba)/dot(ba,ba),0.,1.);
  return length(pa-ba*h);
}
void main(){
  if(M>0.5){gl_FragColor=vec4(texture2D(TX,gl_FragCoord.xy/vec2(1920.,1080.)).rgb,1.);return;}
  vec2 res=vec2(960.,540.);
  vec2 p=(gl_FragCoord.xy*2.-res)/res.y;
  float t=T;
  float s1=ss((t-14.)/6.);
  float s2=ss((t-39.)/6.);
  float kp=kick(t);
  float beat=fract(t*1.6);
  vec3 col=vec3(0.);
  /* ---- emergent turbulence ---- */
  if(s1<0.999){
    vec2 q=p*1.25;
    q+=0.38*vec2(sin(p.y*2.1+t*.45),cos(p.x*1.8-t*.35));
    q+=0.22*vec2(sin(q.y*3.2-t*.25),cos(q.x*2.7+t*.30));
    float n=fbm(q*1.5+vec2(0.,t*.08));
    float n2=fbm(q*2.6-vec2(t*.07,0.)+4.);
    float cha=smoothstep(.32,.82,n)*.85+smoothstep(.55,.92,n2)*.55;
    float sp=pow(h21(floor(p*vec2(76.,43.))+floor(t*9.)+3.),32.)*2.0;
    vec3 c1=vec3(.015,.04,.12)+vec3(.12,.34,.85)*cha*cha
           +vec3(.55,.16,.70)*smoothstep(.45,.95,n2)*(.4+.6*sin(t*1.1)*sin(t*1.1))
           +vec3(.85,.95,1.)*sp;
    c1*=smoothstep(0.,1.,t);
    col=mix(col,c1,s1<1.?1.:0.);
  }
  /* ---- blossoming polar structure ---- */
  if(s1>0.001){
    float r=length(p);
    float a=atan(p.y,p.x);
    float rot=t*.22;
    float pet=pow(.5+.5*cos(6.*a+rot*3.+1.4*sin(3.*a-rot*.7)),2.2);
    float pet2=pow(.5+.5*cos(12.*a-rot*2.5),3.);
    float rr=r*(1.+.16*pet)+.03*sin(6.*a+rot*2.);
    float rings=.5+.5*sin(rr*30.-t*2.0+2.4*pet);
    float fine=.5+.5*sin(rr*54.-t*3.2+14.*a);
    float core=exp(-9.*r*r);
    float glow=exp(-1.8*r);
    float wave=exp(-26.*abs(r-beat*1.35))*(1.-beat);
    float bloom=pet*(.3+.7*rings)+.26*pow(rings,3.)*fine+.45*pet2*smoothstep(.12,.9,r);
    bloom+=wave*.9+core*1.3;
    vec3 c2=mix(vec3(.06,.52,.95),vec3(.76,.22,.70),smoothstep(.15,.85,pet+.22*glow))
           *(0.26+0.72*bloom)*(.72+.5*kp)
           +vec3(.65,.95,1.)*core*.62+vec3(.65,.9,1.)*wave*.48;
    vec3 c3=mix(vec3(.12,.62,.98),vec3(1.,.72,.28),smoothstep(.08,.78,pet+.30*glow+.15*pet2))
           *(0.36+0.86*bloom)*(.78+.45*kp)
           +vec3(1.,.88,.60)*core*.88+vec3(1.,.95,.82)*wave*.50;
    c3+=vec3(1.,.68,.30)*pet2*pow(rings,2.)*.30*(1.-s2*.4);
    col=mix(col,c2,s1);
    col=mix(col,c3,s2);
  }
  col*=0.86+0.14*(1.-min(1.,dot(p,p)*.22));
  /* ---- MORPH lettering & dimmed band ---- */
  float tc=ss((t-43.5)/3.)*(1.-ss((t-57.)/2.8));
  if(tc>0.001){
    float S=.16;
    vec2 pt=vec2(p.x/S+6.,p.y/S+1.5);
    float d=1e9;
    for(int i=0;i<28;i++){
      vec4 g=GLY[i];
      d=min(d,segd(pt,g));
    }
    float band=(1.-smoothstep(.10,.34,abs(p.y)))*(1.-smoothstep(.82,1.16,abs(p.x)));
    col*=1.-.86*tc*band;
    float fill=1.-smoothstep(.085,.155,d);
    float gl=exp(-d*3.8);
    col+=tc*(fill*vec3(1.05,.82,.42)*1.15+gl*vec3(1.,.52,.16)*.30);
  }
  col*=1.-smoothstep(57.5,60.,T);
  col*=0.90;
  col*=smoothstep(0.,.8,T);
  col=pow(max(col,vec3(0.)),vec3(.88));
  gl_FragColor=vec4(col,1.);
}
