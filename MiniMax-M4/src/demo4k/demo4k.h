/* demo4k.h -- interface of the 4k production.
 *
 * The real-time executable uses the minimal entry points below.  The offline
 * verification tools (tools/capture.c, tools/renderaudio.c, tools/fpsprobe.c)
 * expect the shared morph_demo.h interface instead, so demo4k.c also provides
 * thin wrappers for them when it is built with -DCAPTURE_NO_SDL.
 */
#ifndef DEMO4K_H
#define DEMO4K_H
#define S4_RATE 48000
#define S4_STEP 5625
#define S4_BAR 90000

/* Create the GL program; the picture is resolution independent. */
void demo4k_init(void);

/* Render the frame that belongs to timeline time t (seconds). */
void demo4k_frame(float t);

/* Synthesize nframes interleaved stereo floats starting at sample off. */
void demo4k_audio(float *o, int n, int off);

#endif
