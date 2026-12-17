/* morph_demo.h -- interface implemented by each MorphDemo production.
 *
 * The same three entry points are used by the real-time executable
 * (src/common/morph_rt.c) and by the offline verification tools
 * (tools/capture.c, tools/renderaudio.c), so what is verified offline is
 * exactly what runs on screen.
 */
#ifndef MORPH_DEMO_H
#define MORPH_DEMO_H

/* Create GL resources (programs, textures, framebuffers) for a w x h target. */
void demo_init(int w, int h);

/* Render the frame of the production that belongs to timeline time t (seconds). */
void demo_frame(float t, int w, int h);

/* Synthesize nframes interleaved stereo float samples (-1..1) that belong to
 * timeline time t (seconds).  Called from the audio device thread. */
void demo_audio(float *out, int nframes, double t);

/* Total length of the production in seconds. */
double demo_duration(void);

/* Window title. */
const char *demo_title(void);

/* Framebuffer the final pass of demo_frame() draws into (0 = the window).
 * The capture tool points this at an off-screen target. */
extern unsigned int demo_target_fb;

#endif
