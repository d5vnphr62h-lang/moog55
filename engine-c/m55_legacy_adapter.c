#include "m55_legacy_adapter.h"
#include <math.h>
#include <string.h>

static float sanitize_amount(float amount) {
    if (!isfinite(amount)) return 0.0f;
    if (amount < -1.0f) return -1.0f;
    if (amount > 1.0f) return 1.0f;
    return amount;
}

static bool source_is_voice(uint8_t src) {
    return src == M55_SRC_VCO1_OUT || src == M55_SRC_VCO2_OUT ||
           src == M55_SRC_VCO3_OUT || src == M55_SRC_EG1_OUT ||
           src == M55_SRC_VCF_OUT || src == M55_SRC_TRIG1;
}

static m55_legacy_source_tap_t source_tap_for(uint8_t src, uint8_t dst) {
    if (dst == M55_DST_LFO_RATE) {
        switch (src) {
            case M55_SRC_VCO1_OUT:
            case M55_SRC_VCO2_OUT:
            case M55_SRC_VCO3_OUT:
                return M55_LEGACY_TAP_GLOBAL_VOICE0_PREVIOUS_OSCILLATOR_SAMPLE;
            case M55_SRC_LFO_OUT: return M55_LEGACY_TAP_GLOBAL_PREVIOUS_FRAME_LFO;
            case M55_SRC_EG1_OUT: return M55_LEGACY_TAP_GLOBAL_VOICE0_PRE_UPDATE_ENVELOPE;
            case M55_SRC_VCF_OUT: return M55_LEGACY_TAP_GLOBAL_VOICE0_PREVIOUS_VCF_SAMPLE;
            case M55_SRC_TRIG1: return M55_LEGACY_TAP_GLOBAL_VOICE0_TRIGGER_BEFORE_DECREMENT;
            case M55_SRC_EXT1:
            case M55_SRC_EXT2: return M55_LEGACY_TAP_GLOBAL_EXTERNAL_INPUT;
            default: return M55_LEGACY_TAP_NONE;
        }
    }

    switch (src) {
        case M55_SRC_VCO1_OUT:
        case M55_SRC_VCO2_OUT:
        case M55_SRC_VCO3_OUT: return M55_LEGACY_TAP_PER_VOICE_PREVIOUS_OSCILLATOR_SAMPLE;
        case M55_SRC_LFO_OUT: return M55_LEGACY_TAP_GLOBAL_CURRENT_FRAME_LFO;
        case M55_SRC_EG1_OUT: return M55_LEGACY_TAP_PER_VOICE_CURRENT_ENVELOPE;
        case M55_SRC_NOISE: return M55_LEGACY_TAP_GLOBAL_SHARED_CURRENT_FRAME_NOISE;
        case M55_SRC_VCF_OUT: return M55_LEGACY_TAP_PER_VOICE_PREVIOUS_VCF_SAMPLE;
        case M55_SRC_TRIG1: return M55_LEGACY_TAP_PER_VOICE_TRIGGER_0_OR_1;
        case M55_SRC_EXT1:
        case M55_SRC_EXT2: return M55_LEGACY_TAP_GLOBAL_EXTERNAL_INPUT;
        default: return M55_LEGACY_TAP_NONE;
    }
}

static m55_legacy_destination_transform_t transform_for(uint8_t dst) {
    switch (dst) {
        case M55_DST_VCO1_1V_OCT:
        case M55_DST_VCO2_1V_OCT:
        case M55_DST_VCO3_1V_OCT: return M55_LEGACY_TRANSFORM_CV_OCTAVES;
        case M55_DST_VCO1_LIN_FM:
        case M55_DST_VCO2_LIN_FM: return M55_LEGACY_TRANSFORM_LIN_FM_HZ;
        case M55_DST_VCO1_PWM:
        case M55_DST_VCO2_PWM:
        case M55_DST_VCO3_PWM: return M55_LEGACY_TRANSFORM_PWM_DELTA;
        case M55_DST_VCF_CUTOFF: return M55_LEGACY_TRANSFORM_VCF_CUTOFF_OCTAVES;
        case M55_DST_VCA_GAIN: return M55_LEGACY_TRANSFORM_VCA_GAIN_ADD;
        case M55_DST_LFO_RATE: return M55_LEGACY_TRANSFORM_LFO_RATE_HZ;
        default: return M55_LEGACY_TRANSFORM_NONE;
    }
}

bool m55_legacy_adapter_build_plan(const m55_patch_t *patch,
                                   m55_legacy_route_plan_t *plan) {
    if (!patch || !plan) return false;
    memset(plan, 0, sizeof(*plan));

    uint8_t count = patch->cable_count;
    if (count > M55_MAX_CABLES) count = M55_MAX_CABLES;
    plan->record_count = count;

    for (uint8_t i = 0; i < count; ++i) {
        const m55_cable_t *cable = &patch->cables[i];
        m55_legacy_route_record_t *record = &plan->records[i];
        record->original_cable_index = i;
        record->src = cable->src;
        record->dst = cable->dst;
        record->sig_type = cable->sig_type;
        record->amount = sanitize_amount(cable->amount);
        record->enabled = cable->enabled;

        if (!cable->enabled) {
            record->status = M55_LEGACY_ROUTE_DISABLED;
            continue;
        }
        if (!m55_cable_compatible(cable->src, cable->dst, cable->sig_type)) {
            record->status = M55_LEGACY_ROUTE_INCOMPATIBLE;
            continue;
        }

        record->status = M55_LEGACY_ROUTE_ACTIVE;
        record->evaluation_scope = cable->dst == M55_DST_LFO_RATE
            ? M55_LEGACY_SCOPE_GLOBAL : M55_LEGACY_SCOPE_PER_VOICE;
        record->source_scope = cable->dst == M55_DST_LFO_RATE || !source_is_voice(cable->src)
            ? M55_LEGACY_SCOPE_GLOBAL : M55_LEGACY_SCOPE_PER_VOICE;
        record->source_tap = source_tap_for(cable->src, cable->dst);
        record->destination_transform = transform_for(cable->dst);
        ++plan->active_count;
    }
    return true;
}
