#include "m55_952_ctrl.h"

#include <string.h>

static uint8_t select_note(const m55_952_ctrl_t *ctrl)
{
    uint8_t note, selected = ctrl->active_note;
    uint32_t selected_order = 0u;
    int found = 0;
    for (note = 0u; note < 128u; ++note) {
        if (!ctrl->owner_count[note]) continue;
        if (!found) {
            selected = note;
            selected_order = ctrl->note_order[note];
            found = 1;
            continue;
        }
        if (ctrl->priority == M55_952_PRIO_LOW && note < selected)
            selected = note;
        else if (ctrl->priority == M55_952_PRIO_HIGH && note > selected)
            selected = note;
        else if (ctrl->priority == M55_952_PRIO_LAST &&
                 ctrl->note_order[note] > selected_order) {
            selected = note;
            selected_order = ctrl->note_order[note];
        }
    }
    return selected;
}

static void refresh_output(m55_952_ctrl_t *ctrl)
{
    ctrl->gate = (uint8_t)(ctrl->held_owner_count != 0u);
    if (ctrl->gate) ctrl->active_note = select_note(ctrl);
}

void m55_952_ctrl_init(m55_952_ctrl_t *ctrl)
{
    if (!ctrl) return;
    memset(ctrl, 0, sizeof(*ctrl));
    ctrl->mode = M55_952_OFF;
    ctrl->priority = M55_952_PRIO_LOW;
    ctrl->retrig_rule = M55_952_RETRIG_ANY_NEW_KEY;
}

void m55_952_ctrl_reset(m55_952_ctrl_t *ctrl)
{
    if (!ctrl) return;
    memset(ctrl->owner_count, 0, sizeof ctrl->owner_count);
    memset(ctrl->note_order, 0, sizeof ctrl->note_order);
    ctrl->next_order = 0u;
    ctrl->held_owner_count = 0u;
    ctrl->active_note = 0u;
    ctrl->gate = 0u;
    ctrl->trigger_rise = 0u;
}

bool m55_952_ctrl_configure(m55_952_ctrl_t *ctrl,
                            m55_952_mode_t mode,
                            m55_952_priority_t priority,
                            m55_952_retrig_rule_t retrig_rule)
{
    if (!ctrl || (mode != M55_952_OFF && mode != M55_952_MONO_RETRIG && mode != M55_952_DUO) ||
        priority < M55_952_PRIO_LOW || priority > M55_952_PRIO_LAST ||
        retrig_rule < M55_952_RETRIG_NONE || retrig_rule > M55_952_RETRIG_NEW_EXTREME)
        return false;
    ctrl->mode = mode;
    ctrl->priority = priority;
    ctrl->retrig_rule = retrig_rule;
    ctrl->trigger_rise = 0u;
    if (mode == M55_952_OFF) m55_952_ctrl_reset(ctrl);
    else refresh_output(ctrl);
    return true;
}

bool m55_952_ctrl_note_on(m55_952_ctrl_t *ctrl, uint8_t note)
{
    uint8_t i, low = 127u, high = 0u;
    const uint8_t was_gated = ctrl ? ctrl->gate : 0u;
    int is_extreme = 0;
    if (!ctrl || note > 127u) return false;
    if (ctrl->mode == M55_952_OFF) return true;
    if (ctrl->owner_count[note] >= 96u || ctrl->held_owner_count >= 12288u)
        return false;
    if (ctrl->owner_count[note] != 0u) {
        ++ctrl->owner_count[note];
        ++ctrl->held_owner_count;
        return true; /* same pitch, additional owner: no new-key trigger */
    }
    for (i = 0u; i < 128u; ++i) {
        if (!ctrl->owner_count[i]) continue;
        if (i < low) low = i;
        if (i > high) high = i;
    }
    if (was_gated) is_extreme = note < low || note > high;
    if (was_gated && ctrl->retrig_rule == M55_952_RETRIG_ANY_NEW_KEY)
        ctrl->trigger_rise = 1u;
    else if (was_gated && ctrl->retrig_rule == M55_952_RETRIG_NEW_EXTREME && is_extreme)
        ctrl->trigger_rise = 1u;

    if (++ctrl->next_order == 0u) {
        /* Extremely long-running wrap: renumber active pitches in current
         * order without allocating or changing their relative ordering. */
        uint32_t rank = 0u;
        for (i = 0u; i < 128u; ++i)
            if (ctrl->owner_count[i]) ctrl->note_order[i] = ++rank;
        ctrl->next_order = rank + 1u;
    }
    ctrl->owner_count[note] = 1u;
    ctrl->note_order[note] = ctrl->next_order;
    ++ctrl->held_owner_count;
    refresh_output(ctrl);
    return true;
}

bool m55_952_ctrl_note_off(m55_952_ctrl_t *ctrl, uint8_t note)
{
    if (!ctrl || note > 127u) return false;
    if (ctrl->mode == M55_952_OFF) return true;
    if (!ctrl->owner_count[note] || !ctrl->held_owner_count) return false;
    --ctrl->owner_count[note];
    --ctrl->held_owner_count;
    if (!ctrl->owner_count[note]) ctrl->note_order[note] = 0u;
    refresh_output(ctrl);
    return true;
}

void m55_952_ctrl_take_output(m55_952_ctrl_t *ctrl, m55_952_output_t *out)
{
    if (!ctrl || !out) return;
    out->active_note = ctrl->active_note;
    out->gate = ctrl->gate;
    out->trigger_rise = ctrl->trigger_rise;
    out->held_owner_count = ctrl->held_owner_count;
    ctrl->trigger_rise = 0u;
}
