layout(local_size_x=64) in;
layout(std430,binding=0) buffer SB{vec2 s[];};
const int N=3014656; float t,b;
vec2 pan(float x){ return .5+.42*sin(vec2(x,x+PI)); }
float nz(float x){ return r1(x)-.5; }
vec2 noise(float x){ return vec2(r1(x),r1(x+.37))-.5; }
float vn(float x,float k){ float i=floor(x),f=x-i; i=mod(i,4096.)+k*17.3; return mix(r1(i),r1(i+1.),f*f*(3.-2.*f))-.5; } // smooth noise, lowpassed at its own rate
float st(int n){ return 41.2034*exp2(float(n)/12.); } // semitones above E1
int chd(float x){ int i=int(x); return i<14?0:i<22?(i-14)/2:i<24?1:i==24?1:i==25?3:2; }
int cn(int c,int j){ return int[](0,3,7,10,14, 8,12,15,19,22, 3,7,10,14,17, -2,2,5,7,12)[c*5+j]; }
int rt(int c){ return int[](0,8,3,-2)[c]; }
int mel(int k){ k=k>=64&&k<88?k-64:k>=96&&k<112?k-72:-1; return k<0?0:int[](7,7,10,7,3,3,2,3,7,7,10,14,10,10,7,5,5,5,7,10,12,12,10,14, 15,15,14,12,14,14,10,14,15,15,15,19,22,22,22,22)[k]; }
float kick(float u){ return sin(TAU*(47.*u+6.8*(1.-exp(-u*34.))))*exp(-u*6.5)*min(u*900.,1.)+.25*nz(u)*exp(-u*180.); }
vec2 saw(float f,float u,float c,int n,vec2 ph){ vec2 o=vec2(0); for(int h=1;h<=n;h++){ float k=float(h); o+=sin(TAU*f*k*u+ph*k)*exp(-k*c)/k; } return o; }
void main(){
  int i=int(gl_GlobalInvocationID.x);
  if(pass>0){
    vec2 w=vec2(0); int n=pass<2?40:360; float sp=pass<2?97.:430.;
    for(int k=1;k<n;k++){ vec2 q=fract(float(k)*vec2(.754877,.569840)); ivec2 lo=ivec2(N*pass),d=max(i+N*pass-ivec2((float(k)+q)*sp),lo); vec2 x=vec2(s[d.x].x,s[d.y].y);
      if(pass>1&&k>60){ ivec2 e=max(d-5,lo); x=(x+vec2(s[e.x].x,s[e.y].y))*.5; } w+=x*sign(fract(q.yx*7.)-.5)*(pass<2?.18:exp(-float(k)*.0135)); }
    if(pass<2) s[i+N*2]=w+s[i+N]*.3; else s[i]=tanh((s[i]+w*.17)*1.15)*.95;
    return; }
  t=float(i)/48000.; b=t/2.; float bt=fract(b*4.)*.5,x16=b*16.; vec2 o=vec2(0),w=vec2(0); int c=chd(b); 
  float kon=(b>=10.&&b<13.5&&fract(b*2.)<.5||b>=14.&&b<21.75||b>=24.&&b<28.)?1.:0., sc=b>=14.&&b<22.||b>=24.&&b<28.?1.-.75*exp(-bt*7.5):1.;
  // [static] television hiss, 50 Hz hum and crackle, peeled away by a falling filter
  { float a=ss(0.,.02,b)*ss(3.2,.8,b); w+=noise(t)*.30*a*ss(2.2,.6,b); o+=noise(t*1.1)*.32*a*ss(1.6,.6,b); o+=a*.05*(sin(TAU*50.*t)+.6*sin(TAU*150.*t)+.35*sin(TAU*350.*t)); float e=floor(t*37.); o+=a*step(.86,r1(e*.31))*noise(t*.7)*.5*exp(-fract(t*37.)*9.); }
  // [wind] octave bands of smooth noise with a wandering resonance
  { float a=ss(.7,2.2,b)*ss(7.,5.,b)+.10*ss(6.,8.,b)*ss(14.,12.,b)+2.2*ss(21.9,22.3,b)*ss(24.05,23.8,b); if(a>0.) for(int k=0;k<7;k++){ float f=180.*exp2(float(k)*.85),z=2.6+2.1*sin(t*.43)+1.4*sin(t*.97+1.)+(b>22.?(b-22.)*1.6:0.); w+=a*.19*exp(-pow((float(k)-z)*.75,2.))*vec2(vn(t*f*2.,float(k)),vn(t*f*2.,float(k)+40.)); } }
  // [drone] first hint of pitch
  w+=.05*ss(2.,6.,b)*ss(14.,13.,b)*(sin(TAU*st(0)*2.*t+vec2(0,1))+.5*sin(TAU*st(7)*2.*t+vec2(1,0)))*(.7+.3*sin(t*.9));
  o+=.10*ss(3.,6.,b)*ss(13.9,13.2,b)*sin(TAU*st(0)*t);
  // [grains] random clicks that fall into step
  { float n=ss(9.5,4.,b),e0=floor(x16); for(int j=0;j<12;j++){ float e=e0-float(j)+3.,r=r1(e*.713),u=(x16-e-(r*7.-3.5)*n)*.125; if(u>0.&&u<t&&e>18.&&b<14.&&r1(e*.29)<ss(0.,4.,b)){ float f=1700.+6500.*r1(e*.17); w+=pan(e*2.3)*(.07+.10*r)*(sin(TAU*f*u)*n+nz(float(i)*.0013+e)*(1.-.5*n))*exp(-u*mix(110.,16.,r*n)); } } }
  // [plate] every figure strikes the plate and adds one tone to the chord
  for(int j=0;j<8;j++){ float u=t-12.-2.*float(j); if(u>0.&&b<24.){ int q=int[](24,31,27,34,38,41,36,43)[j]; float f=st(q),a=0.; for(int h=0;h<8;h++){ float m=float[](1.,2.5,4.,5.,6.5,8.5,9.,13.)[h]; a+=sin(TAU*f*m*u*(1.+.0015*exp(-u*8.)))*exp(-u*(.7+1.1*float(h)))/(1.+1.1*float(h)); } 
     w+=pan(float(j)*2.)*.22*a*min(u*500.,1.)+noise(t*.8)*.10*exp(-u*30.); float g=ss(0.,.8,u)*ss(14.3,13.7,b); w+=pan(float(j)*2.+1.)*.055*g*sin(TAU*f*u+.6*sin(u*4.7)*.1); o+=.30*sin(TAU*(52.*u+4.*(1.-exp(-u*18.))))*exp(-u*4.)*step(b,14.); } }
  // [kick]
  o+=.62*kon*kick(bt);
  // [clap] and snare roll
  { float h=fract(b*2.+.5)*1.,g=b>=15.&&b<21.75||b>=24.&&b<28.?1.:0.; w+=g*noise(t*1.7)*.58*(exp(-h*20.)+.5*exp(-abs(h-.012)*300.))*ss(0.,.001,h); float r=b>=13.&&b<14.?fract(b*16.)*.125:b>=23.&&b<24.?fract(b*(b<23.5?16.:32.))*(b<23.5?.125:.0625):9.; w+=noise(t*1.3)*.22*exp(-r*30.)*(b<14.?ss(13.,14.,b):ss(22.8,24.,b)); }
  // [hats] sand shaker
  { float g=.5*ss(8.,10.,b)*step(b,13.75)+(b>=14.&&b<21.75?1.:0.)+(b>=25.&&b<28.?.7:0.); float u=fract(x16)*.125,e=floor(x16); w+=g*noise(t*1.9)*(.15+.15*step(.5,fract(e*.25+.25)))*exp(-u*(34.+20.*r1(e)))*pan(e*.8); u=fract(b*4.+.5)*.5; if(b>=14.) o+=g*noise(t*2.3)*.30*exp(-u*13.); }
  // [bass] saw with an opening filter
  if(b>=14.&&b<22.||b>=24.&&b<30.){ float e=floor(b*8.),u=(b*8.-e)*.25,g=b<24.?1.:.8; float f=st(rt(c)); f*=b<22.&&mod(e,8.)==7.?2.:1.; float env=b<22.?exp(-u*4.):.8; o+=g*sc*(.21*sin(TAU*f*t)+.10*saw(f*2.,t,mix(.55,.16,env*ss(13.,20.,b)),16,vec2(0,.1)))*(b<22.?.35+.65*exp(-u*3.):1.)*min(u*200.,1.)*ss(30.,27.,b); }
  // [pad] five-note supersaw
  { float g=ss(13.9,14.05,b)*(1.-.75*ss(21.9,22.1,b)*ss(24.,23.95,b))*ss(31.,28.,b); if(g>0.) for(int j=0;j<5;j++) for(int d=0;d<3;d++){ float f=st(cn(c,j)+24)*(1.+.0035*float(d-1)); w+=g*sc*.036*saw(f,t,mix(.42,.10,ss(14.,21.,b)*step(b,22.)+ss(23.9,24.,b)*ss(31.,26.,b)),18,vec2(j*2+d*3,j*5-d*2)); } }
  // [arp] plucks with a dotted echo
  if(b>=14.&&b<22.||b>=24.&&b<29.) for(int q=0;q<3;q++) for(int j=0;j<3;j++){ float e=floor(x16)-float(j)-float(q)*3.,u=(x16-e)*.125; if(e<224.||u<0.||(e>=352.&&e<384.)) continue; int k=int(mod(e,16.)),p=int[](0,2,4,1,3,4,2,3,0,2,4,1,4,3,2,4)[k]; float f=st(cn(chd(e/16.),p)+36+(k==5||k==12?12:0)); 
     w+=.15*pow(.45,float(q))*pan(e*1.7+float(q)*2.5)*saw(f,u,.10+u*2.6,14,vec2(0,.3))*exp(-u*5.)*min(u*400.,1.)*(.6+.4*sc)*ss(29.,27.,b); }
  // [lead] melody, one entry per beat, equal neighbours are tied
  { int m=int(floor(b*4.)),q=mel(m); if(q>0){ int a=m; for(int h=0;h<7;h++) if(mel(a-1)==q) a--; float u=(b*4.-float(a))*.5,f=st(q+36),g=mel(m+1)==q?1.:ss(.5,.43,fract(b*4.)*.5),v=u+.0011*sin(u*33.)*ss(.15,.6,u);
     w+=g*.062*min(u*60.,1.)*(sin(TAU*f*v)+.45*sin(TAU*f*2.*v)+.30*sin(TAU*f*3.*v+.5)+.16*sin(TAU*f*5.*v)+.10*sin(TAU*f*7.*v))*vec2(1,.92)*exp(-u*.5); } }
  // [final] pure tones : the chord reduced to octaves and fifths
  { float g=ss(25.95,26.05,b); if(g>0.){ float u=t-52.; for(int j=0;j<6;j++){ float f=st(int[](15,27,34,39,43,51)[j]); w+=g*.040*sin(TAU*f*u+vec2(0,j))*(1.+.12*sin(u*(.7+float(j)*.23)))*ss(31.,j<2?29.5:28.5,b); } for(int j=0;j<3;j++){ float v=u-4.-1.*float(j); if(v>0.) w+=pan(float(j)*3.)*.10*sin(TAU*st(int[](51,58,63)[j])*v)*exp(-v*1.2); } } }
  // [fx] impacts, risers, tail of the storm
  { float h[5]=float[](6.,14.,22.,24.,26.); for(int j=0;j<5;j++){ float u=t-h[j]*2.; if(u>0.&&u<8.){ float g=j==1||j==3?1.:j==2?1.1:.55; w+=g*noise(t*.9)*.42*exp(-u*2.1); o+=g*.34*sin(TAU*(33.*u+7.*(1.-exp(-u*5.))))*exp(-u*1.5); } } 
    float r=max(ss(12.,14.,b)*step(b,14.),ss(22.3,24.,b)*step(b,24.)); w+=noise(t*.71)*.30*r*r*r; if(b>22.&&b<24.) for(int k=0;k<8;k++){ float f=110.*exp2(float(k)*.75+(b-22.)*.9),m=(float(k)*.75+(b-22.)*.9)/6.5; w+=.030*r*sin(TAU*110.*exp2(float(k)*.75)*2./(.9*log(2.))*exp2((b-22.)*.9)+vec2(k,k*2))*sin(PI*min(m,1.)); } }
  // [end]
  float fd=ss(31.,30.3,b); s[i]=(o+w)*fd; s[i+N]=w*fd;
}
