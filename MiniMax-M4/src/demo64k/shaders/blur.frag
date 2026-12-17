#version 330 core
/* blur.frag -- separable 9 tap gaussian; also used to downsample and to
 * apply the bright pass threshold of the bloom chain. */
out vec4 o;
uniform sampler2D T;
uniform vec2  UVS;    /* 1 / size of the render target          */
uniform vec2  DIR;    /* step in uv units of the source texture */
uniform float TH;     /* bright pass threshold (0 = off)        */

void main(){
    vec2 uv = gl_FragCoord.xy*UVS;
    const float w[5] = float[5](0.227027, 0.1945946, 0.1216216, 0.054054, 0.016216);
    vec3 c = texture(T, uv).rgb*w[0];
    for (int i = 1; i < 5; i++) {
        vec2 d = DIR*float(i);
        c += (texture(T, uv + d).rgb + texture(T, uv - d).rgb)*w[i];
    }
    c = max(c - TH, 0.0);
    o = vec4(c, 1.0);
}
