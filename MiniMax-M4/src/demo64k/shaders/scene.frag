#version 330 core
/* scene.frag -- "MORPH / LATTICE" (64k production)
 *
 * One full-screen pass that renders the whole production:
 *   act I   : television static, drifting turbulence, isolated impulses
 *   act II  : a jittered dot field that locks into a hexagonal lattice
 *   act III : a raymarched crystal lattice and the word MORPH crystallising
 *             out of noise
 * All sync signals (ORD, K, KA, S, H, IMP, RISE, BEAT, CH, PING, ARP) come
 * from the same score the synthesizer plays.
 */
out vec4 o;

uniform vec2  R;        /* resolution                                   */
uniform float T;        /* time in seconds                              */
uniform float ORD;      /* order parameter 0..1                         */
uniform float K;        /* kick envelope                                */
uniform float KA;       /* seconds since the last kick                  */
uniform float S;        /* snare envelope                               */
uniform float H;        /* hat envelope                                 */
uniform float IMP;      /* crash / impact envelope                      */
uniform float RISE;     /* noise riser level                            */
uniform float BEAT;     /* beat phase 0..1                              */
uniform float CH;       /* chord index 0..3                             */
uniform vec4  PING[4];  /* stochastic pings: x, y, age, pitch           */
uniform vec4  ARP[4];   /* arpeggio notes: pitch, age, gate, -          */

const float TAU = 6.28318530718;

/* ------------------------------------------------------------------ noise -- */
float hash12(vec2 p){
    vec3 p3 = fract(vec3(p.xyx)*0.1031);
    p3 += dot(p3, p3.yzx+33.33);
    return fract((p3.x+p3.y)*p3.z);
}
vec2 hash22(vec2 p){
    vec3 p3 = fract(vec3(p.xyx)*vec3(0.1031, 0.1030, 0.0973));
    p3 += dot(p3, p3.yzx+33.33);
    return fract((p3.xx+p3.yz)*p3.zy);
}
float vnoise(vec2 p){
    vec2 i = floor(p), f = fract(p);
    f = f*f*(3.0-2.0*f);
    return mix(mix(hash12(i), hash12(i+vec2(1,0)), f.x),
               mix(hash12(i+vec2(0,1)), hash12(i+vec2(1,1)), f.x), f.y);
}
float fbm(vec2 p){
    float a = 0.5, s = 0.0;
    for (int i = 0; i < 5; i++) { s += a*vnoise(p); p = p*2.03 + vec2(17.1, 9.2); a *= 0.5; }
    return s;
}

/* ------------------------------------------------------------------ glyphs -- */
float sdSeg(vec2 p, vec2 a, vec2 b){
    vec2 pa = p-a, ba = b-a;
    return length(pa - ba*clamp(dot(pa,ba)/dot(ba,ba), 0.0, 1.0));
}
float sdRoundBox(vec2 p, vec2 b, float r){
    vec2 q = abs(p) - b + r;
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}
/* distance to the stroke centre line of letter i (0..4 = M O R P H) in a
 * 5 x 7 cell, y up, baseline at y = 0 */
float glyph(vec2 p, int i){
    float d = 1e9;
    if (i == 0) {                                   /* M */
        d = sdSeg(p, vec2(0.0,0.0), vec2(0.0,7.0));
        d = min(d, sdSeg(p, vec2(0.0,7.0), vec2(2.5,2.6)));
        d = min(d, sdSeg(p, vec2(2.5,2.6), vec2(5.0,7.0)));
        d = min(d, sdSeg(p, vec2(5.0,7.0), vec2(5.0,0.0)));
    } else if (i == 1) {                            /* O */
        d = abs(sdRoundBox(p - vec2(2.5,3.5), vec2(2.5,3.5), 2.3));
    } else if (i == 2 || i == 3) {                  /* R and P share the bowl */
        d = sdSeg(p, vec2(0.0,0.0), vec2(0.0,7.0));
        float bowl = abs(sdRoundBox(p - vec2(2.1,5.25), vec2(2.1,1.75), 1.75));
        bowl = max(bowl, 3.5 - p.y);                /* keep the upper half only */
        d = min(d, bowl);
        if (i == 2) d = min(d, sdSeg(p, vec2(1.7,3.5), vec2(5.0,0.0)));
    } else {                                        /* H */
        d = sdSeg(p, vec2(0.0,0.0), vec2(0.0,7.0));
        d = min(d, sdSeg(p, vec2(5.0,0.0), vec2(5.0,7.0)));
        d = min(d, sdSeg(p, vec2(0.0,3.5), vec2(5.0,3.5)));
    }
    return d;
}
/* distance to the word MORPH, centred on the origin, 29 x 7 units */
float word(vec2 p){
    p = p/0.036 + vec2(14.5, 3.5);
    if (p.y < -1.5 || p.y > 8.5) return 1e3;
    float x = clamp(p.x, 0.0, 28.999);
    int i = int(x/6.0);
    return glyph(p - vec2(6.0*float(i), 0.0), i);
}

