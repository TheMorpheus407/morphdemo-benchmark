#ifndef DEMO16K_SYNTH_H
#define DEMO16K_SYNTH_H

#include <stdint.h>
#include <math.h>

#define SR16K      48000
#define DUR16K     60.0f
#define ENV16K_HZ  100
#define ENV16K_MAX 6400

/* Per-10ms stem envelopes: [0]=kick, [1]=bass, [2]=pluck_hi, [3]=pad_lead */
static float g_env16[ENV16K_MAX][4];

/* Stereo ping-pong delay + 4-comb Schroeder shimmer reverb in BSS (zero file size!) */
#define DLY16_N 32768
#define DLY16_M (DLY16_N - 1)
static float g_dL16[DLY16_N], g_dR16[DLY16_N];
static float g_rv1[4096], g_rv2[4096], g_rv3[4096], g_rv4[4096];

typedef struct {
    uint64_t pos;
    uint32_t rng;
    int didx;
    int r1, r2, r3, r4;
    float ph_sub;
    float ph_bass[2];
    float bass_lp, bass_bp;
    float n_lp, n_bp;
    float ph_pad[10];
    float pad_lpL, pad_lpR;
    float ph_pluck, ph_pmod;
    float ph_lead, lead_freq, lead_lp;
    float env_acc[4];
    int env_cnt;
    int env_idx;
} Synth16k;

static inline float s16_clamp(float x, float a, float b) {
    return x < a ? a : (x > b ? b : x);
}

