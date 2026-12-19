#include "m55_904a.h"
#include <math.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static float clamp_finite(float x, float lo, float hi, float fallback)
{
    if (!isfinite(x)) return fallback;
    return x < lo ? lo : (x > hi ? hi : x);
}

void m55_904a_reset(m55_904a_state_t *state)
{
    if (state) memset(state, 0, sizeof(*state));
}

float m55_904a_process(m55_904a_state_t *s, float input, float cutoff,
                       float resonance, float sample_rate, bool calibrated)
{
    if (!s) return 0.0f;
    const float fs = (isfinite(sample_rate) && sample_rate > 1000.0f && sample_rate <= 192000.0f)
        ? sample_rate : 48000.0f;
    const float internal_rate = fs * 2.0f;
    /* Keep g <= 0.7 or the four stages can become unstable at high cutoff. */
    const float fc_max = calibrated
        ? fminf(0.45f * internal_rate, -logf(1.0f - 0.7f) * internal_rate / (2.0f * (float)M_PI))
        : fminf(0.45f * internal_rate, (internal_rate / (float)M_PI) * atanf(0.7f));
    const float fc = clamp_finite(cutoff, 20.0f, fc_max, 1000.0f);
    const float g = calibrated
        ? 1.0f - expf(-2.0f * (float)M_PI * fc / internal_rate)
        : tanf((float)M_PI * fc / internal_rate);
    const float k = calibrated
        ? clamp_finite(resonance * 4.5f, 0.0f, 4.6f, 0.0f)
        : clamp_finite(resonance * 3.85f, 0.0f, 3.85f, 0.0f);
    const float x[2] = { 0.5f * (s->input_prev + input), input };
    float y[2] = { 0.0f, 0.0f };
    for (int j = 0; j < 2; ++j) {
        const float u = tanhf(clamp_finite(x[j] - k * s->feedback_prev, -4.0f, 4.0f, 0.0f));
        float a = s->stage[0] + g * (u - tanhf(s->stage[0]));
        s->stage[0] = clamp_finite(a, -2.0f, 2.0f, 0.0f);
        for (int i = 1; i < 4; ++i) {
            a = s->stage[i] + g * (tanhf(s->stage[i - 1]) - tanhf(s->stage[i]));
            s->stage[i] = clamp_finite(a, -2.0f, 2.0f, 0.0f);
        }
        s->feedback_prev = s->stage[3];
        y[j] = s->stage[3];
    }
    s->input_prev = input;
    s->output_prev = 0.5f * (y[0] + y[1]);
    return s->output_prev;
}
