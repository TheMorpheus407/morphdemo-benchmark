out vec4 o;
vec3 tap(vec2 u,float l){ vec2 e=exp2(l)*.5/vec2(textureSize(HT,0)); return (textureLod(HT,u+e*vec2(1,.4),l)+textureLod(HT,u+e*vec2(-.4,1),l)+textureLod(HT,u+e*vec2(-1,-.4),l)+textureLod(HT,u+e*vec2(.4,-1),l)).xyz*.25; }
void main(){
  vec2 s=gl_FragCoord.xy/RS,u=s*2.-1.; s*=SC; vec3 c;
  float l0=log2(max(3840.*SC/RS.x,1.)); for(int i=0;i<3;i++) c[i]=textureLod(HT,s-u*dot(u,u)*float(i)*.0009,l0)[i];
  vec3 b=vec3(0); for(int i=2;i<9;i++) b+=tap(s,float(i))*(.5+.12*float(i)); c+=b*.028;
  c*=1.35*(1.-.28*dot(u,u)); c+=c*flash; c=(c*(2.51*c+.03))/(c*(2.43*c+.59)+.14);
  c=pow(clamp(c,0.,1.),vec3(.4545)); c+=(fract(sin(dot(gl_FragCoord.xy+fract(T)*99.,vec2(12.9898,78.233)))*43758.5453)-.5)*.018; o=vec4(c,1);
}
