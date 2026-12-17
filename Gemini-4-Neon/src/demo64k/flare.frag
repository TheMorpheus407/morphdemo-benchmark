#version 450 core
in vec2 vUV;
out vec4 fragColor;

uniform sampler2D uScene;
uniform vec4 uFlare; // x=time, y=kick, z=lead, w=act45

void main() {
    // 1. Volumetric radial crepuscular god-rays streaming from center monument/sun
    vec2 sunUV = vec2(0.5, 0.52);
    vec2 delta = (vUV - sunUV) * (1.0 / 28.0);
    vec2 cur = vUV;
    vec3 rays = vec3(0.0);
    float decay = 1.0;
    for (int i = 0; i < 28; i++) {
        cur -= delta;
        vec3 s = texture(uScene, clamp(cur, 0.0, 1.0)).rgb;
        float lum = dot(s, vec3(0.2126, 0.7152, 0.0722));
        rays += s * smoothstep(1.55, 3.6, lum) * decay;
        decay *= 0.935;
    }
    rays *= (0.018 + 0.012 * uFlare.w + 0.010 * uFlare.y);

    // 2. Signature cinematic anamorphic horizontal lens streak flare!
    vec3 streak = vec3(0.0);
    for (int k = -8; k <= 8; k++) {
        float fk = float(k);
        vec2 suv = vec2(vUV.x + fk * 0.011, vUV.y);
        vec3 s = texture(uScene, clamp(suv, 0.0, 1.0)).rgb;
        float lum = dot(s, vec3(0.2126, 0.7152, 0.0722));
        float w = exp(-abs(fk) * 0.28) * smoothstep(1.75, 4.0, lum);
        streak += s * w;
    }
    // Classic cool-cyan & warm-gold anamorphic lens tint
    streak *= mix(vec3(0.45, 0.85, 1.25), vec3(1.15, 0.88, 0.55), uFlare.w * 0.55) * (0.036 + 0.020 * uFlare.z);

    fragColor = vec4(rays + streak, 1.0);
}
