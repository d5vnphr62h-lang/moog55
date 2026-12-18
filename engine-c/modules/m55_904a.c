#include "m55_904a.h"

#include <math.h>
#include <stddef.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static float clamp_finite(float x, float lo, float hi, float fallback) {
    if (!isfinite(x)) return fallback;
    if (x < lo) return lo;
    if (x > hi) return hi;
    return x;
}

void m55_904a_init(m55_904a_state_t *state) {
    if (!state) return;
    state->stage[0] = state->stage[1] = state->stage[2] = state->stage[3] = 0.0f;
    state->feedback_prev = state->input_prev = state->output_prev = 0.0f;
}

float m55_904a_process(m55_904a_state_t *state, float input, float cutoff_hz,
                       float resonance, float sample_rate_hz, bool calibrated) {
    if (!state || !isfinite(sample_rate_hz) || sample_rate_hz < 1000.0f) return 0.0f;
    const float internal_rate = sample_rate_hz * 2.0f;
    /* Explicit integrator: keep g <= 0.7 or the stages saturate at low sample rates. */
    /* Calibrated coefficient puts the real -6 dB/pole corner on the label. */
    const float fc_max = calibrated ? fminf(0.45f * internal_rate, -logf(1.0f - 0.7f) * internal_rate / (2.0f * (float)M_PI))
                                    : fminf(0.45f * internal_rate, (internal_rate / (float)M_PI) * atanf(0.7f));
    const float fc = clamp_finite(cutoff_hz, 20.0f, fc_max, 1000.0f);
    const float g = calibrated ? 1.0f - expf(-2.0f * (float)M_PI * fc / internal_rate)
                               : tanf((float)M_PI * fc / internal_rate);
    const float k = calibrated ? clamp_finite(resonance * 4.5f, 0.0f, 4.6f, 0.0f)
                               : clamp_finite(resonance * 3.85f, 0.0f, 3.85f, 0.0f);
    const float x[2] = { 0.5f * (state->input_prev + input), input };
    float y[2] = { 0.0f, 0.0f };
    for (int j = 0; j < 2; ++j) {
        const float u = tanhf(clamp_finite(x[j] - k * state->feedback_prev, -4.0f, 4.0f, 0.0f));
        float a = state->stage[0] + g * (u - tanhf(state->stage[0]));
        state->stage[0] = clamp_finite(a, -2.0f, 2.0f, 0.0f);
        for (int i = 1; i < 4; ++i) {
            a = state->stage[i] + g * (tanhf(state->stage[i - 1]) - tanhf(state->stage[i]));
            state->stage[i] = clamp_finite(a, -2.0f, 2.0f, 0.0f);
        }
        state->feedback_prev = state->stage[3];
        y[j] = state->stage[3];
    }
    state->input_prev = input;
    state->output_prev = 0.5f * (y[0] + y[1]);
    return state->output_prev;
}
