/* MorphDemo-64k — "Lumen Forge"
 * 60 s realtime audiovisual work: furnace embers -> astrolabe wheel -> solar rose + MORPH.
 * Two-pass GLSL (960x540 scene FBO, full-res composite/text) with procedural stereo synth.
 */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;
typedef short s16;

extern int SDL_Init(u32);
extern void *SDL_CreateWindow(const char *, int, int, int, int, u32);
extern void *SDL_GL_CreateContext(void *);
extern void SDL_GL_SwapWindow(void *);
extern int SDL_PollEvent(void *);
extern void SDL_Delay(u32);
extern u32 SDL_OpenAudioDevice(const char *, int, const void *, void *, int);
extern void SDL_PauseAudioDevice(u32, int);

extern void glViewport(s32, s32, s32, s32);
extern u32 glCreateShader(u32);
extern void glShaderSource(u32, s32, const char *const *, const s32 *);
extern void glCompileShader(u32);
extern u32 glCreateProgram(void);
extern void glAttachShader(u32, u32);
extern void glLinkProgram(u32);
extern void glUseProgram(u32);
extern s32 glGetUniformLocation(u32, const char *);
extern void glUniform1f(s32, float);
extern void glGenTextures(s32, u32 *);
extern void glBindTexture(u32, u32);
extern void glTexImage2D(u32, s32, s32, s32, s32, s32, u32, u32, const void *);
extern void glTexParameteri(u32, u32, s32);
extern void glGenFramebuffers(s32, u32 *);
extern void glBindFramebuffer(u32, u32);
extern void glFramebufferTexture2D(u32, u32, u32, u32, s32);
extern void glRectf(float, float, float, float);
extern float sinf(float);

#include "shader64k.h"

#define FW 960
#define FH 540
#define PI 6.28318530718f

static float sat(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }
static float ss(float x) { x = sat(x); return x * x * (3.f - 2.f * x); }
static float ab(float x) { return x < 0.f ? -x : x; }

/* 108 BPM -> beat 1.8 Hz, bar 0.45 Hz; phases at 20 s (bar 9) and 44.44 s (bar 20) */
static const u8 CH[27] = {
  0,0,0,0,0,0,0,0,0,
  0,1,2,3, 0,1,2,3, 1,3,3,
  2,3,0,1,3,2,2
};
/* Em, C, G, D voices (Hz) */
static const float NF[16] = {
  164.81f, 196.00f, 246.94f, 329.63f,
  130.81f, 164.81f, 196.00f, 261.63f,
  196.00f, 246.94f, 293.66f, 392.00f,
  146.83f, 185.00f, 220.00f, 293.66f
};
static const u8 MEL[8] = { 3, 2, 1, 2, 3, 2, 3, 1 };
static int chord(float t) {
  int b = (int)(t * 0.45f);
  if (b > 26) b = 26;
  return CH[b] * 4;
}
static float kick(float t) {
  if (t < 20.f) return 0.f;
  float f = t * 1.8f;
  f -= (float)(int)f;
  float e = 1.f - f * 3.4f;
  if (e < 0.f) e = 0.f;
  return e * e;
}
static u32 hs(u32 x) { x *= 2654435761u; return x ^ (x >> 15); }

