#ifndef DEMO64K_SYNTH_H
#define DEMO64K_SYNTH_H

#include <stdint.h>
#include <math.h>

#define SR64K      48000
#define DUR64K     62.0f
#define ENV64K_HZ  100
#define ENV64K_MAX 6600

/* 8-channel 100Hz stem envelopes:
 * [0]=kick, [1]=snare, [2]=bass, [3]=arp, [4]=pad, [5]=lead, [6]=noise, [7]=energy */
static float g_env64[ENV64K_MAX][8];

/* Stereo ping-pong delay + 4-line Hadamard FDN concert hall reverb in BSS */
#define DLY64_N 32768
#define DLY64_M (DLY64_N - 1)
static float g_dL64[DLY64_N], g_dR64[DLY64_N];
static float g_fdn[4][8192];

typedef struct {
    uint64_t pos;
    uint32_t rng;
    int didx;
    int fpos[4];
    float fdn_lp[4];
    float ph_sub;
    float ph_bass[3];
    float bass_lp, bass_bp;
    float n_lp, n_bp, riser_lp;
    float ph_pad[14]; /* 7 voices x 2 detuned stereo pairs */
    float pad_lpL, pad_lpR;
    float ph_arp, ph_amod;
    float ph_lead[2], lead_freq, lead_lp, lead_bp;
    float ph_bell, ph_bmod;
    float env_acc[8];
    int env_cnt;
    int env_idx;
} Synth64k;

static inline float s64_clamp(float x, float a, float b) {
    return x < a ? a : (x > b ? b : x);
}

