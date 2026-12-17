#version 450 core
in vec2 vUV;
out vec4 fragColor;

uniform sampler2D uTex;
uniform vec4 uBloom; // x=1/w, y=1/h, z=threshold (0 for blur pass, >0 for extract), w=radius

void main() {
    vec2 off = uBloom.xy * uBloom.w;
    vec3 s = texture(uTex, vUV).rgb * 0.28
           + (texture(uTex, vUV + vec2( off.x,  off.y)).rgb
            + texture(uTex, vUV + vec2(-off.x,  off.y)).rgb
            + texture(uTex, vUV + vec2( off.x, -off.y)).rgb
            + texture(uTex, vUV + vec2(-off.x, -off.y)).rgb) * 0.18;

    if (uBloom.z > 0.0) {
        float lum = dot(s, vec3(0.2126, 0.7152, 0.0722));
        float knee = smoothstep(uBloom.z * 0.65, uBloom.z * 1.35, lum);
        s *= knee;
    }
    fragColor = vec4(s, 1.0);
}
