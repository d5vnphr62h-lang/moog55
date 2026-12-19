#ifndef M55_904A_H
#define M55_904A_H
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    float stage[4];
    float feedback_prev;
    float input_prev;
    float output_prev;
} m55_904a_state_t;

void m55_904a_reset(m55_904a_state_t *state);

/* Four-pole 904A-inspired ladder step. The implementation preserves the
 * engine's existing 2x oversampling, nonlinear stage saturation and both
 * calibrated (D5) and legacy coefficient paths. State is caller-owned. */
float m55_904a_process(m55_904a_state_t *state,
                       float input,
                       float cutoff_hz,
                       float resonance,
                       float sample_rate,
                       bool calibrated);

#ifdef __cplusplus
}
#endif
#endif
