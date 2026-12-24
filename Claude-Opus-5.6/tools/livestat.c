// livestat.so - test helper (LD_PRELOAD): passive frame-time log and a few screenshots of a demo running on a real display.
//   LIVE_LOG=file (one double per swap, seconds since SDL_Init)   LIVE_SHOTS="10,30"   LIVE_OUT=dir   LIVE_ESC=sec (injects Escape)
#define _GNU_SOURCE
#include <dlfcn.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
typedef unsigned int u32; typedef unsigned char u8;
static double t0; static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec * 1e-9; }
static int fd = -1, n, k; static double shot[64];
int SDL_Init(u32 f) { static int (*r)(u32); r = dlsym(RTLD_NEXT, "SDL_Init"); t0 = now(); char *e = getenv("LIVE_LOG"); if (e) fd = open(e, O_WRONLY | O_CREAT | O_TRUNC, 0644);
  if ((e = getenv("LIVE_SHOTS"))) { e = strdup(e); for (char *q = strtok(e, ","); q; q = strtok(0, ",")) shot[n++] = atof(q); } return r(f); }
void SDL_GL_SwapWindow(void *w) {
  static void (*r)(void *); static double first; if (!r) r = dlsym(RTLD_NEXT, "SDL_GL_SwapWindow"); double t = now(); if (!first) first = t;
  if (k < n && t - first > shot[k]) { int vp[4]; void *g = dlopen("libGL.so.1", RTLD_NOW); ((void (*)(u32, int *))dlsym(g, "glGetIntegerv"))(0xBA2, vp); u8 *p = malloc(vp[2] * vp[3] * 3); ((void (*)(u32, int))dlsym(g, "glPixelStorei"))(0xD05, 1); ((void (*)(int, int, int, int, u32, u32, void *))dlsym(g, "glReadPixels"))(0, 0, vp[2], vp[3], 0x1907, 0x1401, p);
    char f[512]; sprintf(f, "%s/f_%06d.ppm", getenv("LIVE_OUT") ? getenv("LIVE_OUT") : ".", (int)(shot[k] * 1000)); FILE *o = fopen(f, "wb"); fprintf(o, "P6\n%d %d\n255\n", vp[2], vp[3]); for (int y = vp[3] - 1; y >= 0; y--) fwrite(p + y * vp[2] * 3, 3, vp[2], o); fclose(o); free(p); k++; }
  r(w); t = now() - t0; if (fd >= 0) write(fd, &t, 8); }
int SDL_PollEvent(void *ev) { static int (*r)(void *), s; if (!r) r = dlsym(RTLD_NEXT, "SDL_PollEvent"); char *e = getenv("LIVE_ESC"); if (e && !s && now() - t0 > atof(e)) { s = 1; memset(ev, 0, 56); ((u32 *)ev)[0] = 0x300; ((u8 *)ev)[12] = 1; ((u32 *)ev)[4] = 41; ((u32 *)ev)[5] = 27; return 1; } return r(ev); }
