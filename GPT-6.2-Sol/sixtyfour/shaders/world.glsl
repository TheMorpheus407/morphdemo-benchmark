uniform float uTime;
uniform vec2 uViewport;
uniform vec3 uCamera, uRight, uUp, uForward;

const float TAU = 6.2831853;
const float FOCAL = 1.93;
float aspect() { return uViewport.x / uViewport.y; }
vec4 project(vec3 position) {
    vec3 v = position - uCamera;
    float z = dot(v, uForward);
    return vec4(FOCAL * dot(v, uRight) / aspect(), FOCAL * dot(v, uUp),
                1.001001 * z - .20010, z);
}

float hash(vec2 p) {
    vec3 q = fract(p.xyx * vec3(.1031, .11369, .13787));
    q += dot(q, q.yzx + 19.19);
    return fract((q.x + q.y) * q.z);
}
float noise(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1,0)), f.x),
               mix(hash(i + vec2(0,1)), hash(i + 1.0), f.x), f.y);
}

float emerging() { return smoothstep(7.0, 23.0, uTime); }
float ordered() { return smoothstep(24.0, 46.0, uTime); }
float sunrise() { return smoothstep(35.0, 50.0, uTime); }
float beat() { return exp(-6.8 * fract(uTime * 2.0)); }
float bar() { return exp(-5.0 * fract(uTime * .5)); }

vec3 ember() { return vec3(1.0, .29, .13); }
vec3 glassColor() { return vec3(.14, .94, .77); }
vec3 gold() { return vec3(1.0, .62, .29); }
vec3 energy() { return mix(mix(ember(),glassColor(),emerging()), gold(), sunrise()); }
vec3 air() {
    return mix(mix(vec3(.082,.025,.031),vec3(.012,.064,.081),emerging()),
               vec3(.179,.087,.050),sunrise());
}
vec3 landHaze() { return air() * .67; }
vec3 aerial(vec3 radiance, vec3 position) {
    float d = length(position - uCamera);
    float density = .000062 + .000069 * exp(-max(0.0, position.y) * .24);
    float fog = 1.0 - exp(-d*d*density);
    return mix(radiance, landHaze(), fog);
}
