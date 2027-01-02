/* MorphDemo-4k — "Signal Lattice"
 * 60 s realtime audiovisual work: particle noise -> torus lattice -> lotus mandala + MORPH.
 * Fixed-function OpenGL + SDL2, procedural audio, procedural 3x5 dot-matrix lettering.
 */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef short s16;

extern int SDL_Init(u32);
extern void *SDL_CreateWindow(const char *, int, int, int, int, u32);
extern void *SDL_GL_CreateContext(void *);
extern void SDL_GL_SwapWindow(void *);
extern int SDL_PollEvent(void *);
extern void SDL_Delay(u32);
extern u32 SDL_OpenAudioDevice(const char *, int, const void *, void *, int);
extern void SDL_PauseAudioDevice(u32, int);
extern void glClear(u32);
extern void glEnable(u32);
extern void glBlendFunc(u32, u32);
extern void glPointSize(float);
extern void glEnableClientState(u32);
extern void glVertexPointer(int, u32, int, const void *);
extern void glColorPointer(int, u32, int, const void *);
extern void glDrawArrays(u32, int, int);

#define N 1024
#define TSTART (5 * N)
#define TVTS 80
#define MAXV (TSTART + TVTS)

typedef struct { float x, y, r, g, b, a; } V;
static V vb[MAXV];
static float sd[N * 4];
static float co[32], si[32], tr[32], ti[32];
static const u8 FONT[55] = {
  0, 2, 32, 33, 34, 64, 65, 66, 96, 98, 128, 130, 4, 5, 6, 36, 38, 68, 70, 100, 102, 132, 133, 134, 8, 9, 40, 42, 72, 73, 104, 106, 136, 138, 12, 13, 14, 44, 46, 76, 77, 78, 108, 140, 16, 18, 48, 50, 80, 81, 82, 112, 114, 144, 146
};
static const float SEMI[12] = {
  1.0f, 1.059463f, 1.122462f, 1.189207f, 1.259921f, 1.334840f,
  1.414214f, 1.498307f, 1.587401f, 1.681793f, 1.781797f, 1.887749f
};
/* chord index every 2 s; Am/F/C/G in phase II, F/G/Am/C resolution in phase III */
static const u8 CHORD[32] = {
  0,0,0,0,0,0,0,0,0, 0,1,2,3,0,1,2,3,0,1,2,3, 1,1,3,3,0,0,2,2,2,2,2
};
static const float NF[16] = { 220.00f, 261.63f, 329.63f, 440.00f, 174.61f, 220.00f, 261.63f, 349.23f, 261.63f, 329.63f, 392.00f, 523.25f, 196.00f, 246.94f, 293.66f, 392.00f };

static __attribute__((noinline)) float ab(float x) { return x < 0.f ? -x : x; }
static __attribute__((noinline)) float sat(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }
static __attribute__((noinline)) float ss(float x) { x = sat(x); return x * x * (3.f - 2.f * x); }
static __attribute__((noinline)) float sf(float p) {
  int i = (int)p;
  p -= (float)i;
  int h = p >= 0.5f;
  float a = h ? 2.f - 2.f * p : 2.f * p;
  a = 4.f * a * (1.f - a);
  return h ? -a : a;
}
static float kick(float t) {
  if (t < 18.f) return 0.f;
  float f = t * 2.f;
  f -= (float)(int)f;
  float e = 1.f - f * 3.2f;
  if (e < 0.f) e = 0.f;
  return e * e;
}
static u32 hs(u32 x) { x *= 2654435761u; return x ^ (x >> 15); }
static __attribute__((noinline)) void cp(V *d, const V *s, float a) {
  d->x = s->x; d->y = s->y; d->r = s->r; d->g = s->g; d->b = s->b; d->a = a;
}