/* ---------------------------------------------------------------- hex grid -- */
const vec2 HS = vec2(1.0, 1.7320508);
vec2 hexLocal(vec2 p, out vec2 id){
    vec2 a = mod(p, HS) - HS*0.5;
    vec2 b = mod(p - HS*0.5, HS) - HS*0.5;
    vec2 g = dot(a,a) < dot(b,b) ? a : b;
    id = p - g;
    return g;
}

/* --------------------------------------------------------------- crystal ---- */
vec3 crystal(vec2 p, float t, float amt){
    /* the camera flies down the lattice and settles on a symmetric view */
    float settle = smoothstep(42.5, 46.5, t);
    vec3 ro = vec3(0.0, 0.0, t*0.42);
    float a = (0.35 + 0.22*sin(t*0.19))*(1.0 - settle) + 0.10*sin((t - 46.0)*0.33)*settle;
    vec2 q = mat2(cos(a), -sin(a), sin(a), cos(a))*p;
    vec3 rd = normalize(vec3(q, mix(1.05, 1.55, settle)));
    float d = 0.0, acc = 0.0;
    vec3 col = vec3(0.0);
    for (int i = 0; i < 80; i++) {
        vec3 pos = ro + rd*d;
        vec3 c = mod(pos, 1.0) - 0.5;
        float sp = length(c) - 0.052;
        float rod = min(length(c.xy), min(length(c.yz), length(c.xz))) - 0.0065;
        float m = min(sp, rod);
        float fog = exp(-d*0.30);
        acc += exp(-m*42.0)*0.0050*fog;
        if (m < 0.001) {
            vec3 nrm = normalize(c + 1e-4);
            float nl = 0.30 + 0.70*max(dot(nrm, normalize(vec3(0.35, 0.55, 0.75))), 0.0);
            col += fog*fog*nl*mix(vec3(0.08, 0.38, 0.80), vec3(0.62, 0.92, 1.0), fog)*1.15;
            break;
        }
        d += max(m*0.85, 0.010);
        if (d > 18.0) break;
    }
    col += acc*vec3(0.13, 0.62, 1.35);
    return col*amt;
}

