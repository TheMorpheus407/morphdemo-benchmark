/* synth16k.c -- real-time synthesizer of the 16k production "MORPH / SYNCHRONY".
 *
 * The signature voice is the cluster: six sawtooth oscillators whose detune
 * starts as a wide random spread (a noisy, beating cluster) and converges onto
 * the chord tones of the score -- dissonance turning into harmony, the same
 * journey the picture makes.
 *
 * No libm and no libc: the sine is a parabola, the note frequencies come from
 * the equal temperament table in score16k.h, the envelopes are one pole decays
 * and the master saturator is x/(1+|x|).
 */
#include "morph_gl.h"
#include "demo16k.h"
#include "score16k.h"

#define S16_DL   32768
#define S16_DLM  (S16_DL - 1)
#define S16_RV   2048
#define S16_DELAY_TAP 16875
#define S16_GAIN 0.46f

static int last = -1;

static float k_env, k_ph, k_gain;
static float s_env, s_ph, s_body, s_prev;
static float h_env, h_dec, h_prev;
static float imp_env, imp_ph, imp_prev;
static float b_ph, b_env, b_f, b_l1, b_l2;
static float ar_ph, ar_env, ar_f, ar_l;
static float ld_ph, ld_mph, ld_env, ld_f, ld_idx, ld_dec, ld_pan;
static float tk_ph, tk_mph, tk_env, tk_f, tk_pan;
static float cl_ph[6], cl_f[6], cl_det[6], cl_env, cl_l1[2], cl_l2[2];
static float bed_l1[2], bed_l2[2], ris_lp, ris_bp;
static float dly[2][S16_DL];
static int   dly_i;
static float rvb[2][3][S16_RV], rva[2][S16_RV], rvl[2][3];
static int   rvb_i[2][3], rva_i[2];
static const int RVB_LEN[3] = { 1557, 1491, 1422 };
static const int RVA_LEN = 225;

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

/* master saturator: x/(1+|x|) into |y|*(2-|y|), which reaches 0.9 at x=2.2
   without clipping and keeps the climax from being squashed */
static inline float sat(float x)
{
    float a = x < 0.0f ? -x : x;
    a = a / (1.0f + a);
    a = a * (2.0f - a);
    return x < 0.0f ? -a : a;
}

/* sin(2*pi*p) as a parabola; p may be any real number above -1 */
static inline float sn(float p)
{
    float x;
    p += 1.0f;
    p -= (float)(int)p;
    x = 2.0f * p - 1.0f;
    return -4.0f * x * (1.0f - (x < 0.0f ? -x : x));
}

/* --------------------------------------------------------------- trigger -- */
static void trigger(int s)
{
    int open, note, i;
    float v;

    v = s16_kick(s);
    if (v > 0.0f) { k_env = 1.0f; k_ph = 0.0f; k_gain = v; }
    v = s16_snare(s);
    if (v > 0.0f) { s_env = v; s_body = v; s_ph = 0.0f; }
    v = s16_hat(s, &open);
    if (v > 0.0f) { h_env = v; h_dec = s16_decay(open ? S16_OH_TAU : S16_H_TAU); }
    if (s16_impact(s)) { imp_env = 1.0f; imp_ph = 0.0f; }

    note = s16_bass(s);
    if (note >= 0) { b_f = s16_midi(note); b_env = 1.0f; }
    note = s16_arp(s);
    if (note >= 0) { ar_f = s16_midi(note); ar_env = 1.0f; }

    note = s16_lead(s);
    if (note >= 0) {
        ld_f = s16_midi(note); ld_env = 1.0f; ld_idx = 2.4f;
        ld_dec = s16_decay(0.34f);
        ld_pan = 0.18f * (((s >> 2) & 1) ? 1.0f : -1.0f);
    }
    note = s16_bell(s);
    if (note >= 0) {
        ld_f = s16_midi(note); ld_env = 1.0f; ld_idx = 3.2f;
        ld_dec = s16_decay(0.85f);
        ld_pan = 0.3f * (((s >> 2) & 1) ? 1.0f : -1.0f);
    }

    if (s16_tick(s)) {                          /* act I: isolated impulses */
        int n = 57 + (int)(s16_hashf(s * 7 + 3) * 15.0f) - 7;
        tk_f = s16_midi(n);
        tk_env = 1.0f;
        tk_pan = s16_hashf(s * 5 + 9) * 1.6f - 0.8f;
    }

    if ((s & 15) == 0) {                        /* cluster targets per bar */
        int bar = s >> 4;
        int base, third, n[6];
        if (bar < 8) {
            n[0] = 45; n[1] = 52; n[2] = 57; n[3] = 64; n[4] = 69; n[5] = 76;
        } else {
            base = 45 + S16_ROOT[bar];
            third = S16_MINOR[bar] ? 3 : 4;
            if (bar >= 24 && bar < 28) base += 12;
            n[0] = base; n[1] = base + 7; n[2] = base + 12;
            n[3] = base + 12 + third; n[4] = base + 19; n[5] = base + 24;
        }
        for (i = 0; i < 6; i++) cl_f[i] = s16_midi(n[i]);
    }
}

