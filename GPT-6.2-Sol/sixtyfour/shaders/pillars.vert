out vec3 vLocal, vWorld;
flat out vec3 vNormal;
flat out vec3 vStone;

const vec3 positions[36] = vec3[36](
    vec3(-1, 1,-1),vec3(-1, 1, 1),vec3( 1, 1, 1),vec3(-1, 1,-1),vec3( 1, 1, 1),vec3( 1, 1,-1),
    vec3(-1,-1, 1),vec3(-1,-1,-1),vec3( 1,-1,-1),vec3(-1,-1, 1),vec3( 1,-1,-1),vec3( 1,-1, 1),
    vec3(-1,-1, 1),vec3( 1,-1, 1),vec3( 1, 1, 1),vec3(-1,-1, 1),vec3( 1, 1, 1),vec3(-1, 1, 1),
    vec3( 1,-1,-1),vec3(-1,-1,-1),vec3(-1, 1,-1),vec3( 1,-1,-1),vec3(-1, 1,-1),vec3( 1, 1,-1),
    vec3(-1,-1,-1),vec3(-1,-1, 1),vec3(-1, 1, 1),vec3(-1,-1,-1),vec3(-1, 1, 1),vec3(-1, 1,-1),
    vec3( 1,-1, 1),vec3( 1,-1,-1),vec3( 1, 1,-1),vec3( 1,-1, 1),vec3( 1, 1,-1),vec3( 1, 1, 1));
const vec3 normals[6] = vec3[6](vec3(0,1,0),vec3(0,-1,0),vec3(0,0,1),vec3(0,0,-1),vec3(-1,0,0),vec3(1,0,0));

void main() {
    int id = gl_InstanceID;
    vec2 coordinate = vec2(id % 53 - 26, id / 53 - 23);
    vec2 base = coordinate * vec2(.74,.83);
    float seed = hash(coordinate);
    float extra = hash(coordinate+13.0);
    float birth = emerging();
    float structure = ordered();
    float ax = abs(base.x);
    float d = length(base * vec2(.77,1.04));
    float edgeFade = 1.0 - smoothstep(15.5,24.0,d);
    vec2 wobble = vec2(noise(base*.41+uTime*.59),noise(base*.33-uTime*.46))-.5;
    float early = (.025 + 1.28 * pow(max(0.0, seed + .6*noise(base*.33 + wobble) - .68),3.0)
                 + 2.18 * pow(max(0.0,sin(uTime*1.9+seed*21.0)),9.0) * pow(extra,6.0))
                 * edgeFade;
    float ringRadius = d + .61 * sin(3.0*atan(base.x,base.y+.01)+.8) * (1.0-structure);
    float scallop = .5 + .5*cos(ringRadius*1.18 - .45*sin(.83*base.x));
    float terrace = pow(scallop,2.65) * (2.1 + 2.6 * exp(-d*.055));
    terrace *= (.32 + .68 * smoothstep(0.0,.9,.26+.43*cos(base.y*.49) + .21*sin(base.x*.65)));
    float pulse = exp(-.83*abs(d-(3.0+fract(uTime*.5)*24.0))) * bar();
    float tier = floor((terrace+.84*pulse)*3.0+.2)/3.0;
    float raised = (.15 + tier + .20 * extra) * edgeFade;
    float waveBirth = smoothstep(8.0 + d*.35 + 2.0*extra,19.5 + d*.35,uTime);

    float steps = .15 + .9*pow(.5+.5*cos(d*1.07),3.0)*edgeFade;
    float terraces = 2.5 * exp(-.18*abs(base.y + 8.0)) * smoothstep(2.2,7.2,ax)
                   * (1.0-smoothstep(12.0,18.0,ax));
    float side = smoothstep(2.65,3.1,ax) * (1.0-smoothstep(4.55,5.04,ax));
    float shoulder = smoothstep(4.4,4.85,ax) * (1.0-smoothstep(8.0,10.4,ax));
    float wings = max(0.0,8.3 - .92 * ax) * shoulder;
    float front = 1.0-smoothstep(1.9,3.4,abs(base.y+2.49));
    float rear = 1.0-smoothstep(1.1,2.35,abs(base.y+9.13));
    float temple = front * (side*(10.6 + .36*cos(base.y*1.41)) + wings);
    temple += rear * (side*8.8 + wings*.81);
    float causeway = smoothstep(2.23,2.54,ax);
    float platform = (1.0-smoothstep(6.3,7.2,ax)) * (1.0-smoothstep(6.0,8.0,abs(base.y+5.0)));
    float heightFinal = (steps + terraces*.58 + .62*platform) * causeway + temple;
    float altar = exp(-.32 * abs(base.x)) * exp(-.90*abs(base.y+13.8));
    heightFinal += 1.1 * altar;
    float cellLock = smoothstep(26.0 + .27*d + 1.1*extra,45.0 + .13*d,uTime);
    float height = mix(mix(early,raised,waveBirth),heightFinal,cellLock);
    vec3 local = positions[gl_VertexID];
    vec3 dimensions = vec3(mix(.25+.10*seed,.338,birth),max(.008,height)*.5,
                           mix(.26+.10*extra,.375,birth));
    vec3 center = vec3(base.x,dimensions.y-.105,base.y);
    center.xz += wobble*.63*(1.0-birth);
    vec3 lean = vec3(wobble.x,0,wobble.y) * (1.0-birth) * (local.y + 1.0) * (.41+.59*height);

    // The interlocking lintel blocks are suspended over the two axial gates.
    if (id >= 53*47) {
        int block = id - 53*47;
        float x = float(block % 15 - 7) * .53;
        float gate = float((block / 15) % 2);
        float course = float(block/30);
        float heightGate = mix(8.35,6.95,gate);
        float lock = smoothstep(30.8 + 1.08*abs(x) + course*.93,45.2 + gate*1.1,uTime);
        center = vec3(x, lock*(heightGate + course*.67) - (1.0-lock)*2.7,
                      mix(-2.49,-9.13,gate) + .06*cos(x*1.3));
        dimensions = vec3(.255,.32,mix(1.38,.94,gate)-course*.13);
        lean = vec3(0);
        height = 10.0;
    }
    vLocal = local;
    vWorld = center + local * dimensions + lean;
    vNormal = normals[gl_VertexID / 6];
    vStone = vec3(seed, height, structure);
    gl_Position = project(vWorld);
}
