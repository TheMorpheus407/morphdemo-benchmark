/* Generated split-out shaders; include once, compile the tier flags. */
#ifndef MORPH_SHADERS_H
#define MORPH_SHADERS_H
#include <string.h>

const char VERT[] =
    "#version 330 core\n"
    "layout(location = 0) in vec2 a_pos;\n"
    "void main() { gl_Position = vec4(a_pos, 0.0, 1.0); }\n";

/* letters: MORPH as stroked segments */
const char LETTERS[] =
    "float segSDF(vec2 p, vec2 a, vec2 b, float w) {\n"
    "    vec2 ba = b - a;\n"
    "    vec2 pa = p - a;\n"
    "    float h = clamp(dot(pa, ba) / dot(ba, ba), 0.0, 1.0);\n"
    "    return length(pa - ba * h) - w;\n"
    "}\n"
    "float letterM(vec2 p) {\n"
    "    float d = 1e3;\n"
    "    d = min(d, segSDF(p, vec2(0.0, 0.0), vec2(0.0, 1.0), 0.10));\n"
    "    d = min(d, segSDF(p, vec2(0.0, 1.0), vec2(0.5, 0.46), 0.10));\n"
    "    d = min(d, segSDF(p, vec2(0.5, 0.46), vec2(1.0, 1.0), 0.10));\n"
    "    d = min(d, segSDF(p, vec2(1.0, 1.0), vec2(1.0, 0.0), 0.10));\n"
    "    return d;\n"
    "}\n"
    "float letterO(vec2 p) {\n"
    "    return abs(length(p - vec2(0.5, 0.5)) - 0.44) - 0.075;\n"
    "}\n"
    "float letterR(vec2 p) {\n"
    "    float d = 1e3;\n"
    "    d = min(d, segSDF(p, vec2(0.0, 0.0), vec2(0.0, 1.0), 0.10));\n"
    "    d = min(d, segSDF(p, vec2(0.0, 1.0), vec2(0.62, 1.0), 0.10));\n"
    "    d = min(d, segSDF(p, vec2(0.62, 1.0), vec2(0.62, 0.54), 0.10));\n"
    "    d = min(d, segSDF(p, vec2(0.62, 0.54), vec2(0.0, 0.54), 0.10));\n"
    "    d = min(d, segSDF(p, vec2(0.0, 0.54), vec2(0.64, 0.0), 0.10));\n"
    "    return d;\n"
    "}\n"
    "float letterP(vec2 p) {\n"
    "    float d = 1e3;\n"
    "    d = min(d, segSDF(p, vec2(0.0, 0.0), vec2(0.0, 1.0), 0.10));\n"
    "    d = min(d, segSDF(p, vec2(0.0, 1.0), vec2(0.58, 1.0), 0.10));\n"
    "    d = min(d, segSDF(p, vec2(0.58, 1.0), vec2(0.58, 0.52), 0.10));\n"
    "    d = min(d, segSDF(p, vec2(0.58, 0.52), vec2(0.0, 0.52), 0.10));\n"
    "    return d;\n"
    "}\n"
    "float letterH(vec2 p) {\n"
    "    float d = 1e3;\n"
    "    d = min(d, segSDF(p, vec2(0.0, 0.0), vec2(0.0, 1.0), 0.10));\n"
    "    d = min(d, segSDF(p, vec2(1.0, 0.0), vec2(1.0, 1.0), 0.10));\n"
    "    d = min(d, segSDF(p, vec2(0.0, 0.5), vec2(1.0, 0.5), 0.10));\n"
    "    return d;\n"
    "}\n"
    "float morphText(vec2 p, float o) {\n"
    "    float h = 0.30;\n"
    "    vec2 c = vec2(0.0, 0.10);\n"
    "    float x0 = -(5.0 + 4.0 * 0.32) * 0.5;\n"
    "    float lx = (p.x - c.x) / h;\n"
    "    float ly = (p.y - c.y) / h + 0.5;\n"
    "    float d = 1e3;\n"
    "    for (int i = 0; i < 5; i++) {\n"
    "        float xo = x0 + float(i) * 1.32;\n"
    "        if (ly < -0.25 || ly > 1.25) continue;\n"
    "        if (lx < xo - 0.18 || lx > xo + 1.18) continue;\n"
    "        float dd = 1e3;\n"
    "        if (i == 0) dd = letterM(vec2(lx - xo, ly));\n"
    "        if (i == 1) dd = letterO(vec2(lx - xo, ly));\n"
    "        if (i == 2) dd = letterR(vec2(lx - xo, ly));\n"
    "        if (i == 3) dd = letterP(vec2(lx - xo, ly));\n"
    "        if (i == 4) dd = letterH(vec2(lx - xo, ly));\n"
    "        d = min(d, dd);\n"
    "    }\n"
    "    return d;\n"
    "}\n";