void main(){
    vec2 fc = gl_FragCoord.xy;
    vec2 p = (fc - 0.5*R)/R.y;
    float r = length(p), ang = atan(p.y, p.x);

    /* act weights */
    float act2 = smoothstep(7.0, 15.0, T);           /* lattice emerges      */
    float act3 = smoothstep(33.0, 40.0, T);          /* crystal takes over   */
    float clim = smoothstep(44.5, 45.5, T);          /* the word appears     */
    float ord2 = smoothstep(0.12, 0.92, ORD);

    vec3 col = vec3(0.0);

    /* ------------------------------------------------ act I: static + flow -- */
    {
        /* per pixel static, slowly gaining spatial correlation */
        float st = hash12(fc + vec2(fract(T*7.31)*311.0, fract(T*3.17)*173.0));
        vec2 w = vec2(fbm(p*1.6 + T*0.10), fbm(p*1.6 + vec2(5.2, 1.3) - T*0.08));
        float fl = fbm(p*2.2 + 2.0*w + vec2(0.0, T*0.06));
        float grain = vnoise(p*mix(260.0, 60.0, ord2) + w*4.0 + T*vec2(11.0, 5.0));
        float n = mix(st, grain, smoothstep(0.03, 0.40, ORD));
        /* drifting density + scan bands: a signal is being searched for */
        float dens = smoothstep(0.28, 0.74, fl + 0.18*sin(ang*2.0 + T*0.5));
        float band = 0.5 + 0.5*sin(p.y*52.0 + 6.0*fl - T*3.4);
        band = mix(band, band*band, 0.6)*0.8 + 0.2*(0.5 + 0.5*sin(p.x*31.0 + 4.0*fl + T*2.1));
        float lvl = (0.015 + 0.95*n*n*n)*mix(0.10, 1.0, dens)*mix(0.30, 1.0, band);
        lvl *= 0.45 + 0.55*smoothstep(0.0, 6.0, T);
        vec3 tint = mix(vec3(0.62, 0.70, 0.80), vec3(0.42, 0.66, 1.0), smoothstep(0.0, 0.35, ORD));
        vec3 c1 = tint*lvl;
        c1 += vec3(0.04, 0.26, 0.48)*fl*fl*dens*0.8*smoothstep(0.05, 0.45, ORD);
        col += c1*(1.0 - 0.82*act2);
    }

    /* stochastic impulses: one dot per ping, fading */
    for (int i = 0; i < 4; i++) {
        vec4 pg = PING[i];
        if (pg.w <= 0.0) continue;
        float e = exp(-pg.z/0.26);
        float dd = length(p - pg.xy);
        float dot_ = smoothstep(0.011, 0.003, dd);
        float halo = exp(-dd*42.0);
        float ring = exp(-pow((dd - pg.z*0.34)/0.010, 2.0))*0.45;
        vec3 pc = mix(vec3(1.0, 0.72, 0.42), vec3(0.45, 0.88, 1.0), fract(pg.w*0.37));
        col += pc*(dot_*2.4 + halo*0.9 + ring)*e;
    }

    /* ------------------------------------------------ act II: the lattice --- */
    if (act2 > 0.001) {
        float sc = mix(24.0, 13.0, smoothstep(15.0, 37.0, T));   /* zoom out */
        float rot = 0.05*sin(T*0.21);
        vec2 lp = mat2(cos(rot), -sin(rot), sin(rot), cos(rot))*p*sc;
        vec2 id;
        vec2 g = hexLocal(lp, id);
        float jit = 1.0 - ord2;
        vec2 j = (hash22(id) - 0.5)*1.7*jit;
        float dd = length(g - j);
        /* random flicker -> coherent wave across the lattice */
        float flick = hash12(id + floor(T*9.0));
        float wave = 0.5 + 0.5*sin(TAU*(BEAT - length(id)*0.035) + CH*1.3);
        float br = mix(flick, wave, ord2);
        float rad = mix(0.11, 0.19, br);
        float dot_ = smoothstep(rad, rad*0.30, dd);
        float glow = exp(-dd*6.5)*0.30;
        /* kick ring travelling outwards */
        float ring = exp(-pow((r - KA*1.9)/0.045, 2.0))*K*0.85;
        /* bonds between neighbours appear with order */
        float edge = abs(max(abs(g.x), dot(abs(g), vec2(0.5, 0.8660254))) - 0.5);
        float bond = smoothstep(0.030, 0.0, edge)*smoothstep(0.55, 0.95, ord2);
        vec3 dc = mix(vec3(0.25, 0.45, 0.95), vec3(0.20, 0.95, 0.85), br);
        dc = mix(dc, vec3(1.0, 0.70, 0.32), clamp(ring*0.9 + S*0.3, 0.0, 1.0));
        float spark = H*step(0.90, hash12(id + floor(T*30.0)));
        vec3 lc = dc*(dot_*(0.35 + 1.25*br) + glow)*(0.50 + 1.3*ring + 0.7*S)
                + vec3(0.85, 0.95, 1.0)*spark*dot_*1.8
                + vec3(0.10, 0.45, 0.65)*bond*0.34*(0.35 + br);
        col += lc*act2*(1.0 - 0.96*act3);
    }

    /* the arpeggio becomes ripples: pitch sets the radius, time expands it */
    for (int i = 0; i < 4; i++) {
        vec4 a = ARP[i];
        if (a.z < 0.5) continue;
        float rr = 0.09 + 0.36*a.x + a.y*0.60;
        float e = exp(-a.y*4.2);
        float ring = exp(-pow((r - rr)/0.0045, 2.0));
        col += mix(vec3(0.25, 0.80, 1.0), vec3(1.0, 0.76, 0.42), a.x)*ring*e*0.70
               * act2*(1.0 - 0.6*act3);
    }

    /* ------------------------------------------------ act III: the crystal -- */
    if (act3 > 0.001) {
        vec3 cr = crystal(p, T, act3);
        /* the crystal warms towards gold while the final form settles */
        cr = mix(cr, cr.gbr*vec3(1.5, 1.0, 0.6), 0.35*smoothstep(48.0, 58.0, T));
        col += cr;
    }

    /* ------------------------------------------------ the word ------------- */
    if (clim > 0.001) {
        float d = word(p);
        float reveal = smoothstep(44.6, 46.6, T);
        /* blocks of noise lock into the letter shapes */
        vec2 cell = floor(p*72.0);
        float nb = hash12(cell + 7.0);
        float blk = step(nb, reveal*1.2)*smoothstep(0.52, 0.24, abs(d));
        float solid = smoothstep(0.50, 0.30, abs(d));
        float shape = mix(blk, solid, smoothstep(0.5, 1.0, reveal));
        float core = smoothstep(0.22, 0.0, abs(d));
        float halo = exp(-abs(d)*2.6);
        float flash = exp(-(T-45.0)*1.4)*step(45.0, T);
        /* a soft dark plate behind the word keeps it readable */
        vec2 tp = p/vec2(0.66, 0.24);
        col *= 1.0 - 0.80*clim*exp(-dot(tp, tp)*1.1);
        vec3 tc = mix(vec3(1.0, 0.80, 0.48), vec3(1.0, 0.97, 0.90), core);
        /* a slow light sweep keeps the final form alive */
        float sweep = exp(-pow((p.x - (fract((T - 46.0)*0.11)*2.6 - 1.3))/0.10, 2.0));
        col += tc*shape*(1.9 + 2.5*flash + 1.2*sweep) + vec3(1.0, 0.66, 0.32)*halo*0.34*clim;
        col += vec3(0.55, 0.85, 1.0)*flash*exp(-abs(d)*1.1)*1.2;
    }

    /* riser and impact washes */
    col += vec3(0.45, 0.65, 1.0)*RISE*RISE*0.08*(0.5 + 0.5*vnoise(p*40.0 + T*3.0));
    col += vec3(0.65, 0.82, 1.0)*IMP*0.22*(0.35 + 0.65*exp(-r*2.2));

    o = vec4(max(col, 0.0), 1.0);
}
