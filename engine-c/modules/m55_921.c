#include "m55_921.h"
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static float finite_clamp(float x, float lo, float hi, float fallback)
{
    if (!isfinite(x)) return fallback;
    return x < lo ? lo : (x > hi ? hi : x);
}

static float wrap_phase(float x)
{
    if (!isfinite(x)) return 0.0f;
    x = fmodf(x, 1.0f);
    return x < 0.0f ? x + 1.0f : x;
}

static float poly_blep(float t, float dt)
{
    if (!(dt > 1.0e-6f) || !isfinite(dt)) return 0.0f;
    if (t < dt) {
        t /= dt;
        return t + t - t * t - 1.0f;
    }
    if (t > 1.0f - dt) {
        t = (t - 1.0f) / dt;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
}

/* Four-sample band-limiting (cubic B-spline kernel), step height 2. */
static float blep4(float t, float dt)
{
    if (!(dt > 1.0e-6f) || dt > 0.24f) return poly_blep(t, dt);
    float x, r;
    if (t < 2.0f * dt) {
        x = t / dt;
        r = x < 1.0f
            ? -(0.5f - 2.0f * x / 3.0f + x * x * x / 3.0f - x * x * x * x / 8.0f)
            : -powf(2.0f - x, 4.0f) / 24.0f;
    } else if (t > 1.0f - 2.0f * dt) {
        x = (t - 1.0f) / dt;
        r = x > -1.0f
            ? 0.5f + 2.0f * x / 3.0f - x * x * x / 3.0f - x * x * x * x / 8.0f
            : powf(x + 2.0f, 4.0f) / 24.0f;
    } else {
        return 0.0f;
    }
    return 2.0f * r;
}

/* Residual of a unit-slope kink, in samples; even in x. */
static float blamp4(float t, float dt)
{
    float x;
    if (t < 2.0f * dt) x = t / dt;
    else if (t > 1.0f - 2.0f * dt) x = (1.0f - t) / dt;
    else return 0.0f;

    if (x < 1.0f)
        return 7.0f / 30.0f - x / 2.0f + x * x / 3.0f
             - x * x * x * x / 12.0f + x * x * x * x * x / 40.0f;
    return 4.0f / 15.0f - 2.0f * x / 3.0f + 2.0f * x * x / 3.0f
         - x * x * x / 3.0f + x * x * x * x / 12.0f
         - x * x * x * x * x / 120.0f;
}

float m55_921_process(float phase, float phase_step, uint8_t waveform,
                      float pulse_width, bool high_quality)
{
    const float p = wrap_phase(phase);
    const float dt = finite_clamp(phase_step, 0.0f, 0.49f, 0.0f);
    const float pw = finite_clamp(pulse_width, 0.05f, 0.95f, 0.5f);

    switch (waveform) {
        case M55_921_SINE:
            return sinf(2.0f * (float)M_PI * p);

        case M55_921_TRIANGLE: {
            float y = 1.0f - 4.0f * fabsf(p - 0.5f);
            if (high_quality && dt > 1.0e-6f && dt <= 0.24f)
                y += 8.0f * dt * (blamp4(p, dt) - blamp4(wrap_phase(p + 0.5f), dt));
            return y;
        }

        case M55_921_SAW:
            return finite_clamp(2.0f * p - 1.0f
                - (high_quality ? blep4(p, dt) : poly_blep(p, dt)),
                -1.25f, 1.25f, 0.0f);

        case M55_921_PULSE: {
            float y = p < pw ? 1.0f : -1.0f;
            y += high_quality ? blep4(p, dt) : poly_blep(p, dt);
            y -= high_quality
                ? blep4(wrap_phase(p + 1.0f - pw), dt)
                : poly_blep(wrap_phase(p + 1.0f - pw), dt);
            return finite_clamp(y, -1.25f, 1.25f, 0.0f);
        }

        default:
            return 0.0f;
    }
}
