#ifndef MORPH_SCORE_H
#define MORPH_SCORE_H

#include <stdint.h>

enum { SAMPLE_RATE = 48000, DURATION_SECONDS = 60 };
void prepare_score(void);
void play_score(void *data, uint8_t *stream, int bytes);

#endif
