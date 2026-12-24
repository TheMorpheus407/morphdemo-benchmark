/*
 * pack - context-mixing compressor matching the decompressor in stub.s.
 *
 *   pack [-v] IN OUT.bin OUT.inc OUT.masks
 *
 * Bitwise logistic mixing of sparse byte contexts.  The context "history"
 * is an 8-byte register:
 *     bytes 0-5  the previous six bytes, most recent first
 *     byte 6     hash of the current word
 *     byte 7     indirect context (what followed the last byte pair before)
 * A model is a byte mask over the history; the partial current byte and the
 * model number form the hash seed.  The compressor searches the set of masks
 * and the adaptation parameters.  All arithmetic is single precision in the
 * same order as the assembly, and the mixer weights and the indirect table
 * live inside the counter table exactly as they do there, so both sides
 * agree bit for bit.
 */
#include <immintrin.h>
#include <math.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define TBITS 22
#define TS (1u << TBITS)
#define NMAX 14          /* the masks live in 14 free ELF header bytes */
#define IND_BASE 64      /* the indirect table starts after the weights */

typedef struct {
    int nm;
    uint8_t mask[NMAX];
    float eta;
    int k, lim;
} Cfg;

typedef struct {
    uint8_t T[TS * 2 + 65536 + IND_BASE];
} Work;

static const uint8_t *D;
static float *profile;
static size_t DN;

static inline float fbits(int32_t i) {
    union { int32_t i; float f; } u = {i};
    return u.f;
}
static inline float weight(const Work *wk, int m) {
    float f;
    memcpy(&f, wk->T + 4 * m, 4);
    return f;
}
static inline void set_weight(Work *wk, int m, float f) { memcpy(wk->T + 4 * m, &f, 4); }

typedef struct { uint8_t *bit; size_t n, cap; } Bits;

static void enc_add(Bits *b, size_t shifts, uint32_t add) {
    /* After `shifts` input bits the decoder's value window ends at stream
     * position shifts-1: add `add` there, propagating the carry upwards. */
    unsigned carry = 0;
    for (size_t i = 0; i < shifts && (i < 32 || carry); i++) {
        size_t p = shifts - 1 - i;
        unsigned s = b->bit[p] + (i < 32 ? (add >> i) & 1 : 0) + carry;
        b->bit[p] = s & 1;
        carry = s >> 1;
    }
}

/* Run the model over the data; if out != NULL also arithmetic-code it.
 * Returns the estimated compressed size in bytes (1e18 if unusable). */
