#ifndef M55_904A_H
#define M55_904A_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Stateful 4-pole resonant low-pass approximation representing the 904A signal block. */
typedef struct {
    float stage[4];
    float feedback_prev;
    float input_prev;
    float output_prev;
} m55_904a_state_t;

void m55_904a_init(m55_904a_state_t *state);
float m55_904a_process(m55_904a_state_t *state, float input, float cutoff_hz,
                       float resonance, float sample_rate_hz, bool calibrated);

#ifdef __cplusplus
}
#endif

#endif
