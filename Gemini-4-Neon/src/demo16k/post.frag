#version 450 core
in vec2 vUV;
out vec4 fragColor;

uniform sampler2D uScene;
uniform sampler2D uBloom1;
uniform sampler2D uBloom2;
uniform vec4 uPost; // x=time, y=kick, z=pad, w=aspect

float hash12(vec2 p) {
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

void main() {
    float t = uPost.x;
    vec2 d = vUV - 0.5;
    float r2 = dot(d, d);

    // Subtle organic liquid-prism chromatic dispersion toward screen corners
    float ca = (0.0018 + 0.0032 * uPost.y) * r2;
    vec3 col;
    col.r = texture(uScene, vUV + d * ca).r;
    col.g = texture(uScene, vUV).g;
    col.b = texture(uScene, vUV - d * ca).b;

    // Combine two-stage HDR Kawase bloom
    vec3 b1 = texture(uBloom1, vUV).rgb;
    vec3 b2 = texture(uBloom2, vUV).rgb;
    col += (b1 * 0.36 + b2 * 0.44) * (0.85 + 0.25 * uPost.z);

    // Soft optical vignette + fine organic film grain
    col *= clamp(1.0 - r2 * 0.85, 0.22, 1.0);
    col += (hash12(gl_FragCoord.xy + fract(t) * 61.0) - 0.5) * 0.012;

    // ACES Filmic tone mapping + gamma
    col = (col * (2.51 * col + 0.03)) / (col * (2.43 * col + 0.59) + 0.14);
    col = pow(clamp(col, 0.0, 1.0), vec3(1.0 / 2.2));

    // Smooth fade-in (0..1.8s) and fade-out (57.0..60.0s)
    float fade = smoothstep(0.0, 1.8, t) * (1.0 - smoothstep(57.0, 59.8, t));
    fragColor = vec4(col * fade, 1.0);
}
