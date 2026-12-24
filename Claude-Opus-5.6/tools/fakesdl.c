// fakesdl.so - development harness, NOT part of the demos.
// LD_PRELOADed in front of libSDL2: runs an unmodified demo executable headless on the
// NVIDIA GPU (EGL device platform, pbuffer), with a virtual clock, and captures frames,
// video, audio and per-frame timings.
//   SHIM_TIMES="1,2.5"  capture these times (seconds) to $SHIM_OUT/f_XXXXXX.ppm
//   SHIM_JUMP=1         jump straight from capture to capture (stateless demos); SHIM_WARM=n runs n frames before each
//   SHIM_FPS=60         virtual frame rate
//   SHIM_START=20       begin at this virtual time (after the demo has read its zero point)
//   SHIM_END=61         stop after this virtual time
//   SHIM_VIDEO=x.mp4    encode every frame   SHIM_WAV=x.wav  save queued audio
//   SHIM_PERF=1         per-second GPU+CPU frame cost
//   SHIM_ESC=sec        inject Escape at this time      SHIM_DEV=n  EGL device index
//   SHIM_W/SHIM_H       drawable size
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
typedef unsigned int u32; typedef unsigned char u8; typedef unsigned short u16; typedef void*P;
static int warm, wleft; static double vt, fps = 60, tend = 1e9, escT = -1, T[4096]; static int nT, iT, jump, perf, W = 1920, H = 1080, frames;
static const char *outdir = "."; static FILE *vid; static u8 *px;
static double secCost[256], secMax[256]; static int secN[256];
static void (*ReadPixels)(int, int, int, int, u32, u32, void *), (*Finish)(void), (*PixelStorei)(u32, int), (*BindFramebuffer)(u32,u32), (*BindBuffer)(u32,u32);
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec * 1e-9; }
static double tFrame, tInit;
static P dl(const char *l, const char *s) { P h = dlopen(l, RTLD_NOW | RTLD_GLOBAL); if (!h) { fprintf(stderr, "%s\n", dlerror()); exit(9); } return dlsym(h, s); }
#define ENV(n) getenv("SHIM_" n)
int SDL_Init(u32 f) {
  tInit = now(); char *e;
  if ((e = ENV("FPS"))) fps = atof(e); if ((e = ENV("END"))) tend = atof(e); if ((e = ENV("OUT"))) outdir = e; if ((e = ENV("ESC"))) escT = atof(e);
  if ((e = ENV("W"))) W = atoi(e); if ((e = ENV("H"))) H = atoi(e);
  jump = ENV("JUMP") != 0; if ((e = ENV("WARM"))) warm = atoi(e); perf = ENV("PERF") != 0;
  if ((e = ENV("TIMES"))) { e = strdup(e); for (char *q = strtok(e, ","); q; q = strtok(0, ",")) T[nT++] = atof(q); if (!ENV("END") && !ENV("VIDEO")) tend = T[nT - 1] + .5 / fps; }
  return 0; }
int SDL_setenv(const char *a, const char *b, int c) { return setenv(a, b, c); }
int SDL_InitSubSystem(u32 f) { return 0; }
void SDL_Quit(void) {}
P SDL_CreateWindow(const char *t, int x, int y, int w, int h, u32 f) { fprintf(stderr, "[shim] window %dx%d flags %x\n", w, h, f); return (P)0x1234; }
void SDL_DestroyWindow(P w) {}
void SDL_GL_DeleteContext(P c) {}
int SDL_ShowCursor(int t) { return 0; }
int SDL_GL_SetSwapInterval(int i) { return 0; }
int SDL_GL_SetAttribute(int a, int v) { return 0; }
void SDL_GL_GetDrawableSize(P w, int *a, int *b) { *a = W; *b = H; }
void SDL_GetWindowSize(P w, int *a, int *b) { *a = W; *b = H; }
int SDL_SetHint(const char *a, const char *b) { return 1; }
P SDL_GL_CreateContext(P w) {
  P(*GPA)(const char *) = dl("libEGL.so.1", "eglGetProcAddress"); P e = dlopen("libEGL.so.1", RTLD_NOW);
  u32 (*QD)(int, P *, int *) = GPA("eglQueryDevicesEXT"); P(*GPD)(u32, P, const int *) = GPA("eglGetPlatformDisplayEXT");
  P dev[16]; int n = 0; QD(16, dev, &n); char *s = ENV("DEV");
  P d = GPD(0x313F, dev[s ? atoi(s) : 0], 0); int a, b;
  if (!((u32(*)(P, int *, int *))dlsym(e, "eglInitialize"))(d, &a, &b)) { fprintf(stderr, "[shim] eglInitialize failed\n"); exit(9); }
  ((u32(*)(u32))dlsym(e, "eglBindAPI"))(0x30A2);
  int at[] = {0x3033, 1, 0x3040, 8, 0x3024, 8, 0x3023, 8, 0x3022, 8, 0x3025, 24, 0x3038}; P cfg; int nc = 0;
  ((u32(*)(P, const int *, P *, int, int *))dlsym(e, "eglChooseConfig"))(d, at, &cfg, 1, &nc);
  int pb[] = {0x3057, W, 0x3056, H, 0x3038};
  P sf = ((P(*)(P, P, const int *))dlsym(e, "eglCreatePbufferSurface"))(d, cfg, pb);
  int ca[] = {0x3098, 4, 0x30FB, 6, 0x30FD, 2, 0x3038};
  P c = ((P(*)(P, P, P, const int *))dlsym(e, "eglCreateContext"))(d, cfg, 0, ca);
  if (!((u32(*)(P, P, P, P))dlsym(e, "eglMakeCurrent"))(d, sf, sf, c)) { fprintf(stderr, "[shim] eglMakeCurrent failed\n"); exit(9); }
  fprintf(stderr, "[shim] GL: %s\n", ((const char *(*)(u32))dl("libGL.so.1", "glGetString"))(0x1F01));
  ReadPixels = dl("libGL.so.1", "glReadPixels"); Finish = dl("libGL.so.1", "glFinish"); PixelStorei = dl("libGL.so.1", "glPixelStorei");
  BindFramebuffer = dl("libGL.so.1", "glBindFramebuffer"); BindBuffer = dl("libGL.so.1", "glBindBuffer");
  if (ENV("DEBUG")) { extern void shim_dbg(u32, u32, u32, u32, int, const char *, const void *);
    ((void (*)(u32))dl("libGL.so.1", "glEnable"))(0x92E0); ((void (*)(u32))dl("libGL.so.1", "glEnable"))(0x8242);
    ((void (*)(P, P))dl("libGL.so.1", "glDebugMessageCallback"))(shim_dbg, 0); }
  return c; }