__attribute__((noinline))
static float s16_sm(float a, float b, float x) {
    float t = s16_clamp((x - a) / (b - a), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

__attribute__((noinline))
static float s16_hz(float midi) {
    return 440.0f * exp2f((midi - 69.0f) * (1.0f / 12.0f));
}

static inline float s16_step(float *ph, float hz) {
    float p = *ph + hz * (1.0f / (float)SR16K);
    if (p >= 1.0f) p -= 1.0f;
    *ph = p;
    return p;
}

static void synth16k_init(Synth16k *s) {
    s->pos = 0;
    s->rng = 0x2468ACE1u;
    s->lead_freq = 440.0f;
}

static void synth16k_render(Synth16k *s, float *out, int nframes) {
    const float inv_sr = 1.0f / (float)SR16K;
    const float bpm = 110.0f;
    const float beat_sec = 60.0f / bpm; /* 0.5454545s */
    const float step_sec = beat_sec * 0.25f;
    const float TAU = 6.2831853f;

    /* Harmonic progression: A minor (Am9 -> Fmaj9 -> Dm9 -> Em7) -> Resolution (Fmaj9 -> G6 -> Amaj9) */
    static const int8_t roots_min[4] = {33, 29, 38, 31}; /* A1, F1, D2, G1 */
    static const int8_t pad_chords[7][5] = {
        {45, 52, 55, 59, 64}, /* Am9 */
        {41, 48, 52, 57, 60}, /* Fmaj9 */
        {50, 53, 57, 60, 64}, /* Dm9 */
        {43, 50, 55, 59, 62}, /* Gadd9 */
        {41, 48, 52, 57, 64}, /* Res 0: Fmaj9 */
        {43, 50, 55, 59, 64}, /* Res 1: G6/9 */
        {45, 52, 57, 61, 64}, /* Res 2: Amaj9 (luminous resolution!) */
    };
    static const int8_t pluck_min[8] = {69, 72, 76, 79, 81, 76, 72, 64}; /* A minor pentatonic */
    static const int8_t pluck_maj[8] = {69, 73, 76, 80, 81, 76, 73, 68}; /* A major 9th sparkles */
    /* Emotional singing lead motif during Phase 3-4 (16 half-bar steps) */
    static const int8_t lead_notes[16] = {
        76, 79, 81, 76,  72, 74, 76, 72,
        74, 76, 79, 81,  83, 81, 76, 76
    };
    static const int8_t lead_res[8] = {76, 73, 76, 80, 81, 80, 76, 73};

    for (int i = 0; i < nframes; i++) {
        float t = (float)s->pos * inv_sr;
        s->pos++;

        float beat_f = t / beat_sec;
        int beat_i = (int)beat_f;
        float beat_fr = beat_f - (float)beat_i;
        float step_f = t / step_sec;
        int step_i = (int)step_f;
        float step_fr = step_f - (float)step_i;

        int bar_i = beat_i >> 2;
        int ci = (bar_i >> 1) & 3;
        int is_res = (t >= 46.5f);
        int ri = is_res ? (t < 50.0f ? 4 : (t < 53.2f ? 5 : 6)) : ci;
        int rnote = is_res ? (ri == 4 ? 29 : (ri == 5 ? 31 : 33)) : roots_min[ci];

        float w_p1    = 1.0f - s16_sm(12.0f, 16.5f, t);
        float w_beat  = s16_sm(14.5f, 15.6f, t) * (1.0f - s16_sm(48.0f, 51.5f, t));
        float w_bass  = s16_sm(14.8f, 16.5f, t) * (1.0f - s16_sm(52.0f, 56.0f, t));
        float w_pluck = s16_sm(2.5f, 12.0f, t)  * (1.0f - s16_sm(56.0f, 59.5f, t));
        float w_pad   = s16_sm(11.0f, 18.0f, t) * (1.0f - s16_sm(56.2f, 59.8f, t));
        float w_lead  = s16_sm(30.5f, 33.0f, t) * (1.0f - s16_sm(54.5f, 58.0f, t));

        s->rng = s->rng * 1664525u + 1013904223u;
        float rnd = (float)(int32_t)s->rng * (1.0f / 2147483648.0f);

        /* 1. Abyssal filtered ocean noise (Phase 1 primordial soup) */
        float ncut = 0.03f + 0.08f * (0.5f + 0.5f * sinf(t * 0.45f));
        s->n_lp += ncut * (rnd - s->n_lp);
        s->n_bp += 0.06f * (s->n_lp - s->n_bp);
        float ocean = (s->n_lp - s->n_bp) * 0.42f * w_p1;

        /* Deep warm sub organ */
        float sub_hz = s16_hz((float)rnote);
        float sub = sinf(TAU * s16_step(&s->ph_sub, sub_hz));
        float drone = sub * 0.24f * s16_sm(0.8f, 8.0f, t) * (1.0f - s16_sm(56.0f, 59.5f, t));

        /* 2. Organic heartbeat kick + gentle sidechain */
        float bt = beat_fr * beat_sec;
        float kick = 0.0f;
        if (w_beat > 0.001f) {
            float k_gate = ((beat_i & 3) == 0 || (beat_i & 3) == 2 || (t > 24.0f && (beat_i & 1) == 1)) ? 1.0f : 0.0f;
            float k_env = expf(-bt * 8.2f);
            float k_ph = TAU * (44.0f * bt + 3.8f * (1.0f - expf(-bt * 28.0f)));
            kick = tanhf(sinf(k_ph) * k_env * 1.4f) * 0.48f * w_beat * k_gate;
        }
        float sc = 1.0f - 0.52f * expf(-beat_fr * 5.0f) * w_beat;

        /* 3. Warm analog Moog-like resonant bassline */
        float bass = 0.0f;
        if (w_bass > 0.001f) {
            int oct = ((step_i & 7) == 3 || (step_i & 7) == 6) ? 12 : 0;
            float bhz = s16_hz((float)(rnote + oct));
            float p1 = s16_step(&s->ph_bass[0], bhz);
            float p2 = s16_step(&s->ph_bass[1], bhz * 1.003f);
            float saw = (p1 + p2 - 1.0f) + 0.35f * sub;
            float benv = expf(-step_fr * 5.5f) * s16_sm(0.0f, 0.04f, step_fr);
            float fcut = s16_clamp(0.035f + 0.16f * benv + 0.09f * s16_sm(18.0f, 38.0f, t), 0.02f, 0.42f);
            /* 2-pole SVF resonant lowpass */
            float hp = saw - s->bass_lp - 0.65f * s->bass_bp;
            s->bass_bp += fcut * hp;
            s->bass_lp += fcut * s->bass_bp;
            bass = s->bass_lp * 0.30f * w_bass * sc;
        }

        /* 4. Organic brush shaker & soft rimshot groove */
        float perc = 0.0f;
        float w_perc = s16_sm(19.0f, 22.0f, t) * (1.0f - s16_sm(46.0f, 49.0f, t));
        if (w_perc > 0.001f) {
            float hp_n = rnd - s->n_lp;
            float sh = hp_n * expf(-step_fr * ((step_i & 1) ? 22.0f : 38.0f)) * ((step_i & 3) == 2 ? 0.14f : 0.06f);
            float rim = 0.0f;
            if ((beat_i & 1) == 1 && t > 24.0f) {
                rim = (sinf(TAU * 480.0f * bt) * expf(-bt * 42.0f) * 0.22f + hp_n * expf(-bt * 20.0f) * 0.14f);
            }
            perc = (sh + rim) * w_perc;
        }

        /* 5. Glassy bioluminescent droplet / marimba FM plucks (polymetric 5-step pattern!) */
        float pluck = 0.0f;
        if (w_pluck > 0.001f) {
            /* Sparse erratic droplets in Phase 1 -> hypnotic flowing groove in Phases 2-4 */
            int pat = (step_i * 3 + (bar_i & 3)) & 7;
            float sparse = (t < 14.0f) ? (((step_i * 5 + 1) % 7 == 0) ? 1.0f : 0.0f)
                                       : ((is_res && (step_i & 1)) ? 0.35f : (((step_i % 3) != 2) ? 1.0f : 0.55f));
            int pnote = is_res ? pluck_maj[pat] : pluck_min[pat];
            if (t > 31.0f && (step_i & 7) == 5) pnote += 12;
            float phz = s16_hz((float)pnote);
            float penv = expf(-step_fr * (is_res ? 3.8f : 6.2f)) * s16_sm(0.0f, 0.012f, step_fr);
            float cph = s16_step(&s->ph_pluck, phz);
            float mph = s16_step(&s->ph_pmod, phz * 2.0f);
            pluck = sinf(TAU * cph + 1.4f * penv * sinf(TAU * mph)) * penv * sparse * 0.17f * w_pluck;
        }

        /* 6. Lush 5-voice analog string/choir pad */
        float padL = 0.0f, padR = 0.0f;
        if (w_pad > 0.001f) {
            const int8_t *ch = pad_chords[ri];
            for (int v = 0; v < 5; v++) {
                float hz = s16_hz((float)ch[v]);
                float a = s16_step(&s->ph_pad[v], hz * 0.9965f);
                float b = s16_step(&s->ph_pad[v + 5], hz * 1.0035f);
                /* Warm triangle + sine blend */
                float triA = 4.0f * fabsf(a - 0.5f) - 1.0f;
                float triB = 4.0f * fabsf(b - 0.5f) - 1.0f;
                padL += (triA * 0.55f + sinf(TAU * a) * 0.45f) * 0.10f;
                padR += (triB * 0.55f + sinf(TAU * b) * 0.45f) * 0.10f;
            }
            float pcut = is_res ? 0.14f : (0.03f + 0.09f * s16_sm(15.0f, 44.0f, t));
            s->pad_lpL += pcut * (padL - s->pad_lpL);
            s->pad_lpR += pcut * (padR - s->pad_lpR);
            float pg = w_pad * (is_res ? 1.15f : (0.72f * sc + 0.30f));
            padL = s->pad_lpL * pg;
            padR = s->pad_lpR * pg;
        }

        /* 7. Expressive gliding singing lead melody (Phase 3-4 MORPH emotional centerpiece!) */
        float lead = 0.0f;
        if (w_lead > 0.001f) {
            int lstep = (int)(beat_f * 0.5f); /* half-bar phrasing */
            float lfrac = beat_f * 0.5f - (float)lstep;
            int ln = is_res ? lead_res[lstep & 7] : lead_notes[lstep & 15];
            float target_hz = s16_hz((float)ln);
            /* Smooth portamento glide */
            s->lead_freq += (target_hz - s->lead_freq) * 0.0018f;
            float vib = 1.0f + 0.0045f * sinf(TAU * 5.2f * t) * s16_sm(0.15f, 0.55f, lfrac);
            float lph = s16_step(&s->ph_lead, s->lead_freq * vib);
            float lraw = sinf(TAU * lph) * 0.65f + (2.0f * lph - 1.0f) * 0.35f;
            s->lead_lp += 0.14f * (lraw - s->lead_lp);
            float lenv = s16_sm(0.0f, 0.08f, lfrac) * (0.45f + 0.55f * expf(-lfrac * 2.2f));
            lead = s->lead_lp * lenv * 0.19f * w_lead;
        }

        /* Dotted-eighth stereo ping-pong delay (110 BPM => dotted 1/8 = 0.4091s = 19636 samples) */
        float tapL = g_dL16[(s->didx - 19636) & DLY16_M];
        float tapR = g_dR16[(s->didx - 13091) & DLY16_M]; /* 1/8th on R */
        float dsend = pluck * 0.85f + lead * 0.7f + perc * 0.22f;
        g_dL16[s->didx] = dsend + tapR * 0.46f;
        g_dR16[s->didx] = dsend * 0.72f + tapL * 0.46f;
        s->didx = (s->didx + 1) & DLY16_M;

        /* 4-Comb lush stereo shimmer reverb */
        float rv_in = (padL + padR) * 0.35f + pluck * 0.45f + lead * 0.55f + ocean * 0.4f;
        float c1 = g_rv1[s->r1]; g_rv1[s->r1] = rv_in + c1 * 0.76f; s->r1 = (s->r1 + 1) % 2311;
        float c2 = g_rv2[s->r2]; g_rv2[s->r2] = rv_in + c2 * 0.74f; s->r2 = (s->r2 + 1) % 2797;
        float c3 = g_rv3[s->r3]; g_rv3[s->r3] = rv_in + c3 * 0.72f; s->r3 = (s->r3 + 1) % 3253;
        float c4 = g_rv4[s->r4]; g_rv4[s->r4] = rv_in + c4 * 0.70f; s->r4 = (s->r4 + 1) % 3739;
        float rvL = (c1 + c3) * 0.24f;
        float rvR = (c2 + c4) * 0.24f;

        float mf = s16_sm(0.0f, 1.5f, t) * (1.0f - s16_sm(57.2f, 59.9f, t));
        float dry = kick + bass + drone + ocean;
        float outL = tanhf((dry + perc * 0.92f + pluck * 0.85f + lead * 0.9f + padL + tapL * 0.48f + rvL) * mf * 1.08f) * 0.88f;
        float outR = tanhf((dry + perc * 1.08f + pluck * 0.75f + lead * 0.95f + padR + tapR * 0.48f + rvR) * mf * 1.08f) * 0.88f;

        out[2 * i]     = outL;
        out[2 * i + 1] = outR;

        /* Accumulate 100Hz sample-accurate visual sync stems */
        s->env_acc[0] += fabsf(kick);
        s->env_acc[1] += fabsf(bass + drone * 0.55f);
        s->env_acc[2] += fabsf(pluck + perc + ocean * 0.6f);
        s->env_acc[3] += fabsf(padL + padR) * 0.5f + fabsf(lead);
        s->env_cnt++;
        if (s->env_cnt >= (SR16K / ENV16K_HZ)) {
            if (s->env_idx < ENV16K_MAX) {
                float inv = 1.0f / (float)s->env_cnt;
                g_env16[s->env_idx][0] = s16_clamp(s->env_acc[0] * inv * 4.5f, 0.0f, 1.5f);
                g_env16[s->env_idx][1] = s16_clamp(s->env_acc[1] * inv * 4.0f, 0.0f, 1.5f);
                g_env16[s->env_idx][2] = s16_clamp(s->env_acc[2] * inv * 5.2f, 0.0f, 1.5f);
                g_env16[s->env_idx][3] = s16_clamp(s->env_acc[3] * inv * 4.0f, 0.0f, 1.5f);
                s->env_idx++;
            }
            s->env_acc[0] = s->env_acc[1] = s->env_acc[2] = s->env_acc[3] = 0.0f;
            s->env_cnt = 0;
        }
    }
}

#endif /* DEMO16K_SYNTH_H */
