layout(location=0) in vec4 q; layout(location=0,index=0) out vec4 o; layout(location=0,index=1) out vec4 k;
void main(){ float r=dot(q.xy,q.xy); gl_FragDepth=0.; o=vec4(SUN*q.w*q.z*exp(-r*3.)*step(r,1.),1); k=vec4(1); }