void shim_dbg(u32 src, u32 type, u32 id, u32 sev, int len, const char *m, const void *u) { if (sev == 0x826B && type != 0x824C) return; fprintf(stderr, "[gl] %.*s\n", len > 0 ? len : (int)strlen(m), m); }
static double start0; static int tcalls; u32 SDL_GetTicks(void) { char *e; if (!tcalls++) { if ((e = ENV("START"))) start0 = atof(e); return 0; } if (start0 > 0) { vt += start0; start0 = 0; } return (u32)(vt * 1000 + .5); }
unsigned long SDL_GetTicks64(void) { return SDL_GetTicks(); }
unsigned long SDL_GetPerformanceCounter(void) { return (unsigned long)(vt * 1e9); }
unsigned long SDL_GetPerformanceFrequency(void) { return 1000000000; }
static u8 keys[512];
void SDL_PumpEvents(void) {}
const u8 *SDL_GetKeyboardState(int *n) { keys[41] = escT >= 0 && vt >= escT; return keys; }
static int escSent;
int SDL_PollEvent(void *ev) { if (escT >= 0 && vt >= escT && !escSent) { escSent = 1; if (ev) { memset(ev, 0, 56); ((u32 *)ev)[0] = 0x300; ((u8 *)ev)[12] = 1; ((u32 *)ev)[4] = 41; ((u32 *)ev)[5] = 27; } return 1; } return 0; }
static void report(void) {
  if (vid) { pclose(vid); vid = 0; }
  if (perf) { double tot = 0, mx = 0; int n = 0; for (int i = 0; i < 256; i++) if (secN[i]) { fprintf(stderr, "[perf] %3ds avg %7.2f ms  max %7.2f ms (%d)\n", i, secCost[i] / secN[i] * 1e3, secMax[i] * 1e3, secN[i]); tot += secCost[i]; n += secN[i]; if (secMax[i] > mx) mx = secMax[i]; }
    fprintf(stderr, "[perf] total avg %.2f ms max %.2f ms over %d frames\n", tot / n * 1e3, mx * 1e3, n); }
  fprintf(stderr, "[shim] %d frames, virtual end %.3f s\n", frames, vt); }
