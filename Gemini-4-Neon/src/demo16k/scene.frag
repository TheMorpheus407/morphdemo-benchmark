#version 450 core
in vec2 vUV;
out vec4 fragColor;

uniform sampler2D uSim;
uniform vec4 uTimeRes; // x=time, y=w, z=h, w=beat
uniform vec4 uSync;    // x=kick, y=bass, z=pluck_hi, w=pad_lead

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

mat2 rot(float a) {
    float c = cos(a), s = sin(a);
    return mat2(c, -s, s, c);
}

float smin(float a, float b, float k) {
    float h = clamp(0.5 + 0.5 * (b - a) / k, 0.0, 1.0);
    return mix(b, a, h) - k * h * (1.0 - h);
}

float sdSeg(vec2 p, vec2 a, vec2 b) {
    p -= a; b -= a;
    return length(p - b * clamp(dot(p, b) / dot(b, b), 0.0, 1.0));
}

// Sculpted organic liquid-crystal 3D "MORPH" SDF
const int MORPH_SEG[14] = int[](
    0x0006, 0x0613, 0x1326, 0x2620,
    0x6066, 0x667E, 0x7E85, 0x8584, 0x847B, 0x7B63,
    0x7380, 0xC0C6, 0xE0E6, 0xC3E3
);

float sdMorph3D(vec3 p, float t, float pulse) {
    vec2 q = p.xy * 4.2 + vec2(14.0, 3.0);
    vec2 ob = abs(q - vec2(8.0, 3.0)) - vec2(1.45, 2.45);
    float d = abs(length(max(ob, 0.0)) + min(max(ob.x, ob.y), 0.0) - 0.55);
    for (int i = 0; i < 14; i++) {
        int v = MORPH_SEG[i];
        vec2 a = vec2((v >> 11) & 31, (v >> 8) & 7);
        vec2 b = vec2((v >> 3) & 31, v & 7);
        d = min(d, sdSeg(q, a, b));
        if (i > 3 && i < 10) d = min(d, sdSeg(q - vec2(6.0, 0.0), a, b));
    }
    // Subtle liquid-glass surface ripple on the letters as they materialize
    float rip = sin(p.x * 9.0 + t * 3.5) * cos(p.y * 8.0 - t * 2.5) * 0.015 * (1.0 - smoothstep(34.0, 44.0, t));
    vec2 e = vec2((d - 0.44) / 4.2 + rip, abs(p.z) - 0.17 - 0.03 * pulse);
    return min(max(e.x, e.y), 0.0) + length(max(e, 0.0)) - 0.042;
}

// Phase weights across 0..60s:
// ph.x: 0..15  Emergence (Primordial noise soup & drifting bioluminescent spores)
// ph.y: 15..31 Transformation I (Living cymatic reaction-diffusion terrain & standing waves)
// ph.z: 31..47 Transformation II (Bioluminescent glass helices + liquid-crystal MORPH)
// ph.w: 47..60 Resolution (Serene lotus cymatic sanctuary over mirror ocean + MORPH)
vec4 getPhases(float t) {
    float a = smoothstep(12.5, 17.5, t);
    float b = smoothstep(28.5, 33.5, t);
    float c = smoothstep(44.5, 49.0, t);
    return vec4(1.0 - a, a * (1.0 - b), b * (1.0 - c), c);
}

// Sample live GPU reaction-diffusion / Chladni field at world xz
vec3 sampleCymatic(vec2 xz, float scale) {
    vec2 suv = fract(xz * scale + 0.5);
    return texture(uSim, suv).rgb;
}

