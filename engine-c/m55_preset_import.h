#ifndef M55_PRESET_IMPORT_H
#define M55_PRESET_IMPORT_H

#include "m55_dsp.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Typed, parser-independent boundary for an offline preset importer.
 * JSON parsing and metadata/aux conversion are deliberately outside the DSP. */
typedef struct {
    const char *name;
    bool poly;
    int octave;
    float master;
    int wave[3];
    float base_hz[3], fine_cents[3], pulse_width[3], fm_index[3], mix[3];
    float noise_mix;
    int noise_mode;
    float lfo_hz;
    int lfo_wave;
    float lfo_pitch, lfo_amp;
    float attack, decay, sustain, release;
    float cutoff, resonance;
    bool vca_exponential;
    float vca_gain, glide;
    int env_model;
    m55_911_params_t eg_a, eg_b;
    uint8_t cable_count;
    m55_cable_t cables[M55_MAX_CABLES];
} m55_preset_dsp_input_t;

typedef enum {
    M55_PRESET_IMPORT_OK = 0,
    M55_PRESET_IMPORT_NULL,
    M55_PRESET_IMPORT_NAME,
    M55_PRESET_IMPORT_ENUM,
    M55_PRESET_IMPORT_RANGE,
    M55_PRESET_IMPORT_NONFINITE,
    M55_PRESET_IMPORT_CABLE_COUNT,
    M55_PRESET_IMPORT_CABLE_INVALID,
    M55_PRESET_IMPORT_CABLE_DUPLICATE
} m55_preset_import_result_t;

/* Strict conversion. On any error, *out remains byte-for-byte unchanged.
 * The caller supplies a base patch so firmware-specific 952 defaults remain
 * explicit rather than being silently invented by the importer. */
m55_preset_import_result_t m55_preset_import_dsp(
    const m55_preset_dsp_input_t *input,
    const m55_patch_t *base,
    m55_patch_t *out);

#ifdef __cplusplus
}
#endif
#endif