/* ---- audio ---- */
static double atime;
static volatile float vtime;
static u32 rng = 1;
static float nl1, nl2, blp, plp;
static float dl[16384];
static u32 dptr;
static float synth(float t) {
  rng = rng * 1664525u + 1013904223u;
  float wn = (float)((int)(rng >> 16) - 32768) * (1.f / 32768.f);
  float s1 = ss((t - 14.f) / 6.f);
  float s2 = ss((t - 38.5f) / 6.f);
  float kp = kick(t);
  int c = chord(t);
  float w = 0.f;

  /* phase I: furnace wind, fire crackle, low drone, riser */
  {
    nl1 += 0.055f * (wn - nl1);
    nl2 += 0.018f * (nl1 - nl2);
    float wind = (nl1 - nl2) * (0.78f + 0.34f * sinf(t * 1.21f));
    w += (1.f - s1) * wind * 1.15f;
    float st = t * 23.f;
    int si = (int)st;
    u32 h = hs((u32)si + 11u);
    float e = 1.f - (st - (float)si) * 3.f;
    if (e > 0.f && (h & 15u) < 2u) {
      e *= e;
      w += (1.f - s1) * 0.22f * e * wn;
      w += (1.f - s1) * 0.10f * e * sinf(PI * t * NF[(h >> 4) & 15u] * 2.f);
    }
    w += (1.f - s1) * 0.16f * ss((t - 5.f) / 8.f) * sinf(PI * t * NF[0] * 0.5f);
    if (t > 16.5f && t < 20.f) {
      float u = (t - 16.5f) / 3.5f;
      w += u * u * 0.30f * (wn - 0.5f * nl1);
    }
    if (t > 41.5f && t < 44.5f) {
      float u = (t - 41.5f) / 3.f;
      w += u * u * 0.26f * (wn - 0.5f * nl1);
    }
  }
  /* drums */
  {
    float f = t * 1.8f;
    int bi = (int)f;
    float bf = f - (float)bi;
    float sec = bf * 0.5555556f;
    float kf = 55.f * sec + 45.f * sec / (1.f + 25.f * sec);
    w += kp * 0.55f * sinf(PI * kf);
    float cl = 1.f - bf * 32.f;
    if (cl < 0.f) cl = 0.f;
    w += 0.14f * cl * cl * wn;
    /* snare backbeat on beats 2 & 4 */
    float sg = ss((t - 26.f) / 4.f) * (bi & 1 ? 1.f : 0.f);
    float se = 1.f - bf * 4.2f;
    if (se < 0.f) se = 0.f;
    se *= se;
    w += sg * se * (0.25f * (wn - nl1) + 0.13f * sinf(PI * bf * 100.f));
    /* hats on 16ths */
    float hg = ss((t - 21.f) / 3.f);
    float hf = t * 7.2f;
    int hi = (int)hf;
    float he = 1.f - (hf - (float)hi) * 3.5f;
    if (he < 0.f) he = 0.f;
    he *= he;
    float hamt = (hi & 3) == 2 ? 1.f : 0.38f;
    w += hg * 0.075f * hamt * he * (wn - 0.85f * nl1);
  }
  /* saw bass on 8ths */
  {
    float bg = ss((t - 19.f) / 2.f) * (1.f - 0.55f * kp);
    float st = t * 3.6f;
    int bi = (int)st;
    float e = 1.f - (st - (float)bi) * 1.15f;
    if (e < 0.f) e = 0.f;
    e *= e;
    int p = bi & 7;
    int ni = p == 2 ? 1 : (p == 5 ? 2 : 0);
    float rf = NF[c + ni] * (p == 7 ? 1.f : 0.5f);
    float ph = t * rf;
    float saw = 2.f * (ph - (float)(int)ph) - 1.f;
    blp += 0.065f * (saw - blp);
    w += 0.36f * bg * e * (0.80f * blp + 0.55f * sinf(PI * ph));
  }
  /* pluck arpeggio on 16ths */
  {
    float ag = ss((t - 23.f) / 5.f);
    float st = t * 7.2f;
    int ai = (int)st;
    float e = 1.f - (st - (float)ai) * 3.2f;
    if (e < 0.f) e = 0.f;
    e *= e;
    float fr = NF[c + ((ai >> 1) & 3)] * ((ai & 8) ? 2.f : 1.f);
    float ap = PI * t * fr;
    w += (0.085f + 0.040f * s2) * ag * e * (sinf(ap) + 0.32f * sinf(2.f * ap));
  }
  /* detuned saw pad through lowpass */
  {
    float pg = ss((t - 15.f) / 11.f);
    float pad = 0.f;
    for (int k = 0; k < 4; k++) {
      float cyc = t * NF[c + k];
      float p1 = cyc * 1.004f + (float)k * 0.17f;
      float p2 = cyc * 0.996f + (float)k * 0.31f;
      pad += 2.f * (p1 - (float)(int)p1) - 1.f;
      pad += 2.f * (p2 - (float)(int)p2) - 1.f;
      pad += 0.55f * sinf(PI * cyc);
    }
    plp += 0.045f * (pad * 0.25f - plp);
    w += (0.055f + 0.085f * s2) * pg * (1.f - 0.5f * kp) * plp
       * (0.88f + 0.12f * sinf(t * 1.6f));
  }
  /* lead melody in resolution */
  {
    float st = t * 3.6f;
    int mi = (int)st;
    float e = 1.f - (st - (float)mi) * 1.7f;
    if (e < 0.f) e = 0.f;
    e *= e;
    float fr = NF[c + MEL[mi & 7]] * 2.f;
    float ap = PI * t * fr;
    w += 0.115f * s2 * e * (sinf(ap) + 0.35f * sinf(2.f * ap));
  }
  return 1.12f * w * sat(t / 0.5f) * (1.f - sat((t - 57.f) / 3.f));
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
    dl[dptr & 16383u] = s;
    float d1 = dl[(dptr - 1300u) & 16383u];
    float d2 = dl[(dptr - 2600u) & 16383u];
    dptr++;
    float l = s * 0.82f + d1 * 0.20f + d2 * 0.08f;
    float r = s * 0.82f + d2 * 0.20f + d1 * 0.08f;
    if (l > 0.95f) l = 0.95f;
    if (l < -0.95f) l = -0.95f;
    if (r > 0.95f) r = 0.95f;
    if (r < -0.95f) r = -0.95f;
    o[i] = (s16)(l * 30000.f);
    o[i + 1] = (s16)(r * 30000.f);
    t += 1.0 / 48000.0;
  }
  atime = t;
  vtime = (float)t;
}

