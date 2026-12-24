// MorphDemo 16k "light" - host program.  All timing, cameras, geometry and sound live in the shaders.
typedef unsigned int u32; typedef unsigned char u8; typedef unsigned short u16;
#include "imports.h"
#include "shaders.h"
Imports I;
#define LEN 60000
#define ASAMP 2949120 /* samples per section of the audio buffer */
static float pcm[ASAMP * 2]; static int bounds[4096 * 4];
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
static const u16 tex[6][4] = {{1, 0x881A, 2048, 2048}, {1, 0x822E, 2048, 2048}, {10, 0x881A, 2048, 2048}, {11, 0x881A, 3840, 2160}, {1, 0x8CAC, 2048, 2048}, {1, 0x8CAC, 3840, 2160}};
enum { VS = 0x8B31, FS = 0x8B30, CS = 0x91B9 };
void demo_main(void) {
  int ev[16], w, h, mode = -1; u32 t, t0, last = 0, slow = 0; float sc = .25f; const float one[4] = {1, 1, 1, 60};
  SDL_setenv("DBUS_SESSION_BUS_ADDRESS", "0", 0); // without a session bus libdbus would start dbus-launch
  SDL_Init(0x30); void *win = SDL_CreateWindow("MORPH", 0, 0, 1920, 1080, 0x1003); SDL_GL_CreateContext(win); SDL_ShowCursor(0);
  // sound : two compute passes over one buffer (dry mix + send, then reverb and master)
  u32 p = prog(CS, synth_glsl); glUseProgram(p); glBindBufferBase(0x90D2, 0, 1); glBufferData(0x90D2, ASAMP * 24, 0, 0x88E8);
  for (int i = 0; i < 3; i++) { glProgramUniform1i(p, 2, i); glDispatchCompute(ASAMP / 64, 1, 1); glMemoryBarrier(~0u); }
  glGetBufferSubData(0x90D2, 0, sizeof pcm, pcm); SDL_OpenAudio(&spec, 0); SDL_QueueAudio(1, pcm, LEN * 48 * 8);
  // picture
  u32 pr[8] = {prog(CS, pat_glsl), prog(VS, shardv_glsl), prog(FS, shardf_glsl), prog(VS, quadv_glsl), prog(FS, scene_glsl), prog(FS, post_glsl), prog(VS, motev_glsl), prog(FS, motef_glsl)}, pp[4], tx[6], fb[2];
  static const u8 st[8] = {1, 2, 3, 4, 3, 5, 6, 7}; // shards, nave, post, dust
  glCreateProgramPipelines(4, pp); for (int i = 0; i < 8; i++) glUseProgramStages(pp[i / 2], 1 + (i & 1), pr[st[i]]);
  glCreateTextures(0xDE1, 6, tx); glCreateFramebuffers(2, fb);
  for (int i = 0; i < 6; i++) { glTextureStorage2D(tx[i], tex[i][0], tex[i][1], tex[i][2], tex[i][3]); glTextureParameteri(tx[i], 0x2801, 0x2703); if (i < 4) glBindTextureUnit(i, tx[i]); }
  for (int i = 0; i < 2; i++) { glBindImageTexture(i, tx[i], 0, 0, 0, 0x88B9, tex[i][1]); glNamedFramebufferTexture(fb[i], 0x8CE0, tx[2 + i], 0); glNamedFramebufferTexture(fb[i], 0x8D00, tx[4 + i], 0); }
  glBindBufferBase(0x90D2, 0, 2); 
  SDL_PauseAudio(0); t0 = SDL_GetTicks();
  while ((t = SDL_GetTicks() - t0) < LEN) {
    while (SDL_PollEvent(ev)) if (ev[0] == 0x100 || ev[0] == 0x300 && ev[5] == 27) goto done;
    // internal resolution : ramps up to 3840x2160 within a few frames, backs off on slow (software) renderers
    if (t - last < 40) { slow = 0; if ((sc *= 1.5f) > 1) sc = 1; } else if (++slow > 2 && sc > .15f) sc *= .7f, slow = 0; last = t;
    for (int i = 0; i < 8; i++) { glProgramUniform1f(pr[i], 0, t * .001f); glProgramUniform1f(pr[i], 3, sc); glProgramUniform2f(pr[i], 1, 3840 * sc, 2160 * sc); }
    int m = t > 45500; if (m != mode) { mode = m; for (int i = 0; i < 8192; i++) bounds[i] = i & 2 ? 0 : 9999; glBufferData(0x90D2, sizeof bounds, bounds, 0x88E8); glUseProgram(pr[0]); glDispatchCompute(256, 256, 1); glMemoryBarrier(~0u); glUseProgram(0); }
    glEnable(0xB71); // depth test
    // light map : every pane as seen from the sun
    glBindFramebuffer(0x8D40, fb[0]); glViewport(0, 0, 2048, 2048); glDepthMask(1); glDisable(0xBE2); glClearBufferfv(0x1800, 0, one); glClearBufferfv(0x1801, 0, one);
    glProgramUniform1i(pr[1], 2, 0); glProgramUniform1i(pr[2], 2, 0); glBindProgramPipeline(pp[0]); glDrawArraysInstanced(5, 0, 4, 2048); glGenerateTextureMipmap(tx[2]);
    // the nave, then the panes on top of it
    glBindFramebuffer(0x8D40, fb[1]); glViewport(0, 0, 3840 * sc, 2160 * sc); glClearBufferfv(0x1801, 0, one); glBindProgramPipeline(pp[1]); glDrawArraysInstanced(5, 0, 4, 1);
    glDepthMask(0); glEnable(0xBE2); glBlendFunc(1, 0x88F9); glProgramUniform1i(pr[1], 2, 1); glProgramUniform1i(pr[2], 2, 1); glBindProgramPipeline(pp[0]); glDrawArraysInstanced(5, 0, 4, 2048);
    glBindProgramPipeline(pp[3]); glDrawArraysInstanced(5, 0, 4, 30000); glDisable(0xBE2); glDisable(0xB71); glGenerateTextureMipmap(tx[3]);
    SDL_GL_GetDrawableSize(win, &w, &h); glBindFramebuffer(0x8D40, 0); glViewport(0, 0, w, h); glProgramUniform2f(pr[5], 1, w, h); glBindProgramPipeline(pp[2]); glDrawArraysInstanced(5, 0, 4, 1);
    SDL_GL_SwapWindow(win);
  }
done:
  SDL_Quit();
}
