/* score16k.h -- timeline, score and sync signals of the 16k production
 * "MORPH / SYNCHRONY".
 *
 * The concept: a field of oscillators that starts in complete disorder and
 * gradually locks into one common rhythm (a Kuramoto style synchronisation),
 * then reorganises itself into the word MORPH.
 *
 * Same clock as the other two productions: 128 BPM, 32 bars, 60.000 s.
 * No libm: the note frequencies come from a twelve entry equal temperament
 * table and every envelope is a one pole decay.
 */
#ifndef SCORE16K_H
#define SCORE16K_H

#include "morph_gl.h"

#define S16_SR        48000.0f
#define S16_SPSTEP    5625
#define S16_STEP_SEC  0.1171875f
#define S16_BEAT_SEC  0.46875f
#define S16_BAR_SEC   1.875f
#define S16_DUR       60.0f

#define S16_ACT1      8
#define S16_ACT2      20
#define S16_CLIMAX    24
#define S16_OUTRO     28

#define S16_K_TAU     0.115f
#define S16_S_TAU     0.085f
#define S16_H_TAU     0.022f
#define S16_OH_TAU    0.11f
#define S16_IMP_TAU   0.75f

/* per sample decay factor of a one pole envelope with time constant tau;
   1-1/(tau*fs) is within 2e-7 of exp(-1/(tau*fs)) for every tau used here */
static inline float s16_decay(float tau) { return 1.0f - 1.0f / (tau * S16_SR); }

static inline u32 s16_hashu(u32 x)
{
    x ^= x >> 16; x *= 0x7feb352dU;
    x ^= x >> 15; x *= 0x846ca68bU;
    x ^= x >> 16;
    return x;
}
static inline float s16_hashf(int n) { return (float)(s16_hashu((u32)n) >> 8) * (1.0f / 16777216.0f); }

