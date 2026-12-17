#version 130
// blur.frag -- 13 tap golden angle disc blur of the quarter size bright pass
out vec4 o;
uniform sampler2D T;
uniform vec4 U;   // xy = uv of this fragment, z = radius of the outermost tap
void main(){
  vec2 u = gl_FragCoord.xy*U.xy;
  vec3 c = vec3(0.0);
  for (int i = 0; i < 13; i++) {
    float a = float(i)*2.4, r = sqrt(float(i)+0.5)*U.z;
    c += texture(T, u + vec2(cos(a),sin(a))*r).rgb;
  }
  o = vec4(c*0.077, 1.0);
}
