/* synth64k.c -- real-time synthesizer of the 64k production.
 *
 * Pure C, no samples: every sound is generated from oscillators, noise and
 * filters.  The note events come from score64k.h, the same score the renderer
 * reads for its sync uniforms.
 *
 * Voices: kick, snare, hats, crash/impact, bass, arpeggio pluck, FM lead,
 *         FM bell, stochastic pings, six oscillator pad, sub drone,
 *         noise bed, noise riser, ping-pong delay, Schroeder reverb.
 */
#include "morph_rt.h"
#include "morph_math.h"
#include "score64k.h"

#ifndef S64_MASTER_GAIN
#define S64_MASTER_GAIN 0.62f
#endif

#define S64_DL   32768            /* delay line length (samples) */
#define S64_DLM  (S64_DL - 1)
#define S64_RV   2048             /* reverb line length */
#define S64_RVM  (S64_RV - 1)
#define S64_DELAY_TAP 16875       /* three sixteenths */

static int   a_step = -1;

/* kick */
static float k_env, k_ph, k_gain;
/* snare */
static float s_env, s_ph, s_body, s_prev;
/* hat */
static float h_env, h_dec, h_prev;
/* impact */
static float imp_env, imp_ph, imp_prev;
/* bass */
static float b_ph, b_env, b_f, b_l1, b_l2;
/* arpeggio */
static float ar_ph, ar_env, ar_f, ar_l;
/* lead / bell (FM) */
static float ld_ph, ld_mph, ld_env, ld_f, ld_idx, ld_dec, ld_pan;
/* ping (FM) */
static float pg_ph, pg_mph, pg_env, pg_f, pg_pan;
/* pad */
static float pd_ph[6], pd_f[6], pd_env, pd_l1[2], pd_l2[2];
/* drone */
static float dr_ph, dr_env;
/* noise bed + riser */
static float bed_l1[2], bed_l2[2], ris_lp, ris_bp;
/* delay */
static float dly[2][S64_DL];
static int   dly_i;
/* reverb */
static float rvb[2][4][S64_RV], rva[2][2][S64_RV], rvl[2][4];
static int   rvb_i[2][4], rva_i[2][2];
static const int RVB_LEN[4] = { 1557, 1617, 1491, 1422 };
static const int RVA_LEN[2] = { 225, 556 };

static u32 nz_state = 0x2545F491u;

static inline float nz_next(void)
{
    nz_state = nz_state * 1664525u + 1013904223u;
    return (float)(nz_state >> 8) * (1.0f / 8388608.0f) - 1.0f;
}

static inline void pan_gains(float pan, float *l, float *r)
{
    *l = 0.5f * (1.0f - pan) + 0.25f;
    *r = 0.5f * (1.0f + pan) + 0.25f;
}

/* --------------------------------------------------------------- trigger -- */
static void trigger(int s)
{
    int open, note;
    float v;

    v = s64_kick(s);
    if (v > 0.0f) { k_env = 1.0f; k_ph = 0.0f; k_gain = v; }

    v = s64_snare(s);
    if (v > 0.0f) { s_env = v; s_body = v; s_ph = 0.0f; }

    v = s64_hat(s, &open);
    if (v > 0.0f) { h_env = v; h_dec = s64_decay(open ? S64_OH_TAU : S64_H_TAU); }

    if (s64_impact(s)) { imp_env = 1.0f; imp_ph = 0.0f; }

    note = s64_bass(s);
    if (note >= 0) { b_f = s64_midi(note); b_env = 1.0f; }

    note = s64_arp(s);
    if (note >= 0) { ar_f = s64_midi(note); ar_env = 1.0f; }

    note = s64_lead(s);
    if (note >= 0) {
        ld_f = s64_midi(note);
        ld_env = 1.0f;
        ld_idx = 2.4f;
        ld_dec = s64_decay(0.34f);
        ld_pan = 0.18f * (((s >> 2) & 1) ? 1.0f : -1.0f);
    }
    note = s64_bell(s);
    if (note >= 0) {
        ld_f = s64_midi(note);
        ld_env = 1.0f;
        ld_idx = 3.2f;
        ld_dec = s64_decay(0.85f);
        ld_pan = 0.3f * (((s >> 2) & 1) ? 1.0f : -1.0f);
    }

    if (s64_ping(s, &note)) {
        pg_f = s64_midi(note);
        pg_env = 1.0f;
        pg_pan = s64_hashf(s * 5 + 9) * 1.6f - 0.8f;
    }

    if ((s & 15) == 0) {                        /* chord change on the bar line */
        int bar = s >> 4;
        int base, third, n[3], k;
        if (bar < 8) {                          /* open fifth: no third yet */
            n[0] = 50; n[1] = 57; n[2] = 62;
        } else {
            base = 50 + S64_ROOT[bar];
            third = S64_MINOR[bar] ? 3 : 4;
            if (bar >= 24 && bar < 28) base += 12;   /* lift at the climax */
            n[0] = base; n[1] = base + third; n[2] = base + 7;
        }
        for (k = 0; k < 3; k++) {
            pd_f[2 * k]     = s64_midi(n[k]) * 0.9972f;
            pd_f[2 * k + 1] = s64_midi(n[k]) * 1.0028f;
        }
    }
}

