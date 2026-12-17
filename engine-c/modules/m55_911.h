#ifndef M55_911_H
#define M55_911_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* A configurable digital contour model for a Moog 911-inspired envelope.
 * The stages are explicit and independently testable. This is not a claim
 * of transistor-level or exact historical circuit emulation.
 *
 * One instance is one independent envelope lane. Instantiate two per voice
 * when separate filter and VCA contours are required.
 */
typedef enum {
    M55_911_IDLE = 0,
    M55_911_INITIAL_DELAY,
    M55_911_RISE,
    M55_911_DECAY,
    M55_911_SUSTAIN,
    M55_911_FINAL_DECAY
} m55_911_stage_t;

typedef struct {
    float initial_delay_s;
    float rise_s;
    float decay_s;
    float sustain_level;
    float final_decay_s;
} m55_911_params_t;

typedef struct {
    float sample_rate;
    float level;
    float segment_start;
    float segment_elapsed;
    bool previous_trigger;
    bool gate;
    m55_911_stage_t stage;
} m55_911_t;

void m55_911_init(m55_911_t *eg, float sample_rate);
void m55_911_reset(m55_911_t *eg);
/* Trigger is edge-sensitive; gate is level-sensitive. A rising trigger
 * restarts the contour. A falling gate enters FINAL_DECAY. */
float m55_911_process(m55_911_t *eg, const m55_911_params_t *params,
                      bool gate, bool trigger);
m55_911_stage_t m55_911_stage(const m55_911_t *eg);

#ifdef __cplusplus
}
#endif
#endif
