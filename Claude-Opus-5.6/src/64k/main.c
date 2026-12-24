// MorphDemo 64k "matter" - host program for the particle renderer.  Choreography, physics and sound live in the shaders.
typedef unsigned int u32; typedef unsigned char u8; typedef unsigned short u16;
#include "imports.h"
#include "shaders.h"
Imports I;
#define LEN 62000
#define ASAMP 3014656 /* samples per section of the audio buffer */
#define NMAX 16777216u
static float pcm[ASAMP * 2];
static const struct { int freq; u16 fmt; u8 ch, sil; u16 samples, pad; u32 size; void *cb, *ud; } spec = {48000, 0x8120, 2, 0, 1024};
#ifdef DEV
static char lg[8192];
static void say(const char *s) { long n = 0, r; while (s[n]) n++; __asm__ volatile("syscall" : "=a"(r) : "0"(1L), "D"(2L), "S"(s), "d"(n) : "rcx", "r11", "memory"); }
#endif
static u32 prog(u32 type, const char *src) {
  const char *s[2] = {common_glsl, src}; u32 p = glCreateShaderProgramv(type, 2, s);
#ifdef DEV
  glGetProgramInfoLog(p, 8192, 0, lg); if (lg[0]) say(lg);
#endif
  return p; }
enum { VS = 0x8B31, FS = 0x8B30, CS = 0x91B9, R32UI = 0x8236, R32F = 0x822E, R16F = 0x822D, RGBA16F = 0x881A, UINT = 0x1405, REDI = 0x8D94 };
static void run(u32 p, int pass, u32 x, u32 y, u32 z) { glProgramUniform1i(p, 2, pass); glUseProgram(p); glDispatchCompute(x, y, z); glMemoryBarrier(~0u); }
void demo_main(void) {
  int ev[16], w, h, fr = 0, slow = 0, lo = 0; u32 t, t0, last = 0, cnt = 1 << 20; const u32 ones = ~0u, zero = 0;
  SDL_setenv("DBUS_SESSION_BUS_ADDRESS", "0", 0); // without a session bus libdbus would start dbus-launch
  SDL_Init(0x30); void *win = SDL_CreateWindow("MORPH", 0, 0, 1920, 1080, 0x1003); SDL_GL_CreateContext(win); SDL_ShowCursor(0);
  u32 b[4], tx[10], fb[3], pp[3], ab;
  glCreateBuffers(1, &ab); glNamedBufferStorage(ab, ASAMP * 24L, 0, 0); glBindBufferBase(0x90D2, 0, ab);
  u32 p = prog(CS, synth_glsl); for (int i = 0; i < 3; i++) run(p, i, ASAMP / 64, 1, 1);
  glGetNamedBufferSubData(ab, 0, sizeof pcm, pcm); glDeleteBuffers(1, &ab); SDL_OpenAudio(&spec, 0); SDL_QueueAudio(1, pcm, LEN * 48 * 8);
  u32 pr[8] = {prog(CS, sim_glsl), prog(CS, splat_glsl), prog(CS, vol_glsl), prog(VS, quadv_glsl), prog(FS, res_glsl), prog(VS, bokv_glsl), prog(FS, bokf_glsl), prog(FS, post_glsl)};
  glCreateProgramPipelines(3, pp); glUseProgramStages(pp[0], 1, pr[3]); glUseProgramStages(pp[0], 2, pr[4]); glUseProgramStages(pp[1], 1, pr[5]); glUseProgramStages(pp[1], 2, pr[6]); glUseProgramStages(pp[2], 1, pr[3]); glUseProgramStages(pp[2], 2, pr[7]);
  static const long bs[4] = {NMAX * 16L, NMAX * 16L, 1920 * 1080 * 16, 1 << 22}; glCreateBuffers(4, b); for (int i = 0; i < 4; i++) { glNamedBufferStorage(b[i], bs[i], 0, 0); glClearNamedBufferData(b[i], R32UI, REDI, UINT, &zero); glBindBufferBase(0x90D2, i, b[i]); }
  // 0 depth  1 shadow  2 height  3,4 hdr + history  5 bokeh   |  6 voxel counts  7 density  8 light
  static const u16 t2[6][4] = {{R32UI, 1920, 1080, 1}, {R32UI, 4096, 4096, 1}, {R16F, 1024, 1024, 1}, {RGBA16F, 1920, 1080, 9}, {RGBA16F, 1920, 1080, 9}, {RGBA16F, 960, 540, 1}};
  glCreateTextures(0xDE1, 6, tx); glCreateTextures(0x806F, 3, tx + 6); for (int i = 0; i < 6; i++) glTextureStorage2D(tx[i], t2[i][3], t2[i][0], t2[i][1], t2[i][2]);
  glTextureStorage3D(tx[6], 1, R32UI, 256, 256, 256); glTextureStorage3D(tx[7], 7, R16F, 256, 256, 256); glTextureStorage3D(tx[8], 1, R16F, 128, 128, 128);
  for (int i = 2; i < 9; i++) { if (i != 6) glTextureParameteri(tx[i], 0x2801, 0x2703); for (int k = 0x2802; k < 0x2804; k++) glTextureParameteri(tx[i], k, 0x812F); glTextureParameteri(tx[i], 0x8072, 0x812F); }
  static const u8 im[6] = {0, 1, 6, 2, 7, 8}; static const u16 imf[6] = {R32UI, R32UI, R32UI, R16F, R16F, R16F}; for (int i = 0; i < 6; i++) glBindImageTexture(i, tx[im[i]], 0, 1, 0, 0x88BA, imf[i]);
  glBindTextureUnit(0, tx[2]); glBindTextureUnit(1, tx[7]); glBindTextureUnit(2, tx[8]); glBindTextureUnit(5, tx[5]);
  glCreateFramebuffers(3, fb); for (int i = 0; i < 3; i++) glNamedFramebufferTexture(fb[i], 0x8CE0, tx[3 + i], 0);
  glEnable(0x8642); glEnable(0x8861); glBlendFunc(1, 1); // program point size, point sprites, additive
  SDL_PauseAudio(0); t0 = SDL_GetTicks();
  for (; (t = SDL_GetTicks() - t0) < LEN; fr++) {
    while (SDL_PollEvent(ev)) if (ev[0] == 0x100 || ev[0] == 0x300 && ev[5] == 27) goto done;
    // grain count ramps up to 16.7 million; slow (software) renderers get fewer grains and half the resolution
    // until frames are fast again
    u32 dt = t - last; last = t; if (dt < 45) { slow = lo = 0; if (fr > 2 && cnt < NMAX) cnt *= 2; } else if (++slow > 1) { if (dt > 200) lo = 1, cnt = 1 << 17; else if (cnt > 1 << 17) cnt /= 2; slow = 0; }
    for (int i = 0; i < 8; i++) { glProgramUniform1f(pr[i], 0, t * .001f); glProgramUniform1f(pr[i], 1, dt * .001f); glProgramUniform1ui(pr[i], 3, cnt); glProgramUniform1f(pr[i], 5, fr); glProgramUniform1i(pr[i], 6, lo); }
    u32 sub = dt / 34 + 1; if (sub > 24) sub = 24; glProgramUniform1f(pr[0], 1, dt * .001f / sub); for (u32 i = 0; i < sub; i++) run(pr[0], i, NMAX / 512, 1, 1);
    glClearNamedBufferData(b[3], R32UI, REDI, UINT, &zero); glClearTexImage(tx[1], 0, REDI, UINT, &ones); glClearTexImage(tx[6], 0, REDI, UINT, &zero);
    run(pr[1], 0, NMAX / 512, 1, 1); run(pr[2], 0, 32, 32, 256);
    for (int l = 1; l < 7; l++) { glBindImageTexture(4, tx[7], l, 1, 0, 0x88BA, R16F); run(pr[2], l + 2, (256 >> l) + 7 >> 3, (256 >> l) + 7 >> 3, 256 >> l); } glBindImageTexture(4, tx[7], 0, 1, 0, 0x88BA, R16F);
    run(pr[2], 1, 16, 16, 128); run(pr[2], 2, 128, 128, 1);
    glClearTexImage(tx[0], 0, REDI, UINT, &ones); glClearNamedBufferData(b[2], R32UI, REDI, UINT, &zero);
    run(pr[1], 1, NMAX / 512, 1, 1); run(pr[1], 2, NMAX / 512, 1, 1); glUseProgram(0);
    int c = fr & 1; glBindTextureUnit(4, tx[4 - c]); glBindFramebuffer(0x8D40, fb[c]); glViewport(0, 0, 1920 >> lo, 1080 >> lo); glBindProgramPipeline(pp[0]); glDrawArrays(5, 0, 4); glGenerateTextureMipmap(tx[3 + c]);
    glBindFramebuffer(0x8D40, fb[2]); glViewport(0, 0, 960, 540); glClear(0x4000); glEnable(0xBE2); glBindProgramPipeline(pp[1]); glDrawArrays(0, 0, 4096); glDisable(0xBE2);
    SDL_GL_GetDrawableSize(win, &w, &h); glBindFramebuffer(0x8D40, 0); glViewport(0, 0, w, h); glBindTextureUnit(3, tx[3 + c]); glProgramUniform2f(pr[7], 4, w, h); glBindProgramPipeline(pp[2]); glDrawArrays(5, 0, 4);
    SDL_GL_SwapWindow(win);
  }
done:
  SDL_Quit();
}