#if TIER_FBM >= 4
const char FBM_FN[] =
    "float fbm(vec2 p) {\n"
    "    float v = 0.0;\n"
    "    float a = 0.5;\n"
    "    for (int i = 0; i < 4; i++) {\n"
    "        v += a * noise(p);\n"
    "        p = p * 2.03 + vec2(17.3, 9.7);\n"
    "        a *= 0.5;\n"
    "    }\n"
    "    return v;\n"
    "}\n";
#elif TIER_FBM == 3
const char FBM_FN[] =
    "float fbm(vec2 p) {\n"
    "    float v = 0.0;\n"
    "    float a = 0.5;\n"
    "    for (int i = 0; i < 3; i++) {\n"
    "        v += a * noise(p);\n"
    "        p = p * 2.13 + vec2(13.7, 11.1);\n"
    "        a *= 0.5;\n"
    "    }\n"
    "    return v;\n"
    "}\n";
#else
const char FBM_FN[] =
    "float fbm(vec2 p) {\n"
    "    float v = 0.0;\n"
    "    float a = 0.5;\n"
    "    for (int i = 0; i < 2; i++) {\n"
    "        v += a * noise(p);\n"
    "        p = p * 2.20 + vec2(9.7, 13.1);\n"
    "        a *= 0.5;\n"
    "    }\n"
    "    return v;\n"
    "}\n";
#endif

const char COMMON_HEAD[] =
    "uniform vec2 u_res;\n"
    "uniform float u_time;\n"
    "uniform float u_order;\n"
    "uniform float u_pulse;\n"
    "const float PI = 3.14159265358979323846;\n"
    "float hash1(vec2 p) {\n"
    "    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);\n"
    "}\n"
    "float noise(vec2 p) {\n"
    "    vec2 i = floor(p);\n"
    "    vec2 f = fract(p);\n"
    "    f = f * f * (3.0 - 2.0 * f);\n"
    "    float a = hash1(i);\n"
    "    float b = hash1(i + vec2(1.0, 0.0));\n"
    "    float c = hash1(i + vec2(0.0, 1.0));\n"
    "    float d = hash1(i + vec2(1.0, 1.0));\n"
    "    return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);\n"
    "}\n";

