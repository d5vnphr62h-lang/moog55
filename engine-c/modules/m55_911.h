#ifndef M55_911_H
#define M55_911_H
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    M55_911_IDLE = 0,
    M55_911_DELAY,
    M55_911_ATTACK,
    M55_911_DECAY,
    M55_911_SUSTAIN,
    M55_911_RELEASE
} m55_911_stage_t;

typedef struct {
    float delay_s;
    float attack_s;
    float decay_s;
    float sustain;
    float release_s;
} m55_911_params_t;

typedef struct {
    float level;
    float segment_start;
    float release_start;
    double elapsed_s;
    m55_911_stage_t stage;
    bool gate_prev;
    bool trigger_prev;
} m55_911_state_t;

void m55_911_init(m55_911_state_t *state);
/* One sample per call. A rising gate starts a contour; a rising trigger retriggers
   while gate is high. Gate-off enters release. Durations are bounded to 0..10 s. */
float m55_911_process(m55_911_state_t *state,
                      const m55_911_params_t *params,
                      bool gate,
                      bool trigger,
                      float dt_s);

#ifdef __cplusplus
}
#endif
#endif
