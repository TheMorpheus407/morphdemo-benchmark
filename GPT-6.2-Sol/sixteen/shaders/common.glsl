uniform vec2 res;
uniform vec4 timeline;
#define t timeline.x
#define beat timeline.y
#define key timeline.z
#define crescendo timeline.w
const float tau=6.2831853;

float hash(float u) {
    u=fract(u*.1031);
    u*=u+33.33;
    return fract(u*(u+u));
}
float hash(vec2 q) {
    q=fract(q*vec2(.1031,.11369));
    q+=dot(q,q.yx+33.33);
    return fract((q.x+q.y)*q.x);
}
mat2 turn(float x) { return mat2(cos(x),sin(x),-sin(x),cos(x)); }
float gather() { return smoothstep(5.2,17.8,t); }
float calibrate() { return smoothstep(29.,43.5,t); }
float seal() { return smoothstep(45.,52.5,t); }
vec2 center() { return vec2(.045*sin(t*.19)*(1.-seal()), .335*seal()); }
#ifdef FRAGMENT
vec2 pixel() { return (gl_FragCoord.xy*2.-res)/res.y; }
#endif

vec3 fold(float u,float v,float band) {
    float k=band*tau/3.;
    float speed=.39*t;
    float shear=u*3.+k;
    float radius=1.44+.102*band;
    vec2 axis=vec2(cos(u),sin(u));
    float r=radius+.16*cos(shear+speed);
    float z=.29*sin(shear+speed+k*.28);
    float ribbon=u*2.-speed+k*1.41;
    float w=.31+.12*cos(shear*2.+k+speed);
    vec3 vine=vec3(axis*(r+v*w*cos(ribbon)),z+v*w*sin(ribbon));
    vine.z+=.084*sin(u*14.-speed+v*2.+k)*(1.-v*v);
    vine.yz=turn(.59*sin(k+.44)+.18*sin(t*.17+k))*vine.yz;
    vine.xz=turn(.28*cos(k)+.23*sin(t*.21+k))*vine.xz;
    vine.xy=turn(k*.38)*vine.xy;

    float angle=u+band*.055;
    float petal=angle*12.;
    vec2 dial=vec2(cos(angle),sin(angle));
    float ridge=cos(petal-.22*band);
    float rise=sin(petal-.22*band);
    float rad=.574+.402*band+v*(.092+.052*ridge)+.085*ridge;
    vec3 radial=vec3(dial*rad,.18*rise+.065*cos(v*2.8+petal));
    radial.z*=1.-.82*seal();
    radial.xy*=1.+.059*exp(-32.*pow(.5-v*.5,2.))*beat;
    return mix(vine,radial,calibrate());
}
vec3 aim(vec3 p) {
    float exact=calibrate();
    p.xz=turn((.23*sin(t*.21)+.16*cos(t*.13))*(1.-exact))*p.xz;
    p.yz=turn((.25+.19*sin(t*.27))*(1.-exact))*p.yz;
    p.xy=turn(.28*sin(t*.13)*(1.-exact)-.3*exact-.037*t)*p.xy;
    p *= mix(1.,.86,seal());
    return p;
}
vec4 camera(vec3 p) {
    float distance=4.58+.53*sin(t*.095)*(1.-seal())-p.z;
    return vec4(p.xy*1.82*vec2(res.y/res.x,1.)+
                distance*center()*vec2(res.y/res.x,1.),
                distance*.91-.48,distance);
}
