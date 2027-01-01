#include "m55_legacy_adapter.h"
#include <stdio.h>

static const char *status_name(m55_legacy_route_status_t v) {
    switch (v) {
        case M55_LEGACY_ROUTE_DISABLED: return "DISABLED";
        case M55_LEGACY_ROUTE_INCOMPATIBLE: return "INCOMPATIBLE";
        case M55_LEGACY_ROUTE_ACTIVE: return "ACTIVE";
        default: return "UNKNOWN";
    }
}
static const char *scope_name(m55_legacy_scope_t v) {
    switch (v) {
        case M55_LEGACY_SCOPE_NONE: return "NONE";
        case M55_LEGACY_SCOPE_GLOBAL: return "GLOBAL";
        case M55_LEGACY_SCOPE_PER_VOICE: return "PER_VOICE";
        default: return "UNKNOWN";
    }
}
static const char *tap_name(m55_legacy_source_tap_t v) {
    switch (v) {
        case M55_LEGACY_TAP_NONE: return "NONE";
        case M55_LEGACY_TAP_PER_VOICE_PREVIOUS_OSCILLATOR_SAMPLE: return "PER_VOICE_PREVIOUS_OSCILLATOR_SAMPLE";
        case M55_LEGACY_TAP_GLOBAL_CURRENT_FRAME_LFO: return "GLOBAL_CURRENT_FRAME_LFO";
        case M55_LEGACY_TAP_PER_VOICE_CURRENT_ENVELOPE: return "PER_VOICE_CURRENT_ENVELOPE";
        case M55_LEGACY_TAP_GLOBAL_VOICE0_PRE_UPDATE_ENVELOPE: return "GLOBAL_VOICE0_PRE_UPDATE_ENVELOPE";
        case M55_LEGACY_TAP_GLOBAL_SHARED_CURRENT_FRAME_NOISE: return "GLOBAL_SHARED_CURRENT_FRAME_NOISE";
        case M55_LEGACY_TAP_PER_VOICE_PREVIOUS_VCF_SAMPLE: return "PER_VOICE_PREVIOUS_VCF_SAMPLE";
        case M55_LEGACY_TAP_GLOBAL_VOICE0_PREVIOUS_VCF_SAMPLE: return "GLOBAL_VOICE0_PREVIOUS_VCF_SAMPLE";
        case M55_LEGACY_TAP_PER_VOICE_TRIGGER_0_OR_1: return "PER_VOICE_TRIGGER_0_OR_1";
        case M55_LEGACY_TAP_GLOBAL_VOICE0_TRIGGER_BEFORE_DECREMENT: return "GLOBAL_VOICE0_TRIGGER_BEFORE_DECREMENT";
        case M55_LEGACY_TAP_GLOBAL_EXTERNAL_INPUT: return "GLOBAL_EXTERNAL_INPUT";
        case M55_LEGACY_TAP_GLOBAL_PREVIOUS_FRAME_LFO: return "GLOBAL_PREVIOUS_FRAME_LFO";
        case M55_LEGACY_TAP_GLOBAL_VOICE0_PREVIOUS_OSCILLATOR_SAMPLE: return "GLOBAL_VOICE0_PREVIOUS_OSCILLATOR_SAMPLE";
        default: return "UNKNOWN";
    }
}
static const char *transform_name(m55_legacy_destination_transform_t v) {
    switch (v) {
        case M55_LEGACY_TRANSFORM_NONE: return "NONE";
        case M55_LEGACY_TRANSFORM_CV_OCTAVES: return "CV_OCTAVES";
        case M55_LEGACY_TRANSFORM_LIN_FM_HZ: return "LIN_FM_HZ";
        case M55_LEGACY_TRANSFORM_PWM_DELTA: return "PWM_DELTA";
        case M55_LEGACY_TRANSFORM_VCF_CUTOFF_OCTAVES: return "VCF_CUTOFF_OCTAVES";
        case M55_LEGACY_TRANSFORM_VCA_GAIN_ADD: return "VCA_GAIN_ADD";
        case M55_LEGACY_TRANSFORM_LFO_RATE_HZ: return "LFO_RATE_HZ";
        default: return "UNKNOWN";
    }
}

int main(void) {
    unsigned count;
    while (scanf("%u", &count) == 1) {
        m55_patch_t patch = {0};
        m55_legacy_route_plan_t plan;
        patch.cable_count = (uint8_t)count;
        for (unsigned i = 0; i < count; ++i) {
            unsigned src, dst, type, enabled;
            float amount;
            if (scanf("%u %u %u %f %u", &src, &dst, &type, &amount, &enabled) != 5) return 2;
            if (i < M55_MAX_CABLES) {
                patch.cables[i].src = (uint8_t)src;
                patch.cables[i].dst = (uint8_t)dst;
                patch.cables[i].sig_type = (m55_sig_type_t)type;
                patch.cables[i].amount = amount;
                patch.cables[i].enabled = enabled != 0u;
            }
        }
        if (!m55_legacy_adapter_build_plan(&patch, &plan)) return 3;
        printf("%u %u\n", plan.record_count, plan.active_count);
        for (uint8_t i = 0; i < plan.record_count; ++i) {
            const m55_legacy_route_record_t *r = &plan.records[i];
            printf("%u %u %u %d %.9g %u %s %s %s %s %s\n",
                   r->original_cable_index, r->src, r->dst, (int)r->sig_type,
                   (double)r->amount, r->enabled ? 1u : 0u,
                   status_name(r->status), scope_name(r->source_scope),
                   scope_name(r->evaluation_scope), tap_name(r->source_tap),
                   transform_name(r->destination_transform));
        }
    }
    return ferror(stdin) ? 4 : 0;
}
