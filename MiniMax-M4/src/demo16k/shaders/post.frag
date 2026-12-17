#version 130
// post.frag -- background, bloom, tone map, vignette, grain and fade
out vec4 o;
uniform sampler2D A, B;
uniform vec4 U[2];   // U[0] = width, height, time, -    U[1] = kick, order, fade, -
float h12(vec2 p){
  vec3 q = fract(vec3(p.xyx)*0.1031);
  q += dot(q, q.yzx+33.33);
  return fract((q.x+q.y)*q.z);
}
void main(){
  vec2 uv = gl_FragCoord.xy/U[0].xy, d = uv - 0.5, p = d*vec2(U[0].x/U[0].y,1.0);
  float rr = dot(p,p);
  vec3 bg = vec3(0.010,0.004,0.003) + vec3(0.030,0.011,0.004)*exp(-rr*3.0)*(0.35+0.65*U[1].y)
          + vec3(0.12,0.045,0.012)*U[1].x*exp(-rr*2.2);
  vec3 c = bg + texture(A,uv).rgb + texture(B,uv).rgb*0.95;
  c = 1.0 - exp(-c*1.30);
  c *= 1.0 - 0.90*dot(d,d);
  c = sqrt(c);
  c += (h12(gl_FragCoord.xy + fract(U[0].z)*311.0) - 0.5)*0.030;
  o = vec4(c*U[1].z, 1.0);
}
