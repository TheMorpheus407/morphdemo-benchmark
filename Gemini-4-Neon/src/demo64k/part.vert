#version 450 core

struct Particle {
    vec4 posLife;
    vec4 velSeed;
    vec4 colSize;
};

layout(std430, binding = 0) readonly buffer Particles {
    Particle P[];
};

uniform vec4 uTimeRes; // x=t, y=w, z=h, w=beat
uniform vec4 uCamPos;  // xyz=ro, w=fov
uniform vec4 uCamTgt;  // xyz=ta, w=roll

out vec3 vColor;
out float vLinDepth;
out float vAlpha;

mat2 rot(float a) {
    float c = cos(a), s = sin(a);
    return mat2(c, -s, s, c);
}

void main() {
    Particle pt = P[gl_VertexID];
    vec3 ro = uCamPos.xyz;
    vec3 ta = uCamTgt.xyz;
    vec3 fw = normalize(ta - ro);
    vec3 rt = normalize(cross(vec3(0.0, 1.0, 0.0), fw));
    vec3 up = cross(fw, rt);

    vec3 d = pt.posLife.xyz - ro;
    float z = dot(d, fw);
    if (z < 0.25 || z > 55.0) {
        gl_Position = vec4(2.0, 2.0, 2.0, 1.0);
        gl_PointSize = 0.0;
        vColor = vec3(0.0);
        vLinDepth = 100.0;
        vAlpha = 0.0;
        return;
    }

    vec2 camXY = vec2(dot(d, rt), dot(d, up));
    // Inverse roll matches scene.frag camera roll!
    camXY *= rot(-uCamTgt.w);

    float aspect = uTimeRes.y / uTimeRes.z;
    float fov = uCamPos.w;
    vec2 ndc = 2.0 * vec2(camXY.x * fov / (z * aspect), camXY.y * fov / z);

    gl_Position = vec4(ndc, 0.0, 1.0);
    float pxSize = clamp(pt.colSize.a * (uTimeRes.z / 720.0) * (4.2 / z), 1.0, 7.5);
    gl_PointSize = pxSize;
    vColor = pt.colSize.rgb;
    vLinDepth = z;
    // Balanced additive alpha: crisp starlight embers in Act I/II, rich golden rings in III/IV/V
    float actAlpha = mix(0.062, 0.15, smoothstep(23.0, 30.0, uTimeRes.x));
    vAlpha = smoothstep(0.25, 1.4, z) * (1.0 - smoothstep(32.0, 52.0, z)) * actAlpha;
}
