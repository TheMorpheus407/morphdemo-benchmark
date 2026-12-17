#version 130
// dots.frag -- soft additive point sprite
in vec3 vcol;
out vec4 o;
void main(){
  float r = length(gl_PointCoord - 0.5)*2.0;
  o = vec4(vcol*max(exp(-r*r*4.0) - 0.018, 0.0), 1.0);
}