/* ---- audio ---- */
static double atime;
static volatile float vtime;
static u32 rng = 1;
static float synth(float t) {
  rng = rng * 1664525u + 1013904223u;
  float wn = (float)((int)(rng >> 16) - 32768) * (1.f / 32768.f);
  float s1 = ss((t - 14.f) / 8.f);
  float s2 = ss((t - 38.f) / 8.f);
  float w = (1.f - s1) * 0.18f * wn;
  {
    float st = t * 4.f;
    int idx = (int)st;
    u32 h = hs((u32)idx + 123u);
    float e = 1.f - (st - (float)idx) * 4.f;
    if (e > 0.f && (h & 3u) == 0u) {
      e *= e;
      w += (1.f - s1) * 0.18f * e * sf(t * NF[(h >> 2) & 15u]);
    }
  }
  float pk = kick(t);
  int c = CHORD[((int)(t * 0.5f)) & 31] * 4;
  {
    float bs = (t * 2.f - (float)(int)(t * 2.f)) * 0.5f;
    w += 0.45f * pk * sf(70.f * bs);
  }
  {
    float g = ss((t - 25.f) / 4.f);
    float st = t * 8.f;
    int idx = (int)st;
    float e = 1.f - (st - (float)idx) * 3.f;
    if (e < 0.f) e = 0.f;
    float ap = t * NF[c + ((idx >> 1) & 3)];
    w += (0.09f + 0.03f * s2) * g * e * e * (sf(ap) + 0.4f * sf(ap * 2.f));
  }
  {
    float g = ss((t - 32.f) / 8.f);
    float pad = 0.f;
    for (int k = 0; k < 4; k++) pad += sf(t * NF[c + k]);
    w += (0.030f + 0.055f * s2) * g * (1.f - 0.5f * pk) * pad;
  }
  return 1.3f * w * sat(t * 2.f) * (1.f - sat((t - 56.5f) / 3.5f));
}
typedef struct {
  int freq; u16 format; u8 channels, silence; u16 samples, padding; u32 size;
  void (*callback)(void *, u8 *, int); void *userdata;
} ASpec;
static void acb(void *u, u8 *stream, int len) {
  s16 *o = (s16 *)stream;
  int n = len >> 1;
  double t = atime;
  for (int i = 0; i < n; i += 2) {
    float s = synth((float)t);
    if (s > 0.95f) s = 0.95f;
    if (s < -0.95f) s = -0.95f;
    s16 v = (s16)(s * 30000.f);
    o[i] = v; o[i + 1] = v;
    t += 1.0 / 48000.0;
  }
  atime = t;
  vtime = (float)t;
}

