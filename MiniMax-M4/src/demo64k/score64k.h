/* score64k.h -- timeline, score and sync signals of the 64k production
 * "MORPH / LATTICE".
 *
 * Everything here is shared by the synthesizer (which triggers notes) and by
 * the renderer (which derives the sync uniforms), so sound and picture are
 * locked to the same deterministic score.
 *
 * 128 BPM at 48 kHz gives exact integer lengths:
 *   1 beat = 22500 samples, 1 sixteenth = 5625 samples, 1 bar = 90000 samples
 *   32 bars = 2 880 000 samples = 60.000 s
 */
#ifndef SCORE64K_H
#define SCORE64K_H

#include "morph_gl.h"
#include "morph_math.h"

#define S64_BPM       128.0
#define S64_SR        48000.0
#define S64_SPBEAT    22500
#define S64_SPSTEP    5625
#define S64_STEP_SEC  0.1171875      /* 5625 / 48000, exact in binary */
#define S64_BEAT_SEC  0.46875
#define S64_BAR_SEC   1.875
#define S64_BARS      32
#define S64_STEPS     512
#define S64_DUR       60.0

/* act boundaries, in bars */
#define S64_ACT1      8              /*  0.0 .. 15.0 s  emergence   */
#define S64_ACT2      20             /* 15.0 .. 37.5 s  transformation */
#define S64_CLIMAX    24             /* 45.0 s          resolution  */
#define S64_OUTRO     28             /* 52.5 .. 60.0 s  final form  */

/* envelope time constants (seconds) -- used for both the per sample decay
 * factors of the synth and the analytic envelopes of the picture */
#define S64_K_TAU     0.115f
#define S64_S_TAU     0.085f
#define S64_H_TAU     0.022f
#define S64_OH_TAU    0.11f
#define S64_IMP_TAU   0.75f
#define S64_PING_TAU  0.26f

static inline float s64_decay(float tau) { return expf(-1.0f / (tau * (float)S64_SR)); }

/* ------------------------------------------------------------------ hash -- */
static inline u32 s64_hashu(u32 x)
{
    x ^= x >> 16; x *= 0x7feb352dU;
    x ^= x >> 15; x *= 0x846ca68bU;
    x ^= x >> 16;
    return x;
}
static inline float s64_hashf(int n) { return (float)(s64_hashu((u32)n) >> 8) * (1.0f / 16777216.0f); }