/* ------------------------------------------------------------------ voice -- */
void demo16k_audio(float *o, int n, int off)
{
    const float k_dec = s16_decay(S16_K_TAU);
    const float s_dec = s16_decay(S16_S_TAU);
    const float b_dec = s16_decay(0.20f);
    const float ar_dec = s16_decay(0.13f);
    const float tk_dec = s16_decay(0.16f);
    const float imp_dec = s16_decay(S16_IMP_TAU);
    const float isr = 1.0f / S16_SR;
    int i, c, ch;

    if (cl_det[0] == 0.0f) {                    /* one time: the random spread */
        for (i = 0; i < 6; i++) cl_det[i] = (s16_hashf(i * 31 + 7) - 0.5f) * 0.95f;
    }

    for (i = 0; i < n; i++) {
        int si = off + i;
        int step = si / S16_SPSTEP;
        float tt = (float)si * isr;
        float bar = tt * 0.5333333f;
        float ord = s16_order(tt);
        float L = 0.0f, R = 0.0f, rv_in = 0.0f, dl_in = 0.0f;
        float v, l, r, n1, n2;

        if (step != last) { last = step; trigger(step); }

        /* --- kick ------------------------------------------------------- */
        if (k_env > 1.0e-5f) {
            k_ph += (40.0f + 150.0f * k_env * k_env) * isr;
            k_ph -= (float)(int)k_ph;
            v = sn(k_ph) * k_env * k_gain * 0.88f;
            v += nz_next() * k_env * k_env * k_env * 0.18f * k_gain;
            L += v; R += v;
            k_env *= k_dec;
        } else k_env = 0.0f;

        /* --- snare ------------------------------------------------------ */
        if (s_env > 1.0e-5f) {
            n1 = nz_next();
            s_ph += 186.0f * isr;
            s_ph -= (float)(int)s_ph;
            v = (n1 - s_prev) * 0.55f * s_env + sn(s_ph) * s_body * 0.55f;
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
            imp_ph += 52.0f * isr;
            imp_ph -= (float)(int)imp_ph;
            v = (n1 - imp_prev) * imp_env * 0.24f + sn(imp_ph) * imp_env * imp_env * 0.30f;
            imp_prev = n1;
            L += v; R += v;
            rv_in += v * 0.45f;
            imp_env *= imp_dec;
        } else imp_env = 0.0f;

        /* --- bass ------------------------------------------------------- */
        if (b_env > 1.0e-5f) {
            float cut;
            b_ph += b_f * isr;
            b_ph -= (float)(int)b_ph;
            v = 2.0f * b_ph - 1.0f;
            cut = 0.035f + 0.20f * b_env * b_env;
            b_l1 += (v - b_l1) * cut;
            b_l2 += (b_l1 - b_l2) * cut;
            v = (b_l2 * 0.85f + sn(b_ph) * 0.38f) * b_env;
            b_env *= b_dec;
            v *= 1.0f - 0.4f * k_env;
            L += v * 0.80f; R += v * 0.80f;
        } else b_env = 0.0f;

        /* --- arpeggio --------------------------------------------------- */
        if (ar_env > 1.0e-5f) {
            ar_ph += ar_f * isr;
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
            ld_ph += ld_f * isr;
            ld_ph -= (float)(int)ld_ph;
            ld_mph += ld_f * 2.0f * isr;
            ld_mph -= (float)(int)ld_mph;
            v = sn(ld_mph) * ld_idx * ld_env;
            v = sn(ld_ph + v * 0.159155f) * ld_env * (bar >= 24.0f && bar < 28.0f ? 0.56f : 0.42f);
            ld_env *= ld_dec;
            pan_gains(ld_pan, &l, &r);
            L += v * l; R += v * r;
            dl_in += v * 0.40f;
            rv_in += v * 0.38f;
        } else ld_env = 0.0f;

        /* --- stochastic tick -------------------------------------------- */
        if (tk_env > 1.0e-5f) {
            tk_ph += tk_f * isr;
            tk_ph -= (float)(int)tk_ph;
            tk_mph += tk_f * 3.01f * isr;
            tk_mph -= (float)(int)tk_mph;
            v = sn(tk_mph) * 1.6f * tk_env;
            v = sn(tk_ph + v * 0.159155f) * tk_env * 0.24f;
            tk_env *= tk_dec;
            pan_gains(tk_pan, &l, &r);
            L += v * l; R += v * r;
            dl_in += v * 0.45f;
            rv_in += v * 0.50f;
        } else tk_env = 0.0f;

        /* --- the cluster: detune collapses onto the chord --------------- */
        {
            float conv = s16_smooth(0.0f, 22.0f, bar);
            float target = 0.0f, cut, pl = 0.0f, pr = 0.0f;
            if (bar < 4.0f) target = 0.10f * s16_smooth(0.5f, 4.0f, bar);
            else if (bar < 8.0f) target = 0.10f + 0.12f * s16_smooth(4.0f, 8.0f, bar);
            else if (bar < 24.0f) target = 0.24f + 0.14f * s16_smooth(8.0f, 20.0f, bar);
            else if (bar < 28.0f) target = 0.50f;
            else target = 0.44f * (1.0f - 0.6f * s16_smooth(28.0f, 32.0f, bar));
            cl_env += (target - cl_env) * 0.0006f;
            if (cl_env > 1.0e-4f) {
                for (c = 0; c < 6; c++) {
                    float f = cl_f[c] * (1.0f + cl_det[c] * (1.0f - conv));
                    cl_ph[c] += f * isr;
                    cl_ph[c] -= (float)(int)cl_ph[c];
                    v = 2.0f * cl_ph[c] - 1.0f;
                    if (c & 1) pr += v; else pl += v;
                }
                cut = 0.020f + 0.10f * ord + 0.05f * conv;
                cl_l1[0] += (pl - cl_l1[0]) * cut; cl_l2[0] += (cl_l1[0] - cl_l2[0]) * cut;
                cl_l1[1] += (pr - cl_l1[1]) * cut; cl_l2[1] += (cl_l1[1] - cl_l2[1]) * cut;
                v = 1.0f - 0.5f * k_env;
                pl = cl_l2[0] * cl_env * v * 0.32f;
                pr = cl_l2[1] * cl_env * v * 0.32f;
                L += pl; R += pr;
                rv_in += (pl + pr) * 0.25f;
            }
        }

        /* --- noise bed -------------------------------------------------- */
        {
            float lvl = s16_noisebed(tt) * 0.050f;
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
            float rise = s16_riser(tt);
            if (rise > 0.0f) {
                float f = 0.015f + 0.30f * rise * rise;
                n1 = nz_next();
                v = n1 - ris_lp - 0.35f * ris_bp;
                ris_bp += v * f;
                ris_lp += ris_bp * f;
                v = ris_bp * rise * rise * 0.30f;
                L += v * 0.9f; R += v * 1.1f;
                rv_in += v * 0.3f;
            }
        }

        /* --- ping-pong delay -------------------------------------------- */
        {
            int j = (dly_i - S16_DELAY_TAP) & S16_DLM;
            float yl = dly[0][j], yr = dly[1][j];
            dly[0][dly_i] = dl_in + yr * 0.44f;
            dly[1][dly_i] = yl * 0.44f;
            dly_i = (dly_i + 1) & S16_DLM;
            L += yl * 0.42f; R += yr * 0.42f;
            rv_in += (yl + yr) * 0.12f;
        }

        /* --- reverb ----------------------------------------------------- */
        for (ch = 0; ch < 2; ch++) {
            float acc = 0.0f, x = rv_in;
            for (c = 0; c < 3; c++) {
                int len = RVB_LEN[c] + ch * 23;
                int idx = rvb_i[ch][c];
                float o2 = rvb[ch][c][idx];
                rvl[ch][c] = o2 * 0.72f + rvl[ch][c] * 0.28f;
                rvb[ch][c][idx] = x + rvl[ch][c] * 0.83f;
                rvb_i[ch][c] = (idx + 1 >= len) ? 0 : idx + 1;
                acc += o2;
            }
            {
                int len = RVA_LEN + ch * 23;
                int idx = rva_i[ch];
                float o2 = rva[ch][idx];
                rva[ch][idx] = acc + o2 * 0.5f;
                acc = o2 - acc;
                rva_i[ch] = (idx + 1 >= len) ? 0 : idx + 1;
            }
            if (ch == 0) L += acc * 0.24f; else R += acc * 0.24f;
        }

        /* --- master ----------------------------------------------------- */
        v = S16_GAIN * s16_master(tt) * (1.0f + 0.10f * s16_smooth(23.5f, 24.5f, bar));
        o[2 * i] = sat(L * v);
        o[2 * i + 1] = sat(R * v);
    }
}
