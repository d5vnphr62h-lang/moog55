#ifndef M55_952_CTRL_H
#define M55_952_CTRL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define M55_952_MAX_HELD 32u

typedef enum {
    M55_MIDI_SRC_KBD27 = 0,
    M55_MIDI_SRC_USB = 1,
    M55_MIDI_SRC_BLE = 2,
    M55_MIDI_SRC_TRS = 3
} m55_midi_source_id_t;

typedef enum {
    M55_952_OFF = 0,
    M55_952_MONO_RETRIG = 1
} m55_952_mode_t;

typedef enum {
    M55_952_PRIO_LOW = 0,
    M55_952_PRIO_HIGH = 1,
    M55_952_PRIO_LAST = 2
} m55_952_priority_t;

typedef enum {
    M55_952_RETRIG_NONE = 0,
    M55_952_RETRIG_ANY_NEW_KEY = 1,
    M55_952_RETRIG_NEW_EXTREME = 2
} m55_952_retrig_rule_t;

typedef struct {
    uint8_t source_id;
    uint8_t channel;
    uint8_t note;
} m55_952_held_note_t;

typedef struct {
    m55_952_held_note_t held[M55_952_MAX_HELD];
    uint8_t held_count;
    uint8_t mode;
    uint8_t priority;
    uint8_t retrig_rule;
    uint8_t active_note;
    uint8_t gate;
    uint8_t trigger_rise;
} m55_952_ctrl_t;

typedef struct {
    uint8_t active_note;
    uint8_t gate;
    uint8_t trigger_rise;
    uint8_t held_count;
} m55_952_output_t;

/* Default config: OFF, LOW priority, ANY_NEW_KEY retrigger. */
void m55_952_ctrl_init(m55_952_ctrl_t *ctrl);
bool m55_952_ctrl_configure(m55_952_ctrl_t *ctrl,
                            m55_952_mode_t mode,
                            m55_952_priority_t priority,
                            m55_952_retrig_rule_t retrig_rule);

/* Note ownership key is the full (source_id, channel, note) tuple. */
bool m55_952_ctrl_note_on(m55_952_ctrl_t *ctrl,
                          m55_midi_source_id_t source_id,
                          uint8_t channel,
                          uint8_t note);
bool m55_952_ctrl_note_off(m55_952_ctrl_t *ctrl,
                           m55_midi_source_id_t source_id,
                           uint8_t channel,
                           uint8_t note);

/* CC123 uses release_channel; transport disconnect uses release_source. */
uint8_t m55_952_ctrl_release_channel(m55_952_ctrl_t *ctrl,
                                     m55_midi_source_id_t source_id,
                                     uint8_t channel);
uint8_t m55_952_ctrl_release_source(m55_952_ctrl_t *ctrl,
                                    m55_midi_source_id_t source_id);

/* Consume one event snapshot; trigger_rise is cleared after the snapshot. */
void m55_952_ctrl_take_output(m55_952_ctrl_t *ctrl, m55_952_output_t *out);

#ifdef __cplusplus
}
#endif
#endif