static double run(const Cfg *c, Work *wk, Bits *out) {
    memset(wk->T, 0, sizeof wk->T);
    uint64_t hist = 0;
    double cost = 0;
    uint32_t r = 1;
    size_t shifts = 0;
    float neta = -(c->eta / (float)(1u << 23));
    uint32_t idx[NMAX];
    float st[NMAX];
    for (size_t i = 0; i < DN; i++) {
        uint32_t c0 = 1;
        for (int bp = 7; bp >= 0; bp--) {
            int bit = (D[i] >> bp) & 1;
            __m128 x = _mm_setzero_ps();
            for (int m = c->nm - 1; m >= 0; m--) {
                uint64_t mm = _pdep_u64(c->mask[m], 0x0101010101010101ull) * 255;
                uint32_t h = (uint32_t)_mm_crc32_u64(m + c0 * 256, hist & mm);
                idx[m] = h >> (32 - TBITS);
                int n0 = wk->T[idx[m] * 2], n1 = wk->T[idx[m] * 2 + 1];
                __m128 a = _mm_cvtsi32_ss(_mm_setzero_ps(), c->k * n1 + 1);
                __m128 bb = _mm_cvtsi32_ss(_mm_setzero_ps(), c->k * n0 + 1);
                __m128i d = _mm_sub_epi32(_mm_castps_si128(a), _mm_castps_si128(bb));
                __m128 s = _mm_cvtepi32_ps(d);
                st[m] = _mm_cvtss_f32(s);
                x = _mm_fmadd_ss(s, _mm_set_ss(weight(wk, m)), x);
            }
            int32_t xi = _mm_cvtss_si32(x);
            __m128 one = _mm_set_ss(1.0f);
            float p = _mm_cvtss_f32(_mm_div_ss(one, _mm_add_ss(_mm_set_ss(fbits(0x3f800000 - xi)), one)));
            if (!(p >= 0.0f && p <= 1.0f)) return 1e18;
            /* the decoder's range arithmetic, also while searching: an
             * over-confident model that would break it must not be chosen */
            while (!(r & 0x80000000u)) { r <<= 1; shifts++; }
            __m128 pr = _mm_mul_ss(_mm_cvtsi64_ss(_mm_setzero_ps(), (long long)(uint64_t)r), _mm_set_ss(p));
            uint32_t r1 = (uint32_t)(uint64_t)_mm_cvttss_si64(pr) - 1u;
            if (r1 >= r || (bit && r1 == 0)) return 1e18;
            if (bit) r = r1;
            else {
                if (out) enc_add(out, shifts, r1);
                r -= r1;
            }
            double pc = p;
            if (pc < 1.0 / 65536) pc = 1.0 / 65536;
            if (pc > 1 - 1.0 / 65536) pc = 1 - 1.0 / 65536;
            cost += -log2(bit ? pc : 1 - pc);
            if (profile && out) profile[i] += -log2(bit ? pc : 1 - pc) / 8;
            float err = _mm_cvtss_f32(_mm_add_ss(_mm_cvtsi32_ss(_mm_setzero_ps(), -bit), _mm_set_ss(p)));
            float g = _mm_cvtss_f32(_mm_mul_ss(_mm_set_ss(err), _mm_set_ss(neta)));
            for (int m = 0; m < c->nm; m++) {
                set_weight(wk, m, _mm_cvtss_f32(_mm_fmadd_ss(_mm_set_ss(g), _mm_set_ss(st[m]), _mm_set_ss(weight(wk, m)))));
                uint8_t *cn = wk->T + idx[m] * 2;
                cn[bit]++; /* wraps like the assembly */
                if (cn[bit ^ 1] > c->lim) cn[bit ^ 1] = (cn[bit ^ 1] >> 1) + 1;
            }
            c0 = c0 * 2 + bit;
        }
        uint32_t ch = D[i];
        uint32_t word = (hist >> 48) & 255, ind = hist >> 56;
        (void)ind;
        uint32_t key = hist & 0xffff;
        wk->T[IND_BASE + key] = ch;
        uint32_t nkey = (ch | key << 8) & 0xffff;
        word = ch - 'a' < 26 ? (uint8_t)((word + ch) * 37) : 0;
        uint32_t ib = wk->T[IND_BASE + nkey];
        hist = (hist << 8 | ch) & 0x0000ffffffffffffull;
        hist |= (uint64_t)word << 48 | (uint64_t)ib << 56;
    }
    return cost / 8;
}

/* ---------------- parallel evaluation ---------------- */
typedef struct { Cfg c; double r; } Job;
static Job *jobs;
static int njobs, nextjob;
static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;

static void *worker(void *arg) {
    (void)arg;
    Work *wk = malloc(sizeof *wk);
    for (;;) {
        pthread_mutex_lock(&mu);
        int j = nextjob++;
        pthread_mutex_unlock(&mu);
        if (j >= njobs) break;
        jobs[j].r = run(&jobs[j].c, wk, 0);
    }
    free(wk);
    return 0;
}

static void runjobs(Job *j, int n) {
    jobs = j;
    njobs = n;
    nextjob = 0;
    int nt = sysconf(_SC_NPROCESSORS_ONLN);
    if (nt > 32) nt = 32;
    if (nt > n) nt = n;
    pthread_t t[32];
    for (int i = 0; i < nt; i++) pthread_create(&t[i], 0, worker, 0);
    for (int i = 0; i < nt; i++) pthread_join(t[i], 0);
}

static int has(const Cfg *c, int m) {
    for (int j = 0; j < c->nm; j++)
        if (c->mask[j] == m) return 1;
    return 0;
}

static double search(Cfg *c, int maxm) {
    static Job J[1024];
    J[0].c = *c;
    runjobs(J, 1);
    double best = J[0].r;
    for (int round = 0; round < 200; round++) {
        int n = 0;
        if (c->nm < maxm)
            for (int m = 0; m < 256; m++) {
                if (has(c, m)) continue;
                J[n].c = *c;
                J[n].c.mask[J[n].c.nm++] = m;
                n++;
            }
        for (int k = 0; k < c->nm && c->nm > 1; k++) {
            J[n].c = *c;
            memmove(J[n].c.mask + k, J[n].c.mask + k + 1, c->nm - k - 1);
            J[n].c.nm--;
            n++;
        }
        for (int k = 0; k < c->nm; k++)
            for (int b = 0; b < 8; b++) { /* flip one history byte */
                int m = c->mask[k] ^ (1 << b);
                if (has(c, m)) continue;
                J[n].c = *c;
                J[n].c.mask[k] = m;
                n++;
            }
        runjobs(J, n);
        int bi = -1;
        for (int i = 0; i < n; i++)
            if (J[i].r < best - 0.4) best = J[i].r, bi = i;
        if (bi < 0) break;
        *c = J[bi].c;
    }
    return best;
}

