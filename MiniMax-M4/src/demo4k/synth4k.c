/* synth4k.c -- the synthesizer of the 4k production "MORPH / SYMMETRY".
 *
 * Voices: kick, snare/impact, hat, an 8th note bass+arpeggio line, a static
 * bed and a ping-pong delay.  No libm and no libc: the kick sine is a
 * parabola and the note frequencies are built by repeated multiplication
 * with 2^(1/12).
 *
 * The score is expressed in 16th note steps (5625 samples at 48 kHz, 128 BPM)
 * and mirrors the rules in shader4k.frag exactly.
 *
 * Almost every float in here comes out of one shared constant pool, so the
 * gains are written to reuse the same few values (0.3 is the low-pass
 * coefficient, the delay feedback and the stereo spread all at once, and so
 * on).  That is deliberate: at this size a constant costs as much as a
 * multiplication.
 */
#include "morph_gl.h"
#include "demo4k.h"

/* voices per two bars: 1 kick, 2 snare, 4 hat, 8 bass/arp line */
static const u8 V[16] = { 0, 0, 1, 1, 9, 9, 31, 31, 31, 31, 31, 31, 31, 31, 1, 1 };
/* root of the chord in semitones above A, one nibble per bar; R[(bar/2-4)&7]
   so the last four bars repeat the first two chords of the phrase */
static const u8 R[8] = { 0x00, 0x00, 0x33, 0xAA, 0x00, 0x00, 0x33, 0xAA };
/* interval of the 8th note line: bass, arp, bass+8ve, arp+8ve+third */
static const u8 A[8] = { 0, 7, 12, 12, 0, 7, 12, 12 };

static float dly[16384];
static int   last, di;
static float k, kp, sr, hh, hp, ph, fr, en, lp, fd, ft, bed;
static u32   nz;

/* 2^(m/12) by repeated multiplication */
static float nf(int m)
{
    float f = 1.f;
    while (m-- > 0) f *= 1.0594631f;
    return f;
}

void demo4k_audio(float *o, int n, int off)
{
    int i;
    for (i = 0; i < n; i++) {
        int si = off + i, st = si / S4_STEP, bar = st >> 4, q = st & 15;
        float s, y, w, x;

        if (st != last) {
            int m = V[bar >> 1];
            int root = (R[((bar >> 1) - 4) & 7] >> ((bar & 1) * 4)) & 15;
            int j = q >> 1;
            last = st;
            if ((m & 1) && (q & 3) == 0) { k = bar < 8 ? .5f : 1.f; kp = 0.f; }
            if ((m & 2) && (q & 7) == 4) sr = 1.f;
            if ((m & 4) && (q & 1) == 0) hh = .5f;
            if (q == 0 && (bar & 3) == 0 && bar > 7 && bar < 29) sr = 1.5f;
            if ((m & 8) && !(q & 1)) {
                /* 55 Hz bass, two octaves up for the arpeggio, and a major
                   third on the last 8th note once the piece has resolved */
                fr = 55.f * nf(root + A[j] + (j & 1) * 24
                         + ((j & 3) == 3 ? 4 - ((root == 0) & (bar < 24)) : 0));
                en = 1.f;
            }
            bed = bar < 9 ? 1.f - .1f * (float)bar : .1f;
            if (bar < 24 && (bar & 7) > 5) bed += (float)((bar & 7) * 16 + q - 96) * .04f;
            ft = bar < 30;
        }

        nz = nz * 1664525u + 1013904223u;
        w = (float)(nz >> 8) * (1.f / 8388608.f) - 1.f;
        hp += (w - hp) * .5f;

        /* 40 Hz .. 190 Hz pitch sweep over the length of the kick */
        kp += 8.3333e-4f + 3.125e-3f * k * k;
        x = kp - (float)(int)kp;
        x = x * 2.f - 1.f;
        s = x * (1.f - x * x) * k * 2.2f;
        k *= .9998f;

        s += (w - hp) * ((hh + sr) * .5f + bed * .3f);
        hh *= .985f;
        sr *= .9995f;

        ph += fr * (1.f / 48000.f);
        ph -= (float)(int)ph;
        lp += ((ph < .5f ? 1.f : -1.f) - lp) * (.04f + .3f * en);
        s += lp * en * .6f;
        en *= .9995f;

        y = dly[(di - 16875) & 16383];
        dly[di & 16383] = lp * en * .5f + y * .3f;
        di++;

        fd += (ft - fd) * .00006f;
        s *= .62f;
        /* soft clip: x*1.5/(1+x*x) peaks at 0.75, so the +-0.21 delay spread
           that is added below can never push a sample past full scale */
        s = s * 1.5f / (1.f + s * s);
        s *= fd;
        o[2 * i] = s + y * .3f;
        o[2 * i + 1] = s - y * .3f;
    }
}
