#include "m55_952_ctrl.h"

#include <string.h>

static int valid_source(m55_midi_source_id_t source)
{
    return source >= M55_MIDI_SRC_KBD27 && source <= M55_MIDI_SRC_TRS;
}

static int find_note(const m55_952_ctrl_t *ctrl, uint8_t source,
                     uint8_t channel, uint8_t note)
{
    uint8_t i;
    for (i = 0; i < ctrl->held_count; ++i) {
        const m55_952_held_note_t *held = &ctrl->held[i];
        if (held->source_id == source && held->channel == channel &&
            held->note == note) return (int)i;
    }
    return -1;
}

static uint8_t select_note(const m55_952_ctrl_t *ctrl)
{
    uint8_t selected, i;
    if (!ctrl->held_count) return ctrl->active_note;
    selected = ctrl->held[0].note;
    if (ctrl->priority == M55_952_PRIO_LAST)
        return ctrl->held[ctrl->held_count - 1u].note;
    for (i = 1; i < ctrl->held_count; ++i) {
        const uint8_t note = ctrl->held[i].note;
        if (ctrl->priority == M55_952_PRIO_LOW && note < selected)
            selected = note;
        else if (ctrl->priority == M55_952_PRIO_HIGH && note > selected)
            selected = note;
    }
    return selected;
}

static void refresh_output(m55_952_ctrl_t *ctrl)
{
    ctrl->gate = (uint8_t)(ctrl->held_count != 0u);
    if (ctrl->held_count) ctrl->active_note = select_note(ctrl);
}

static uint8_t remove_matching(m55_952_ctrl_t *ctrl, uint8_t source,
                               int channel, int note)
{
    uint8_t read, write = 0u, removed = 0u;
    for (read = 0; read < ctrl->held_count; ++read) {
        const m55_952_held_note_t item = ctrl->held[read];
        const int match = item.source_id == source &&
            (channel < 0 || item.channel == (uint8_t)channel) &&
            (note < 0 || item.note == (uint8_t)note);
        if (match) {
            ++removed;
        } else {
            if (write != read) ctrl->held[write] = item;
            ++write;
        }
    }
    ctrl->held_count = write;
    refresh_output(ctrl);
    return removed;
}

void m55_952_ctrl_init(m55_952_ctrl_t *ctrl)
{
    if (!ctrl) return;
    memset(ctrl, 0, sizeof(*ctrl));
    ctrl->mode = M55_952_OFF;
    ctrl->priority = M55_952_PRIO_LOW;
    ctrl->retrig_rule = M55_952_RETRIG_ANY_NEW_KEY;
}

bool m55_952_ctrl_configure(m55_952_ctrl_t *ctrl,
                            m55_952_mode_t mode,
                            m55_952_priority_t priority,
                            m55_952_retrig_rule_t retrig_rule)
{
    if (!ctrl || (mode != M55_952_OFF && mode != M55_952_MONO_RETRIG) ||
        priority < M55_952_PRIO_LOW || priority > M55_952_PRIO_LAST ||
        retrig_rule < M55_952_RETRIG_NONE || retrig_rule > M55_952_RETRIG_NEW_EXTREME)
        return false;
    ctrl->mode = (uint8_t)mode;
    ctrl->priority = (uint8_t)priority;
    ctrl->retrig_rule = (uint8_t)retrig_rule;
    ctrl->trigger_rise = 0u;
    if (mode == M55_952_OFF) {
        ctrl->held_count = 0u;
        ctrl->gate = 0u;
        ctrl->trigger_rise = 0u;
    } else {
        refresh_output(ctrl);
    }
    return true;
}

bool m55_952_ctrl_note_on(m55_952_ctrl_t *ctrl,
                          m55_midi_source_id_t source_id,
                          uint8_t channel, uint8_t note)
{
    uint8_t i, low, high;
    const uint8_t was_gated = ctrl ? ctrl->gate : 0u;
    int is_extreme = 0;
    if (!ctrl || !valid_source(source_id) || channel > 15u || note > 127u)
        return false;
    if (ctrl->mode == M55_952_OFF) return true;
    if (find_note(ctrl, (uint8_t)source_id, channel, note) >= 0) return true;
    if (ctrl->held_count >= M55_952_MAX_HELD) return false;

    if (ctrl->held_count) {
        low = high = ctrl->held[0].note;
        for (i = 1; i < ctrl->held_count; ++i) {
            if (ctrl->held[i].note < low) low = ctrl->held[i].note;
            if (ctrl->held[i].note > high) high = ctrl->held[i].note;
        }
        is_extreme = note < low || note > high;
    }
    if (was_gated && ctrl->retrig_rule == M55_952_RETRIG_ANY_NEW_KEY)
        ctrl->trigger_rise = 1u;
    else if (was_gated && ctrl->retrig_rule == M55_952_RETRIG_NEW_EXTREME && is_extreme)
        ctrl->trigger_rise = 1u;

    ctrl->held[ctrl->held_count].source_id = (uint8_t)source_id;
    ctrl->held[ctrl->held_count].channel = channel;
    ctrl->held[ctrl->held_count].note = note;
    ++ctrl->held_count;
    refresh_output(ctrl);
    return true;
}

bool m55_952_ctrl_note_off(m55_952_ctrl_t *ctrl,
                           m55_midi_source_id_t source_id,
                           uint8_t channel, uint8_t note)
{
    if (!ctrl || !valid_source(source_id) || channel > 15u || note > 127u)
        return false;
    if (ctrl->mode == M55_952_OFF) return true;
    (void)remove_matching(ctrl, (uint8_t)source_id, channel, note);
    return true;
}

uint8_t m55_952_ctrl_release_channel(m55_952_ctrl_t *ctrl,
                                     m55_midi_source_id_t source_id,
                                     uint8_t channel)
{
    if (!ctrl || !valid_source(source_id) || channel > 15u) return 0u;
    if (ctrl->mode == M55_952_OFF) return 0u;
    return remove_matching(ctrl, (uint8_t)source_id, channel, -1);
}

uint8_t m55_952_ctrl_release_source(m55_952_ctrl_t *ctrl,
                                    m55_midi_source_id_t source_id)
{
    if (!ctrl || !valid_source(source_id)) return 0u;
    if (ctrl->mode == M55_952_OFF) return 0u;
    return remove_matching(ctrl, (uint8_t)source_id, -1, -1);
}

void m55_952_ctrl_take_output(m55_952_ctrl_t *ctrl, m55_952_output_t *out)
{
    if (!ctrl || !out) return;
    out->active_note = ctrl->active_note;
    out->gate = ctrl->gate;
    out->trigger_rise = ctrl->trigger_rise;
    out->held_count = ctrl->held_count;
    ctrl->trigger_rise = 0u;
}
