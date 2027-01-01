#ifndef M55_LEGACY_ADAPTER_H
#define M55_LEGACY_ADAPTER_H

#include "m55_dsp.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    M55_LEGACY_ROUTE_DISABLED = 0,
    M55_LEGACY_ROUTE_INCOMPATIBLE,
    M55_LEGACY_ROUTE_ACTIVE
} m55_legacy_route_status_t;

typedef enum {
    M55_LEGACY_SCOPE_NONE = 0,
    M55_LEGACY_SCOPE_GLOBAL,
    M55_LEGACY_SCOPE_PER_VOICE
} m55_legacy_scope_t;

typedef enum {
    M55_LEGACY_TAP_NONE = 0,
    M55_LEGACY_TAP_PER_VOICE_PREVIOUS_OSCILLATOR_SAMPLE,
    M55_LEGACY_TAP_GLOBAL_CURRENT_FRAME_LFO,
    M55_LEGACY_TAP_PER_VOICE_CURRENT_ENVELOPE,
    M55_LEGACY_TAP_GLOBAL_VOICE0_PRE_UPDATE_ENVELOPE,
    M55_LEGACY_TAP_GLOBAL_SHARED_CURRENT_FRAME_NOISE,
    M55_LEGACY_TAP_PER_VOICE_PREVIOUS_VCF_SAMPLE,
    M55_LEGACY_TAP_GLOBAL_VOICE0_PREVIOUS_VCF_SAMPLE,
    M55_LEGACY_TAP_PER_VOICE_TRIGGER_0_OR_1,
    M55_LEGACY_TAP_GLOBAL_VOICE0_TRIGGER_BEFORE_DECREMENT,
    M55_LEGACY_TAP_GLOBAL_EXTERNAL_INPUT,
    M55_LEGACY_TAP_GLOBAL_PREVIOUS_FRAME_LFO,
    M55_LEGACY_TAP_GLOBAL_VOICE0_PREVIOUS_OSCILLATOR_SAMPLE
} m55_legacy_source_tap_t;

typedef enum {
    M55_LEGACY_TRANSFORM_NONE = 0,
    M55_LEGACY_TRANSFORM_CV_OCTAVES,
    M55_LEGACY_TRANSFORM_LIN_FM_HZ,
    M55_LEGACY_TRANSFORM_PWM_DELTA,
    M55_LEGACY_TRANSFORM_VCF_CUTOFF_OCTAVES,
    M55_LEGACY_TRANSFORM_VCA_GAIN_ADD,
    M55_LEGACY_TRANSFORM_LFO_RATE_HZ
} m55_legacy_destination_transform_t;

typedef struct {
    uint8_t original_cable_index;
    uint8_t src;
    uint8_t dst;
    m55_sig_type_t sig_type;
    float amount;
    bool enabled;
    m55_legacy_route_status_t status;
    m55_legacy_scope_t source_scope;
    m55_legacy_scope_t evaluation_scope;
    m55_legacy_source_tap_t source_tap;
    m55_legacy_destination_transform_t destination_transform;
} m55_legacy_route_record_t;

typedef struct {
    uint8_t record_count;
    uint8_t active_count;
    m55_legacy_route_record_t records[M55_MAX_CABLES];
} m55_legacy_route_plan_t;

typedef struct {
    float cv_octaves[3];
    float fm_hz[3];
    float pwm_delta[3];
    float cutoff_mod_octaves;
    float gain_mod;
    float lfo_rate_mod_hz;
} m55_legacy_modulation_accumulator_t;

/*
 * Build a bounded metadata-only sidecar from the first M55_MAX_CABLES patch
 * records. This does not alter the patch, evaluate modulation or render audio.
 * Original cable indices and stable input order are retained.
 */
bool m55_legacy_adapter_build_plan(const m55_patch_t *patch,
                                   m55_legacy_route_plan_t *plan);

/*
 * Add one already-resolved legacy source sample to its destination accumulator.
 * This reproduces the legacy per-route scaling only; it does not fetch taps,
 * render audio, apply final destination clamps or mutate the engine.
 * fm_index is required for LIN_FM_HZ routes and may be NULL otherwise.
 */
bool m55_legacy_adapter_accumulate(const m55_legacy_route_record_t *route,
                                   float source_sample,
                                   const float fm_index[3],
                                   m55_legacy_modulation_accumulator_t *accumulator);

#ifdef __cplusplus
}
#endif

#endif
