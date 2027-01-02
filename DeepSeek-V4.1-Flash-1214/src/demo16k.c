/* MorphDemo-16k — "Aether Bloom"
 * 60 s realtime audiovisual work: turbulent aether -> kaleidoscopic bloom -> luminous lotus + MORPH.
 * OpenGL fragment shader on a low-res FBO (bilinear upscaled), procedural stereo synth.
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
extern void glUniform1i(s32, s32);
extern void glRectf(float, float, float, float);
extern float sinf(float);

#include "shader16k.h"

#define SS(a) ((float)sizeof(a) / sizeof((a)[0]))
#define PI 6.28318530718f
#ifndef FW
#define FW 960
#define FH 540
#endif

static float sat(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }
static float ss(float x) { x = sat(x); return x * x * (3.f - 2.f * x); }
static float ab(float x) { return x < 0.f ? -x : x; }

/* ---- shared musical timeline: 96 BPM, 2.5 s bars, phases at 20 s and 45 s ---- */
static const u8 CH[24] = {
  0,0,0,0,0,0,0,0,
  0,1,2,3, 0,1,2,3, 1,3,
  2,3,0,1,3,2
};
/* Dm, Bb, F, C voices (Hz) */
static const float NF[16] = {
  146.83f, 220.00f, 293.66f, 349.23f,
  233.08f, 293.66f, 349.23f, 466.16f,
  174.61f, 261.63f, 349.23f, 440.00f,
  130.81f, 196.00f, 261.63f, 329.63f
};
static int chord(float t) {
  int b = (int)(t * 0.4f);
  if (b > 23) b = 23;
  return CH[b] * 4;
}
static float kick(float t) {
  if (t < 20.f) return 0.f;
  float f = t * 1.6f;
  f -= (float)(int)f;
  float e = 1.f - f * 3.2f;
  if (e < 0.f) e = 0.f;
  return e * e;
}
static u32 hs(u32 x) { x *= 2654435761u; return x ^ (x >> 15); }

/* ---- audio ---- */
static double atime;
static volatile float vtime;
static u32 rng = 1;
static float nl1, nl2, bl1;
static float dl[16384];
static u32 dptr;
static float synth(float t) {
  rng = rng * 1664525u + 1013904223u;
  float wn = (float)((int)(rng >> 16) - 32768) * (1.f / 32768.f);
  float s1 = ss((t - 14.f) / 6.f);
  float s2 = ss((t - 39.f) / 6.f);
  float w = 0.f;
  /* phase I: breathing wind + scattered crystal pings */
  {
    float coef = 0.025f + 0.075f * (0.5f + 0.5f * sinf(t * 0.8f));
    nl1 += coef * (wn - nl1);
    nl2 += 0.02f * (nl1 - nl2);
    float wind = (nl1 - nl2) * (0.45f + 0.35f * sinf(t * 1.13f));
    w += (1.f - s1) * wind * 1.8f;
    float st = t * 3.2f;
    int si = (int)st;
    u32 h = hs((u32)si + 7u);
    float e = 1.f - (st - (float)si) * 5.f;
    if (e > 0.f && (h & 7u) < 3u) {
      e *= e;
      w += (1.f - s1) * 0.20f * e * sinf(PI * t * NF[(h >> 3) & 15u]);
    }
  }
  float kp = kick(t);
  int c = chord(t);
  /* kick: warm pitch-dropping thump */
  {
    float bs = (t * 1.6f - (float)(int)(t * 1.6f)) * 0.625f;
    float kf = 70.f * bs + 35.f * bs / (1.f + 25.f * bs);
    w += 0.52f * kp * sinf(PI * kf);
  }
  /* filtered saw bass on 8th notes */
  {
    float bg = ss((t - 19.f) / 2.f) * (1.f - 0.45f * kp);
    float st = t * 3.2f;
    int bi = (int)st;
    float e = 1.f - (st - (float)bi) * 0.95f;
    if (e < 0.f) e = 0.f;
    float rf = NF[c] * 0.5f * ((bi & 3) == 2 ? 2.f : 1.f);
    float ph = t * rf;
    float saw = 2.f * (ph - (float)(int)ph) - 1.f;
    bl1 += 0.045f * (saw - bl1);
    w += 0.30f * bg * e * (bl1 * 1.5f + 0.55f * sinf(PI * ph));
  }
  /* shimmering 16th arpeggio */
  {
    float ag = ss((t - 23.f) / 6.f);
    float st = t * 6.4f;
    int ai = (int)st;
    float e = 1.f - (st - (float)ai) * 3.f;
    if (e < 0.f) e = 0.f;
    e *= e;
    float fr = NF[c + ((ai >> 1) & 3)] * ((ai & 8) ? 2.f : 1.f);
    float ap = PI * t * fr;
    w += (0.085f + 0.035f * s2) * ag * e * (sinf(ap) + 0.35f * sinf(2.f * ap));
  }
  /* lush detuned pad chord */
  {
    float pg = ss((t - 15.f) / 10.f);
    float pad = 0.f;
    for (int k = 0; k < 4; k++) {
      float p = PI * t * NF[c + k];
      pad += sinf(p) + 0.55f * sinf(p * 1.004f + (float)k) + 0.35f * sinf(p * 0.5f);
    }
    w += (0.036f + 0.062f * s2) * pg * (1.f - 0.45f * kp) * pad
       * (0.88f + 0.12f * sinf(t * 1.7f));
  }
  /* bell arpeggio on beats in resolution */
  {
    float bt = t * 1.6f;
    int bi = (int)bt;
    float e = 1.f - (bt - (float)bi) * 2.2f;
    if (e < 0.f) e = 0.f;
    e *= e;
    float fr = NF[c + (bi & 1 ? 3 : 1)] * (bi & 2 ? 2.f : 1.f);
    float bp = PI * t * fr;
    w += 0.13f * s2 * e * (sinf(bp) + 0.30f * sinf(2.f * bp));
  }
  return 1.15f * w * sat(t / 0.6f) * (1.f - sat((t - 57.f) / 3.f));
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
    float d1 = dl[(dptr - 1100u) & 16383u];
    float d2 = dl[(dptr - 2300u) & 16383u];
    dptr++;
    float l = s * 0.82f + d1 * 0.22f + d2 * 0.09f;
    float r = s * 0.82f + d2 * 0.22f + d1 * 0.09f;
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
    glUniform1f(uM, 1.f);
    glRectf(-1.f, -1.f, 1.f, 1.f);
    glUniform1f(uM, 0.f);
    SDL_GL_SwapWindow(win);
    SDL_Delay(10);
  }
  return 0;
}
