layout(location=0) in vec4 q; out vec4 o;
void main(){ float r=length(gl_PointCoord-.5)*2.; o=vec4(q.xyz*ss(1.,1.-1.5/q.w-.02,r)*(.7+.6*r*r),0); }
