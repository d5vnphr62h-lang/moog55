/* Minimal freestanding math header for the FM-1 target.
 * M55 math calls are mapped to fm1-base fastmath.h by target_math.h. */
#ifndef M55_FM1_MATH_H
#define M55_FM1_MATH_H
#if defined(__STDC_HOSTED__) && __STDC_HOSTED__
#include_next <math.h>
#else
#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif
#endif
#endif
