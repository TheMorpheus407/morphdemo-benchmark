// pack - context-mixing packer for the MorphDemo executables (build-time tool).
//   pack payload.bin outdir [-t tablebits] [-n maxmodels] [-c config] [-O] [-q] [-L] (-L: adaptive counters, -S: the 4k variant)
// Writes outdir/{packed.bin,params.inc,masks.inc}.  With -c an earlier optimisation result is reused; -O searches
// for better parameters (starting from the config if it exists) and stores them back into the config file.
// The final encoder performs exactly the same x87 operations as src/common/stub.S.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <omp.h>
typedef unsigned char u8; typedef unsigned int u32; typedef unsigned long long u64; typedef long double ld;
typedef struct { int n, m[16]; float w0, lr, lim; u32 mul; } Par; // lim == 0 : stationary counters, no limit
#define TSC 0.998f /* counter target when a limit is used : keeps q away from +-1 */
static int useLim, small; // small : the golfed 4k variant (src/4k/stub4.S)
static float NQ = .25f; static int LRD = 28, W0D = 6, SB = 25; static u32 HK = 0x2F0B4C47u;
static u8 *buf; static int N, BITS, TB = 24, MAXN = 14; static u8 *bv, *c0v, *c1v;
static inline u32 hsh(u32 mul, int mask, const u8 *p, int c0) {
  if (small) { u32 h = 0x08000000u | mask << 8; h = (h ^ c0) * HK; for (u8 m = mask; m; m <<= 1) { p--; if (m & 0x80) h = (h ^ *p) * HK; } return h; }
  u32 h = mask << 8; h = (h ^ c0) * mul; for (u8 m = mask; m; m <<= 1) { p--; if (m & 0x80) h = (h ^ *p) * mul; } return h; }

// ---------- fast approximate model used by the optimiser ----------
static void slots(const Par *P, int mask, float *out, int tb) {
  float (*t)[2] = calloc(1u << tb, 8), T = P->lim ? TSC : 1.f; int k = 0;
  for (int p = 0; p < N; p++) for (int b = 0; b < 8; b++, k++) {
    float *s = t[hsh(P->mul, mask, buf + p, c0v[k]) >> (32 - tb)], q = s[0]; out[k] = log2f((1 + q) / (1 - q));
    float n = s[1] + 1; if (P->lim && n > P->lim) n = P->lim; s[1] = n; s[0] = q + ((bv[k] ? T : -T) - q) / (n + NQ); }
  free(t); }
static double cost(float **S, int n, float W0, float LR, double giveup) {
  static __thread float w[2][256 * 16] __attribute__((aligned(64))); for (int i = 0; i < 256 * 16; i++) w[0][i] = w[1][i] = 0; double r = 0;
  for (int k = 0; k < BITS; k++) { float *a = w[0] + 16 * c0v[k], *b = w[1] + 16 * c1v[k], x = 0, s[16]; 
    for (int i = 0; i < n; i++) { s[i] = S[i][k]; x += s[i] * (a[i] + b[i] + W0); }
    if (x > 24) x = 24; if (x < -24) x = -24; float p = 1 / (1 + exp2f(-x)); int bit = bv[k]; r -= log2f(bit ? p : 1 - p); float e = ((float)bit - p) * LR;
    for (int i = 0; i < n; i++) { float d = e * s[i]; a[i] += d; b[i] += d; } 
    if ((k & 4095) == 0 && r > giveup) return 1e18; }
  return r; }
static float *Sm[256]; static float curLim; static u32 curMul;
static void need(const Par *P) { // (re)compute all slot streams for the current counter parameters
  if (Sm[0] && curLim == P->lim && curMul == P->mul) return; curLim = P->lim; curMul = P->mul;
  int tb = 14; while (tb < TB && tb < 23 && (1 << tb) < BITS * 4) tb++;
#pragma omp parallel for schedule(dynamic)
  for (int i = 0; i < 256; i++) { if (!Sm[i]) Sm[i] = malloc(BITS * sizeof(float)); slots(P, i, Sm[i], tb); } }
static double evalp(const Par *P, double lim) { float *S[16]; for (int i = 0; i < P->n; i++) S[i] = Sm[P->m[i]]; return cost(S, P->n, P->w0, P->lr, lim); }
static double tune(Par *P, double best) {
  if (small) return evalp(P, 1e18); // weights init / learning rate line search
  for (int it = 0; it < 3; it++) { Par c[16]; double r[16]; for (int i = 0; i < 16; i++) { c[i] = *P; if (i < 8) c[i].w0 *= .8f + .06f * i; else c[i].lr *= .7f + .09f * (i - 8); }
#pragma omp parallel for schedule(dynamic)
    for (int i = 0; i < 16; i++) r[i] = evalp(&c[i], 1e18);
    int b = 0; for (int i = 1; i < 16; i++) if (r[i] < r[b]) b = i; if (r[b] >= best - 1) break; best = r[b]; *P = c[b]; }
  return best; }
