#version 450 core
in vec2 vUV;
out vec4 fragColor;

uniform sampler2D uScene;
uniform sampler2D uBloom1;
uniform sampler2D uBloom2;
uniform sampler2D uBloom3;
uniform sampler2D uFlare;
uniform vec4 uPost; // x=time, y=kick, z=energy, w=act45

float hash12(vec2 p) {
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

void main() {
    float t = uPost.x;
    vec2 d = vUV - 0.5;
    float r2 = dot(d, d);

    // Subtle IMAX lens radial chromatic aberration synced to impact hits
    float ca = (0.0016 + 0.0038 * uPost.y) * r2;
    vec3 col;
    col.r = texture(uScene, vUV + d * ca).r;
    col.g = texture(uScene, vUV).g;
    col.b = texture(uScene, vUV - d * ca).b;

    // 3-tier Dual-Kawase HDR Bloom + Volumetric God-Rays + Anamorphic Streak Flares
    vec3 b1 = texture(uBloom1, vUV).rgb;
    vec3 b2 = texture(uBloom2, vUV).rgb;
    vec3 b3 = texture(uBloom3, vUV).rgb;
    vec3 fl = texture(uFlare, vUV).rgb;
    col += (b1 * 0.22 + b2 * 0.28 + b3 * 0.32) * (0.48 + 0.14 * uPost.z) + fl * 0.55;

    // Cinematic vignette + crisp 35mm organic film grain
    col *= clamp(1.0 - r2 * 0.82, 0.20, 1.0);
    col += (hash12(gl_FragCoord.xy + fract(t * 24.0) * 73.0) - 0.5) * 0.013;

    // ACES Filmic Tone Mapping + gamma
    col = (col * (2.51 * col + 0.03)) / (col * (2.43 * col + 0.59) + 0.14);
    col = pow(clamp(col, 0.0, 1.0), vec3(1.0 / 2.2));

    // Smooth opening fade-in (0..1.8s) and grand finale fade-out (59.0..62.0s)
    float fade = smoothstep(0.0, 1.8, t) * (1.0 - smoothstep(59.0, 61.8, t));
    fragColor = vec4(col * fade, 1.0);
}
