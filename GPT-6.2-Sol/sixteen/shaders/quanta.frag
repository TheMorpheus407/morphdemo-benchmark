in vec3 light;
in float elongate;
out vec4 color;
void main() {
    vec2 p=gl_PointCoord*2.-1.;
    p=turn(.70)*p;
    p.y*=1.+2.6*elongate;
    float d=dot(p,p);
    float soft=exp(-4.4*d)*(1.-smoothstep(.68,1.,d));
    float centerBright=exp(-16.*d)*1.9;
    color=vec4(light*(soft+centerBright),1);
}