static double optimise(Par *P, int quiet, double budget) {
  double t0 = omp_get_wtime(); need(P); double best = P->n ? evalp(P, 1e18) : 1e18;
  while (P->n < MAXN) { double r[256]; // greedy growth
#pragma omp parallel for schedule(dynamic)
    for (int c = 0; c < 256; c++) { Par q = *P; q.m[q.n++] = c; if (!small) q.w0 = P->w0 * (P->n ? (P->n + .6f) / (P->n + 1.f) : 1); r[c] = evalp(&q, best); }
    int b = 0; for (int c = 1; c < 256; c++) if (r[c] < r[b]) b = c; if (r[b] > best - 12) break; if (!small) P->w0 *= P->n ? (P->n + .6f) / (P->n + 1.f) : 1; P->m[P->n++] = b; best = tune(P, r[b]); }
  int idle = 0; // replace one context at a time
  for (int i = 0; idle < P->n && omp_get_wtime() - t0 < budget; i = (i + 1) % P->n) { double r[256];
#pragma omp parallel for schedule(dynamic)
    for (int c = 0; c < 256; c++) { Par q = *P; q.m[i] = c; r[c] = evalp(&q, best); }
    int b = 0; for (int c = 1; c < 256; c++) if (r[c] < r[b]) b = c; if (r[b] < best - 2) { best = r[b]; P->m[i] = b; idle = 0; best = tune(P, best); } else idle++; }
  if (!quiet) fprintf(stderr, "pack: %d models, est %.1f bytes (w0 %.4f lr %.5f lim %g) %.1fs\n", P->n, best / 8, P->w0, P->lr, P->lim, omp_get_wtime() - t0);
  return best; }

// ---------- exact encoder : same operations, same precision, same order as the stub ----------
static inline ld lg2(ld x) { ld r; __asm__("fyl2x" : "=t"(r) : "0"(x), "u"(1.0L) : "st(1)"); return r; }
static inline ld pw2(ld x) { ld r; __asm__("fld %%st(0)\n frndint\n fsubr %%st(0),%%st(1)\n fxch\n f2xm1\n fld1\n faddp\n fscale\n fstp %%st(1)" : "=t"(r) : "0"(x) : "st(7)", "st(6)"); return r; }
static u8 *em; static int ne; static u32 low;
static void shiftbit(void) { em[ne++] = low >> 31; low <<= 1; }
static int encode(const Par *P, u8 *out) {
  float (*T)[4] = calloc((size_t)1 << TB, 16), (*W)[16 + 1] = 0; static float wa[256][17], wb[256][17]; memset(wa, 0, sizeof wa); memset(wb, 0, sizeof wb);
  (void)W; em = malloc(BITS * 4 + 4096); ne = 0; low = 0; u32 range = 1; ld minp = 1;
  for (int p = 0; p < N; p++) { int c0 = 1, c1 = buf[p - 1]; for (int b = 7; b >= 0; b--) { int bit = buf[p] >> b & 1; float *sl[17]; ld x = 0;
      for (int i = P->n; i >= 1; i--) { float *s = sl[i] = T[hsh(P->mul, P->m[i - 1], buf + p, c0) >> (32 - TB)]; ld a = 1.0L + s[0], d = 1.0L - s[0]; ld v = lg2(a / d); s[2] = (float)v; x += v * (((ld)wa[c0][i] + wb[c1][i]) + P->w0); }
      ld pb = 1.0L / (1.0L + pw2(x)); if (pb < minp) minp = pb; if (1 - pb < minp) minp = 1 - pb;
      while (!(range >> 31)) { shiftbit(); range <<= 1; }
      range >>= 1; int sp; ld pr = pb * (int)range; __asm__("fistpl %0" : "=m"(sp) : "t"(pr) : "st"); u32 split = (u32)sp * 2; range <<= 1;
      if (bit ? split == 0 : split >= range) { fprintf(stderr, "pack: probability saturated at byte %d - raise precision or lower rate\n", p); free(T); free(em); return -1; }
      if (bit) range = split; else { u32 o = low; low += split; if (low < o) { int j = ne - 1; while (em[j]) em[j--] = 0; em[j] = 1; } range -= split; }
      ld e = (pb + (bit ? -1 : 0)) * P->lr; ld t = bit ? -1 : 1; if (P->lim) t = t * TSC;  // x is the log-odds of "bit 0"
      for (int i = 1; i <= P->n; i++) { float *s = sl[i]; ld d = (ld)s[2] * e; wa[c0][i] = (float)(d + wa[c0][i]); wb[c1][i] = (float)(d + wb[c1][i]); ld n = (ld)s[1] + 1.0L; if (P->lim && n > P->lim) n = P->lim; s[1] = (float)n; ld nq = n + .25f; s[0] = (float)((t - s[0]) / nq + s[0]); }
      c0 = c0 * 2 + bit; } }
  // terminate : choose the value inside [low, low+range) with the most trailing zeros
  u64 L = low, R = (u64)low + range - 1; int j = 0; while (j < 33 && ((R >> (j + 1)) << (j + 1)) >= L) j++; u64 v = (R >> j) << j; if (v >> 32) { int k = ne - 1; while (em[k]) em[k--] = 0; em[k] = 1; } low = (u32)v;
  for (int i = 0; i < 32; i++) shiftbit();
  int nb = ne - 32; while (nb > 0 && !em[32 + nb - 1]) nb--; int bytes = (nb + 7) / 8; memset(out, 0, bytes); for (int i = 0; i < nb; i++) out[i >> 3] |= em[32 + i] << (i & 7);
  free(T); free(em); return bytes; }

