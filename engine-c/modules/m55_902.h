#ifndef M55_902_H
#define M55_902_H
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Functional VCA model inspired by the Moog 902. Not a circuit-level clone. */
typedef enum { M55_902_LINEAR=0, M55_902_EXPONENTIAL=1 } m55_902_response_t;
typedef struct { float gain; float control; float floor_gain; m55_902_response_t response; } m55_902_t;
void m55_902_init(m55_902_t *vca, m55_902_response_t response);
void m55_902_set_control(m55_902_t *vca, float control);
void m55_902_set_response(m55_902_t *vca, m55_902_response_t response);
/* Envelope/control is 0..1. floor_gain is a small closed-state floor for
 * exponential response; default 0.0001. Output is input * effective gain. */
float m55_902_process_sample(m55_902_t *vca, float input, float envelope);
#ifdef __cplusplus
}
#endif
#endif
