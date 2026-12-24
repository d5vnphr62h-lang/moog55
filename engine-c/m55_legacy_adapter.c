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


static int oscillator_index_for_destination(uint8_t dst, uint8_t first) {
    if (dst < first || dst > (uint8_t)(first + 2u)) return -1;
    return (int)(dst - first);
}

static float clamp_route_source_for_lfo_rate(float source) {
    if (!isfinite(source)) return 0.0f;
    if (source < -1.25f) return -1.25f;
    if (source > 1.25f) return 1.25f;
    return source;
}

bool m55_legacy_adapter_accumulate(const m55_legacy_route_record_t *route,
                                   float source_sample,
                                   const float fm_index[3],
                                   m55_legacy_modulation_accumulator_t *accumulator) {
    if (!route || !accumulator || route->status != M55_LEGACY_ROUTE_ACTIVE) return false;

    const float amount = sanitize_amount(route->amount);
    if (route->destination_transform == M55_LEGACY_TRANSFORM_CV_OCTAVES) {
        const int i = route->dst == M55_DST_VCO1_1V_OCT ? 0 :
                      route->dst == M55_DST_VCO2_1V_OCT ? 1 :
                      route->dst == M55_DST_VCO3_1V_OCT ? 2 : -1;
        if (i < 0) return false;
        accumulator->cv_octaves[i] += source_sample * amount;
        return true;
    }
    if (route->destination_transform == M55_LEGACY_TRANSFORM_LIN_FM_HZ) {
        const int i = route->dst == M55_DST_VCO1_LIN_FM ? 0 :
                      route->dst == M55_DST_VCO2_LIN_FM ? 1 : -1;
        if (i < 0 || !fm_index) return false;
        const float value = source_sample * amount;
        accumulator->fm_hz[i] += value * fm_index[i] * M55_LIN_FM_MAX_HZ;
        return true;
    }
    if (route->destination_transform == M55_LEGACY_TRANSFORM_PWM_DELTA) {
        const int i = route->dst == M55_DST_VCO1_PWM ? 0 :
                      route->dst == M55_DST_VCO2_PWM ? 1 :
                      route->dst == M55_DST_VCO3_PWM ? 2 : -1;
        if (i < 0) return false;
        accumulator->pwm_delta[i] += (source_sample * amount) * 0.45f;
        return true;
    }
    if (route->destination_transform == M55_LEGACY_TRANSFORM_VCF_CUTOFF_OCTAVES) {
        if (route->dst != M55_DST_VCF_CUTOFF) return false;
        accumulator->cutoff_mod_octaves += (source_sample * amount) * M55_VCF_MOD_OCTAVES;
        return true;
    }
    if (route->destination_transform == M55_LEGACY_TRANSFORM_VCA_GAIN_ADD) {
        if (route->dst != M55_DST_VCA_GAIN) return false;
        accumulator->gain_mod += source_sample * amount;
        return true;
    }
    if (route->destination_transform == M55_LEGACY_TRANSFORM_LFO_RATE_HZ) {
        if (route->dst != M55_DST_LFO_RATE) return false;
        accumulator->lfo_rate_mod_hz +=
            clamp_route_source_for_lfo_rate(source_sample) * amount * 4.0f;
        return true;
    }
    return false;
}
