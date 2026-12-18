/* Target math compatibility: the FM-1 float-only FPU has no linked libm.
 * The pinned fm1-base fastmath implementation is also used by the host build. */
#pragma once
#include <math.h>
#include "fastmath.h"

static inline float m55_target_fmodf(float x, float y)
{
    if (y == 0.0f)
        return 0.0f;
    const float q = x / y;
    const float whole = q < 0.0f ? -fm_floorf(-q) : fm_floorf(q);
    return x - whole * y;
}

static inline float m55_target_atanf(float x)
{
    const float sign = x < 0.0f ? -1.0f : 1.0f;
    float a = fm_fabsf(x);
    if (a > 1.0f)
        return sign * (0.5f * FM_PI - m55_target_atanf(1.0f / a));
    if (a > 0.5f) {
        const float z = (a - 1.0f) / (a + 1.0f);
        const float z2 = z * z;
        const float z4 = z2 * z2;
        return sign * (0.25f * FM_PI + z * (1.0f + z2 * (-0.3333333333f + z2 * (0.2f - z2 * 0.1428571429f))));
    }
    {
        const float z = a * a;
        const float p = 1.0f + z * (-0.3333333333f + z * (0.2f + z * (-0.1428571429f + z * (0.1111111111f - z * 0.0909090909f))));
        return sign * a * p;
    }
}

#undef isfinite
#define isfinite(x) __builtin_isfinite(x)
#define sinf fm_sinf
#define cosf fm_cosf
#define tanf fm_tanf
#define tanhf fm_tanhf
#define expf fm_expf
#define exp2f fm_exp2f
#define logf fm_logf
#define powf fm_powf
#define sqrtf fm_sqrtf
#define fabsf fm_fabsf
#define fmodf m55_target_fmodf
#define floorf fm_floorf
#define fminf fm_minf
#define fmaxf fm_maxf
#define atanf m55_target_atanf