/* ------------------------------------------------------------------ voice -- */
void demo_audio(float *out, int nframes, double t)
{
    const float k_dec = s64_decay(S64_K_TAU);
    const float s_dec = s64_decay(S64_S_TAU);
    const float b_dec = s64_decay(0.20f);
    const float ar_dec = s64_decay(0.13f);
    const float pg_dec = s64_decay(S64_PING_TAU);
    const float imp_dec = s64_decay(S64_IMP_TAU);
    int i, c, ch;

    for (i = 0; i < nframes; i++) {
        double ts = t + (double)i / S64_SR;
        long samp = (long)(ts * S64_SR + 0.5);
        int step = (int)(samp / S64_SPSTEP);
        float tt = (float)ts;
        float bar = tt / (float)S64_BAR_SEC;
        float ord = s64_order(tt);
        float L = 0.0f, R = 0.0f, rv_in = 0.0f, dl_in = 0.0f;
        float v, l, r, n1, n2, energy;

        if (step != a_step) { a_step = step; trigger(step); }

        /* --- kick ------------------------------------------------------- */
        if (k_env > 1.0e-5f) {
            k_ph += (40.0f + 150.0f * k_env * k_env) / (float)S64_SR;
            v = sinf(6.2831853f * k_ph) * k_env * k_gain * 0.88f;
            v += nz_next() * k_env * k_env * k_env * 0.18f * k_gain;
            L += v; R += v;
            k_env *= k_dec;
        } else k_env = 0.0f;

        /* --- snare ------------------------------------------------------ */
        if (s_env > 1.0e-5f) {
            n1 = nz_next();
            s_ph += 186.0f / (float)S64_SR;
            v = (n1 - s_prev) * 0.55f * s_env + sinf(6.2831853f * s_ph) * s_body * 0.55f;
            s_prev = n1;
            L += v * 0.9f; R += v;
            rv_in += v * 0.30f;
            s_env *= s_dec;
            s_body *= s_dec * 0.9993f;
        } else { s_env = 0.0f; s_body = 0.0f; }

        /* --- hats ------------------------------------------------------- */
        if (h_env > 1.0e-5f) {
            n1 = nz_next();
            v = (n1 - h_prev) * h_env * 0.42f;
            h_prev = n1;
            L += v * 0.8f; R += v * 1.1f;
            h_env *= h_dec;
        } else h_env = 0.0f;

        /* --- crash / impact --------------------------------------------- */
        if (imp_env > 1.0e-5f) {
            n1 = nz_next();
            imp_ph += 52.0f / (float)S64_SR;
            v = (n1 - imp_prev) * imp_env * 0.24f
              + sinf(6.2831853f * imp_ph) * imp_env * imp_env * 0.30f;
            imp_prev = n1;
            L += v; R += v;
            rv_in += v * 0.45f;
            imp_env *= imp_dec;
        } else imp_env = 0.0f;

        /* --- bass ------------------------------------------------------- */
        if (b_env > 1.0e-5f) {
            float cut;
            b_ph += b_f / (float)S64_SR;
            b_ph -= (float)(int)b_ph;
            v = 2.0f * b_ph - 1.0f;
            cut = 0.035f + 0.20f * b_env * b_env;
            b_l1 += (v - b_l1) * cut;
            b_l2 += (b_l1 - b_l2) * cut;
            v = (b_l2 * 0.85f + sinf(6.2831853f * b_ph) * 0.38f) * b_env;
            b_env *= b_dec;
            v *= 1.0f - 0.4f * k_env;            /* sidechain duck */
            L += v * 0.80f; R += v * 0.80f;
        } else b_env = 0.0f;

        /* --- arpeggio --------------------------------------------------- */
        if (ar_env > 1.0e-5f) {
            ar_ph += ar_f / (float)S64_SR;
            ar_ph -= (float)(int)ar_ph;
            v = ar_ph < 0.5f ? 1.0f : -1.0f;
            ar_l += (v - ar_l) * (0.10f + 0.45f * ar_env);
            v = ar_l * ar_env * 0.42f;
            ar_env *= ar_dec;
            pan_gains(((step & 3) == 1) ? 0.5f : -0.5f, &l, &r);
            L += v * l; R += v * r;
            dl_in += v * 0.55f;
            rv_in += v * 0.22f;
        } else ar_env = 0.0f;

        /* --- lead / bell ------------------------------------------------ */
        if (ld_env > 1.0e-5f) {
            ld_ph += ld_f / (float)S64_SR;
            ld_mph += ld_f * 2.0f / (float)S64_SR;
            v = sinf(6.2831853f * ld_mph) * ld_idx * ld_env;
            v = sinf(6.2831853f * ld_ph + v) * ld_env * (bar >= 24.0f && bar < 28.0f ? 0.56f : 0.42f);
            ld_env *= ld_dec;
            pan_gains(ld_pan, &l, &r);
            L += v * l; R += v * r;
            dl_in += v * 0.40f;
            rv_in += v * 0.38f;
        } else ld_env = 0.0f;

        /* --- stochastic ping -------------------------------------------- */
        if (pg_env > 1.0e-5f) {
            pg_ph += pg_f / (float)S64_SR;
            pg_mph += pg_f * 3.01f / (float)S64_SR;
            v = sinf(6.2831853f * pg_mph) * 1.6f * pg_env;
            v = sinf(6.2831853f * pg_ph + v) * pg_env * 0.26f;
            pg_env *= pg_dec;
            pan_gains(pg_pan, &l, &r);
            L += v * l; R += v * r;
            dl_in += v * 0.50f;
            rv_in += v * 0.55f;
        } else pg_env = 0.0f;

        /* --- pad -------------------------------------------------------- */
        {
            float target = 0.0f, cut;
            if (bar < 4.0f) target = 0.0f;
            else if (bar < 8.0f) target = 0.20f * s64_smooth(4.0f, 8.0f, bar);
            else if (bar < 24.0f) target = 0.20f + 0.16f * s64_smooth(8.0f, 20.0f, bar);
            else if (bar < 28.0f) target = 0.58f;
            else target = 0.42f * (1.0f - 0.6f * s64_smooth(28.0f, 32.0f, bar));
            pd_env += (target - pd_env) * 0.0006f;
            if (pd_env > 1.0e-4f) {
                float pl = 0.0f, pr = 0.0f;
                for (c = 0; c < 6; c++) {
                    pd_ph[c] += pd_f[c] / (float)S64_SR;
                    pd_ph[c] -= (float)(int)pd_ph[c];
                    v = 2.0f * pd_ph[c] - 1.0f;
                    if (c & 1) pr += v; else pl += v;
                }
                cut = 0.018f + 0.085f * ord;
                pd_l1[0] += (pl - pd_l1[0]) * cut; pd_l2[0] += (pd_l1[0] - pd_l2[0]) * cut;
                pd_l1[1] += (pr - pd_l1[1]) * cut; pd_l2[1] += (pd_l1[1] - pd_l2[1]) * cut;
                v = 1.0f - 0.5f * k_env;           /* sidechain pump */
                pl = pd_l2[0] * pd_env * v * 0.30f;
                pr = pd_l2[1] * pd_env * v * 0.30f;
                L += pl; R += pr;
                rv_in += (pl + pr) * 0.25f;
            }
        }

        /* --- sub drone (act I) ------------------------------------------ */
        {
            float target = 0.19f * s64_smooth(1.5f, 7.0f, bar) * (1.0f - s64_smooth(8.0f, 10.0f, bar));
            dr_env += (target - dr_env) * 0.0004f;
            if (dr_env > 1.0e-4f) {
                dr_ph += 73.42f / (float)S64_SR;
                v = sinf(6.2831853f * dr_ph) * dr_env * (0.75f + 0.25f * sinf(6.2831853f * tt * 0.31f));
                L += v; R += v;
            }
        }

        /* --- noise bed -------------------------------------------------- */
        {
            float lvl = s64_noisebed(tt) * 0.050f;
            if (lvl > 1.0e-5f) {
                n1 = nz_next(); n2 = nz_next();
                bed_l1[0] += (n1 - bed_l1[0]) * 0.45f;
                bed_l1[1] += (n2 - bed_l1[1]) * 0.45f;
                bed_l2[0] += (bed_l1[0] - bed_l2[0]) * 0.60f;
                bed_l2[1] += (bed_l1[1] - bed_l2[1]) * 0.60f;
                L += (bed_l1[0] - bed_l2[0]) * lvl;
                R += (bed_l1[1] - bed_l2[1]) * lvl;
            }
        }

        /* --- riser ------------------------------------------------------ */
        {
            float rise = s64_riser(tt);
            if (rise > 0.0f) {
                float f = 0.015f + 0.30f * rise * rise;
                n1 = nz_next();
                v = n1 - ris_lp - 0.35f * ris_bp;      /* state variable band pass */
                ris_bp += v * f;
                ris_lp += ris_bp * f;
                v = ris_bp * rise * rise * 0.30f;
                L += v * 0.9f; R += v * 1.1f;
                rv_in += v * 0.3f;
            }
        }

        /* --- ping-pong delay -------------------------------------------- */
        {
            int j = (dly_i - S64_DELAY_TAP) & S64_DLM;
            float yl = dly[0][j], yr = dly[1][j];
            dly[0][dly_i] = dl_in + yr * 0.44f;
            dly[1][dly_i] = yl * 0.44f;
            dly_i = (dly_i + 1) & S64_DLM;
            L += yl * 0.42f; R += yr * 0.42f;
            rv_in += (yl + yr) * 0.12f;
        }

        /* --- Schroeder reverb ------------------------------------------- */
        for (ch = 0; ch < 2; ch++) {
            float acc = 0.0f, x = rv_in;
            for (c = 0; c < 4; c++) {
                int len = RVB_LEN[c] + ch * 23;
                int idx = rvb_i[ch][c];
                float o = rvb[ch][c][idx];
                rvl[ch][c] = o * 0.72f + rvl[ch][c] * 0.28f;
                rvb[ch][c][idx] = x + rvl[ch][c] * 0.83f;
                rvb_i[ch][c] = (idx + 1 >= len) ? 0 : idx + 1;
                acc += o;
            }
            for (c = 0; c < 2; c++) {
                int len = RVA_LEN[c] + ch * 23;
                int idx = rva_i[ch][c];
                float o = rva[ch][c][idx];
                rva[ch][c][idx] = acc + o * 0.5f;
                acc = o - acc;
                rva_i[ch][c] = (idx + 1 >= len) ? 0 : idx + 1;
            }
            if (ch == 0) L += acc * 0.22f; else R += acc * 0.22f;
        }

        /* --- master ----------------------------------------------------- */
        v = s64_master(tt);
        energy = 1.0f + 0.10f * s64_smooth(23.5f, 24.5f, bar)
                     - 0.08f * s64_smooth(19.5f, 20.5f, bar) * (1.0f - s64_smooth(23.5f, 24.5f, bar));
#ifdef S64_RAW
        L = L * energy * v; R = R * energy * v;
#else
        L = tanhf(L * S64_MASTER_GAIN * energy) * v;
        R = tanhf(R * S64_MASTER_GAIN * energy) * v;
#endif
        out[2 * i] = L;
        out[2 * i + 1] = R;
    }
}
