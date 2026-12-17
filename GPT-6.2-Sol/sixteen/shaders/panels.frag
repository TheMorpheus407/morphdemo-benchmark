in vec3 world;
in vec2 panel;
flat in vec3 pigment;
flat in float salt;
in float weave;
out vec4 color;
void main() {
    vec3 view=normalize(vec3(0,0,4.8)-world);
    vec3 n=normalize(cross(dFdx(world),dFdy(world)));
    n*=sign(dot(n,view));
    vec3 keylight=normalize(vec3(-2.4,3.6,5.1)-world);
    vec3 rimlight=normalize(vec3(2.8,-.45,1.1)-world);
    float lambert=max(0.,dot(n,keylight));
    float sheen=pow(max(0.,dot(n,normalize(keylight+view))),22.);
    float fire=pow(max(0.,dot(n,normalize(rimlight+view))),44.);
    float edge=pow(1.-max(0.,dot(n,view)),2.4);
    float border=smoothstep(.80,1.,max(abs(panel.x),abs(panel.y)));
    float carat=smoothstep(.74,.98,sin(weave-t*.89))*salt*key;
    float polish=step(.975,salt)*(.39+.61*key);
    vec3 metal=pigment*(.55+.74*lambert)*(0.85+.33*salt)
        +vec3(.48,.70,.79)*(.51*sheen+.29*edge+carat*.26)
        +vec3(.97,.58,.29)*(.46*fire+edge*.13+crescendo*sheen*1.08);
    metal+=vec3(.48,.88,1.)*(polish*.48+border*(.10+.22*beat+.13*edge));
    float groove=sin(panel.y*87.+salt*23.)*.027*(1.-smoothstep(.05,.19,fwidth(panel.y)));
    color=vec4(metal*(1.+groove),1);
}
