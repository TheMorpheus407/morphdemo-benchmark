#version 130
// down.frag -- bright pass and exact 4x4 box downsample to a quarter size
// target: four bilinear taps at +-1 source pixel average a 4x4 block exactly.
out vec4 o;
uniform sampler2D T;
uniform vec4 U;   // xy = uv of this fragment, zw = one source pixel
void main(){
  vec2 u = gl_FragCoord.xy*U.xy;
  vec3 c = texture(T,u+U.zw).rgb + texture(T,u-U.zw).rgb
         + texture(T,u+vec2(U.z,-U.w)).rgb + texture(T,u-vec2(U.z,-U.w)).rgb;
  o = vec4(max(c*0.25 - 0.05, 0.0), 1.0);
}
