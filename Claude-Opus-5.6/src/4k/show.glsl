#version 460
layout(location=0) uniform int m; // width of the window
buffer B{vec4 s[];};
out vec4 o;
vec3 g(ivec2 p){ p=min(p,ivec2(1919,1079)); vec4 c=s[p.y*1920+p.x]; return c.xyz*c.w; }
void main(){ // scale the picture to the window, tone map
  vec2 p=max(gl_FragCoord.xy*1920./m-.5,0.),f=fract(p); ivec2 i=ivec2(p); 
  vec3 c=mix(mix(g(i),g(i+ivec2(1,0)),f.x),mix(g(i+ivec2(0,1)),g(i+1),f.x),f.y);
  c=(c*(2.51*c+.03))/(c*(2.43*c+.59)+.14); o=vec4(pow(c,vec3(.4545)),1);
}
