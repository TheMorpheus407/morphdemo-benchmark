#version 450 core
in vec2 vUV;
layout(location = 0) out vec4 outColor;
layout(location = 1) out float outDepth;

uniform vec4 uTimeRes; // x=t, y=w, z=h, w=beat
uniform vec4 uSync1;   // x=kick, y=snare, z=bass, w=arp
uniform vec4 uSync2;   // x=pad, y=lead, z=noise, w=energy
uniform vec4 uCamPos;  // xyz=ro, w=fov
uniform vec4 uCamTgt;  // xyz=ta, w=roll

float hash12(vec2 p) {
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

float hash13(vec3 p3) {
    p3 = fract(p3 * 0.1031);
    p3 += dot(p3, p3.zyx + 31.32);
    return fract((p3.x + p3.y) * p3.z);
}

float noise3(vec3 p) {
    vec3 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    float n000 = hash13(i);
    float n100 = hash13(i + vec3(1, 0, 0));
    float n010 = hash13(i + vec3(0, 1, 0));
    float n110 = hash13(i + vec3(1, 1, 0));
    float n001 = hash13(i + vec3(0, 0, 1));
    float n101 = hash13(i + vec3(1, 0, 1));
    float n011 = hash13(i + vec3(0, 1, 1));
    float n111 = hash13(i + vec3(1, 1, 1));
    return mix(
        mix(mix(n000, n100, f.x), mix(n010, n110, f.x), f.y),
        mix(mix(n001, n101, f.x), mix(n011, n111, f.x), f.y),
        f.z
    );
}

mat2 rot(float a) {
    float c = cos(a), s = sin(a);
    return mat2(c, -s, s, c);
}

float sdBox(vec3 p, vec3 b) {
    vec3 d = abs(p) - b;
    return length(max(d, 0.0)) + min(max(d.x, max(d.y, d.z)), 0.0);
}

float sdSeg(vec2 p, vec2 a, vec2 b) {
    p -= a; b -= a;
    return length(p - b * clamp(dot(p, b) / dot(b, b), 0.0, 1.0));
}

// Monumental chiseled architectural 3D "MORPH" SDF
const int M_SEG[14] = int[](
    0x0006, 0x0613, 0x1326, 0x2620,
    0x6066, 0x667E, 0x7E85, 0x8584, 0x847B, 0x7B63,
    0x7380, 0xC0C6, 0xE0E6, 0xC3E3
);

float sdMorph3D(vec3 p, float depth, float bevel) {
    vec2 q = p.xy * 4.0 + vec2(14.0, 3.0);
    vec2 ob = abs(q - vec2(8.0, 3.0)) - vec2(1.48, 2.48);
    float d = abs(length(max(ob, 0.0)) + min(max(ob.x, ob.y), 0.0) - 0.52);
    for (int i = 0; i < 14; i++) {
        int v = M_SEG[i];
        vec2 a = vec2((v >> 11) & 31, (v >> 8) & 7);
        vec2 b = vec2((v >> 3) & 31, v & 7);
        d = min(d, sdSeg(q, a, b));
        if (i > 3 && i < 10) d = min(d, sdSeg(q - vec2(6.0, 0.0), a, b));
    }
    vec2 e = vec2((d - 0.46) / 4.0, abs(p.z) - depth);
    return min(max(e.x, e.y), 0.0) + length(max(e, 0.0)) - bevel;
}

// 5-Act smooth weights across 0..62s
void getActs(float t, out float a1, out float a2, out float a3, out float a4, out float a5) {
    float s1 = smoothstep(10.0, 14.5, t);
    float s2 = smoothstep(23.0, 27.5, t);
    float s3 = smoothstep(37.0, 41.0, t);
    float s4 = smoothstep(50.0, 54.0, t);
    a1 = 1.0 - s1;
    a2 = s1 * (1.0 - s2);
    a3 = s2 * (1.0 - s3);
    a4 = s3 * (1.0 - s4);
    a5 = s4;
}

// Material IDs:
// 1 = dark brushed titanium megastructure
// 2 = molten amber / plasma cyan emissive conduit
// 3 = chiseled forged titanium-and-gold "MORPH" monument
// 4 = mirror-black volcanic obsidian ocean
// 5 = eclipsing solar corona monolith ring
vec2 mapScene(vec3 p, float t, float a1, float a2, float a3, float a4, float a5) {
    vec2 res = vec2(1e5, 0.0);

    // === ACT I & II: Volcanic Obsidian Canyon & Awakening Rib Megastructure ===
    if (a1 + a2 > 0.01) {
        vec3 cp = p;
        cp.z += t * (1.2 + 5.2 * a2);
        // Canyon walls flanking a central chasm
        float canyonW = 3.2 + 0.8 * sin(cp.z * 0.22) + a1 * 2.0;
        float wall = canyonW - abs(cp.x);
        // Stepped brutalist obsidian monolith ribs along walls
        vec3 rp = vec3(abs(cp.x) - canyonW, cp.y, mod(cp.z, 3.2) - 1.6);
        float rib = sdBox(rp - vec3(1.1, 0.0, 0.0), vec3(1.25, 5.5 + 1.5 * sin(floor(cp.z / 3.2) * 1.7), 0.42));
        // Chaotic distortion in Act I that locks into crisp brutalist geometry in Act II
        float jitt = a1 * (sin(cp.x * 3.5 + t * 5.0) * sin(cp.y * 3.0 - t * 4.0) * 0.35);
        float dCan = min(max(wall, -2.5 - cp.y), rib) + jitt;
        // Volcanic canyon floor with glowing magma-copper fissure
        float fl = cp.y + 2.35 - 0.25 * sin(cp.x * 1.6) * cos(cp.z * 0.6) * a2;
        if (dCan < res.x) res = vec2(dCan, 1.0);
        if (fl < res.x) res = vec2(fl, (abs(cp.x) < 0.22 + 0.12 * uSync1.x && a2 > 0.15) ? 2.0 : 1.0);
        // Glowing conduit strips recessed into monolith ribs
        float strip = sdBox(rp - vec3(-0.08, 0.0, 0.0), vec3(0.05, 4.5, 0.06));
        if (a2 > 0.05 && strip < res.x) res = vec2(strip, 2.0);
    }

    // === ACT III: Cyber-Gothic Fractal Titanium Cathedral & Brass Gyroscope Vaults ===
    if (a3 > 0.01) {
        // Grand 16-column radial titanium cathedral colonnade
        vec3 cp = p;
        cp.xz *= rot(t * 0.08);
        float ang = atan(cp.z, cp.x);
        float sec = 6.2831853 / 16.0;
        float qa = mod(ang + sec * 0.5, sec) - sec * 0.5;
        float rad = length(cp.xz);
        vec3 sp = vec3(rad - 11.2, mod(cp.y + 2.0, 4.0) - 2.0, qa * rad);
        // KIFS-carved gothic capital details on each titanium pillar
        vec3 fp = sp;
        for (int i = 0; i < 2; i++) {
            fp = abs(fp) - vec3(0.32, 0.55, 0.28);
            fp.xy *= rot(0.35);
        }
        float pil = min(sdBox(vec3(rad - 11.2, cp.y, qa * rad), vec3(0.45, 9.5, 0.45)), sdBox(fp, vec3(0.20, 0.95, 0.20)));
        float vein = sdBox(vec3(rad - 10.70, cp.y, qa * rad), vec3(0.05, 9.0, 0.06));
        // Push outward cleanly during transition out of Act III
        pil += (1.0 - a3) * 4.0;
        vein += (1.0 - a3) * 4.0;
        if (pil < res.x) res = vec2(pil, 1.0);
        if (vein < res.x) res = vec2(vein, 2.0);

        // Towering central fractal gyroscope rings in the cathedral nave
        for (int k = 0; k < 3; k++) {
            float fk = float(k);
            vec3 gp = p - vec3(0.0, 0.25, 0.4);
            gp.xy *= rot(t * (0.42 + 0.18 * fk) * (k == 1 ? -1.0 : 1.0));
            gp.yz *= rot(0.55 * fk + t * 0.22);
            float gr = length(vec2(length(gp.xy) - (3.3 + fk * 1.15 + 0.18 * uSync1.x), gp.z)) - 0.075;
            gr += (1.0 - a3) * 3.5;
            if (gr < res.x) res = vec2(gr, (k == 1) ? 2.0 : 1.0);
        }
        // Reflective cathedral marble floor
        float cfl = p.y + 2.8;
        if (cfl < res.x) res = vec2(cfl, 4.0);
    }

    // === ACT IV & V: APOTHEOSIS & EQUILIBRIUM — Colossal 3D "MORPH" Monument over Mirror Sea ===
    float monW = a4 + a5;
    if (monW > 0.01) {
        // Infinite obsidian mirror ocean rising cleanly into place
        float seaY = mix(-4.2, -1.55, smoothstep(37.5, 43.0, t));
        float dSea = p.y - seaY;
        if (dSea < res.x) res = vec2(dSea, 4.0);

        // Colossal forged brushed-titanium & gold 3D "MORPH" monument
        vec3 mp = p - vec3(0.0, 0.35, 0.0);
        float reveal = smoothstep(38.2, 41.5, t);
        float sway = sin(t * 0.32) * 0.14 * (1.0 - 0.65 * a5);
        mp.xz *= rot(sway);
        // Forging vertical rise + kinetic lock-in right at the 39s drop!
        mp.y += sin(floor(mp.x * 1.1) * 2.4 + t * 3.0) * (1.0 - reveal) * 1.6;
        float dM = sdMorph3D(mp, 0.24 + 0.05 * uSync1.x, 0.036);
        dM = max(dM, (1.0 - smoothstep(37.5, 39.2, t)) * 3.0);
        if (dM < res.x) res = vec2(dM, 3.0);

        // Eclipsing Celestial Solar-Corona Monolith Ring framing MORPH
        vec3 sp = p - vec3(0.0, 0.35, 1.45);
        float sRing = length(vec2(length(sp.xy) - (3.65 + 0.18 * uSync1.x * a4), sp.z)) - 0.085;
        // Precision outer astrolabe dial ring
        vec3 sp2 = p - vec3(0.0, 0.35, 1.45);
        sp2.xy *= rot(-t * 0.18);
        sp2.yz *= rot(0.32 * a4 + 0.08 * a5);
        float sRing2 = length(vec2(length(sp2.xy) - 4.75, sp2.z)) - 0.048;
        sRing += (1.0 - smoothstep(38.0, 40.5, t)) * 4.0;
        sRing2 += (1.0 - smoothstep(38.5, 41.5, t)) * 4.0;
        if (sRing < res.x) res = vec2(sRing, 5.0);
        if (sRing2 < res.x) res = vec2(sRing2, 1.0);
    }

    return res;
}

vec3 calcNormal(vec3 p, float t, float a1, float a2, float a3, float a4, float a5) {
    vec2 e = vec2(0.003, -0.003);
    return normalize(
        e.xyy * mapScene(p + e.xyy, t, a1, a2, a3, a4, a5).x +
        e.yyx * mapScene(p + e.yyx, t, a1, a2, a3, a4, a5).x +
        e.yxy * mapScene(p + e.yxy, t, a1, a2, a3, a4, a5).x +
        e.xxx * mapScene(p + e.xxx, t, a1, a2, a3, a4, a5).x
    );
}

float calcAO(vec3 p, vec3 n, float t, float a1, float a2, float a3, float a4, float a5) {
    float occ = 0.0, sca = 1.0;
    for (int i = 1; i <= 4; i++) {
        float h = 0.12 * float(i);
        float d = mapScene(p + h * n, t, a1, a2, a3, a4, a5).x;
        occ += (h - d) * sca;
        sca *= 0.62;
    }
    return clamp(1.0 - 1.6 * occ, 0.08, 1.0);
}

void main() {
    float t = uTimeRes.x;
    vec2 res = uTimeRes.yz;
    vec2 uv = (gl_FragCoord.xy - 0.5 * res) / res.y;

    float a1, a2, a3, a4, a5;
    getActs(t, a1, a2, a3, a4, a5);

    vec3 ro = uCamPos.xyz;
    vec3 ta = uCamTgt.xyz;
    vec3 fw = normalize(ta - ro);
    vec3 rt = normalize(cross(vec3(0.0, 1.0, 0.0), fw));
    vec3 up = cross(fw, rt);
    vec2 ruv = uv * rot(uCamTgt.w);
    vec3 rd = normalize(fw * uCamPos.w + rt * ruv.x + up * ruv.y);

    // Signature IMAX sci-fi palette: volcanic obsidian, molten copper-amber, electric cyan, titanium gold
    vec3 cAmber = vec3(1.00, 0.45, 0.10);
    vec3 cCyan  = vec3(0.04, 0.86, 1.00);
    vec3 cGold  = vec3(1.00, 0.78, 0.34);
    vec3 cPrimary = cCyan * a1 + cAmber * a2 + mix(cCyan, cGold, 0.45) * a3 + cGold * a4 + mix(cGold, vec3(0.45, 0.85, 1.0), 0.42) * a5;
    vec3 cSecond  = cAmber * a1 + cCyan * a2 + cAmber * a3 + cCyan * a4 + cGold * a5;
    vec3 lightDir = normalize(vec3(0.42, 0.72, -0.58));

    vec3 col = vec3(0.0);
    float att = 1.0;
    float primaryDepth = 80.0;

    // Unified 2-bounce HDR raymarcher (primary + mirror obsidian sea reflection)
    for (int bnc = 0; bnc < 2; bnc++) {
        // Deep cosmic obsidian-sapphire sky with tight solar corona & Act V starfield
        vec3 bg = mix(vec3(0.003, 0.005, 0.014), vec3(0.010, 0.018, 0.044), clamp(rd.y * 0.7 + 0.5, 0.0, 1.0));
        float sunDot = max(dot(rd, normalize(vec3(0.0, 0.05, 1.0))), 0.0);
        float corona = pow(sunDot, 52.0) * (0.12 + 0.24 * a4 + 0.14 * a5 + 0.10 * uSync2.x);
        float horizon = exp(-abs(rd.y + 0.02) * 18.0) * (0.14 * a2 + 0.12 * a4 + 0.10 * a5);
        bg += cPrimary * (corona + horizon);

        // Crisp pinpoint cosmic starfield emerging cleanly in Act IV/V night sky
        if (rd.y > -0.05 && (a4 + a5) > 0.05) {
            vec2 sP = rd.xy / max(abs(rd.z) + 0.25, 0.25) * 140.0;
            vec2 sCell = floor(sP);
            vec2 sF = fract(sP) - 0.5;
            float sh = hash12(sCell);
            float star = step(0.984, sh) * exp(-dot(sF, sF) * 65.0) * (0.45 + 0.55 * sin(t * 2.5 + sh * 80.0));
            bg += mix(vec3(0.75, 0.90, 1.0), cGold, fract(sh * 17.3)) * star * (0.40 * a4 + 1.15 * a5);
        }

        // Subtle volumetric nebular cloud wisps in upper sky (zero washout)
        if (bnc == 0 && rd.y > -0.15) {
            vec3 np = rd * (3.5 / max(rd.y + 0.35, 0.12)) + vec3(0.0, 0.0, t * 0.35);
            float neb = noise3(np * 0.6) * 0.6 + noise3(np * 1.35) * 0.4;
            neb = smoothstep(0.48, 0.88, neb) * exp(-abs(rd.y - 0.18) * 5.0);
            bg += mix(cSecond, cPrimary, 0.5) * neb * (0.08 + 0.10 * uSync2.x + 0.08 * a5);
        }

        float d = 0.0, mt = 0.0;
        vec3 glowAcc = vec3(0.0);
        vec3 p = ro;
        int steps = (bnc == 0) ? 96 : 48;

        for (int i = 0; i < steps; i++) {
            p = ro + rd * d;
            vec2 h = mapScene(p, t, a1, a2, a3, a4, a5);
            if (h.y == 2.0) {
                glowAcc += cPrimary * (0.005 / (0.06 + abs(h.x) * 14.0));
            } else if (h.y == 5.0) {
                glowAcc += mix(cGold, cPrimary, 0.5 * a5) * (0.007 / (0.06 + abs(h.x) * 12.0));
            } else if (h.y == 3.0) {
                glowAcc += mix(cAmber, cGold, 0.65) * (0.0025 / (0.07 + abs(h.x) * 16.0));
            }
            if (h.x < 0.003 || d > 50.0) {
                if (h.x < 0.003) mt = h.y;
                break;
            }
            d += h.x * 0.86;
        }

        // Analytical infinite ocean horizon fallback so grazing ocean rays never leave step cutouts behind MORPH!
        if (mt < 0.5 && (a4 + a5) > 0.01 && rd.y < -0.0005) {
            float seaY = mix(-4.2, -1.55, smoothstep(37.5, 43.0, t));
            if (ro.y > seaY) {
                float tSea = (seaY - ro.y) / rd.y;
                if (tSea > 0.0 && tSea < 180.0) {
                    p = ro + rd * tSea;
                    d = tSea;
                    mt = 4.0;
                }
            }
        }

        // Record true linear ray depth along camera forward axis for GPU particle depth occlusion!
        if (bnc == 0) {
            primaryDepth = (mt > 0.5) ? dot(p - uCamPos.xyz, fw) : 80.0;
        }

        vec3 sc = bg;
        bool reflected = false;

        if (mt > 0.5) {
            vec3 n = (mt == 4.0) ? vec3(0.0, 1.0, 0.0) : calcNormal(p, t, a1, a2, a3, a4, a5);
            float ao = (mt == 4.0) ? 1.0 : calcAO(p, n, t, a1, a2, a3, a4, a5);
            float diff = max(dot(n, lightDir), 0.0);
            float diff2 = max(dot(n, normalize(vec3(-0.65, -0.15, -0.45))), 0.0);
            float spec = pow(max(dot(n, normalize(lightDir - rd)), 0.0), 80.0);
            float fres = pow(1.0 - max(dot(n, -rd), 0.0), 4.0);

            if (mt == 1.0) {
                // Brushed dark titanium & volcanic obsidian megastructure
                float panel = smoothstep(0.92, 0.98, abs(sin(p.y * 5.0))) * 0.15;
                vec3 base = vec3(0.028, 0.034, 0.048) * (0.20 + 1.15 * diff) * ao;
                sc = base + cSecond * diff2 * 0.22 * ao
                   + mix(vec3(0.95), cPrimary, 0.45) * spec * 1.25
                   + cPrimary * (fres * (0.28 + 0.38 * (1.0 - a1) + 0.45 * uSync1.x) + panel * (0.25 + uSync1.z));
            } else if (mt == 2.0) {
                // High-energy molten amber / plasma cyan conduit
                sc = cPrimary * (1.7 + 1.6 * uSync1.x + 0.7 * uSync1.w);
            } else if (mt == 3.0) {
                // Colossal forged dark-titanium & burnished 24K gold "MORPH" Monument
                float micro = noise3(p * 18.0) * 0.07;
                vec3 metalHi = mix(vec3(0.92, 0.58, 0.14), vec3(0.88, 0.78, 0.52), a5 * 0.55);
                vec3 gold = mix(vec3(0.045, 0.028, 0.012), metalHi, 0.10 + 0.90 * diff + micro);
                // Crisp forged ember rim glow along beveled edges
                float hotEdge = pow(fres, 2.6) * (0.65 + 0.48 * uSync1.x + 0.35 * uSync2.y);
                sc = gold * ao
                   + vec3(1.0, 0.93, 0.74) * pow(max(dot(n, normalize(lightDir - rd)), 0.0), 120.0) * 1.9
                   + mix(cAmber, cPrimary, 0.5) * hotEdge
                   + cSecond * diff2 * 0.22 * ao;
            } else if (mt == 4.0) {
                // Infinite mirror-black volcanic obsidian ocean with concentric harmonic wave rings!
                float rad = length(p.xz);
                float rip = pow(0.5 + 0.5 * sin(rad * 4.0 - t * 3.0), 6.0) * exp(-rad * 0.12);
                float grid = smoothstep(0.96, 0.995, max(abs(sin(p.x * 2.0)), abs(sin(p.z * 2.0)))) * a3 * 0.22;
                float distFade = exp(-d * d * 0.00045);
                col += att * (vec3(0.003, 0.005, 0.012) + cPrimary * (rip * (0.14 + 0.14 * uSync1.x) + grid)) * 0.48 * distFade;
                vec3 rn = normalize(n + vec3(cos(rad * 4.0 - t * 3.0), 0.0, sin(rad * 4.0 - t * 3.0)) * 0.006 * exp(-rad * 0.10));
                ro = p + rn * 0.025;
                rd = reflect(rd, rn);
                att *= (0.58 + 0.38 * fres) * distFade;
                reflected = true;
            } else if (mt == 5.0) {
                // Blazing eclipsing solar-corona monolith ring (shifting to serene celestial platinum-cyan in Act V)
                vec3 rCol = mix(mix(cAmber, vec3(1.0, 0.94, 0.78), 0.45 + 0.35 * uSync1.x), vec3(0.65, 0.88, 1.0), a5 * 0.45);
                sc = rCol * (1.85 + 0.85 * uSync2.y - 0.45 * a5);
            }

            if (!reflected) {
                float fog = 1.0 - exp(-d * d * (0.0024 - 0.0011 * a5));
                sc = mix(sc, bg, clamp(fog, 0.0, 1.0));
            }
        }

        sc += min(glowAcc * (0.10 + 0.08 * uSync1.x + 0.05 * uSync2.x), vec3(0.55));

        if (!reflected) {
            col += att * sc;
            break;
        }
    }

    // Act I: Sleek electromagnetic entropy scanlines & spark pulses dissolving into canyon ignition
    if (a1 > 0.001) {
        float chaos = a1 * (1.0 - smoothstep(4.0, 12.5, t));
        float band = floor(uv.y * 54.0 + floor(t * 16.0));
        float glitchLine = step(0.982, hash12(vec2(band, floor(t * 20.0)))) * 0.05;
        float sparks = pow(hash12(gl_FragCoord.xy + fract(t * 41.0) * 100.0), 10.0) * (0.55 + 0.85 * uSync2.z);
        col += mix(cCyan, cAmber, 0.35) * (glitchLine + sparks) * chaos;
    }

    // Act transition impact flashes (12s, 25s, 39s big Apotheosis drop, 52s)
    float flash = exp(-pow((t - 12.2) * 1.8, 2.0)) * 0.25
                + exp(-pow((t - 25.2) * 1.6, 2.0)) * 0.30
                + exp(-pow((t - 39.0) * 1.3, 2.0)) * 0.65
                + exp(-pow((t - 52.0) * 1.4, 2.0)) * 0.25;
    col += mix(cGold, vec3(1.0), 0.4) * flash;

    outColor = vec4(max(col, 0.0), 1.0);
    outDepth = primaryDepth;
}
