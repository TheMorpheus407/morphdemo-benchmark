out vec3 vColor;
out float vShape;
void main() {
    float id = float(gl_VertexID);
    vec2 state = vec2(id, id*.173);
    float a = hash(state), b = hash(state+17.3), c = hash(state+91.0), d = hash(state+7.0);
    float birth = emerging(), form = ordered();
    float age = fract(c+uTime*(.09 + .11*d));
    vec3 chaos = vec3((a-.5) * 48.0, .06 + pow(age,2.2)*(2.0+13.0*b), (b-.5)*51.0);
    chaos += vec3(3.1*sin(uTime*.63+31.0*b),.8*sin(age*8.0),2.4*cos(uTime*.57+19.0*a))*age;
    float phi = a*TAU + uTime*(.09+.34*b) + .25 * sin(TAU*age);
    float radius = 4.0 + 2.5 * floor(d*8.0) + .25*sin(TAU*age);
    vec3 flow = vec3(cos(phi)*radius, .12 + age*(.55+4.7*b*b), sin(phi)*radius*.87);
    float lane = a < .5 ? -1.0 : 1.0;
    vec3 current = vec3(lane * (2.51 + .10 * sin(b*16.0)) + (d-.5)*.56,
                        .11 + .40*d*d, 22.0-40.0*fract(b+uTime*(.18+.025*d)));
    vec3 highDust = vec3((a-.5)*46.0+.59*sin(.8*uTime+17.0*b),
                         .25 + age*age*(3.0+9.0*d),(b-.5)*36.0);
    vec3 final = c > .61 ? current : highDust;
    vec3 world = mix(mix(chaos,flow,birth),final,form);
    gl_Position = project(world);
    gl_PointSize = clamp(uViewport.y * (.018 + .065*pow(d,5.0)) / gl_Position.w, 1.0, 12.0);
    float life = smoothstep(0.0,.09,age) * (1.0-smoothstep(.48,1.0,age));
    float trace = form * step(.61,c);
    vShape = mix(.73,.27,trace);
    vColor = energy() * (.13 + .72*pow(d,6.0)) * life * (.50 + .65*beat());
    vColor *= .32 + .68*exp(-.019*gl_Position.w);
    vColor *= mix(1.0,.62,form) + trace * (beat()*.80);
    vColor *= smoothstep(.2,1.4,gl_Position.w);
}