static float s64_sm(float a, float b, float x) {
    float t = s64_clamp((x - a) / (b - a), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

static float s64_hz(float midi) {
    return 440.0f * exp2f((midi - 69.0f) * (1.0f / 12.0f));
}

static inline float s64_step(float *ph, float hz) {
    float p = *ph + hz * (1.0f / (float)SR64K);
    if (p >= 1.0f) p -= 1.0f;
    *ph = p;
    return p;
}

static void synth64k_init(Synth64k *s) {
    s->pos = 0;
    s->rng = 0xCAFEBABEu;
    s->lead_freq = 587.33f; /* D5 */
}

static void synth64k_render(Synth64k *s, float *out, int nframes) {
    const float inv_sr = 1.0f / (float)SR64K;
    const float bpm = 126.0f;
    const float beat_sec = 60.0f / bpm; /* 0.4761905s */
    const float step_sec = beat_sec * 0.25f;
    const float TAU = 6.2831853f;
    static const int fdn_lens[4] = {2903, 3541, 4219, 4937};

    /* Epic progression: D minor (Dm -> Bb -> C -> Am) -> Apotheosis/Equilibrium (Bb -> C -> D major 9th!) */
    static const int8_t roots_min[4] = {38, 34, 36, 33}; /* D2, Bb1, C2, A1 */
    static const int8_t pad_chords[7][7] = {
        {50, 57, 62, 65, 69, 72, 76}, /* Dm9 */
        {46, 53, 58, 62, 65, 69, 72}, /* Bbmaj9 */
        {48, 55, 60, 64, 67, 71, 74}, /* Cmaj9 */
        {45, 52, 57, 60, 64, 67, 71}, /* Am9 */
        {46, 53, 58, 62, 65, 69, 74}, /* Drop 0: Bbmaj7/9 */
        {48, 55, 60, 64, 67, 74, 76}, /* Drop 1: Cadd9 */
        {50, 57, 62, 66, 69, 73, 76}, /* Drop 2 / Res: Dmaj9 (triumphant luminous major!) */
    };
    static const int8_t arp_min[8] = {62, 65, 69, 72, 74, 76, 74, 69}; /* D minor 9th */
    static const int8_t arp_maj[8] = {62, 66, 69, 73, 74, 76, 74, 69}; /* D major 9th */
    /* Soaring heroic anthem melody for Act IV Apotheosis (39..52s) */
    static const int8_t lead_anthem[16] = {
        74, 74, 76, 78,  81, 81, 78, 76,
        74, 76, 78, 81,  86, 85, 81, 78
    };
    static const int8_t bell_res[8] = {74, 81, 78, 85, 86, 81, 78, 74};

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
        int is_apoth = (t >= 39.0f);
        int is_res = (t >= 52.0f);

        int ri = ci;
        int rnote = roots_min[ci];
        if (is_res) {
            ri = 6; rnote = 38; /* Pure D major 9th equilibrium */
        } else if (is_apoth) {
            int ap_bar = (int)((t - 39.0f) / (beat_sec * 4.0f));
            int ap_i = ap_bar & 3;
            ri = (ap_i == 0) ? 4 : ((ap_i == 1) ? 5 : 6);
            rnote = (ap_i == 0) ? 34 : ((ap_i == 1) ? 36 : 38);
        }

        /* Pre-drop tension window (36.0 .. 39.0s): filter opens, accelerating snare roll, noise riser! */
        float pre_drop = s64_sm(35.8f, 38.95f, t) * (t < 39.0f ? 1.0f : 0.0f);
        float drop_gap = (t >= 38.55f && t < 39.0f) ? 0.0f : 1.0f; /* dramatic half-beat breath before drop! */

        float w_act1 = 1.0f - s64_sm(10.5f, 13.5f, t);
        float w_beat = s64_sm(12.0f, 12.6f, t) * (1.0f - s64_sm(51.5f, 53.0f, t)) * drop_gap;
        float w_bass = s64_sm(12.2f, 13.5f, t) * (1.0f - s64_sm(51.8f, 54.0f, t)) * drop_gap;
        float w_arp  = s64_sm(18.0f, 22.0f, t) * (1.0f - s64_sm(57.5f, 60.5f, t));
        float w_pad  = s64_sm(22.5f, 27.0f, t) * (1.0f - s64_sm(58.5f, 61.8f, t));
        float w_lead = s64_sm(38.95f, 39.5f, t) * (1.0f - s64_sm(52.5f, 55.5f, t));
        float w_bell = s64_sm(51.5f, 53.5f, t) * (1.0f - s64_sm(58.5f, 61.5f, t));

        s->rng = s->rng * 1664525u + 1013904223u;
        float rnd = (float)(int32_t)s->rng * (1.0f / 2147483648.0f);

        /* 1. Act I Electromagnetic Entropy Static + Sub-Seismic Brass Rumble + Pre-Drop Riser */
        float ncut = 0.04f + 0.20f * (0.5f + 0.5f * sinf(t * 0.9f)) + 0.45f * pre_drop;
        s->n_lp += ncut * (rnd - s->n_lp);
        s->n_bp += 0.14f * (s->n_lp - s->n_bp);
        float static_sig = (s->n_lp - s->n_bp) * 0.36f * w_act1;
        /* Crackling electromagnetic sparks locking to 16th grid during 4..12s */
        float sparks = rnd * expf(-step_fr * 36.0f) * (((step_i * 5 + 2) & 3) == 0 ? 1.0f : 0.3f)
                     * s64_sm(2.5f, 8.0f, t) * w_act1 * 0.24f;
        /* Dramatic pre-drop noise sweep riser + post-drop explosive sub-boom */
        float riser_cut = 0.02f + 0.48f * pre_drop * pre_drop;
        s->riser_lp += riser_cut * (rnd - s->riser_lp);
        float riser = (rnd - s->riser_lp) * pre_drop * 0.34f;
        float drop_boom = (t >= 39.0f && t < 41.5f)
                        ? sinf(TAU * (52.0f * (t - 39.0f) * expf(-(t - 39.0f) * 0.7f))) * expf(-(t - 39.0f) * 2.2f) * 0.55f
                        : 0.0f;

        /* Deep seismic sub drone */
        float sub_hz = s64_hz((float)(rnote - (w_act1 > 0.3f ? 12 : 0)));
        float sub = sinf(TAU * s64_step(&s->ph_sub, sub_hz));
        float drone = sub * (0.28f * s64_sm(0.6f, 6.0f, t) * (1.0f - s64_sm(58.0f, 61.5f, t)));

        /* Act I lonely sonar bell ping awakening order */
        float sonar = 0.0f;
        if (w_act1 > 0.01f && t > 2.5f) {
            float s2_fr = beat_f * 0.25f - floorf(beat_f * 0.25f);
            float shz = s64_hz(74.0f); /* D5 */
            float senv = expf(-s2_fr * 4.5f) * s64_sm(0.0f, 0.01f, s2_fr);
            sonar = sinf(TAU * shz * t + 1.5f * senv * sinf(TAU * shz * 2.0f * t)) * senv * 0.16f * w_act1;
        }

        /* 2. Thunderous Layered Kick Drum */
        float bt = beat_fr * beat_sec;
        float kick = 0.0f;
        if (w_beat > 0.001f) {
            float k_env = expf(-bt * 10.0f);
            float k_ph = TAU * (48.0f * bt + 4.8f * (1.0f - expf(-bt * 36.0f)));
            float k_click = expf(-bt * 180.0f) * 0.32f * rnd;
            kick = tanhf((sinf(k_ph) * k_env + k_click) * 1.65f) * 0.54f * w_beat;
        }
        float sc = 1.0f - 0.68f * expf(-beat_fr * 6.5f) * w_beat;

        /* 3. Snare + 16th Hi-Hats + Accelerating Pre-Drop Snare Roll */
        float snare = 0.0f, hats = 0.0f;
        float w_perc = s64_sm(15.5f, 17.0f, t) * (1.0f - s64_sm(51.5f, 52.8f, t));
        if (w_perc > 0.001f) {
            float hp_n = rnd - s->n_lp;
            if (drop_gap > 0.5f) {
                float open_h = ((step_i & 3) == 2) ? 1.0f : 0.0f;
                hats = hp_n * expf(-step_fr * (open_h > 0.5f ? 15.0f : 44.0f)) * (open_h > 0.5f ? 0.19f : 0.07f) * w_perc;
                if ((beat_i & 1) == 1 && t > 18.0f) {
                    snare = (hp_n * 0.72f + sinf(TAU * 195.0f * bt) * expf(-bt * 24.0f) * 0.5f)
                          * expf(-bt * 14.5f) * 0.34f * w_perc;
                }
            }
            /* Accelerating snare roll from 36.0s -> 38.55s */
            if (pre_drop > 0.05f && t < 38.55f) {
                float rate = (t < 37.5f) ? 4.0f : 8.0f;
                float rfr = beat_f * rate - floorf(beat_f * rate);
                snare += (hp_n * 0.75f + sinf(TAU * 210.0f * rfr * 0.1f) * 0.3f) * expf(-rfr * 9.0f) * 0.34f * pre_drop;
            }
        }

        /* 4. Snarling Resonant Acid-Analog Saw/Sub Bassline */
        float bass = 0.0f;
        if (w_bass > 0.001f) {
            int oct = ((step_i & 3) == 2 || (step_i & 7) == 5 || (is_apoth && (step_i & 1) == 1)) ? 12 : 0;
            float bhz = s64_hz((float)(rnote + oct));
            float s1 = s64_step(&s->ph_bass[0], bhz);
            float s2 = s64_step(&s->ph_bass[1], bhz * 1.004f);
            float s3 = s64_step(&s->ph_bass[2], bhz * 0.5f);
            float raw = ((s1 + s2 - 1.0f) * 0.75f + sinf(TAU * s3) * 0.45f);
            float benv = expf(-step_fr * 6.5f) * s64_sm(0.0f, 0.03f, step_fr);
            float fcut = s64_clamp(0.04f + 0.24f * benv + 0.16f * s64_sm(20.0f, 40.0f, t) + 0.18f * pre_drop, 0.03f, 0.55f);
            float hp = raw - s->bass_lp - 0.55f * s->bass_bp;
            s->bass_bp += fcut * hp;
            s->bass_lp += fcut * s->bass_bp;
            bass = tanhf(s->bass_lp * 1.4f) * 0.31f * w_bass * sc;
        }

        /* 5. High-Velocity 16th-Note FM Crystal Arpeggio */
        float arpL = 0.0f, arpR = 0.0f;
        if (w_arp > 0.001f) {
            int idx = (step_i + (bar_i & 3)) & 7;
            int an = (is_apoth ? arp_maj[idx] : arp_min[idx]) + (t > 28.0f && (step_i & 7) == 6 ? 12 : 0);
            float ahz = s64_hz((float)an);
            float aenv = expf(-step_fr * (is_res ? 4.0f : 7.5f)) * s64_sm(0.0f, 0.015f, step_fr);
            float cph = s64_step(&s->ph_arp, ahz);
            float mph = s64_step(&s->ph_amod, ahz * 3.0f);
            float gate = (is_res && (step_i & 1)) ? 0.2f : 1.0f;
            float a = sinf(TAU * cph + 1.9f * aenv * sinf(TAU * mph)) * aenv * 0.15f * w_arp * gate;
            float pan = 0.5f + 0.4f * sinf(t * 1.8f);
            arpL = a * (1.0f - pan);
            arpR = a * pan;
        }

        /* 6. Massive 7-Voice Detuned Supersaw Epic Brass/Choir Pad */
        float padL = 0.0f, padR = 0.0f;
        if (w_pad > 0.001f) {
            const int8_t *ch = pad_chords[ri];
            for (int v = 0; v < 7; v++) {
                float hz = s64_hz((float)ch[v]);
                float det = 0.0032f + 0.0007f * (float)(v & 3);
                float a = s64_step(&s->ph_pad[v], hz * (1.0f - det));
                float b = s64_step(&s->ph_pad[v + 7], hz * (1.0f + det));
                float wa = (2.0f * a - 1.0f) * 0.62f + sinf(TAU * a) * 0.38f;
                float wb2 = (2.0f * b - 1.0f) * 0.62f + sinf(TAU * b) * 0.38f;
                padL += wa * 0.085f;
                padR += wb2 * 0.085f;
            }
            float pcut = is_res ? 0.14f : (is_apoth ? 0.24f : (0.045f + 0.15f * s64_sm(24.0f, 38.5f, t)));
            s->pad_lpL += pcut * (padL - s->pad_lpL);
            s->pad_lpR += pcut * (padR - s->pad_lpR);
            float pg = w_pad * (is_res ? 1.15f : (0.78f * sc + 0.28f));
            padL = s->pad_lpL * pg;
            padR = s->pad_lpR * pg;
        }

        /* 7. Soaring Heroic Anthem Lead Synth (Act IV Apotheosis Drop 39..52s!) */
        float lead = 0.0f;
        if (w_lead > 0.001f) {
            int lstep = (int)((t - 39.0f) / (beat_sec * 1.0f));
            if (lstep < 0) lstep = 0;
            float lfrac = ((t - 39.0f) / beat_sec) - (float)lstep;
            float thz = s64_hz((float)lead_anthem[lstep & 15]);
            s->lead_freq += (thz - s->lead_freq) * 0.0028f;
            float vib = 1.0f + 0.005f * sinf(TAU * 5.8f * t) * s64_sm(0.15f, 0.5f, lfrac);
            float p1 = s64_step(&s->ph_lead[0], s->lead_freq * vib * 0.996f);
            float p2 = s64_step(&s->ph_lead[1], s->lead_freq * vib * 1.004f);
            float lraw = (2.0f * p1 - 1.0f) * 0.55f + (p2 > 0.5f ? 0.45f : -0.45f);
            float hp = lraw - s->lead_lp - 0.65f * s->lead_bp;
            s->lead_bp += 0.22f * hp;
            s->lead_lp += 0.22f * s->lead_bp;
            float lenv = s64_sm(0.0f, 0.04f, lfrac) * (0.65f + 0.35f * expf(-lfrac * 2.0f));
            lead = tanhf(s->lead_lp * 1.25f) * lenv * 0.21f * w_lead;
        }

        /* 8. Celestial Cathedral Bell Chimes (Act V Equilibrium 52..62s) */
        float bell = 0.0f;
        if (w_bell > 0.001f) {
            float bstep_f = (t - 51.5f) / (beat_sec * 2.0f);
            if (bstep_f > 0.0f) {
                int bi2 = (int)bstep_f;
                float bfr2 = bstep_f - (float)bi2;
                float bhz = s64_hz((float)bell_res[bi2 & 7]);
                float benv = expf(-bfr2 * 3.4f) * s64_sm(0.0f, 0.01f, bfr2);
                float cph = s64_step(&s->ph_bell, bhz);
                float mph = s64_step(&s->ph_bmod, bhz * 2.756f); /* authentic metallic bell ratio! */
                bell = sinf(TAU * cph + 2.1f * benv * sinf(TAU * mph)) * benv * 0.16f * w_bell;
            }
        }

        /* Dotted-eighth stereo ping-pong delay (126 BPM => 0.35714s = 17143 samples) */
        float tapL = g_dL64[(s->didx - 17143) & DLY64_M];
        float tapR = g_dR64[(s->didx - 11428) & DLY64_M];
        float dsend = (arpL + arpR) * 0.7f + lead * 0.65f + sonar * 0.9f + bell * 0.8f + snare * 0.18f;
        g_dL64[s->didx] = dsend + tapR * 0.48f;
        g_dR64[s->didx] = dsend * 0.75f + tapL * 0.48f;
        s->didx = (s->didx + 1) & DLY64_M;

        /* 4-Line Hadamard Orthogonal FDN Concert-Hall Reverb (studio lushness!) */
        float rv_in = (padL + padR) * 0.32f + lead * 0.55f + bell * 0.65f + sonar * 0.5f + snare * 0.25f + riser * 0.35f;
        float y[4];
        for (int k = 0; k < 4; k++) {
            float raw = g_fdn[k][s->fpos[k]];
            /* Damping lowpass inside reverb feedback loop for warm concert hall decay */
            s->fdn_lp[k] += 0.38f * (raw - s->fdn_lp[k]);
            y[k] = s->fdn_lp[k];
        }
        /* Orthogonal Hadamard H4 feedback matrix * 0.415 (0.5 * 0.83 decay) */
        float g = 0.41f;
        float h0 = ( y[0] + y[1] + y[2] + y[3]) * g;
        float h1 = ( y[0] - y[1] + y[2] - y[3]) * g;
        float h2 = ( y[0] + y[1] - y[2] - y[3]) * g;
        float h3 = ( y[0] - y[1] - y[2] + y[3]) * g;
        g_fdn[0][s->fpos[0]] = rv_in + h0;
        g_fdn[1][s->fpos[1]] = rv_in + h1;
        g_fdn[2][s->fpos[2]] = rv_in + h2;
        g_fdn[3][s->fpos[3]] = rv_in + h3;
        for (int k = 0; k < 4; k++) {
            s->fpos[k]++;
            if (s->fpos[k] >= fdn_lens[k]) s->fpos[k] = 0;
        }
        float rvL = (y[0] + y[2]) * 0.28f;
        float rvR = (y[1] + y[3]) * 0.28f;

        /* Master fade in/out + warm bus saturation limiter */
        float mf = s64_sm(0.0f, 1.6f, t) * (1.0f - s64_sm(59.2f, 61.9f, t));
        float mono = kick + bass + drone + drop_boom + static_sig + sparks + riser + sonar + bell;
        float outL = tanhf((mono + snare * 0.92f + hats * 0.85f + arpL + lead * 0.95f + padL + tapL * 0.45f + rvL) * mf * 1.05f) * 0.88f;
        float outR = tanhf((mono + snare * 1.08f + hats * 1.15f + arpR + lead * 1.00f + padR + tapR * 0.45f + rvR) * mf * 1.05f) * 0.88f;

        out[2 * i]     = outL;
        out[2 * i + 1] = outR;

        /* Accumulate 8-channel 100Hz stem envelopes for dead-on audiovisual sync */
        s->env_acc[0] += fabsf(kick) + fabsf(drop_boom) * 0.8f;
        s->env_acc[1] += fabsf(snare);
        s->env_acc[2] += fabsf(bass + drone * 0.5f);
        s->env_acc[3] += fabsf(arpL + arpR) + fabsf(hats) * 0.8f + fabsf(bell);
        s->env_acc[4] += fabsf(padL + padR) * 0.5f;
        s->env_acc[5] += fabsf(lead);
        s->env_acc[6] += fabsf(static_sig + sparks + riser);
        s->env_acc[7] += (fabsf(outL) + fabsf(outR)) * 0.5f;
        s->env_cnt++;
        if (s->env_cnt >= (SR64K / ENV64K_HZ)) {
            if (s->env_idx < ENV64K_MAX) {
                float inv = 1.0f / (float)s->env_cnt;
                static const float scs[8] = {4.5f, 5.5f, 3.8f, 5.2f, 3.8f, 5.0f, 4.5f, 2.8f};
                for (int c = 0; c < 8; c++) {
                    g_env64[s->env_idx][c] = s64_clamp(s->env_acc[c] * inv * scs[c], 0.0f, 1.6f);
                }
                s->env_idx++;
            }
            for (int c = 0; c < 8; c++) s->env_acc[c] = 0.0f;
            s->env_cnt = 0;
        }
    }
}

#endif /* DEMO64K_SYNTH_H */