static inline ld ldlg2(void) { ld r; __asm__("fldlg2" : "=t"(r)); return r; }
static int encode_small(const Par *P, u8 *out) { // mirrors src/4k/stub4.S
  float (*T)[4] = calloc((size_t)1 << SB, 16); static float wa[256][17], wb[256][17]; memset(wa, 0, sizeof wa); memset(wb, 0, sizeof wb); ld lg = ldlg2();
  em = malloc(BITS * 4 + 4096); ne = 0; low = 0; u32 range = 1; int bad = 0;
  for (int p = 0; p < N && !bad; p++) { int c0 = 1, c1 = buf[p - 1]; for (int b = 7; b >= 0; b--) { int bit = buf[p] >> b & 1; float *sl[17]; ld x = 0;
      for (int i = P->n; i >= 1; i--) { float *s = sl[i] = T[hsh(0, P->m[i - 1], buf + p, c0) >> (32 - SB)]; ld a = 1.0L + s[0], d = 1.0L - s[0], v = lg2(a / d); s[2] = (float)v; x += v * ((1.0L + wa[c0][i]) + wb[c1][i]); }
      x /= W0D; ld pb = 1.0L / (1.0L + pw2(x));
      while (!(range >> 31)) { shiftbit(); range <<= 1; }
      long long sp; ld pr = (ld)range * pb; __asm__("fistpll %0" : "=m"(sp) : "t"(pr) : "st"); u32 split = (u32)sp;
      if (bit ? sp <= 0 : sp >= range) { bad = 1; break; }
      if (bit) range = split; else { u32 o = low; low += split; if (low < o) { int j = ne - 1; while (em[j]) em[j--] = 0; em[j] = 1; } range -= split; }
      ld e = (pb - bit) / LRD, t = bit ? -1 : 1;
      for (int i = 1; i <= P->n; i++) { float *s = sl[i]; ld d = (ld)s[2] * e; wa[c0][i] = (float)(d + wa[c0][i]); wb[c1][i] = (float)(d + wb[c1][i]); ld n = 1.0L + s[1]; s[1] = (float)n; ld nq = n + lg; s[0] = (float)((t - s[0]) / nq + s[0]); }
      c0 = c0 * 2 + bit; } }
  if (bad) { free(T); free(em); return -1; }
  u64 L = low, R = (u64)low + range - 1; int j = 0; while (j < 33 && ((R >> (j + 1)) << (j + 1)) >= L) j++; u64 v = (R >> j) << j; if (v >> 32) { int k = ne - 1; while (em[k]) em[k--] = 0; em[k] = 1; } low = (u32)v;
  for (int i = 0; i < 32; i++) shiftbit();
  int nb = ne - 32; while (nb > 0 && !em[32 + nb - 1]) nb--; int bytes = (nb + 7) / 8; memset(out, 0, bytes); for (int i = 0; i < nb; i++) out[i >> 3] |= em[32 + i] << (i & 7);
  free(T); free(em); return bytes; }

