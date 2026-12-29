#ifndef M55_952_CTRL_H
#define M55_952_CTRL_H

#include <stdbool.h>
#include <stdint.h>
#include "../m55_dsp.h"

/*
 * Runtime priority selector. The app's note_owners[128][12] remains the
 * authoritative source/owner table; this helper receives only accepted
 * owner transitions and tracks per-pitch reference counts/order.
 */
typedef struct {
    uint8_t owner_count[128];
    uint32_t note_order[128];
    uint32_t next_order;
    uint16_t held_owner_count;
    m55_952_mode_t mode;
    m55_952_priority_t priority;
    m55_952_retrig_rule_t retrig_rule;
    uint8_t active_note;
    uint8_t gate;
    uint8_t trigger_rise;
} m55_952_ctrl_t;

typedef struct {
    uint8_t active_note;
    uint8_t gate;
    uint8_t trigger_rise;
    uint16_t held_owner_count;
} m55_952_output_t;

void m55_952_ctrl_init(m55_952_ctrl_t *ctrl);
void m55_952_ctrl_reset(m55_952_ctrl_t *ctrl);
bool m55_952_ctrl_configure(m55_952_ctrl_t *ctrl,
                            m55_952_mode_t mode,
                            m55_952_priority_t priority,
                            m55_952_retrig_rule_t retrig_rule);

/* Call once per accepted owner transition in the app's authoritative table. */
bool m55_952_ctrl_note_on(m55_952_ctrl_t *ctrl, uint8_t note);
bool m55_952_ctrl_note_off(m55_952_ctrl_t *ctrl, uint8_t note);

/* Consume one event snapshot; trigger_rise is cleared after the snapshot. */
void m55_952_ctrl_take_output(m55_952_ctrl_t *ctrl, m55_952_output_t *out);

#endif