static int fix_k_g, fix_lim_g;
static double tune(Cfg *c) {
    static Job J[64];
    J[0].c = *c;
    runjobs(J, 1);
    double best = J[0].r;
    for (int round = 0; round < 8; round++) {
        int n = 0;
        const float em[] = {0.7f, 0.85f, 1.18f, 1.4f};
        for (int i = 0; i < 4; i++) J[n].c = *c, J[n++].c.eta *= em[i];
        for (int d = -1; d <= 1; d += 2)
            if (!fix_lim_g && c->lim + d >= 0) J[n].c = *c, J[n++].c.lim += d;
        static const int ks[] = {2, 3, 5, 9}; /* one-instruction lea forms */
        for (int i = 0; i < 4; i++)
            if (!fix_k_g && c->k != ks[i]) J[n].c = *c, J[n++].c.k = ks[i];
        runjobs(J, n);
        int bi = -1;
        for (int i = 0; i < n; i++)
            if (J[i].r < best - 0.4) best = J[i].r, bi = i;
        if (bi < 0) break;
        *c = J[bi].c;
    }
    return best;
}

int main(int argc, char **argv) {
    int verbose = 0;
    const char *env;
    int maxm = NMAX;
    if ((env = getenv("PACK_MODELS")) && atoi(env) < NMAX) maxm = atoi(env);
    if (argc > 1 && !strcmp(argv[1], "-v")) verbose = 1, argv++, argc--;
    if (argc != 5) {
        fprintf(stderr, "usage: pack [-v] in out.bin out.inc out.masks\n");
        return 1;
    }
    FILE *f = fopen(argv[1], "rb");
    if (!f) return perror(argv[1]), 1;
    static uint8_t data[1 << 23];
    DN = fread(data, 1, sizeof data, f);
    fclose(f);
    D = data;

    Cfg c = {.nm = 4, .mask = {0x00, 0x01, 0x03, 0x07}, .eta = 0.002f, .k = 5, .lim = 3};
    if ((env = getenv("PACK_K"))) c.k = atoi(env);
    if ((env = getenv("PACK_LIM"))) c.lim = atoi(env);
    fix_k_g = !!getenv("PACK_K"), fix_lim_g = !!getenv("PACK_LIM");
    search(&c, maxm);
    tune(&c);
    search(&c, maxm);
    double est = tune(&c);

    Work *wk = malloc(sizeof *wk);
    Bits b = {0};
    b.cap = DN * 16 + 1024;
    b.bit = calloc(b.cap, 1);
    const char *prof = getenv("PACK_PROFILE");
    if (prof) profile = calloc(DN, sizeof *profile);
    double real = run(&c, wk, &b);
    if (real >= 1e18) return fprintf(stderr, "pack: parameters unusable\n"), 1;
    if (prof) {
        FILE *pf = fopen(prof, "wb");
        fwrite(profile, sizeof *profile, DN, pf);
        fclose(pf);
    }
    /* the stream ends where the final interval starts */
    size_t last = 0;
    for (size_t i = 0; i < b.cap; i++)
        if (b.bit[i]) last = i + 1;
    size_t nbytes = (last + 7) / 8;
    uint8_t *packed = calloc(nbytes + 1, 1);
    for (size_t i = 0; i < last; i++) packed[i / 8] |= b.bit[i] << (i % 8);

    FILE *o = fopen(argv[2], "wb");
    fwrite(packed, 1, nbytes, o);
    fclose(o);
    uint8_t masks[NMAX] = {0};
    memcpy(masks, c.mask, c.nm);
    o = fopen(argv[4], "wb");
    fwrite(masks, 1, NMAX, o);
    fclose(o);
    FILE *inc = fopen(argv[3], "w");
    union { float f; uint32_t u; } eta = {-(c.eta / (float)(1u << 23))};
    fprintf(inc, ".equ NMODELS, %d\n.equ KSCALE, %d\n.equ LIMIT, %d\n", c.nm, c.k - 1, c.lim);
    fprintf(inc, ".equ ETA_BITS, 0x%08x\n.equ USIZE, %zu\n", eta.u, DN);
    fclose(inc);
    fprintf(stderr, "pack: %zu -> %zu bytes (model cost %.0f, estimate %.0f) models %d, k %d lim %d eta %g\n",
            DN, nbytes, real, est, c.nm, c.k, c.lim, c.eta);
    if (verbose) {
        fprintf(stderr, "masks:");
        for (int i = 0; i < c.nm; i++) fprintf(stderr, " %02x", c.mask[i]);
        fprintf(stderr, "\n");
    }
    return 0;
}
