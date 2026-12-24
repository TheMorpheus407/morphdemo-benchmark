out vec4 o; layout(binding=5) uniform sampler2D BK;
vec3 tap(vec2 u,float l){ vec2 e=exp2(l)*.5/vec2(textureSize(CT,0)); return (textureLod(CT,u+e*vec2(1,.4),l)+textureLod(CT,u+e*vec2(-.4,1),l)+textureLod(CT,u+e*vec2(-1,-.4),l)+textureLod(CT,u+e*vec2(.4,-1),l)).xyz*.25; }
void main(){
  vec2 s=gl_FragCoord.xy/RS,u=s*2.-1.; float hs=1./float(1+LO); vec3 c,b=vec3(0);
  for(int i=0;i<3;i++) c[i]=textureLod(CT,(s-u*dot(u,u)*float(i)*.0008)*hs,0.)[i]; 
  c+=textureLod(BK,s,0.).xyz; for(int i=1;i<8;i++) b+=tap(s*hs,float(i))*(.5+.15*float(i)); c+=b*.028;
  c*=(1.-.32*dot(u,u))*ss(31.,30.,B)*1.05; c=(c*(2.51*c+.03))/(c*(2.43*c+.59)+.14); c=pow(clamp(c,0.,1.),vec3(.4545));
  float g=fract(sin(dot(gl_FragCoord.xy+fract(T)*99.,vec2(12.9898,78.233)))*43758.5453)-.5; o=vec4(c+g*mix(.05,.012,ss(2.,24.,B)),1);
}
