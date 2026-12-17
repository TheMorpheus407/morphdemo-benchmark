/* demo64k.c -- renderer of the 64k production "MORPH / LATTICE".
 *
 * Passes per frame:
 *   1. scene.frag  -> HDR target A (full resolution)
 *   2. blur.frag   -> bright pass + 1/4 downsample, then vertical blur
 *   3. blur.frag   -> 1/16 downsample, then vertical blur
 *   4. post.frag   -> bloom, chromatic aberration, tone map, grain, fade
 *
 * The sync uniforms are derived from score64k.h, the score the synthesizer
 * plays, so every kick, snare, ping and arpeggio note has a visible effect.
 */
#include "morph_rt.h"
#include "morph_incbin.h"
#include "morph_math.h"
#include "score64k.h"

MORPH_INCBIN(scene_src, "shaders/scene.frag")
MORPH_INCBIN(blur_src, "shaders/blur.frag")
MORPH_INCBIN(post_src, "shaders/post.frag")
extern const char scene_src[], blur_src[], post_src[];

static GLuint p_scene, p_blur, p_post, vao;
static GLint s_R, s_T, s_ORD, s_K, s_KA, s_S, s_H, s_IMP, s_RISE, s_BEAT, s_CH, s_PING, s_ARP;
static GLint b_T, b_UVS, b_DIR, b_TH;
static GLint q_A, q_B, q_C, q_R, q_T, q_K, q_IMP, q_FADE;

/* render targets: 0 = scene (full), 1,2 = bloom level 1, 3,4 = bloom level 2 */
static GLuint fbo[5], tex[5];
static int tw, th, rw[5], rh[5];

/* --------------------------------------------------------------- sync ----- */
typedef struct {
    float ord, k, ka, s, h, imp, rise, beat, ch, fade;
    float ping[16];
    float arp[16];
} sync_t;

static void sync_at(float t, sync_t *y)
{
    int step = (int)(t / S64_STEP_SEC);
    int i, np = 0, na = 0;

    y->ord  = s64_order(t);
    y->beat = s64_fract(t / (float)S64_BEAT_SEC);
    y->ch   = (float)s64_chord_index(step >> 4);
    y->fade = s64_master(t);
    y->rise = s64_riser(t);
    y->k = 0.0f; y->ka = 1.0f; y->s = 0.0f; y->h = 0.0f; y->imp = 0.0f;
    for (i = 0; i < 16; i++) { y->ping[i] = 0.0f; y->arp[i] = 0.0f; }

    for (i = step; i >= 0 && i > step - 48; i--) {
        float age = t - (float)i * (float)S64_STEP_SEC;
        float v;
        int note, open;
        if (age < 0.0f) continue;
        if (y->k == 0.0f) {
            v = s64_kick(i);
            if (v > 0.0f) { y->k = v * expf(-age / S64_K_TAU); y->ka = age; }
        }
        if (y->s == 0.0f) {
            v = s64_snare(i);
            if (v > 0.0f) y->s = v * expf(-age / S64_S_TAU);
        }
        if (y->h == 0.0f) {
            v = s64_hat(i, &open);
            if (v > 0.0f) y->h = v * expf(-age / (open ? S64_OH_TAU : S64_H_TAU));
        }
        if (y->imp == 0.0f && s64_impact(i)) y->imp = expf(-age / S64_IMP_TAU);
        if (na < 4 && age < 1.2f) {
            note = s64_arp(i);
            if (note >= 0) {
                y->arp[4 * na + 0] = (float)(note - 62) / 24.0f;
                y->arp[4 * na + 1] = age;
                y->arp[4 * na + 2] = 1.0f;
                y->arp[4 * na + 3] = 0.0f;
                na++;
            }
        }
        if (np < 4 && age < 1.6f && s64_ping(i, &note)) {
            y->ping[4 * np + 0] = (s64_hashf(i * 13 + 1) - 0.5f) * 1.55f;
            y->ping[4 * np + 1] = (s64_hashf(i * 17 + 5) - 0.5f) * 0.85f;
            y->ping[4 * np + 2] = age;
            y->ping[4 * np + 3] = (float)note;
            np++;
        }
    }
}

/* ------------------------------------------------------------- targets ---- */
static void make_target(int i, int w, int h)
{
    rw[i] = w; rh[i] = h;
    glBindTexture(GL_TEXTURE_2D, tex[i]);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, w, h, 0, GL_RGBA, GL_FLOAT, 0);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo[i]);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex[i], 0);
}

static void resize_targets(int w, int h)
{
    int i;
    tw = w; th = h;
    for (i = 0; i < 5; i++) {
        if (!tex[i]) { glGenTextures(1, &tex[i]); glGenFramebuffers(1, &fbo[i]); }
    }
    make_target(0, w, h);
    make_target(1, w / 4 > 0 ? w / 4 : 1, h / 4 > 0 ? h / 4 : 1);
    make_target(2, w / 4 > 0 ? w / 4 : 1, h / 4 > 0 ? h / 4 : 1);
    make_target(3, w / 16 > 0 ? w / 16 : 1, h / 16 > 0 ? h / 16 : 1);
    make_target(4, w / 16 > 0 ? w / 16 : 1, h / 16 > 0 ? h / 16 : 1);
}

