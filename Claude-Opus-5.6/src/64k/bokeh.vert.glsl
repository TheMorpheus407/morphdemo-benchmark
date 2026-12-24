out gl_PerVertex{vec4 gl_Position; float gl_PointSize;}; layout(location=0) out vec4 q;
void main(){ // one grain in 4096 is big and bright enough to show the lens
  uint i=uint(gl_VertexID)*(CNT/4096u); vec4 p=P[i]; rs=i*77u+5u; R(); vec3 n=sph(); Cam c=cam(T); vec3 d=p.xyz-c.ro; float z=dot(d,c.fw),sf=c.zm*270./z; vec3 v=-normalize(d);
  float r=max(abs(z/c.fd-1.)*c.ap*2.2*sf,1.),tw=pow(max(dot(normalize(n+.5*sin(vec3(1,2,3)*T*(1.+R()*2.)+n*9.)),normalize(v-LD)),0.),24.); 
  float e=max(ss(6.5,5.5,B)*ss(1.2,3.,B),win(22.,24.,B,.2))+.25; if(p.w>=4.) e=0.; q=vec4(mix(vec3(.7,.85,1.1),vec3(1.,.75,.45),ss(5.,9.,B)+.3*n.x)*(.05+4.*tw)*e*3./(r*r+.8),r); 
  gl_PointSize=clamp(r*2.+1.,1.,90.); gl_Position=z<.05?vec4(9):vec4(dot(d,c.ri)*c.zm*.5625,dot(d,c.up)*c.zm,0.,z); }