const char COMMON_MAIN_PRE[] =
    "void main() {\n"
    "    vec2 uv = (gl_FragCoord.xy * 2.0 - u_res) / u_res.y;\n"
    "    float t = u_time;\n"
    "    float o = u_order;\n"
    "    float r = length(uv);\n"
    "    float grain = hash1(gl_FragCoord.xy * 0.75 + vec2(t * 913.1, -t * 511.7));\n"
    "    float nbig = fbm(uv * 2.6 + vec2(t * 0.070, -t * 0.045));\n"
    "    float spark = hash1(floor(uv * 130.0) + vec2(floor(t * 14.0), floor(t * 9.0)));\n"
    "    vec3 emergence = vec3(0.018, 0.022, 0.040);\n"
    "    emergence += vec3(0.55, 0.11, 0.04) * pow(max(nbig - 0.42, 0.0), 3.6);\n"
    "    emergence += vec3(0.10, 0.34, 0.40) * smoothstep(0.60, 0.92, fbm(uv * 5.2 - vec2(t * 0.11, 0.0))) * 0.50;\n"
    "    float band = hash1(vec2(floor(t * 9.0), floor(uv.y * 20.0)));\n"
    "    float glitch = smoothstep(0.78, 0.95, band) * smoothstep(0.30, 0.75, nbig);\n"
    "    emergence += vec3(0.62, 0.28, 0.14) * glitch * 1.15;\n"
    "    emergence *= 1.0 - 0.22 * sin(uv.y * 155.0 + t * 2.5);\n"
    "    emergence += vec3(1.00, 0.72, 0.38) * (spark * spark * 0.55);\n"
    "    emergence += (grain - 0.5) * 0.10;\n"
    "    float emergenceFade = 1.0 - smoothstep(0.10, 0.42, o);\n"
    "    float grid = 0.0;\n"
    "    float ridge = 0.0;\n"
    "    {\n"
    "        vec2 gp = uv * vec2(9.0, 5.6) - vec2(t * 0.28, t * 0.17);\n"
    "        vec2 gf = abs(fract(gp) - 0.5);\n"
    "        float gln = 1.0 - smoothstep(0.02, 0.10, min(gf.x, gf.y));\n"
    "        grid = gln * 0.55 + smoothstep(0.86, 0.99, fbm(uv * 6.5 + vec2(0.0, t * 0.25))) * 0.45;\n"
    "        float wf = 1.0 - abs(noise(uv * 1.7 + vec2(t * 0.15, 0.0)) * 2.0 - 1.0);\n"
    "        ridge = pow(wf, 6.0);\n"
    "    }\n"
    "    vec3 transformation = mix(vec3(0.022, 0.055, 0.11), vec3(0.085, 0.27, 0.40), nbig);\n"
    "    transformation += vec3(0.15, 0.62, 0.70) * grid;\n"
    "    transformation += vec3(1.00, 0.76, 0.40) * ridge * 1.05;\n"
    "    transformation *= 1.0 + u_pulse * 0.30;\n"
    "    float transFade = smoothstep(0.10, 0.32, o) * (1.0 - smoothstep(0.78, 0.92, o));\n"
    "    float rings = 0.5 + 0.5 * sin(r * 24.0 - t * 1.6);\n"
    "    float breathe = 0.90 + 0.10 * sin(t * 1.35) + u_pulse * 0.35;\n"
    "    vec3 resolution = mix(vec3(0.045, 0.030, 0.085), vec3(0.16, 0.085, 0.16), rings);\n"
    "    resolution = mix(resolution, vec3(0.30, 0.17, 0.055), smoothstep(0.18, 0.9, rings) * 0.32);\n"
    "    resolution += vec3(0.34, 0.20, 0.08) * smoothstep(0.60, 0.0, r);\n"
    "    resolution *= breathe;\n"
    "    float resFade = smoothstep(0.78, 0.94, o);\n"
    "    vec3 col = emergence * emergenceFade + transformation * transFade + resolution * resFade;\n"
    "    float reveal = smoothstep(0.72, 0.94, o);\n"
    "    float td = morphText(uv, o);\n"
    "    float core = 1.0 - smoothstep(0.010, 0.026, td);\n"
    "    float halo = exp(-td * 8.5) * 0.55;\n"
    "    vec3 gold = vec3(1.00, 0.85, 0.46);\n"
    "    float shimmer = 0.90 + 0.10 * sin(t * 2.2);\n"
    "    vec3 textCol = gold * (core * 1.4 + halo * 0.6) * shimmer;\n"
    "    col = mix(col, textCol, min(1.0, core + halo * 0.7) * reveal);\n"
    "    float vignette = 1.0 - 0.45 * smoothstep(0.35, 1.05, r);\n"
    "    col *= vignette;\n"
    "    gl_FragColor = vec4(col, 1.0);\n"
    "}\n";

char fragBuf[24576];

const char *getFrag() {
    fragBuf[0] = '\0';
    strcat(fragBuf, COMMON_HEAD);
    strcat(fragBuf, FBM_FN);
    strcat(fragBuf, LETTERS);
    strcat(fragBuf, COMMON_MAIN_PRE);
    return fragBuf;
}


#endif /* MORPH_SHADERS_H */
