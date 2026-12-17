#version 450 core
in vec3 vColor;
in float vLinDepth;
in float vAlpha;
out vec4 fragColor;

uniform sampler2D uDepth;
uniform vec4 uTimeRes;

void main() {
    vec2 pc = gl_PointCoord * 2.0 - 1.0;
    float r2 = dot(pc, pc);
    if (r2 > 1.0) discard;

    // True raymarched depth occlusion against 3D megastructures & MORPH monolith!
    vec2 suv = gl_FragCoord.xy / uTimeRes.yz;
    float sceneZ = texture(uDepth, suv).r;
    float occ = smoothstep(0.0, 0.45, (sceneZ + 0.18) - vLinDepth);
    if (occ <= 0.001) discard;

    // Soft glowing bokeh kernel with hot star core
    float core = exp(-r2 * 5.2) + 0.35 * (1.0 - r2) * (1.0 - r2);
    fragColor = vec4(vColor * core * vAlpha * occ, 1.0);
}