static void blur_pass(int src, int dst, float dx, float dy, float th)
{
    glBindFramebuffer(GL_FRAMEBUFFER, fbo[dst]);
    glViewport(0, 0, rw[dst], rh[dst]);
    glBindTexture(GL_TEXTURE_2D, tex[src]);
    glUniform2f(b_UVS, 1.0f / (float)rw[dst], 1.0f / (float)rh[dst]);
    glUniform2f(b_DIR, dx, dy);
    glUniform1f(b_TH, th);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}

/* ---------------------------------------------------------------- init ---- */
void demo_init(int w, int h)
{
    p_scene = morph_fullscreen_program(scene_src);
    p_blur  = morph_fullscreen_program(blur_src);
    p_post  = morph_fullscreen_program(post_src);

    s_R    = morph_uniform(p_scene, "R");
    s_T    = morph_uniform(p_scene, "T");
    s_ORD  = morph_uniform(p_scene, "ORD");
    s_K    = morph_uniform(p_scene, "K");
    s_KA   = morph_uniform(p_scene, "KA");
    s_S    = morph_uniform(p_scene, "S");
    s_H    = morph_uniform(p_scene, "H");
    s_IMP  = morph_uniform(p_scene, "IMP");
    s_RISE = morph_uniform(p_scene, "RISE");
    s_BEAT = morph_uniform(p_scene, "BEAT");
    s_CH   = morph_uniform(p_scene, "CH");
    s_PING = morph_uniform(p_scene, "PING[0]");
    s_ARP  = morph_uniform(p_scene, "ARP[0]");

    b_T   = morph_uniform(p_blur, "T");
    b_UVS = morph_uniform(p_blur, "UVS");
    b_DIR = morph_uniform(p_blur, "DIR");
    b_TH  = morph_uniform(p_blur, "TH");

    q_A    = morph_uniform(p_post, "A");
    q_B    = morph_uniform(p_post, "B");
    q_C    = morph_uniform(p_post, "C");
    q_R    = morph_uniform(p_post, "R");
    q_T    = morph_uniform(p_post, "T");
    q_K    = morph_uniform(p_post, "K");
    q_IMP  = morph_uniform(p_post, "IMP");
    q_FADE = morph_uniform(p_post, "FADE");

    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glDisable(GL_BLEND);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    tw = th = 0;
    resize_targets(w, h);
}

/* --------------------------------------------------------------- frame ---- */
void demo_frame(float t, int w, int h)
{
    sync_t y;

    if (w != tw || h != th) resize_targets(w, h);
    sync_at(t, &y);

    glBindVertexArray(vao);

    /* 1. scene */
    glBindFramebuffer(GL_FRAMEBUFFER, fbo[0]);
    glViewport(0, 0, tw, th);
    glUseProgram(p_scene);
    glUniform2f(s_R, (float)tw, (float)th);
    glUniform1f(s_T, t);
    glUniform1f(s_ORD, y.ord);
    glUniform1f(s_K, y.k);
    glUniform1f(s_KA, y.ka);
    glUniform1f(s_S, y.s);
    glUniform1f(s_H, y.h);
    glUniform1f(s_IMP, y.imp);
    glUniform1f(s_RISE, y.rise);
    glUniform1f(s_BEAT, y.beat);
    glUniform1f(s_CH, y.ch);
    glUniform4fv(s_PING, 4, y.ping);
    glUniform4fv(s_ARP, 4, y.arp);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    /* 2. bloom chain */
    glUseProgram(p_blur);
    glActiveTexture(GL_TEXTURE0);
    glUniform1i(b_T, 0);
    blur_pass(0, 1, 2.0f / (float)tw, 0.0f, 0.30f);
    blur_pass(1, 2, 0.0f, 4.0f / (float)th, 0.0f);
    blur_pass(2, 3, 8.0f / (float)tw, 0.0f, 0.0f);
    blur_pass(3, 4, 0.0f, 16.0f / (float)th, 0.0f);

    /* 3. composite */
    glBindFramebuffer(GL_FRAMEBUFFER, demo_target_fb);
    glViewport(0, 0, tw, th);
    glUseProgram(p_post);
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, tex[0]); glUniform1i(q_A, 0);
    glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, tex[2]); glUniform1i(q_B, 1);
    glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, tex[4]); glUniform1i(q_C, 2);
    glUniform2f(q_R, (float)tw, (float)th);
    glUniform1f(q_T, t);
    glUniform1f(q_K, y.k);
    glUniform1f(q_IMP, y.imp);
    glUniform1f(q_FADE, y.fade);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glActiveTexture(GL_TEXTURE0);
}

double demo_duration(void) { return S64_DUR; }
const char *demo_title(void) { return "MORPH"; }
