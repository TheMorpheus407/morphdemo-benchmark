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
  for(int i=0;i<4;i++){v+=a*vn(p);p=mat2(.8,.6,-.6,.8)*p*2.03+vec2(2.7,1.3);a*=.5;}
  return v;
}
float ss(float x){x=clamp(x,0.,1.);return x*x*(3.-2.*x);}
float kick(float t){
  if(t<20.)return 0.;
  float f=fract(t*1.8);
  float e=max(0.,1.-f*3.4);
  return e*e;
}
float segd(vec2 p,vec4 g){
  vec2 pa=p-g.xy,ba=g.zw-g.xy;
  float h=clamp(dot(pa,ba)/dot(ba,ba),0.,1.);
  return length(pa-ba*h);
}
void main(){
  /* ---------- full-resolution composite pass ---------- */
  if(M>0.5){
    vec2 uv=gl_FragCoord.xy/vec2(1920.,1080.);
    vec2 p=(gl_FragCoord.xy*2.-vec2(1920.,1080.))/1080.;
    vec2 cd=p*.0011;
    vec3 col;
    col.r=texture2D(TX,uv+cd).r;
    col.g=texture2D(TX,uv).g;
    col.b=texture2D(TX,uv-cd).b;
    col*=0.78+0.22*(1.-min(1.,dot(p,p)*.24));
    col+=(h21(gl_FragCoord.xy+fract(T)*91.)-.5)*.018;
    float tc=ss((T-44.5)/2.8)*(1.-ss((T-57.5)/2.5));
    if(tc>0.001){
      float band=(1.-smoothstep(.10,.36,abs(p.y)))*(1.-smoothstep(.92,1.25,abs(p.x)));
      col*=1.-.88*tc*band;
      vec2 pt=vec2(p.x/.155+6.,p.y/.155+1.5);
      float d=1e9;
      for(int i=0;i<28;i++){
        vec4 g=GLY[i];
        d=min(d,segd(pt,g));
      }
      float fill=1.-smoothstep(.070,.140,d);
      float glow=exp(-d*3.6);
      vec3 tcol=mix(vec3(1.,.66,.20),vec3(1.,.96,.78),smoothstep(.11,.015,d));
      col+=tc*(fill*tcol*1.15+glow*vec3(1.,.55,.15)*.32);
      float lineM=smoothstep(.008,.0,abs(abs(p.y)-.315))*smoothstep(1.10,.92,abs(p.x));
      float dia=abs(p.x)-1.14;
      col+=tc*vec3(1.,.78,.34)*(lineM*.38+lineM*smoothstep(.03,.0,abs(dia))*.8);
    }
    col*=1.-smoothstep(57.5,60.,T);
    col*=smoothstep(0.,.8,T);
    gl_FragColor=vec4(pow(max(col,vec3(0.)),vec3(.90)),1.);
    return;
  }
  /* ---------- scene pass (960x540 FBO) ---------- */
  vec2 res=vec2(960.,540.);
  vec2 p=(gl_FragCoord.xy*2.-res)/res.y;
  float t=T;
  float s1=ss((t-14.)/6.);
  float s2=ss((t-38.5)/6.);
  float kp=kick(t);
  float beat=fract(t*1.8);
  vec3 col=vec3(0.);
  /* embers, smoke and furnace turbulence */
  if(s1<0.999){
    vec2 q=p*1.35;
    q+=0.36*vec2(sin(q.y*2.4+t*.55),cos(q.x*2.1-t*.45));
    q+=0.18*vec2(sin(q.y*4.7+t*.30),sin(q.x*4.1-t*.35));
    float n=fbm(q*1.5+vec2(0.,-t*.06));
    float n2=fbm(q*2.6+vec2(t*.07,2.));
    float fire=pow(smoothstep(.42,.85,n),2.2);
    float smoke=smoothstep(.2,.9,n2);
    vec2 sp=p*vec2(38.,21.);
    sp.y-=t*1.25;
    vec2 gi=floor(sp),gf=fract(sp)-.5;
    float h=h21(gi),h2=h21(gi+17.);
    vec2 off=(vec2(h2,h)-.5)*.6+vec2(0.,sin(t*1.5+h*20.)*.1);
    float em=step(.80,h2)*smoothstep(.075,.0,length(gf-off));
    em+=step(.94,h)*smoothstep(.16,.0,length(gf-off))*.5;
    em*=.6+.4*sin(t*3.+h*30.);
    float flick=.72+.28*sin(t*1.3+sin(t*.8)*2.);
    vec3 c1=vec3(.035,.008,.006)
         +vec3(.55,.09,.03)*smoke*.35
         +vec3(1.,.24,.03)*fire*.85*flick
         +vec3(1.,.72,.20)*pow(fire,2.)*.7*flick
         +vec3(1.,.55,.12)*em*1.25;
    col=c1*smoothstep(0.,1.,t)*1.05;
  }
  /* astrolabe / forge wheel -> solar rose */
  if(s1>0.001){
    float r=length(p);
    float a=atan(p.y,p.x);
    float ang=a+t*.22;
    float pet12=pow(.5+.5*cos(12.*ang+1.2*sin(6.*ang+t*.7)),2.5);
    float pet24=pow(.5+.5*cos(24.*ang-3.*t),1.5);
    float rr=r*(1.+.10*cos(12.*ang));
    float ringLine=smoothstep(.11,.0,abs(fract(rr*7.-t*.25)-.5));
    float ringLine2=smoothstep(.075,.0,abs(fract(rr*15.+t*.32+.5*sin(6.*ang))-.5));
    float spikes=pow(.5+.5*cos(12.*ang+3.*sin(4.*ang-t*.4)),8.);
    float fine=.5+.5*sin(rr*52.-t*2.1+24.*ang);
    float core=exp(-11.*r*r);
    float wave=exp(-28.*abs(r-beat*1.35))*(1.-beat);
    float bloom=pet12*(.35+.65*smoothstep(.55,.95,.5+.5*sin(rr*30.-t*2.3)))
              +.45*ringLine+.22*ringLine2+.35*spikes
              +.25*fine*smoothstep(.2,.9,r)+core*1.4+wave*.8;
    vec3 c2=mix(vec3(.05,.25,.65),vec3(1.,.42,.06),smoothstep(.15,.85,pet12+.3*ringLine+.2*spikes))
           *(0.24+.80*bloom)*(.72+.55*kp)
           +vec3(1.,.62,.15)*ringLine*.52+vec3(.4,.75,1.)*core*.32+vec3(1.,.85,.55)*wave*.5;
    /* resolution: celestial rose window */
    float ang3=a-t*.12;
    float pet12b=pow(.5+.5*cos(12.*ang3+.9*sin(4.*ang3+t*.25)),2.2);
    float pet6b=pow(.5+.5*cos(6.*ang3-t*.35),3.);
    float star=pow(.5+.5*cos(24.*ang3+1.5*sin(12.*ang3)),10.);
    float rr3=r*(1.+.12*pet12b+.05*sin(6.*ang3));
    float ringA=smoothstep(.12,.0,abs(fract(rr3*6.-t*.18)-.5));
    float ringB=smoothstep(.085,.0,abs(fract(rr3*13.+t*.26+.4*sin(6.*ang3))-.5));
    float petalWave=.5+.5*sin(rr3*34.-t*1.8+2.5*pet12b);
    float core3=exp(-9.*r*r);
    float halo=exp(-1.7*r);
    float bloom3=pet12b*(.4+.6*petalWave)+.35*star+.35*ringA+.25*ringB
               +.30*pet6b*petalWave+core3*1.5+wave*.85;
    vec3 c3=mix(vec3(.06,.35,.85),vec3(1.,.63,.15),smoothstep(.05,.72,pet12b+.28*ringA+.22*halo))
           *(0.38+.95*bloom3)*(.78+.52*kp)
           +vec3(1.,.9,.62)*core3*1.0+vec3(1.,.92,.78)*wave*.55;
    c3+=vec3(1.,.72,.25)*star*pow(petalWave,2.)*.42;
    col=mix(col,c2,s1);
    col=mix(col,c3,s2);
  }
  gl_FragColor=vec4(max(col,vec3(0.)),1.);
}
