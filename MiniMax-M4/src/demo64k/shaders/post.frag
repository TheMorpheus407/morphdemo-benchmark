#version 330 core
/* post.frag -- final composite: bloom, chromatic aberration, tone mapping,
 * vignette, film grain and the master fade. */
out vec4 o;
uniform sampler2D A;      /* scene, full resolution        */
uniform sampler2D B;      /* bloom level 1 (1/4)           */
uniform sampler2D C;      /* bloom level 2 (1/16)          */
uniform vec2  R;
uniform float T, K, IMP, FADE;

float hash12(vec2 p){
    vec3 p3 = fract(vec3(p.xyx)*0.1031);
    p3 += dot(p3, p3.yzx+33.33);
    return fract((p3.x+p3.y)*p3.z);
}

void main(){
    vec2 uv = gl_FragCoord.xy/R;
    vec2 d = uv - 0.5;
    float ca = 0.0015 + 0.0050*K + 0.010*IMP;
    vec3 c;
    c.r = texture(A, uv + d*ca).r;
    c.g = texture(A, uv).g;
    c.b = texture(A, uv - d*ca).b;
    vec3 bl = texture(B, uv).rgb*0.55 + texture(C, uv).rgb*0.85;
    c += bl;
    c = 1.0 - exp(-c*1.25);                          /* tone map           */
    c *= 1.0 - 0.85*dot(d, d);                        /* vignette           */
    c = pow(c, vec3(0.4545));                         /* gamma              */
    c += (hash12(gl_FragCoord.xy + fract(T)*311.0) - 0.5)*0.030;   /* grain  */
    o = vec4(c*FADE, 1.0);
}
