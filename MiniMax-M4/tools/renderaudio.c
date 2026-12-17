/* tools/renderaudio.c -- offline audio render for verification.
 *
 * Runs the production's synthesizer for the whole timeline in the same 1024
 * frame blocks the real audio callback uses and writes a 16 bit WAV file.
 * It also reports the true (pre-clamp) peak level and the RMS of the mix.
 *
 *   renderaudio <out.wav> [seconds]
 */
#include "../src/common/morph_gl.h"
#include "../src/common/morph_demo.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

int main(int argc, char **argv)
{
    const char *path;
    double dur, peak = 0.0, sumsq = 0.0;
    long total, pos, i, clipped = 0;
    float block[1024 * 2];
    FILE *fp;
    short *pcm;

    if (argc < 2) { fprintf(stderr, "usage: renderaudio <out.wav> [seconds]\n"); return 1; }
    path = argv[1];
    dur = argc > 2 ? atof(argv[2]) : demo_duration();
    total = (long)(dur * 48000.0);
    pcm = malloc(sizeof(short) * (size_t)total * 2);
    if (!pcm) return 1;

    pos = 0;
    while (pos < total) {
        int n = (int)(total - pos);
        if (n > 1024) n = 1024;
        demo_audio(block, n, (double)pos / 48000.0);
        for (i = 0; i < n * 2; i++) {
            float v = block[i];
            double a = v < 0.0f ? -(double)v : (double)v;
            if (a > peak) peak = a;
            if (a >= 1.0) clipped++;
            sumsq += (double)v * (double)v;
            if (v > 1.0f) v = 1.0f;
            if (v < -1.0f) v = -1.0f;
            pcm[pos * 2 + i] = (short)(v * 32767.0f);
        }
        pos += n;
    }

    fp = fopen(path, "wb");
    if (!fp) { fprintf(stderr, "cannot write %s\n", path); return 1; }
    {
        unsigned int data = (unsigned int)(total * 4), riff = data + 36, fmt = 16, sr = 48000,
                     br = 48000 * 4, fmtid = 1, ch = 2, bits = 16, balign = 4;
        fwrite("RIFF", 1, 4, fp); fwrite(&riff, 4, 1, fp); fwrite("WAVEfmt ", 1, 8, fp);
        fwrite(&fmt, 4, 1, fp); fwrite(&fmtid, 2, 1, fp); fwrite(&ch, 2, 1, fp);
        fwrite(&sr, 4, 1, fp); fwrite(&br, 4, 1, fp); fwrite(&balign, 2, 1, fp);
        fwrite(&bits, 2, 1, fp); fwrite("data", 1, 4, fp); fwrite(&data, 4, 1, fp);
        fwrite(pcm, 2, (size_t)total * 2, fp);
    }
    fclose(fp);
    fprintf(stderr, "renderaudio: %s  %.2f s  %ld frames  peak=%.4f rms=%.4f clipped=%ld/%ld\n",
            path, (double)total / 48000.0, total, peak,
            sqrt(sumsq / (double)(total * 2)), clipped, total * 2);
    return 0;
}
