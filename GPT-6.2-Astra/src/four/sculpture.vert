#version 130
uniform float T,A;
out vec3 P;
out vec2 S;

mat2 turn(float a) {
    return mat2(cos(a),-sin(a),sin(a),cos(a));
}

float hash(float a) {
    return fract(sin(a*127.1)*4375.4);
}

void main() {
    int n=gl_VertexID-6;
    if(n<0) {
        int k=gl_VertexID;
        vec2 p=vec2(k==1||k==4||k==5?1:-1,k==2||k==3||k==5?1:-1);
        P=vec3(p.x*A,p.y,-2);
        S=vec2(-1);
        gl_Position=vec4(p,.99,1);
        return;
    }
    // Each band has two faces meeting along a narrow raised bevel.
    int quad=n/6, corner=n%6;
    float id=float(quad/256), band=id/24.;
    float edge=float(corner==1||corner==4||corner==5);
    float side=(float(quad/128%2)+float(corner==2||corner==3||corner==5))*.5;
    float u=(float(quad%128)+edge)/128.;
    float r=hash(id+1.), r2=hash(id+83.);
    float gather=smoothstep(4.,27.,T);
    float accord=smoothstep(27.,48.,T);
    float broken=1.-gather;
    float a=u*6.283185*(1.-broken*(.28+.65*r))+r*9.*broken;
    // A ring first becomes an orbit in a gyroscope. The orbits deform
    // into individual filaments of a single closed (2,3) torus knot.
    float q=band*6.283185;
    float h=q+T*.29+side*.21;
    vec3 orbit=vec3(cos(a),sin(a),0);
    orbit.yz=turn(q+sin(q*3.+T*.67)*.45)*orbit.yz;
    orbit.xy=turn(q*.5)*orbit.xy;
    orbit*=.74+.27*sin(q*3.+side*.12)+.045*exp(-9.*fract(2.*T-band*.36));
    orbit+=.026*(1.-abs(2.*side-1.))*normalize(orbit);
    float v=cos(3.*a), w=sin(3.*a);
    vec3 radial=vec3(cos(2.*a),sin(2.*a),0);
    vec3 knot=radial*(.67+.37*v)+vec3(0,0,.48*w);
    float wall=.16+.024*(1.-abs(side*2.-1.));
    wall+=.022*exp(-8.*fract(T*2.-u));
    knot+=wall*(radial*cos(h+2.*a)+vec3(0,0,sin(h+2.*a)));
    vec3 p=mix(orbit,knot,accord);
    p.xy=turn(broken*(r-.5)*4.)*p.xy;
    p+=broken*vec3((r-.5)*2.9,(r2-.5)*1.6,sin(id)*.9);
    p.xz=turn((.35+broken)*sin(T*.33))*p.xz;
    p.xy=turn(.10+.19*sin(T*.12)) * p.xy;
    p.yz=turn(.34+.19*sin(T*.10+.8))*p.yz;
    P=p;
    S=vec2(band,side);
    float size=.80+.036*accord;
    gl_Position=vec4(p.x*size/A,p.y*size+.03,-p.z*.23,1);
}
