/* demo16k.h -- interface of the 16k production "MORPH / SYNCHRONY".
 *
 * The real-time executable uses the minimal entry points below.  The offline
 * verification tools (tools/capture.c, tools/renderaudio.c, tools/fpsprobe.c)
 * expect the shared morph_demo.h interface instead, so demo16k.c also provides
 * thin wrappers for them when it is built with -DCAPTURE_NO_SDL.
 */
#ifndef DEMO16K_H
#define DEMO16K_H
#define S16_RATE 48000
#define S16_STEP 5625
#define S16_BAR  90000

/* Create the programs and the render targets for a tw x th framebuffer;
 * the composite pass draws into the framebuffer target (0 = the window). */
void demo16k_init(int tw, int th, unsigned int target);

/* Render the frame that belongs to timeline time t (seconds). */
void demo16k_frame(float t);

/* Synthesize nframes interleaved stereo floats starting at sample off. */
void demo16k_audio(float *o, int n, int off);

#endif