// Returns vec2(dist, matID):
// 1 = living cymatic coral terrain / membrane
// 2 = bioluminescent glass helix / acoustic crystal resonators
// 3 = liquid-crystal pearl "MORPH" sculpture
// 4 = tranquil mirror ocean (Phase 4)
// 5 = primordial drifting bioluminescent spores (Phase 1)
vec2 mapScene(vec3 p, float t, vec4 ph, vec4 sy) {
    vec2 res = vec2(1e5, 0.0);

    // 1. Living Cymatic Terrain / Acoustic Membrane (Phases 1 -> 2 -> fades into mirror sea in Phase 4)
    if (ph.x + ph.y + ph.z * 0.6 > 0.02) {
        vec3 sim = sampleCymatic(p.xz, 0.065);
        float chWave = sin(length(p.xz) * 1.5 - t * 2.2) * exp(-length(p.xz) * 0.07);
        float chaos = ph.x * (sin(p.x * 2.1 + t * 1.8) * cos(p.z * 2.3 - t * 1.5) * 0.32);
        float terrH = mix(-1.85, -1.45, ph.y) + sim.g * (0.58 * ph.y + 0.28 * ph.x)
                    + sim.b * (0.34 + 0.16 * sy.x) * ph.y + chWave * 0.22 * sy.y + chaos;
        terrH -= smoothstep(32.0, 44.0, t) * 2.5;
        float dTerr = (p.y - terrH) * 0.38;
        if (dTerr < res.x) res = vec2(dTerr, 1.0);
    }

    // 2. Phase 1: Floating chaotic bioluminescent micro-spores & turbulent tendrils
    if (ph.x > 0.02) {
        vec3 sp = p;
        sp.z += t * 0.9;
        sp.xy += vec2(sin(p.z * 0.6 + t), cos(p.z * 0.5 - t * 0.8)) * 0.55 * ph.x;
        vec3 id = floor((sp + 1.5) / 3.0);
        vec3 q = mod(sp + 1.5, 3.0) - 1.5;
        float h = hash13(id);
        vec3 off = (vec3(h, fract(h * 17.3), fract(h * 41.7)) - 0.5) * 1.3;
        off.y += sin(t * 2.2 + h * 12.0) * 0.25;
        float rad = (0.09 + 0.14 * fract(h * 7.1) + 0.05 * sy.z) * ph.x;
        float dSpore = length(q - off) - rad;
        if (dSpore < res.x) res = vec2(dSpore, 5.0);
    }

    // 3. Phase 2 & 3: Floating acoustic crystal orbs & double bioluminescent glass helices
    float helW = ph.y * 0.55 + ph.z + ph.w * 0.85;
    if (helW > 0.02) {
        // Orbiting twin organic ribbons framing the sanctuary
        for (int k = 0; k < 2; k++) {
            float fk = float(k);
            vec3 hp = p - vec3(0.0, 0.25, 0.5);
            float ang = atan(hp.y, hp.x);
            float rad = 3.25 + 0.95 * fk + 0.35 * sin(ang * 3.0 + t * (0.9 + 0.3 * fk)) * (1.0 - 0.6 * ph.w);
            float zOff = sin(ang * 2.0 - t * 1.1 + fk * 3.14159) * (0.85 * ph.z + 0.22 * ph.w + 0.5 * ph.y);
            // Smoothly morph from wide undulating wave in Phase 2 to symmetric lotus halo in Phase 4
            vec2 tube = vec2(length(hp.xy) - rad * mix(1.35, 1.0, ph.z + ph.w), hp.z - zOff);
            float thick = 0.065 + 0.03 * sin(ang * 6.0 + t * 2.0) + 0.025 * sy.x;
            float dHel = (length(tube) - thick) * 0.72;
            // Fade in smoothly after t=18s
            dHel = max(dHel, (1.0 - smoothstep(17.0, 22.0, t)) * 3.0);
            if (dHel < res.x) res = vec2(dHel, 2.0);
        }

        // Orbiting bioluminescent acoustic pearl nodes (8-fold continuous seamless symmetry!)
        vec3 np = p - vec3(0.0, 0.25, 0.3);
        np.xz *= rot(t * 0.22);
        float na = atan(np.z, np.x);
        float sec = 6.2831853 / 8.0;
        float qa = mod(na + sec * 0.5, sec) - sec * 0.5;
        float nr = length(np.xz);
        float nRad = mix(5.6, 5.2, ph.w);
        vec3 nodeP = vec3(nr - nRad, np.y - sin(t * 1.1) * 0.35 * (1.0 - 0.65 * ph.w), qa * nr);
        float dNode = (length(nodeP) - (0.14 + 0.04 * sy.z) * smoothstep(20.0, 27.0, t)) * 0.85;
        if (dNode < res.x) res = vec2(dNode, 2.0);
    }

    // 4. Phase 3 & 4 Hero: Liquid-Crystal Pearl "MORPH" Sculpture
    if (ph.z + ph.w > 0.01) {
        vec3 mp = p - vec3(0.0, 0.22, 0.0);
        float reveal = smoothstep(29.5, 35.0, t);
        float sway = sin(t * 0.38) * 0.16 * (1.0 - 0.55 * ph.w);
        mp.xz *= rot(sway);
        // Organic wave condensation into solid crystal MORPH
        mp.y += sin(mp.x * 1.8 + t * 2.8) * (1.0 - reveal) * 1.1;
        mp.z += cos(mp.x * 1.4 - t * 2.2) * (1.0 - reveal) * 0.9;
        float dM = sdMorph3D(mp, t, sy.x);
        dM = max(dM, (1.0 - smoothstep(28.5, 31.5, t)) * 2.5);
        if (dM < res.x) res = vec2(dM, 3.0);
    }

    // 5. Phase 3-4 Tranquil Bioluminescent Mirror Sea
    if (ph.z * 0.5 + ph.w > 0.02) {
        float seaY = mix(-3.6, -1.52, smoothstep(34.0, 47.0, t));
        float dSea = p.y - seaY;
        if (dSea < res.x) res = vec2(dSea, 4.0);
    }

    return res;
}

