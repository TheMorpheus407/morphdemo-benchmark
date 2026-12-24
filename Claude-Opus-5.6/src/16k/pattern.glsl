// window pattern : colour + piece id.  mode 0 = rose window, 1 = the word
float circ(vec2 p,float r){ return length(p)-r; }
vec2 rot(vec2 p,float a){ return p*mat2(cos(a),sin(a),-sin(a),cos(a)); }
float seg(vec2 p,vec2 a,vec2 b){ p-=a; b-=a; return length(p-b*clamp(dot(p,b)/dot(b,b),0.,1.)); }
vec3 glass(float h){ // jewel palette
  int i=int(fract(h)*8.);
  return vec3[](vec3(.015,.07,.85),vec3(.9,.012,.03),vec3(.01,.2,.95),vec3(1.,.5,.03),vec3(.02,.03,.5),vec3(.02,.55,.16),vec3(.42,.02,.62),vec3(.95,.85,.6))[i]; }
// one glazed opening: d = signed distance (inside <0), q = local coords, returns piece number, edge distance in e
// two-tone fill of one hue family, k selects the family
vec3 fam(int k,int j){ k&=3; j&=1; return k==0?(j>0?vec3(.01,.05,.80):vec3(.02,.24,1.)):k==1?(j>0?vec3(.85,.01,.02):vec3(1.,.10,.03)):k==2?(j>0?vec3(1.,.42,.01):vec3(1.,.66,.10)):(j>0?vec3(.01,.45,.40):vec3(.03,.75,.45)); }
int pane(float d,vec2 q,float n,float s,inout float e){
  e=min(e,-d); float a=atan(q.y,q.x)/6.2831853*n, f=abs(fract(a)-.5); int k=int(mod(floor(a),n));
  float zone=d<-s*.62?2.:d<-s*.22?1.:0.;
  e=min(e,min(abs(d+s*.62),abs(d+s*.22)));
  if(zone<2.) e=min(e,(.5-f)*6.2831853/n*length(q));
  return zone>1.?0:1+k+(zone>0.?0:int(n));
}
vec4 rose(vec2 p,out int id){
  float r=length(p),a=atan(p.y,p.x),e=1.; int g=-1,k=0,sub=0; float d; vec3 c=vec3(0);
  float s12=6.2831853/12., s24=s12/2.; 
  // sector folds
  float k12=floor(a/s12+.5), k24=floor(a/s24), k24b=floor(a/s24+.5); 
  vec2 p12=rot(p,k12*s12), p24=rot(p,(k24+.5)*s24), h12=rot(p,(floor(a/s12)+.5)*s12), p24b=rot(p,k24b*s24);
  if((d=circ(p,.125))<0.){ g=0; sub=pane(d,p,6.,.1,e); c=sub==0?glass(.4):sub<7?glass((sub&1)>0?.15:.3):glass(.9); }
  else if((d=min(max(abs(p12.y)-p12.x*.255+.008,abs(p12.x-.255)-.105),circ(p12-vec2(.36,0),.082)))<0.){ g=1; k=int(k12); sub=pane(d,p12-vec2(.33,0),6.,.075,e); c=sub==0?glass((k&1)>0?.4:.15):sub<7?fam(k%3,sub):glass((sub&1)>0?.4:.9); }
  else if((d=circ(h12-vec2(.452,0),.034))<0.){ g=2; k=int(floor(a/s12)); sub=pane(d,h12-vec2(.452,0),4.,.034,e); c=sub==0?glass(.9):glass(.15); }
  else if((d=min(max(abs(p24.y)-p24.x*.124+.007,abs(p24.x-.585)-.09),circ(p24-vec2(.675,0),.077)))<0.){ g=3; k=int(k24); sub=pane(d,p24-vec2(.655,0),6.,.07,e); c=sub==0?glass(.9):sub<7?fam((k&1)>0?0:1+((k>>1)%3),sub):glass((sub&1)>0?.4:.8); }
  else if((d=circ(p24b-vec2(.79,0),.028))<0.){ g=4; k=int(k24b); sub=0; e=-d; c=glass(.4); }
  else if((d=circ(p24-vec2(.868,0),.072))<0.){ g=5; k=int(k24); sub=pane(d,p24-vec2(.868,0),8.,.07,e); c=sub==0?glass(.4):sub<9?fam((k&1)>0?1:0,sub):glass((sub&1)>0?.4:.9); }
  else if((d=max(abs(r-.972)-.0165,0.))<=0.){ g=6; float z=a/6.2831853*72.; k=int(floor(z)); e=min(.0165-abs(r-.972),(.5-abs(fract(z)-.5))*.0848); c=glass((k&1)>0?.4:(k&2)>0?.02:.15); }
  k&=31; if(g==6) k=int(floor(a/6.2831853*72.))&127;
  // piece numbers : one contiguous range per region, 2047 = stone
  id=g<0?2047:g==6?1800+k:int[](0,20,420,640,1060,1100)[g]+k%24*int[](0,17,9,17,1,17)[g]+sub;
  return vec4(c,g<0?0.:e);
}
float txt(vec2 p){
  p*=1.06; p.x+=.77; vec2 q=p; float d=min(seg(vec2(abs(q.x),q.y),vec2(.115,-.15),vec2(.115,.15)),seg(vec2(abs(q.x),q.y),vec2(.115,.15),vec2(0,-.02))); q.x-=.405;
  d=min(d,abs(length(q)-.15)); q.x-=.37;
  for(int i=0;i<2;i++){ d=min(d,seg(q,vec2(-.1,-.15),vec2(-.1,.15))); vec2 h=q-vec2(.02,.075); d=min(d,h.x>0.?abs(length(h)-.075):length(vec2(min(h.x+.12,0.),abs(h.y)-.075))); if(i==0)d=min(d,seg(q,vec2(.01,-.01),vec2(.1,-.15))); q.x-=.345; }
  return min(d,min(seg(vec2(abs(q.x),q.y),vec2(.11,-.15),vec2(.11,.15)),seg(q,vec2(-.11,0),vec2(.11,0))));
}
vec4 word(vec2 p,out int id){
  // voronoi mosaic with the letters cut into it
  vec2 g=p*9.5,b=vec2(9),bi=vec2(0),d1; float e=1.;
  for(int j=-1;j<2;j++)for(int i=-1;i<2;i++){ vec2 c=floor(g)+vec2(i,j),o=c+.5+.38*sin(vec2(c.x*12.1+c.y*7.7,c.x*5.3+c.y*17.9)*3.); if(length(o-g)<length(b-g)){ b=o; bi=c; } }
  for(int j=-2;j<3;j++)for(int i=-2;i<3;i++){ vec2 c=bi+vec2(i,j),o=c+.5+.38*sin(vec2(c.x*12.1+c.y*7.7,c.x*5.3+c.y*17.9)*3.); if(c!=bi) e=min(e,dot(.5*(o+b)-g,normalize(o-b))/9.5); }
  float d=txt(p)-.036,r=length(p),z=atan(p.y,p.x)/6.2831853*72.; float hh=fract(sin(bi.x*7.1+bi.y*31.7)*437.5);
  e=min(e,abs(d)); vec3 c=d<0.?mix(vec3(1.,.62,.1),vec3(1.,.9,.55),hh):mix(vec3(.01,.035,.55),vec3(.02,.2,.95),hh*hh); if(d>0.&&hh>.86)c=vec3(.5,.02,.6); if(d>0.&&hh<.07)c=vec3(.8,.01,.05);
  id=int(bi.x+16.)+int(bi.y+16.)*32+(d<0.?1024:0);
  e=min(e,.945-r); if(r>.9555){ int k=int(floor(z)); id=1024+(k&127); e=min(.0165-abs(r-.972),(.5-abs(fract(z)-.5))*.0848); c=glass((k&1)>0?.4:.02); }
  if(e<=0.){ e=0.; if(r>.93)id=2047; }
  return vec4(c,e);
}