static const char *VSRC = "#version 120\nvoid main(){gl_Position=gl_Vertex;}\n";

int demo(void) {
  SDL_Init(0x30);
  void *win = SDL_CreateWindow("", 0, 0, 1920, 1080, 0x1003);
  SDL_GL_CreateContext(win);
  u32 vs = glCreateShader(0x8B31), fs = glCreateShader(0x8B30);
  glShaderSource(vs, 1, &VSRC, 0);
  const char *fsp = SHADER;
  glShaderSource(fs, 1, &fsp, 0);
  glCompileShader(vs);
  glCompileShader(fs);
  u32 prog = glCreateProgram();
  glAttachShader(prog, vs);
  glAttachShader(prog, fs);
  glLinkProgram(prog);
  glUseProgram(prog);
  s32 uT = glGetUniformLocation(prog, "T");
  s32 uM = glGetUniformLocation(prog, "M");
  u32 tex, fbo;
  glGenTextures(1, &tex);
  glBindTexture(0xDE1, tex);
  glTexParameteri(0xDE1, 0x2801, 0x2601);
  glTexParameteri(0xDE1, 0x2800, 0x2601);
  glTexImage2D(0xDE1, 0, 0x1908, FW, FH, 0, 0x1908, 0x1401, 0);
  glGenFramebuffers(1, &fbo);
  glBindFramebuffer(0x8D40, fbo);
  glFramebufferTexture2D(0x8D40, 0x8CE0, 0xDE1, tex, 0);

  ASpec want = { 48000, 0x8010, 2, 0, 256, 0, 0, acb, 0 };
  u32 ad = SDL_OpenAudioDevice(0, 0, &want, 0, 0);
  atime = 0.0; vtime = 0.f; rng = 987654321u; dptr = 0;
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
    glBindFramebuffer(0x8D40, fbo);
    glViewport(0, 0, FW, FH);
    glUniform1f(uT, t);
    glUniform1f(uM, 0.f);
    glRectf(-1.f, -1.f, 1.f, 1.f);
    glBindFramebuffer(0x8D40, 0);
    glViewport(0, 0, 1920, 1080);
    glBindTexture(0xDE1, tex);
    glUniform1f(uT, t);
    glUniform1f(uM, 1.f);
    glRectf(-1.f, -1.f, 1.f, 1.f);
    glUniform1f(uM, 0.f);
    SDL_GL_SwapWindow(win);
    SDL_Delay(10);
  }
  return 0;
}