int main(int ac, char **av) {
  const char *in = 0, *dir = 0, *cfg = 0; int opt = 0, quiet = 0; double budget = 25;
  for (int i = 1; i < ac; i++) if (!strcmp(av[i], "-t")) TB = atoi(av[++i]); else if (!strcmp(av[i], "-n")) MAXN = atoi(av[++i]); else if (!strcmp(av[i], "-c")) cfg = av[++i]; else if (!strcmp(av[i], "-b")) budget = atof(av[++i]); else if (!strcmp(av[i], "-O")) opt = 1; else if (!strcmp(av[i], "-q")) quiet = 1; else if (!strcmp(av[i], "-L")) useLim = 1; else if (!strcmp(av[i], "-S")) { small = 1; NQ = .30103f; } else if (!strcmp(av[i], "-k")) HK = strtoul(av[++i], 0, 0); else if (!strcmp(av[i], "-s")) SB = atoi(av[++i]); else if (!in) in = av[i]; else dir = av[i];
  FILE *f = fopen(in, "rb"); if (!f) { perror(in); return 1; } fseek(f, 0, 2); N = ftell(f); rewind(f); buf = (u8 *)calloc(N + 32, 1) + 16; fread(buf, 1, N, f); fclose(f); BITS = N * 8;
  bv = malloc(BITS); c0v = malloc(BITS); c1v = malloc(BITS); for (int p = 0, k = 0; p < N; p++) { int c = 1; for (int b = 7; b >= 0; b--, k++) { bv[k] = buf[p] >> b & 1; c0v[k] = c; c1v[k] = buf[p - 1]; c = c * 2 + bv[k]; } }
  Par P = {0, {0}, .36f, .004f, useLim ? 30 : 0, 0x2F0B4C47u}; int have = 0;
  if (cfg && (f = fopen(cfg, "r"))) { if (fscanf(f, "%d %f %f %f %x", &P.n, &P.w0, &P.lr, &P.lim, &P.mul) == 5) { have = 1; for (int i = 0; i < P.n; i++) fscanf(f, "%x", &P.m[i]); } fclose(f); }
  if (small) { P.w0 = 1.f / W0D; P.lr = 1.f / LRD / W0D; P.lim = 0; }
  if (opt || !have) { double b; if (!have) { P.n = 0; }
    b = optimise(&P, quiet, budget * .5);
    float ls[] = {12, 20, 45, 80, 160}; Par bp = P; int bi = -1; if (P.lim) for (int i = 0; i < 5; i++) if (ls[i] != P.lim) { Par q = P; q.lim = ls[i]; need(&q); double r = tune(&q, evalp(&q, 1e18)); if (r < b) { b = r; bp = q; bi = i; } }
    if (bi >= 0) { P = bp; b = optimise(&P, quiet, budget * .4); } }
  u8 *out = malloc(N * 2 + 4096); int sz; 
  if (small) { sz = encode_small(&P, out); if (sz < 0) { fprintf(stderr, "pack: cannot encode\n"); return 1; } }
  else { sz = encode(&P, out); while (sz < 0) { P.lr *= .8f; sz = encode(&P, out); } }
  char fn[1024]; sprintf(fn, "%s/packed.bin", dir); f = fopen(fn, "wb"); fwrite(out, 1, sz, f); fclose(f);
  sprintf(fn, "%s/masks.inc", dir); f = fopen(fn, "w"); fprintf(f, ".byte "); for (int i = 0; i < P.n; i++) fprintf(f, "%s0x%02x", i ? "," : "", P.m[i]); fprintf(f, "\n"); fclose(f);
  sprintf(fn, "%s/params.inc", dir); f = fopen(fn, "w"); if (small) fprintf(f, "HK = 0x%x\n", HK); fprintf(f, "NMODELS = %d\nHMUL = 0x%x\nOUTLEN = %d\nTBITS = %d\n.macro .cW0\n.long 0x%08x # %.9g\n.endm\n.macro .cLR\n.long 0x%08x # %.9g\n.endm\n.macro .cLIM\n.long 0x%08x # %g\n.endm\nUSELIM = %d\n", P.n, P.mul, N, TB, *(u32 *)&P.w0, P.w0, *(u32 *)&P.lr, P.lr, *(u32 *)&P.lim, P.lim, P.lim != 0); fclose(f);
  if (cfg && (opt || !have)) { f = fopen(cfg, "w"); fprintf(f, "%d %.9g %.9g %.9g %x", P.n, P.w0, P.lr, P.lim, P.mul); for (int i = 0; i < P.n; i++) fprintf(f, " %02x", P.m[i]); fprintf(f, "\n"); fclose(f); }
  if (!quiet) fprintf(stderr, "pack: %d -> %d bytes (%.1f%%)\n", N, sz, 100. * sz / N);
  return 0; }
