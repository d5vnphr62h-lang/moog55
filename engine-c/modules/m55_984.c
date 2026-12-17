#include "m55_984.h"
#include <math.h>

static float finite_gain(float value) {
    if (!isfinite(value)) return 0.0f;
    if (value < 0.0f) return 0.0f;
    if (value > 2.0f) return 2.0f;
    return value;
}

void m55_984_init(m55_984_t *mixer) {
    if (!mixer) return;
    for (size_t i = 0; i < M55_984_INPUTS; ++i) {
        mixer->channel[i].level = 1.0f;
        mixer->channel[i].inverted = false;
        mixer->channel[i].enabled = true;
    }
}

void m55_984_set_channel(m55_984_t *mixer, size_t channel,
                         float level, bool inverted, bool enabled) {
    if (!mixer || channel >= M55_984_INPUTS) return;
    mixer->channel[channel].level = finite_gain(level);
    mixer->channel[channel].inverted = inverted;
    mixer->channel[channel].enabled = enabled;
}

float m55_984_process_sample(const m55_984_t *mixer,
                             const float input[M55_984_INPUTS]) {
    if (!mixer || !input) return 0.0f;
    float sum = 0.0f;
    for (size_t i = 0; i < M55_984_INPUTS; ++i) {
        const m55_984_channel_t *channel = &mixer->channel[i];
        const float sample = input[i];
        if (!channel->enabled || !isfinite(sample)) continue;
        const float polarity = channel->inverted ? -1.0f : 1.0f;
        sum += sample * finite_gain(channel->level) * polarity;
    }
    return isfinite(sum) ? sum : 0.0f;
}