int demo(void) {
  SDL_Init(0x30);
  void *win = SDL_CreateWindow("", 0, 0, 1920, 1080, 0x1003);
  SDL_GL_CreateContext(win);
  u32 r = 123456789u;
  for (int i = 0; i < N * 4; i++) {
    r = r * 1664525u + 1013904223u;
    sd[i] = (float)(r >> 8) * (1.f / 16777216.f);
  }
  glEnable(0x0BE2);
  glBlendFunc(0x0302, 1);
  glEnableClientState(0x8074);
  glEnableClientState(0x8076);
  glVertexPointer(2, 0x1406, 24, vb);
  glColorPointer(4, 0x1406, 24, (u8 *)vb + 8);
  ASpec want = { 48000, 0x8010, 2, 0, 256, 0, 0, acb, 0 };
  u32 ad = SDL_OpenAudioDevice(0, 0, &want, 0, 0);
  atime = 0.0; vtime = 0.f; rng = 987654321u;
  if (ad) SDL_PauseAudioDevice(ad, 0);
  u8 ev[64];
  for (;;) {
    float t = vtime;
    if (t >= 60.f) break;
    int quit = 0;
    while (SDL_PollEvent(ev)) {
      u32 ty = *(u32 *)ev;
      if (ty == 0x100u || (ty == 0x300u && *(int *)(ev + 20) == 27)) quit = 1;
    }
    if (quit) break;
    float s1 = ss((t - 14.f) / 8.f);
    float s2 = ss((t - 38.f) / 8.f);
    float w0 = 1.f - s1, w1 = s1 * (1.f - s2), w2 = s1 * s2;
    float pk = kick(t);
    for (int k = 0; k < 32; k++) {
      float a = (float)k * 0.03125f;
      co[k] = sf(a + 0.25f); si[k] = sf(a);
      float ar = a + t * 0.30f;
      tr[k] = sf(ar + 0.25f); ti[k] = sf(ar);
    }
    float br = 1.f + 0.055f * pk;
    int i = 0;
    for (int rr = 0; rr < 32; rr++) {
      float ring = (float)rr / 31.f;
      for (int cc = 0; cc < 32; cc++, i++) {
        float a = sd[i * 4], b = sd[i * 4 + 1], c = sd[i * 4 + 2], d = sd[i * 4 + 3];
        float q = sf(t * (0.4f + b * 0.6f) + c * 5.f);
        float nx = (a * 2.f - 1.f) * 1.72f + 0.30f * q;
        float ny = (b * 2.f - 1.f) * 0.94f + 0.30f * q * (d * 2.f - 1.f);
        float rr2 = 0.66f + 0.25f * co[rr];
        float t2x = rr2 * tr[cc] * br;
        float t2y = (0.50f * si[rr] + 0.75f * rr2 * ti[cc]) * br;
        float rad = (0.10f + 0.83f * ring) * br;
        rad *= 1.f + 0.13f * sf(8.f * cc * 0.03125f + 0.35f * t + ring * 0.55f);
        float t3x = rad * tr[cc], t3y = rad * ti[cc];
        float x = nx * w0 + t2x * w1 + t3x * w2;
        float y = ny * w0 + t2y * w1 + t3y * w2;
        float gold = w2 * (1.f - 0.55f * ring) + 0.12f * pk * s1;
        float in2 = (0.72f + 0.42f * q) * (0.75f + 0.55f * pk)
                  * (1.f - 0.86f * s2 * sat((0.30f - ab(y)) * 12.f) * sat((1.12f - ab(x)) * 5.f));
        V *v = &vb[i];
        v->x = x * 0.5625f; v->y = y;
        v->r = (0.20f + 0.80f * gold) * in2;
        v->g = (0.64f + 0.20f * gold) * in2;
        v->b = (0.95f - 0.78f * gold) * in2;
        v->a = 0.35f;
      }
    }
    {
      int o = N;
      float la = 0.12f + s1 * (0.50f - 0.18f * s2);
      for (int ii = 0; ii < N; ii++) {
        int jh = (ii & ~31) | ((ii + 1) & 31);
        int jv = (ii + 32) & 1023;
        cp(&vb[o], &vb[ii], la);
        cp(&vb[o + 1], &vb[jh], la);
        cp(&vb[o + 2], &vb[ii], la);
        cp(&vb[o + 3], &vb[jv], la);
        o += 4;
      }
    }
    float ta = sat((t - 42.f) * 0.2f) * sat((60.f - t) * 0.4f);
    if (ta > 0.001f) {
      int o = TSTART;
      for (int k = 0; k < 55; k++) {
        u8 q = FONT[k];
        V *v = &vb[o++];
        v->x = -0.5625f + (float)(q & 31) * 0.0625f;
        v->y = 0.22222f - (float)(q >> 5) * 0.11111f;
        v->r = 1.f; v->g = 0.82f; v->b = 0.45f; v->a = ta;
      }
    }
    glClear(0x4000);
    glPointSize(6.0f);
    glDrawArrays(0, 0, N);
    glPointSize(2.2f);
    glDrawArrays(0, 0, N);
    glDrawArrays(1, N, 4 * N);
    if (ta > 0.001f) { glPointSize(50.f); glDrawArrays(0, TSTART, 55); }
    SDL_GL_SwapWindow(win);
    SDL_Delay(8);
  }
  return 0;
}
