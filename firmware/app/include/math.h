/* SPDX-License-Identifier: MPL-2.0
 * Minimal freestanding math header for the FM-1 target.
 * The M55 target math adapter supplies its own fastmath mapping.
 */
#ifndef M55_FM1_MATH_H
#define M55_FM1_MATH_H
#ifdef PLAT_HOST
#include_next <math.h>
#else
#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif
/* Prototypes needed by freestanding C translation units. These are declarations,
 * not a promise that libm is linked. M55 calls are mapped by target_math.h. */
float sinf(float);
float cosf(float);
float tanf(float);
float tanhf(float);
float expf(float);
float exp2f(float);
float logf(float);
float powf(float, float);
float sqrtf(float);
float fabsf(float);
float fmodf(float, float);
float floorf(float);
float fminf(float, float);
float fmaxf(float, float);
float atanf(float);
#endif
#endif