static inline float s64_clamp(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline float s64_smooth(float a, float b, float x)
{
    x = s64_clamp((x - a) / (b - a), 0.0f, 1.0f);
    return x * x * (3.0f - 2.0f * x);
}
static inline float s64_fract(float x) { return x - floorf(x); }
static inline float s64_midi(int m) { return 440.0f * powf(2.0f, (float)(m - 69) / 12.0f); }

/* --------------------------------------------------------------- harmony -- */
/* semitone offset of the chord root from D, and triad quality (1 = minor) */
static const signed char S64_ROOT[32] = {
    0, 0, 0, 0,  0, 0, 0, 0,          /* act I   : no harmony yet            */
    0, 8, 3, 10, 0, 8, 3, 10,         /* act II  : Dm  Bb  F   C             */
    0, 8, 3, 10,                      /*          Dm  Bb  F   C             */
    5, 8, 10, 10,                     /* act III : Gm  Bb  C   C   (tension) */
    0, 9, 5, 7,                       /* climax  : D   Bm  G   A             */
    0, 0, 0, 0                        /* outro   : D                         */
};
static const signed char S64_MINOR[32] = {
    0, 0, 0, 0,  0, 0, 0, 0,
    1, 0, 0, 0,  1, 0, 0, 0,
    1, 0, 0, 0,
    1, 0, 0, 0,
    0, 1, 0, 0,
    0, 0, 0, 0
};

static inline int s64_chord_index(int bar) { return bar < 8 ? 0 : (bar & 3); }

/* ------------------------------------------------------------- percussion -- */
/* returns the velocity (0 = no hit) of the kick drum on sixteenth step s */
static inline float s64_kick(int s)
{
    int bar = s >> 4, st = s & 15;
    if (bar < 4) return 0.0f;
    if (bar < 8) {                                   /* a heartbeat finds its pulse */
        float p = 0.30f + 0.70f * (float)(bar - 4) / 3.0f;
        if (st == 0) return 0.50f + 0.12f * (float)(bar - 4);
        if ((st & 3) == 0) return s64_hashf(s) < p ? 0.45f : 0.0f;
        if (st == 10) return s64_hashf(s + 7) < p * 0.35f ? 0.35f : 0.0f;
        return 0.0f;
    }
    if (bar < 20) {
        if (bar == 19 && st >= 12) return 0.0f;      /* gap under the snare roll */
        if ((st & 3) == 0) return 1.0f;
        if (bar >= 16 && (bar & 1) && st == 14) return 0.8f;
        return 0.0f;
    }
    if (bar < 24) {
        if (bar == 23 && st >= 8) return 0.0f;       /* tension gap before the drop */
        if ((st & 3) == 0) return 1.0f;
        if (st == 14 && (bar & 1)) return 0.8f;
        return 0.0f;
    }
    if (bar < 28) {
        if ((st & 3) == 0) return 1.0f;
        if (st == 7 || st == 14) return 0.72f;
        return 0.0f;
    }
    if (bar == 28 && st == 0) return 1.0f;           /* last full hit */
    if (bar >= 29 && bar < 31 && (st == 0 || st == 3))   /* the heartbeat returns */
        return 0.42f - 0.14f * (float)(bar - 29);
    return 0.0f;
}

static inline float s64_snare(int s)
{
    int bar = s >> 4, st = s & 15;
    if (bar < 12) return 0.0f;
    if (bar == 19 || bar == 23) {
        if (st >= 8) return 0.30f + 0.07f * (float)(st - 8);
        return (st == 4) ? 1.0f : 0.0f;
    }
    if (bar < 28) return (st == 4 || st == 12) ? 1.0f : 0.0f;
    return 0.0f;
}

/* hat velocity; *open is set for open hats */
static inline float s64_hat(int s, int *open)
{
    int bar = s >> 4, st = s & 15;
    *open = 0;
    if (bar < 8) return 0.0f;
    if (bar < 12) return (st & 3) == 2 ? 0.55f : 0.0f;
    if (bar < 20) {
        if ((st & 3) == 2) { *open = (st == 14); return 0.70f; }
        if (st & 1) return 0.28f;
        return 0.14f;
    }
    if (bar < 24) {
        if ((st & 3) == 2) { *open = (st == 14); return 0.75f; }
        if (st & 1) return 0.34f;
        return 0.20f;
    }
    if (bar < 28) {
        if ((st & 3) == 2) { *open = 1; return 0.80f; }
        if (st & 1) return 0.40f;
        return 0.25f;
    }
    return 0.0f;
}

/* crash / impact on the downbeat of these bars */
static inline int s64_impact(int s)
{
    int bar = s >> 4, st = s & 15;
    if (st != 0) return 0;
    return bar == 8 || bar == 12 || bar == 16 || bar == 20 || bar == 24 || bar == 28;
}

/* noise riser level 0..1 (rising into bar 8, 20 and 24) */
static inline float s64_riser(float t)
{
    float b = t / S64_BAR_SEC;
    float r = 0.0f;
    if (b > 5.0f && b < 8.0f)  r = s64_smooth(5.0f, 8.0f, b);
    if (b > 17.0f && b < 20.0f) r = s64_smooth(17.0f, 20.0f, b);
    if (b > 21.5f && b < 24.0f) r = s64_smooth(21.5f, 24.0f, b);
    return r;
}

/* ------------------------------------------------------------------ bass -- */
/* semitone offset from D2 (MIDI 38), or -1 for a rest */
static const signed char S64_BASS_A[16] = { 0,-1,-1,-1,  0,-1,-1,-1,  0,-1,-1,-1,  0,-1,12,-1};
static const signed char S64_BASS_B[16] = { 0,-1,12,-1,  0,-1,12, 0,  0,-1,12,-1,  0,12, 0,12};
static const signed char S64_BASS_C[16] = { 0,-1,12, 0, -1,12, 0,-1, 12, 0,-1,12,  0,12, 7,12};

static inline int s64_bass(int s)
{
    int bar = s >> 4, st = s & 15;
    const signed char *p;
    int n;
    if (bar < 8 || bar >= 28) return -1;
    p = bar < 12 ? S64_BASS_A : (bar < 20 ? S64_BASS_B : S64_BASS_C);
    n = p[st];
    if (n < 0) return -1;
    if (bar >= 24) n += 0;             /* climax keeps the same register */
    return 38 + S64_ROOT[bar] + n;
}

/* ------------------------------------------------------------------- arp -- */
/* index into the chord tone table */
static const signed char S64_ARP[16] = { 0, 2, 1, 2,  3, 2, 1, 2,  0, 2, 1, 2,  4, 2, 1, 2};

static inline int s64_arp(int s)
{
    int bar = s >> 4, st = s & 15;
    int third, tone;
    if (bar < 12 || bar >= 28) return -1;
    if (bar < 16 && (st & 1)) return -1;              /* eighths first, sixteenths later */
    third = S64_MINOR[bar] ? 3 : 4;
    switch (S64_ARP[st]) {
        case 0: tone = 0; break;
        case 1: tone = third; break;
        case 2: tone = 7; break;
        case 3: tone = 12; break;
        default: tone = 12 + third; break;
    }
    return 62 + S64_ROOT[bar] + tone;
}

/* ------------------------------------------------------------------ lead -- */
/* bars 20..27, MIDI note numbers, -1 = rest */
static const signed char S64_LEAD[8][16] = {
    { 79,-1,-1,-1,  82,-1,-1,-1,  86,-1,-1,-1,  82,-1,-1,-1},  /* Gm */
    { 77,-1,-1,-1,  82,-1,-1,-1,  86,-1,-1,-1,  89,-1,-1,-1},  /* Bb */
    { 76,-1,-1,-1,  79,-1,-1,-1,  84,-1,-1,-1,  88,-1,-1,-1},  /* C  */
    { 79,-1,-1,-1,  84,-1,-1,-1,  88,-1,-1,-1,  91,-1,-1,-1},  /* C  */
    { 78,-1,81,-1,  86,-1,81,-1,  78,-1,81,-1,  86,-1,88,-1},  /* D  */
    { 86,-1,83,-1,  78,-1,83,-1,  86,-1,90,-1,  88,-1,86,-1},  /* Bm */
    { 83,-1,86,-1,  91,-1,86,-1,  83,-1,86,-1,  91,-1,93,-1},  /* G  */
    { 93,-1,91,-1,  88,-1,85,-1,  81,-1,85,-1,  88,-1,93,-1}   /* A  */
};

static inline int s64_lead(int s)
{
    int bar = s >> 4, st = s & 15;
    if (bar < 20 || bar >= 28) return -1;
    return S64_LEAD[bar - 20][st];
}

/* ------------------------------------------------------------ outro bells -- */
static const signed char S64_BELL[4][4] = {
    { 74, 78, 81, 86 }, { 81, 86, 90, 93 }, { 86, 93, 90, 86 }, { 74, -1, -1, -1 }
};

static inline int s64_bell(int s)
{
    int bar = s >> 4, st = s & 15;
    if (bar < 28) return -1;
    if ((st & 3) != 0) return -1;
    return S64_BELL[bar - 28][st >> 2];
}

/* ------------------------------------------------------- stochastic pings -- */
/* act I: isolated impulses at random pitch.  Returns 1 and the MIDI note when
 * a ping fires on step s.  The pitch starts as a chromatic cluster and
 * converges onto the D minor pentatonic scale -- dissonance resolving into
 * order, the same journey the picture makes. */
static inline int s64_ping(int s, int *note)
{
    int bar = s >> 4;
    float density, conv, rnd;
    int chroma, scale, off;
    static const signed char PENTA[5] = { 0, 3, 5, 7, 10 };
    if (bar >= 8) return 0;
    density = 0.16f + 0.50f * (float)s / 128.0f;
    if (s64_hashf(s * 3 + 1) >= density) return 0;
    rnd = s64_hashf(s * 7 + 3);
    chroma = (int)(rnd * 13.0f) - 6;
    scale = PENTA[(int)(s64_hashf(s * 11 + 5) * 5.0f)];
    conv = s64_clamp((float)(s - 12) / 100.0f, 0.0f, 1.0f);
    off = (int)(chroma * (1.0f - conv) + (float)scale * conv + 0.5f);
    *note = 62 + off;
    return 1;
}

/* --------------------------------------------------------------- order ---- */
/* the order parameter of the whole production: 0 = pure noise, 1 = crystal */
static inline float s64_order(float t)
{
    float o = 0.16f * s64_smooth(0.0f, 15.0f, t);
    o += 0.66f * s64_smooth(13.0f, 37.5f, t);
    o += 0.18f * s64_smooth(37.5f, 45.0f, t);
    return s64_clamp(o, 0.0f, 1.0f);
}

/* noise bed level: full at the very start, almost gone once order sets in */
static inline float s64_noisebed(float t)
{
    return s64_smooth(0.0f, 1.2f, t) * (1.0f - 0.9f * s64_smooth(6.0f, 17.0f, t));
}

/* master fade: in over the first moments, out over the last three seconds */
static inline float s64_master(float t)
{
    return s64_smooth(0.0f, 0.6f, t) * (1.0f - s64_smooth(S64_DUR - 3.2f, S64_DUR - 0.15f, t));
}

#endif
