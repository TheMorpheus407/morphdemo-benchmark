out gl_PerVertex{vec4 gl_Position;}; layout(location=0) out vec4 q;
void main(){ // dust drifting through the light
  float i=float(gl_InstanceID); vec3 h=vec3(r1(i*.731),r1(i*.317+.2),r1(i*.553+.3)); vec2 v=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.;
  vec3 p=vec3(h.x*7.6-3.8,fract(h.y-T*.006*(1.+h.z))*10.,h.z*21.-7.)+.25*sin(T*(.15+.3*h.zxy)+h*40.); vec3 ro; mat3 M; float z; camera(ro,M,z); vec3 d=(p-ro)*M; float r=.0035+.006*h.x*h.x; r=max(r,d.z*.0009);
  float ph=.10+1.6*pow(max(dot(normalize(ro-p),LD),0.),4.),e=.0000022/(r*r); q=vec4(v,0,0); vec3 L=sun(p,0.); gl_Position=d.z<.3||dot(L,L)<1e-4?vec4(9):vec4((d.x+v.x*r)*z*.5625,(d.y+v.y*r)*z,d.z*.5,d.z); 
  q.z=ph*min(e*(.4+1.2*pow(.5+.5*sin(T*(1.+3.*h.y)+i),6.)),1.)*9.; q.w=dot(L,vec3(.4)); }
