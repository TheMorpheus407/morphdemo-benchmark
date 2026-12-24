layout(local_size_x=64) in;
layout(location=2) uniform int pass; // 0 dry + send, 1 diffusion, 2 late reverb + master
layout(std430,binding=0) buffer SB{vec2 s[];};
const int N=2949120; const float TAU=6.2831853;
float t,b;
vec2 pan(float x){ return .5+.45*sin(vec2(x,x+3.1416)); }
vec2 noise(float x){ return vec2(r1(x),r1(x+.37))-.5; }
// harmony : one chord per bar, root in semitones above D + quality
int root(int k){ return int[](0,0,0,0, 0,0,8,10, 0,8,3,10, 5,0,8,3, 10,7,7,7, 0,5,0,0)[clamp(k,0,23)]; }
int third(int k){ return int[](3,3,3,3, 3,3,4,4, 3,4,4,4, 3,3,4,4, 4,4,5,4, 4,4,4,4)[clamp(k,0,23)]; }
float tone(int k,int j){ int iv=j==0?0:j==1?third(k):7; return 146.832*exp2(float((root(k)+iv)%12)/12.); } // close voicing inside one octave from D3
float env(float u,float a,float d){ return u<0.?0.:min(u/a,1.)*exp(-max(u-a,0.)*d); }
float organ(float f,float u){ float o=0.; for(int h=0;h<12;h++){ float m=float[](.5,1.,1.5,2.,3.,4.,5.,6.,8.,10.,12.,16.)[h],a=float[](.35,1.,.22,.8,.5,.55,.25,.35,.34,.16,.24,.18)[h]; o+=a*sin(TAU*f*m*(u+.0004*float(h)*sin(u*5.3+float(h)))+float(h)*float(h)); } return o; }
float bell(float f,float u){ float o=0.; for(int h=0;h<9;h++){ float m=float[](.5,1.,1.19,1.5,2.,2.52,3.01,4.1,5.3)[h]; o+=sin(TAU*f*m*u+float(h))*exp(-u*(.35+.55*float(h)))/(1.+.35*float(h)); } return u<0.?0.:o*min(u*900.,1.); }
void main(){
  int i=int(gl_GlobalInvocationID.x);
  if(pass>0){
    vec2 w=vec2(0); int n=pass<2?48:420; float sp=pass<2?88.:560.;
    for(int k=1;k<n;k++){ vec2 q=fract(float(k)*vec2(.754877,.569840)); ivec2 d=i+N*pass-ivec2((float(k)+q)*sp),lo=ivec2(N*pass); d=max(d,lo);
      vec2 x=vec2(s[d.x].x,s[d.y].y); if(pass>1&&k>40){ ivec2 e=max(d-5,lo),g=max(d-9,lo); x=(x+vec2(s[e.x].x,s[e.y].y)+vec2(s[g.x].x,s[g.y].y))/3.; } // treble dies first
      w+=x*sign(fract(q.yx*7.)-.5)*(pass<2?.17:exp(-float(k)*.0125)); }
    if(pass<2) s[i+N*2]=w+s[i+N]*.3; else { w=s[i]+w*.21; s[i]=tanh(w*1.1)*.94; }
    return; }
  t=float(i)/48000.; b=t/2.5; int k=int(b); float bf=fract(b),st=b*16.; vec2 o=vec2(0),w=vec2(0);
  float body=ss(3.5,8.,b)*(1.-ss(17.8,18.,b)*(1.-ss(19.9,20.,b)));
  // [wind] slow filtered noise from detuned random partials
  for(int h=0;h<40;h++){ float f=90.*exp2(float(h)*.13+r1(float(h))*.13); w+=.0060*sin(TAU*(f*t+3.*sin(t*(.3+r1(float(h)*3.))+float(h)))+vec2(0,h))*(.5+.5*sin(t*(.21+.4*r1(float(h)*7.))+float(h)*2.)); }
  w*=1.4*(1.-.75*ss(4.,9.,b))*ss(0.,1.,b)+0.;
  // [choir] with vowel formants
  float ch=ss(4.,7.,b)*(1.-.8*ss(17.9,18.05,b)*(1.-ss(19.7,20.,b))); vec2 cv=vec2(0);
  if(ch>0.) for(int j=0;j<2;j++){ int q=k-j; float g=j==0?ss(0.,.06,bf):1.-ss(0.,.10,bf); if(g>0.) for(int n=0;n<3;n++) for(int d=0;d<3;d++){ float f=tone(q,n)*(1.+.004*float(d-1))*(n==0?2.:1.),ph=t+.0012*sin(t*(5.1+float(d))+float(n))/6.; for(int h=1;h<15;h++){ float F=f*float(h); 
     float a=exp(-pow((F-620.)/230.,2.))+.55*exp(-pow((F-1080.)/200.,2.))+.28*exp(-pow((F-2600.)/420.,2.))+.10/float(h); cv+=g*a*sin(TAU*F*ph+vec2(h*d,h*n+d)); } } }
  w+=cv*ch*.017*(1.+.6*ss(12.9,13.,b));
  // [organ] chords and pedal
  float ov=ss(7.5,8.,b)*body; 
  if(b>4.) for(int j=0;j<2;j++){ int q=k-j; float u=(bf+float(j))*2.5,g=j==0?ss(0.,.012,bf):1.-ss(0.,.05,bf); if(g>0.){ 
     float pf=tone(q,0)*.25; w+=g*.036*organ(pf*2.,u)*body; o+=g*(.075*sin(TAU*pf*u)+.085*sin(TAU*pf*2.*u))*body;
     for(int n=0;n<3;n++) w+=g*ov*.036*organ(tone(q,n)*(b>13.?2.:1.),u)*pan(float(n)*1.7); if(b>=20.) for(int n=0;n<3;n++) w+=g*.02*organ(tone(q,n)*4.,u)*pan(float(n)*2.3); } }
  // [toccata] sixteenth figures over the chord
  float tv=ss(12.95,13.,b)*(1.-ss(17.9,18.,b))+.8*ss(19.98,20.,b)*(1.-ss(22.,23.,b))+.45*ss(9.,12.,b)*step(b,13.);
  if(tv>0.) for(int j=0;j<3;j++){ float e=floor(st)-float(j),u=(st-e)*.15625; int m=int(mod(e,8.)),p=int[](0,1,2,3,4,3,2,1)[m]; int q=int(e/16.); float f=tone(q,p%3)*(p>2?4.:2.); w+=tv*.125*organ(f,u)*env(u,.004,7.)*pan(e*1.3); }
  // [reed] solo stop with the melody, two notes per bar (semitones above D4)
  if(b>=13.&&b<18.||b>=20.) for(int j=0;j<2;j++){ float e=floor(b*2.)-float(j),u=(b*2.-e)*1.25; int q=int(e)-26; if(q>=0&&(q<10||q>=14)){ int n=int[](12,15,15,12,10,15,14,17,14,11,0,0,0,0,16,19,17,21,19,19,24,24)[min(q,21)]; float f=293.665*exp2(float(n)/12.),g=j==0?ss(0.,.05,u):ss(1.33,1.25,u),h; u+=.0009*sin(u*34.)*ss(.2,.8,u); 
    for(h=1.;h<14.;h++) w+=g*.030*sin(TAU*f*h*u+vec2(0,h*.4))/h*(.6+1.6*exp(-pow((f*h-1500.)/900.,2.)))*ss(24.,22.5,b); } }
  // [bells] on the landings, single strokes elsewhere
  for(int j=0;j<4;j++){ int q=k-j; float u=(bf+float(j))*2.5; if(q>=9&&q<18||q>=20){ float a=q>=20?.20:q<14?.17:.09; w+=a*bell(tone(q,0)*2.,u)*pan(float(q))+a*.5*bell(tone(q,2)*4.,u-.02)*pan(float(q)+2.); } }
  // [glass] random pings that settle onto chord tones and onto the grid
  float dn=mix(.18,1.,ss(0.,7.,b)),ord=ss(6.,12.,b); 
  for(int j=0;j<14;j++){ float e=floor(st)-float(j)+2.,r=r1(e*.713),q=(st-e-(r*3.-1.5)*(1.-ord))*.15625; if(q>0.&&q<t&&r1(e*.291)<dn*mix(1.,.6,ord)&&b<18.){ float f=mix(1500.+5200.*r1(e*.17),tone(int(e/16.),int(r*3.))*(8.+8.*floor(r1(e*.53)*2.)),step(.5,ord)); 
     w+=.055*(.4+r)*pan(e*2.7)*(sin(TAU*f*q)+.5*sin(TAU*f*2.32*q)*exp(-q*9.)+.3*sin(TAU*f*4.25*q)*exp(-q*22.))*exp(-q*(5.-2.*r)); } }
  // [shatter]
  float u=t-45.; if(u>0.&&u<6.){ o+=noise(t)*.9*exp(-u*9.); w+=noise(t*.7)*.8*exp(-u*4.); for(int j=0;j<60;j++){ float x=float(j),d=pow(r1(x*.77),2.)*1.8,v=u-d; if(v>0.){ float f=1200.+7800.*r1(x*.31); w+=.11*pan(x*2.1)*(sin(TAU*f*v)+.5*sin(TAU*f*2.76*v))*exp(-v*(6.+9.*r1(x))); } } }
  // [drums] low hits on 1 and 3 and at the landings
  float bt=fract(b*2.)*1.25,dv=(b>13.&&b<18.?1.:b>9.&&b<13.&&fract(b)<.5?.8:b>=20.&&b<21.?1.2:0.); { float x=sin(TAU*(48.*bt+5.*(1.-exp(-bt*22.))))*exp(-bt*4.); o+=dv*.42*x; w+=dv*(.10*x+noise(t*.9)*.12*exp(-bt*24.)); }
  float h2=fract(b*4.+.5)*.625; if(b>14.&&b<18.) w+=noise(t*1.3)*.07*exp(-h2*20.);
  // [risers] into the big moments
  float rz=max(max(ss(11.,13.,b)*step(b,13.),ss(16.5,18.,b)*step(b,18.)),ss(18.6,20.,b)*step(b,20.)); w+=noise(t*.83)*.16*rz*rz*rz; if(b>18.&&b<20.) for(int j=0;j<8;j++) w+=.018*rz*sin(TAU*tone(17,j%3)*exp2(float(j/3)+1.)*t*(1.+.002*float(j))+vec2(j,j*2));
  // [end]
  float fd=ss(24.,22.6,b); s[i]=(o+w)*fd; s[i+N]=w*fd;
}