static inline float s16_clamp(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline float s16_smooth(float a, float b, float x)
{
    x = s16_clamp((x - a) / (b - a), 0.0f, 1.0f);
    return x * x * (3.0f - 2.0f * x);
}

/* 2^(m/12) from a twelve entry table: 8.175799 * 2^(m/12) is MIDI note m in Hz */
static const float S16_SEMI[12] = {
    1.0f, 1.0594631f, 1.1224620f, 1.1892071f, 1.2599210f, 1.3348399f,
    1.4142136f, 1.4983071f, 1.5874011f, 1.6817928f, 1.7817974f, 1.8877486f
};
static inline float s16_midi(int m) { return 8.175799f * (float)(1 << (m / 12)) * S16_SEMI[m % 12]; }

/* --------------------------------------------------------------- harmony -- */
/* chord root in semitones above A, and quality (1 = minor) */
static const signed char S16_ROOT[32] = {
    0, 0, 0, 0,  0, 0, 0, 0,          /* act I   : cluster, no chords        */
    0, 8, 3, 10, 0, 8, 3, 10,         /* act II  : Am  F   C   G             */
    0, 8, 3, 10,
    5, 8, 10, 10,                     /* act III : Dm  F   G   G   (build)    */
    0, 0, 5, 7,                       /* climax  : A   A   D   E             */
    0, 0, 0, 0                        /* outro   : A                         */
};
static const signed char S16_MINOR[32] = {
    0, 0, 0, 0,  0, 0, 0, 0,
    1, 0, 0, 0,  1, 0, 0, 0,
    1, 0, 0, 0,
    1, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0
};

/* ------------------------------------------------------------- percussion -- */
static inline float s16_kick(int s)
{
    int bar = s >> 4, st = s & 15;
    if (bar < 4) return 0.0f;
    if (bar < 8) {
        float p = 0.30f + 0.70f * (float)(bar - 4) / 3.0f;
        if (st == 0) return 0.50f + 0.12f * (float)(bar - 4);
        if ((st & 3) == 0) return s16_hashf(s + 3) < p ? 0.45f : 0.0f;
        if (st == 10) return s16_hashf(s + 11) < p * 0.35f ? 0.35f : 0.0f;
        return 0.0f;
    }
    if (bar < 20) {
        if (bar == 19 && st >= 12) return 0.0f;
        if ((st & 3) == 0) return 1.0f;
        if (bar >= 16 && (bar & 1) && st == 14) return 0.8f;
        return 0.0f;
    }
    if (bar < 24) {
        if (bar == 23 && st >= 8) return 0.0f;
        if ((st & 3) == 0) return 1.0f;
        if (st == 14 && (bar & 1)) return 0.8f;
        return 0.0f;
    }
    if (bar < 28) {
        if ((st & 3) == 0) return 1.0f;
        if (st == 7 || st == 14) return 0.72f;
        return 0.0f;
    }
    if (bar == 28 && st == 0) return 1.0f;
    if (bar >= 29 && bar < 31 && (st == 0 || st == 3)) return 0.42f - 0.14f * (float)(bar - 29);
    return 0.0f;
}

static inline float s16_snare(int s)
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

static inline float s16_hat(int s, int *open)
{
    int bar = s >> 4, st = s & 15;
    *open = 0;
    if (bar < 8) return 0.0f;
    if (bar < 12) return (st & 3) == 2 ? 0.55f : 0.0f;
    if (bar < 24) {
        if ((st & 3) == 2) { *open = (st == 14); return 0.70f; }
        if (st & 1) return 0.30f;
        return 0.15f;
    }
    if (bar < 28) {
        if ((st & 3) == 2) { *open = 1; return 0.80f; }
        if (st & 1) return 0.40f;
        return 0.25f;
    }
    return 0.0f;
}

static inline int s16_impact(int s)
{
    int bar = s >> 4, st = s & 15;
    if (st != 0) return 0;
    return bar == 8 || bar == 12 || bar == 16 || bar == 20 || bar == 24 || bar == 28;
}

static inline float s16_riser(float t)
{
    float b = t / S16_BAR_SEC;
    float r = 0.0f;
    if (b > 5.0f && b < 8.0f)   r = s16_smooth(5.0f, 8.0f, b);
    if (b > 17.0f && b < 20.0f) r = s16_smooth(17.0f, 20.0f, b);
    if (b > 21.5f && b < 24.0f) r = s16_smooth(21.5f, 24.0f, b);
    return r;
}

/* ------------------------------------------------------------------ bass -- */
static const signed char S16_BASS_A[16] = { 0,-1,-1,-1,  0,-1,-1,-1,  0,-1,-1,-1,  0,-1,12,-1};
static const signed char S16_BASS_B[16] = { 0,-1,12,-1,  0,-1,12, 0,  0,-1,12,-1,  0,12, 0,12};
static const signed char S16_BASS_C[16] = { 0,-1,12, 0, -1,12, 0,-1, 12, 0,-1,12,  0,12, 7,12};

static inline int s16_bass(int s)
{
    int bar = s >> 4, st = s & 15;
    const signed char *p;
    int n;
    if (bar < 8 || bar >= 28) return -1;
    p = bar < 12 ? S16_BASS_A : (bar < 20 ? S16_BASS_B : S16_BASS_C);
    n = p[st];
    if (n < 0) return -1;
    return 33 + S16_ROOT[bar] + n;         /* A1 = MIDI 33 */
}

/* ------------------------------------------------------------------- arp -- */
static const signed char S16_ARP[16] = { 0, 2, 1, 2,  3, 2, 1, 2,  0, 2, 1, 2,  4, 2, 1, 2};

static inline int s16_arp(int s)
{
    int bar = s >> 4, st = s & 15;
    int third, tone;
    if (bar < 12 || bar >= 28) return -1;
    if (bar < 16 && (st & 1)) return -1;
    third = S16_MINOR[bar] ? 3 : 4;
    switch (S16_ARP[st]) {
        case 0: tone = 0; break;
        case 1: tone = third; break;
        case 2: tone = 7; break;
        case 3: tone = 12; break;
        default: tone = 12 + third; break;
    }
    return 57 + S16_ROOT[bar] + tone;      /* A3 = MIDI 57 */
}

/* ------------------------------------------------------------------ lead -- */
/* bars 20..27, MIDI notes, -1 = rest */
static const signed char S16_LEAD[8][16] = {
    { 74,-1,-1,-1,  77,-1,-1,-1,  81,-1,-1,-1,  77,-1,-1,-1},  /* Dm */
    { 72,-1,-1,-1,  77,-1,-1,-1,  81,-1,-1,-1,  84,-1,-1,-1},  /* F  */
    { 74,-1,-1,-1,  79,-1,-1,-1,  83,-1,-1,-1,  86,-1,-1,-1},  /* G  */
    { 79,-1,-1,-1,  83,-1,-1,-1,  86,-1,-1,-1,  91,-1,-1,-1},  /* G  */
    { 73,-1,76,-1,  81,-1,76,-1,  73,-1,76,-1,  81,-1,83,-1},  /* A  */
    { 81,-1,76,-1,  73,-1,76,-1,  81,-1,85,-1,  83,-1,81,-1},  /* A  */
    { 78,-1,81,-1,  86,-1,81,-1,  78,-1,81,-1,  86,-1,88,-1},  /* D  */
    { 88,-1,86,-1,  83,-1,80,-1,  76,-1,80,-1,  83,-1,88,-1}   /* E  */
};

static inline int s16_lead(int s)
{
    int bar = s >> 4, st = s & 15;
    if (bar < 20 || bar >= 28) return -1;
    return S16_LEAD[bar - 20][st];
}

static const signed char S16_BELL[4][4] = {
    { 69, 73, 76, 81 }, { 76, 81, 85, 88 }, { 81, 88, 85, 81 }, { 69, -1, -1, -1 }
};

static inline int s16_bell(int s)
{
    int bar = s >> 4, st = s & 15;
    if (bar < 28) return -1;
    if ((st & 3) != 0) return -1;
    return S16_BELL[bar - 28][st >> 2];
}

/* ------------------------------------------------------- stochastic ticks -- */
static inline int s16_tick(int s)
{
    int bar = s >> 4;
    float density;
    if (bar >= 8) return 0;
    density = 0.14f + 0.45f * (float)s / 128.0f;
    return s16_hashf(s * 5 + 2) < density;
}

/* --------------------------------------------------------------- order ---- */
static inline float s16_order(float t)
{
    float o = 0.14f * s16_smooth(0.0f, 15.0f, t);
    o += 0.68f * s16_smooth(12.0f, 37.5f, t);
    o += 0.18f * s16_smooth(37.5f, 45.0f, t);
    return s16_clamp(o, 0.0f, 1.0f);
}

static inline float s16_noisebed(float t)
{
    return s16_smooth(0.0f, 1.2f, t) * (1.0f - 0.9f * s16_smooth(6.0f, 17.0f, t));
}

static inline float s16_master(float t)
{
    return s16_smooth(0.0f, 0.6f, t) * (1.0f - s16_smooth(S16_DUR - 3.2f, S16_DUR - 0.15f, t));
}

#endif