vec3 calcNormal(vec3 p, float t, vec4 ph, vec4 sy) {
    vec2 e = vec2(0.003, -0.003);
    return normalize(
        e.xyy * mapScene(p + e.xyy, t, ph, sy).x +
        e.yyx * mapScene(p + e.yyx, t, ph, sy).x +
        e.yxy * mapScene(p + e.yxy, t, ph, sy).x +
        e.xxx * mapScene(p + e.xxx, t, ph, sy).x
    );
}

// Iridescent bioluminescent palette helper (aqua -> coral -> violet -> pearl)
vec3 bioPalette(float x) {
    vec3 a = vec3(0.08, 0.42, 0.62);
    vec3 b = vec3(0.32, 0.38, 0.38);
    vec3 c = vec3(1.0, 0.85, 0.72);
    vec3 d = vec3(0.05, 0.32, 0.58);
    return a + b * cos(6.2831853 * (c * x + d));
}

void main() {
    float t = uTimeRes.x;
    vec2 res = uTimeRes.yz;
    vec2 uv = (gl_FragCoord.xy - 0.5 * res) / res.y;
    vec4 ph = getPhases(t);
    vec4 sy = uSync;

    // Choreographed smooth camera across all 4 phases
    vec3 ro1 = vec3(sin(t * 0.25) * 0.9, -0.15 + sin(t * 0.3) * 0.3, -4.5);
    vec3 ro2 = vec3(sin(t * 0.22) * 2.2, 1.35 + sin(t * 0.35) * 0.35, -6.2 + sin(t * 0.18) * 0.8);
    vec3 ro3 = vec3(sin(t * 0.24) * 1.4, 0.45 + sin(t * 0.32) * 0.25, -7.8 + sin(t * 0.2) * 0.4);
    vec3 ro4 = vec3(sin((t - 47.0) * 0.14) * 1.8, 0.32 + 0.18 * smoothstep(47.0, 58.0, t), -8.9 - 0.8 * smoothstep(47.0, 58.0, t));
    vec3 ro = ro1 * ph.x + ro2 * ph.y + ro3 * ph.z + ro4 * ph.w;

    vec3 ta1 = vec3(0.0, -0.4, 2.0);
    vec3 ta2 = vec3(0.0, -0.75, 1.5);
    vec3 ta3 = vec3(0.0, 0.2, 0.0);
    vec3 ta4 = vec3(0.0, 0.12, 0.0);
    vec3 ta = ta1 * ph.x + ta2 * ph.y + ta3 * ph.z + ta4 * ph.w;

    vec3 fw = normalize(ta - ro);
    vec3 rt = normalize(cross(vec3(0.0, 1.0, 0.0), fw));
    vec3 up = cross(fw, rt);
    vec3 rd = normalize(fw * 1.48 + rt * uv.x + up * uv.y);

    vec3 cCyan  = vec3(0.06, 0.92, 1.00);
    vec3 cCoral = vec3(1.00, 0.24, 0.54);
    vec3 cPearl = vec3(1.00, 0.92, 0.80);
    vec3 lightDir = normalize(vec3(0.35, 0.78, -0.52));

    // Unified 2-bounce HDR raymarcher (primary + mirror ocean reflection!)
    vec3 col = vec3(0.0);
    float att = 1.0;

    for (int bounce = 0; bounce < 2; bounce++) {
        // Abyssal midnight-teal backdrop with subtle cymatic aurora halo
        vec3 bg = mix(vec3(0.006, 0.016, 0.032), vec3(0.018, 0.045, 0.085), clamp(rd.y * 0.7 + 0.45, 0.0, 1.0));
        // Subtle live cymatic aura projected onto the deep sanctuary dome in Phase 3-4
        vec2 domeUV = rd.xy * 0.48 + 0.5;
        vec3 domeSim = texture(uSim, fract(domeUV)).rgb;
        float haloR = length(rd.xy);
        float lotusHalo = exp(-abs(haloR - 0.34) * 10.0) * (ph.z * 0.4 + ph.w * 0.75);
        bg += mix(cCyan, cCoral, 0.35 + 0.35 * sin(t * 0.4 + domeSim.g * 3.0))
            * (domeSim.b * 0.16 * (ph.y + ph.z + ph.w) * exp(-haloR * 2.2) + lotusHalo * (0.28 + 0.25 * sy.w));
        // Abyssal caustic aurora ribbons in sky
        float aur = pow(max(sin(rd.x * 5.0 + t * 0.4 + sin(rd.y * 6.0 - t * 0.3)) * 0.5 + 0.5, 0.0), 6.0)
                  * exp(-abs(rd.y - 0.18) * 5.5);
        bg += mix(cCyan, cCoral, 0.45) * aur * (0.12 + 0.14 * sy.w);

        float d = 0.0, mt = 0.0;
        vec3 glowAcc = vec3(0.0);
        vec3 p = ro;
        int steps = (bounce == 0) ? 92 : 48;

        for (int i = 0; i < steps; i++) {
            p = ro + rd * d;
            vec2 h = mapScene(p, t, ph, sy);
            // Soft bioluminescent halo around crystals, spores & MORPH
            if (h.y == 2.0) {
                glowAcc += mix(cCyan, cCoral, 0.5 + 0.5 * sin(p.x * 0.8 + t)) * (0.0055 / (0.06 + abs(h.x) * 10.0));
            } else if (h.y == 3.0) {
                glowAcc += mix(cCyan, cPearl, 0.65) * (0.0045 / (0.06 + abs(h.x) * 12.0));
            } else if (h.y == 5.0) {
                glowAcc += mix(cCyan, cCoral, fract(p.z * 0.3)) * (0.005 / (0.08 + abs(h.x) * 8.0));
            }
            if (h.x < 0.003 || d > 36.0) {
                if (h.x < 0.003) mt = h.y;
                break;
            }
            d += h.x * 0.82;
        }

        vec3 sc = bg;
        bool reflected = false;

        if (mt > 0.5) {
            vec3 n = calcNormal(p, t, ph, sy);
            float diff = max(dot(n, lightDir), 0.0);
            float spec = pow(max(dot(n, normalize(lightDir - rd)), 0.0), 72.0);
            float fres = pow(1.0 - max(dot(n, -rd), 0.0), 3.8);

            if (mt == 1.0) {
                // Living GPU Reaction-Diffusion & Chladni Coral Landscape!
                vec3 sim = sampleCymatic(p.xz, 0.065);
                float veins = smoothstep(0.14, 0.45, sim.g);
                float nodes = smoothstep(0.45, 0.92, sim.b);
                // Crisp contour elevation lines + glowing Chladni filaments
                float contour = pow(0.5 + 0.5 * sin(p.y * 26.0), 8.0) * 0.35;
                vec3 darkBed = vec3(0.008, 0.022, 0.042);
                vec3 coralCol = mix(cCyan, cCoral, smoothstep(0.15, 0.55, sim.g + 0.15 * sin(t * 0.4)));
                sc = darkBed * (0.25 + 0.85 * diff);
                sc += coralCol * veins * (0.38 + 0.38 * ph.y + 0.25 * sy.y);
                sc += mix(cCoral, cPearl, 0.55) * nodes * (0.35 + 0.45 * sy.x) * ph.y;
                sc += cCyan * (fres * 0.45 + contour * ph.y) + cPearl * spec * 0.45;
            } else if (mt == 2.0) {
                // Translucent bioluminescent glass helices & resonant pearl orbs
                vec3 irid = bioPalette(fres * 0.8 + p.x * 0.12 + t * 0.08);
                sc = irid * (0.35 + 0.75 * diff) + cPearl * spec * 1.9 + mix(cCyan, cCoral, fres) * fres * (1.2 + 0.7 * sy.x);
            } else if (mt == 3.0) {
                // Sculpted 3D Liquid-Crystal Pearl "MORPH" with Iridescent Caustic Rim
                vec3 base = mix(vec3(0.08, 0.22, 0.34), cPearl, 0.35 + 0.65 * diff);
                vec3 irid = mix(cCyan, cCoral, 0.5 + 0.5 * sin(p.x * 1.4 - t * 0.9));
                float caustic = pow(0.5 + 0.5 * sin(p.x * 11.0 + p.y * 9.0 - t * 3.0), 5.0);
                sc = base * 0.95 + cPearl * pow(max(dot(n, normalize(lightDir - rd)), 0.0), 96.0) * 2.6;
                sc += irid * fres * (1.55 + 0.85 * sy.x) + cCyan * caustic * 0.28 * (0.5 + sy.z);
            } else if (mt == 4.0) {
                // Mirror-calm abyssal ocean with live GPU cymatic caustic rings & crisp reflection!
                vec3 sim = sampleCymatic(p.xz, 0.055);
                float rad = length(p.xz);
                float ring = pow(0.5 + 0.5 * sin(rad * 4.2 - t * 2.6), 4.0) * exp(-rad * 0.14);
                vec3 seaTint = vec3(0.006, 0.018, 0.032) + mix(cCyan, cCoral, 0.35) * (ring * (0.16 + 0.18 * sy.x) + sim.g * 0.08);
                col += att * seaTint * 0.52;
                // Gentle micro-ripple normal perturbation
                vec3 rn = normalize(n + vec3(cos(rad * 4.2 - t * 2.6), 0.0, sin(rad * 4.2 - t * 2.6)) * 0.008 * exp(-rad * 0.12));
                ro = p + rn * 0.025;
                rd = reflect(rd, rn);
                att *= (0.58 + 0.38 * fres) * exp(-d * d * 0.0018);
                reflected = true;
            } else {
                // Phase 1 drifting bioluminescent spores
                vec3 spCol = mix(cCyan, cCoral, fract(p.x * 0.7 + p.y * 0.5));
                sc = spCol * (0.55 + 0.95 * diff + 0.8 * sy.z) + cPearl * spec * 1.4 + spCol * fres * 1.1;
            }

            if (!reflected) {
                float fog = 1.0 - exp(-d * d * (0.0038 - 0.0016 * ph.w));
                sc = mix(sc, bg, clamp(fog, 0.0, 1.0));
            }
        }

        // Accumulate controlled bioluminescent volumetric glow
        sc += min(glowAcc * (0.28 + 0.16 * sy.x + 0.14 * sy.w), vec3(1.1));

        if (!reflected) {
            col += att * sc;
            break;
        }
    }

    // Phase 1: Primordial abyssal noise haze & bioluminescent plankton dust settling into clarity
    if (ph.x > 0.001) {
        float haze = ph.x * (1.0 - smoothstep(4.5, 15.0, t));
        float n = hash12(floor(gl_FragCoord.xy * 0.75) + fract(t * 23.0) * 71.0);
        float dust = pow(n, 11.0) * (1.1 + 1.0 * sy.z);
        // Acoustic standing-wave ripple line awakening in the dark soup
        float waveY = sin(uv.x * 9.0 + t * 4.0) * cos(uv.x * 3.0 - t * 2.0) * (0.06 + 0.12 * sy.y);
        float wLine = exp(-abs(uv.y - waveY) * 52.0) * (0.6 + 0.8 * sy.z) * smoothstep(2.0, 10.0, t);
        col += mix(cCyan, cCoral, 0.35 + 0.3 * sin(t)) * (dust * 0.55 + wLine * 0.85) * haze;
    }

    // Subtle organic phase transition bloom pulses (15s, 31s, 47s)
    float pulse = exp(-pow((t - 15.0) * 1.2, 2.0)) * 0.25
                + exp(-pow((t - 31.0) * 1.1, 2.0)) * 0.32
                + exp(-pow((t - 47.0) * 1.0, 2.0)) * 0.28;
    col += mix(cCyan, cPearl, 0.5) * pulse;

    fragColor = vec4(max(col, 0.0), 1.0);
}
