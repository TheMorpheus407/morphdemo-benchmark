float ch(vec3 p,float w){ p*=PI; return cos(w*p.x)*cos((w+1.)*p.y)*cos(w*.5*p.z)+cos((w+1.)*p.x)*cos(w*.5*p.y)*cos(w*p.z)+cos(w*.5*p.x)*cos(w*p.y)*cos((w+1.)*p.z); }
// 3D bodies, one per bar : where the grain with random numbers h belongs
vec3 ball(float u,float v){ float a=u*TAU,z=v*2.-1.; return vec3(sqrt(1.-z*z)*vec2(cos(a),sin(a)),z).xzy; }
vec3 body(vec3 h,int k,float b){
  float a=h.x*TAU,z=h.y*2.-1.,fb=fract(b),pulse=1.+.07*exp(-fract(b*4.)*5.); vec3 n=ball(h.x,h.y);
  if(k<2){ // spherical harmonics, a new one on every beat
    float x=b*4.,i=floor(x),f=ss(0.,.5,fract(x)); vec2 s; for(int j=0;j<2;j++){ float e=i+float(j)-1.,l=2.+mod(e*3.,k<1?3.:6.),m=mod(e*2.+1.,4.)+1.; s[j]=cos(l*a)*pow(sqrt(1.-z*z),l*.5)*cos(m*acos(z)*2.); } 
    return n*(.62+(k<1?.17:.25)*mix(s.x,s.y,f))*(1.-.03*h.z)*pulse; }
  if(k<4){ // standing wave in a cube : project onto the nodal surface
    vec3 p=h*2.-1.; float w=k<3?1.:2.; for(int i=0;i<6;i++){ vec3 g; vec2 e=vec2(.01,0); float f=ch(p,w); g=vec3(ch(p+e.xyy,w),ch(p+e.yxy,w),ch(p+e.yyx,w))-f; g/=.01; p-=f*g/(dot(g,g)+.6); } return clamp(p,-1.,1.)*.60*pulse; }
  if(k<5){ // bundle of five strands on a torus knot
    float s=floor(h.y*5.),q=3.; a=h.x*TAU*2.; float r=.60+.22*cos(a*q*.5); vec3 c=vec3(cos(a)*r,.24*sin(a*q*.5),sin(a)*r); 
    float d=h.z*TAU; vec3 t=normalize(vec3(-sin(a),q*.19*cos(a*q*.5),cos(a))),u=normalize(cross(t,vec3(0,1,0))),v=cross(t,u); float tw=a*2.5+s*TAU/5.+b*TAU; return (c+(u*cos(tw)+v*sin(tw))*.095+(u*cos(d)+v*sin(d))*.036)*pulse; }
  if(k<6){ // armillary sphere : nested rings turning about their own axes, around a core
    float s=floor(h.y*8.); if(s<1.) return ball(h.x,h.z)*.13*pulse; float r=.17+.092*s,d=floor(h.z*4.),w=fract(h.z*4.)*2.-1.,e=.026; vec2 q=d<1.?vec2(w,1):d<2.?vec2(w,-1):d<3.?vec2(1,w):vec2(-1,w); 
    vec3 p=vec3(cos(a)*(r+q.x*e*.55),q.y*e,sin(a)*(r+q.x*e*.55)); float g=b*TAU*.5+(8.-s)*.55*ss(0.,.8,fb)+s*.7; p.yz*=rot(g*(mod(s,2.)*2.-1.)); p.xy*=rot(s*.9+g*.35); return p; }
  if(k<7){ // phyllotaxis : 610 spheres on a sphere
    float i=floor(h.x*610.),y=1.-2.*(i+.5)/610.,g=i*2.3999632+b*.5,v=sin(i*.05-b*TAU*2.); vec3 c=vec3(sqrt(1.-y*y)*vec2(cos(g),sin(g)),y).xzy; return (c*(.70+.05*v)+ball(h.y,h.z)*.034*(1.+.5*v))*pulse; }
  // perfect lattice : 343 cubes
  vec3 c=floor(h*7.)-3.,f=fract(h*7.)*2.-1.; int m=int(hash1(h)*3.); f[m]=sign(f[m]); float v=length(c); return c*.190*(1.+.10*sin(v*1.6-b*TAU*2.)*(1.-ss(.6,1.,fb)))+f*.062*(1.+.25*exp(-fract(b*4.)*5.)); }
