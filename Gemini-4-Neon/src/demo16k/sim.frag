#version 450 core
in vec2 vUV;
out vec4 fragColor;

uniform sampler2D uPrev;
uniform vec4 uParam; // x=time, y=initFlag, z=kick, w=high

float hash12(vec2 p) {
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

// Chladni acoustic standing-wave eigenmode on [-1, 1]^2
float chladni(vec2 p, float n, float m) {
    const float PI = 3.14159265;
    return cos(n * PI * p.x) * cos(m * PI * p.y) - cos(m * PI * p.x) * cos(n * PI * p.y);
}

void main() {
    float t = uParam.x;
    if (uParam.y > 0.5) {
        // Seed primordial noise soup (u=1, v=scattered noise spores)
        float n = hash12(vUV * 512.0 + 7.13);
        float centerSeed = exp(-length(vUV - 0.5) * 8.0);
        float v = step(0.84, n) * (0.45 + 0.55 * centerSeed);
        fragColor = vec4(1.0 - v * 0.5, v, 0.0, 1.0);
        return;
    }

    vec2 px = vec2(1.0 / 512.0);
    vec4 c = texture(uPrev, vUV);

    // 9-point isotropic Laplacian for smooth organic coral growth
    vec4 lap = -c
        + 0.20 * (texture(uPrev, vUV + vec2(px.x, 0.0)) + texture(uPrev, vUV - vec2(px.x, 0.0))
                + texture(uPrev, vUV + vec2(0.0, px.y)) + texture(uPrev, vUV - vec2(0.0, px.y)))
        + 0.05 * (texture(uPrev, vUV + px) + texture(uPrev, vUV - px)
                + texture(uPrev, vUV + vec2(px.x, -px.y)) + texture(uPrev, vUV + vec2(-px.x, px.y)));

    float u = c.r;
    float v = c.g;
    float wave = c.b;

    // Evolving Gray-Scott parameters: chaotic spots -> crisp labyrinth coral -> harmonic lotus
    float pOrder = smoothstep(10.0, 26.0, t);
    float pRes = smoothstep(44.0, 52.0, t);
    float feed = mix(0.032, 0.044, pOrder) + 0.003 * uParam.z;
    float kill = mix(0.062, 0.0645, pOrder);

    float uvv = u * v * v;
    float du = 0.92 * lap.r - uvv + feed * (1.0 - u);
    float dv = 0.44 * lap.g + uvv - (feed + kill) * v;

    // Acoustic Chladni standing-wave injection synced to music & phase!
    vec2 cp = vUV * 2.0 - 1.0;
    float r = length(cp);
    float ang = atan(cp.y, cp.x);
    float modeN = mix(2.0, 5.0, smoothstep(14.0, 38.0, t));
    float modeM = mix(3.0, 8.0, smoothstep(20.0, 48.0, t));
    float ch1 = abs(chladni(cp * (1.0 + 0.08 * sin(t * 0.4)), floor(modeN), floor(modeM)));
    float nodal = exp(-ch1 * 12.0);
    // Radial lotus wave in Phase 3-4
    float lotus = pow(0.5 + 0.5 * cos(r * 18.0 - t * 2.4 + cos(ang * 6.0) * 1.4), 6.0) * exp(-r * 1.1);
    float targetWave = mix(nodal, lotus, pRes);

    // Gently nudge reaction-diffusion along acoustic nodal lines as order emerges
    dv += (targetWave - 0.42) * (0.008 * pOrder + 0.01 * uParam.z) * exp(-r * 0.65);

    // Random primordial agitation in Phase 1
    float chaos = 1.0 - smoothstep(4.0, 15.0, t);
    if (chaos > 0.01) {
        float sp = hash12(floor(vUV * 128.0) + fract(t * 17.0) * 91.0);
        dv += (sp - 0.52) * 0.05 * chaos;
    }

    float nu = clamp(u + du * 0.95, 0.0, 1.0);
    float nv = clamp(v + dv * 0.95, 0.0, 1.0);
    float nw = mix(wave, clamp(targetWave * (0.6 + 0.4 * uParam.z), 0.0, 1.0), 0.08);

    fragColor = vec4(nu, nv, nw, 1.0);
}
