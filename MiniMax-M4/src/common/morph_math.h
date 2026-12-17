/* morph_math.h -- the handful of libm entry points used by the 16k and 64k
 * productions (declared here so that no system headers are required). */
#ifndef MORPH_MATH_H
#define MORPH_MATH_H

float sinf(float);
float cosf(float);
float expf(float);
float logf(float);
float powf(float, float);
float sqrtf(float);
float fabsf(float);
float floorf(float);
float fmodf(float, float);
float tanhf(float);
float atan2f(float, float);

#endif
