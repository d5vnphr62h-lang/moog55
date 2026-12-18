/* 10-second, sample-by-sample reference trace for two independent 911 contours.
 * The JS counterpart uses the production AudioWorklet helper, not a copied implementation. */
#include "m55_911.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define SAMPLE_RATE 48000u
#define FRAME_COUNT (SAMPLE_RATE * 10u)

static bool gate_at(uint32_t frame)
{
    return frame < 115200u ||
           (frame >= 153600u && frame < 312000u) ||
           (frame >= 336000u && frame < 432000u);
}

static bool trigger_at(uint32_t frame)
{
    return frame < 48u ||
           (frame >= 196800u && frame < 196848u) ||
           (frame >= 350400u && frame < 350448u);
}

int main(void)
{
    const m55_911_params_t eg_a = {
        .delay_s = 0.007f, .attack_s = 0.120f, .decay_s = 0.350f,
        .sustain = 0.350f, .release_s = 0.650f
    };
    const m55_911_params_t eg_b = {
        .delay_s = 0.000f, .attack_s = 0.025f, .decay_s = 0.180f,
        .sustain = 0.720f, .release_s = 0.220f
    };
    m55_911_state_t a, b;
    const float dt = 1.0f / (float)SAMPLE_RATE;
    m55_911_init(&a);
    m55_911_init(&b);

    for (uint32_t frame = 0; frame < FRAME_COUNT; ++frame) {
        const bool gate = gate_at(frame);
        const bool trigger = trigger_at(frame);
        const float ya = m55_911_process(&a, &eg_a, gate, trigger, dt);
        const float yb = m55_911_process(&b, &eg_b, gate, trigger, dt);
        if (printf("%.9g %.9g\n", (double)ya, (double)yb) < 0) return 2;
    }
    return 0;
}