__attribute__((destructor)) static void fin(void) { report(); }
static void grab(void) { if (!px) px = malloc(W * H * 3); BindFramebuffer(0x8CA8, 0); BindBuffer(0x88EB, 0); PixelStorei(0xD05, 1); ReadPixels(0, 0, W, H, 0x1907, 0x1401, px); }
static void save(double t) { char f[512]; sprintf(f, "%s/f_%06d.ppm", outdir, (int)(t * 1000 + .5)); FILE *o = fopen(f, "wb"); if (!o) { perror(f); return; } fprintf(o, "P6\n%d %d\n255\n", W, H); for (int y = H - 1; y >= 0; y--) fwrite(px + y * W * 3, 3, W, o); fclose(o); }
extern void prof_frame(void); void profout(void);
void SDL_GL_SwapWindow(P w) {
  prof_frame();
  Finish(); double t = now(); if (frames == 0) fprintf(stderr, "[shim] init to first frame: %.2f s\n", t - tInit);
  else { int s = (int)vt; if (s >= 0 && s < 256) { double c = t - tFrame; secCost[s] += c; secN[s]++; if (c > secMax[s]) secMax[s] = c; } }
  char *v = ENV("VIDEO"); int g = 0;
  if (v) { if (!vid) { char c[1024]; sprintf(c, "ffmpeg -y -loglevel error -f rawvideo -pix_fmt rgb24 -s %dx%d -r %g -i - -vf vflip -c:v libx264 -preset veryfast -crf 16 -pix_fmt yuv420p %s", W, H, fps, v); vid = popen(c, "w"); } grab(); g = 1; fwrite(px, 1, W * H * 3, vid); }
  while (iT < nT && vt >= T[iT] - .5 / fps) { if (!g) grab(); g = 1; save(T[iT]); iT++; }
  if (jump && iT < nT) { if (g || frames == 0) { vt = T[iT] - warm / fps; if (vt < 0) vt = 0; } else vt += 1 / fps; if (T[iT] - vt < .5 / fps) vt = T[iT]; } else vt += 1 / fps;
  frames++; if (vt > tend || (jump && iT >= nT)) { report(); profout(); _exit(0); }
  tFrame = now(); }
static u16 afmt; static u32 arate = 48000, ach = 2;
int SDL_OpenAudio(void *d, void *o) { arate = *(u32 *)d; afmt = ((u16 *)d)[2]; ach = ((u8 *)d)[6]; if (o) memcpy(o, d, 32); fprintf(stderr, "[shim] audio %u Hz fmt %x ch %u\n", arate, afmt, ach); return 0; }
u32 SDL_OpenAudioDevice(const char *n, int c, void *d, void *o, int f) { SDL_OpenAudio(d, o); return 2; }
void SDL_PauseAudio(int p) {} void SDL_PauseAudioDevice(u32 d, int p) {}
void SDL_CloseAudio(void) {}
u32 SDL_GetQueuedAudioSize(u32 d) { return 0; }
int SDL_QueueAudio(u32 d, const void *data, u32 len) {
  char *f = ENV("WAV"); fprintf(stderr, "[shim] queued %u bytes (init so far %.2f s)\n", len, now() - tInit); if (!f) return 0;
  static FILE *o; static u32 tot; if (!o) o = fopen(f, "wb"); tot += len; int fl = afmt == 0x8120, b = fl ? 32 : 16;
  u32 h[11]; memcpy(h, "RIFF", 4); h[1] = 36 + tot; memcpy(h + 2, "WAVEfmt ", 8); h[4] = 16; ((u16 *)h)[10] = fl ? 3 : 1; ((u16 *)h)[11] = ach; h[6] = arate; h[7] = arate * ach * b / 8; ((u16 *)h)[16] = ach * b / 8; ((u16 *)h)[17] = b; memcpy(h + 9, "data", 4); h[10] = tot;
  fseek(o, 0, SEEK_SET); fwrite(h, 1, 44, o); fseek(o, 0, SEEK_END); fwrite(data, 1, len, o); fflush(o); return 0; }
// ---- SHIM_PROF=1 : serialised timing of every dispatch / draw / mip generation, averaged per call position in the frame
static int prof = -1, callIx; static double pT[64]; static int pN[64]; static const char *pName[64]; static int pArg[64];
#define REAL(n) static __typeof__(n) *f; if (!f) f = dl("libGL.so.1", #n);
#define TIMED(name, arg, call) { if (prof < 0) prof = ENV("PROF") != 0; if (!prof || !Finish) { call; return; } Finish(); double t0_ = now(); call; Finish(); int ix_ = callIx++; if (ix_ < 64 && frames > 14) { pT[ix_] += now() - t0_; pN[ix_]++; pName[ix_] = name; pArg[ix_] = arg; } }
void glDispatchCompute(u32 x, u32 y, u32 z) { REAL(glDispatchCompute) TIMED("dispatch", x * y * z, f(x, y, z)) }
void glDrawArrays(u32 m, int a, int n) { REAL(glDrawArrays) TIMED("draw", n, f(m, a, n)) }
void glDrawArraysInstanced(u32 m, int a, int n, int c) { REAL(glDrawArraysInstanced) TIMED("drawinst", c, f(m, a, n, c)) }
void glGenerateTextureMipmap(u32 t) { REAL(glGenerateTextureMipmap) TIMED("mipmap", t, f(t)) }
void glClearTexImage(u32 t, int l, u32 a, u32 b, const void *d) { REAL(glClearTexImage) TIMED("cleartex", t, f(t, l, a, b, d)) }
void glClearNamedBufferData(u32 t, u32 l, u32 a, u32 b, const void *d) { REAL(glClearNamedBufferData) TIMED("clearbuf", t, f(t, l, a, b, d)) }
void profout(void) { if (prof > 0) for (int i = 0; i < 64; i++) if (pN[i]) fprintf(stderr, "[prof] %2d %-9s %9d  %7.3f ms\n", i, pName[i], pArg[i], pT[i] / pN[i] * 1e3); }
void prof_frame(void) { callIx = 0; }
