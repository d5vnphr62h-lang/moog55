#include "m55_preset_import.h"
#include "m55_17_presets_native_generated.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static m55_preset_dsp_input_t valid_input(void)
{
    m55_preset_dsp_input_t in;
    memset(&in, 0, sizeof in);
    in.name = "IMPORT TEST";
    in.poly = true;
    in.master = 0.75f;
    for (unsigned i = 0; i < 3; ++i) {
        in.wave[i] = (int)i;
        in.base_hz[i] = 440.0f;
        in.pulse_width[i] = 0.5f;
        in.mix[i] = i == 0 ? 0.7f : 0.0f;
    }
    in.noise_mode = M55_NOISE_WHITE;
    in.lfo_hz = 5.0f;
    in.attack = 0.01f; in.decay = 0.2f; in.sustain = 0.7f; in.release = 0.3f;
    in.cutoff = 1200.0f; in.resonance = 0.2f;
    in.vca_gain = 0.8f; in.env_model = M55_ENV_MODEL_LEGACY_ADSR;
    in.eg_a = (m55_911_params_t){0};
    in.eg_b = (m55_911_params_t){0};
    return in;
}

int main(void)
{
    m55_engine_t engine;
    m55_engine_init(&engine, 48000.0f);
    m55_preset_dsp_input_t in = valid_input();
    m55_patch_t out, before;
    memset(&out, 0xA5, sizeof out);
    assert(m55_preset_import_dsp(&in, &engine.current_patch, &out) == M55_PRESET_IMPORT_OK);
    assert(strcmp(out.name, "IMPORT TEST") == 0);
    assert(out.poly_mode && out.master_gain == 0.75f && out.mix[0] == 0.7f);
    assert(out.m55_952_mode == engine.current_patch.m55_952_mode);

    in.cable_count = 1;
    in.cables[0] = (m55_cable_t){ M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.4f, false };
    assert(m55_preset_import_dsp(&in, &engine.current_patch, &out) == M55_PRESET_IMPORT_OK);
    assert(out.cable_count == 1 && out.cables[0].enabled);
    assert(m55_cable_compatible(out.cables[0].src, out.cables[0].dst, out.cables[0].sig_type));

    before = out;
    in.cables[1] = in.cables[0]; in.cable_count = 2;
    assert(m55_preset_import_dsp(&in, &engine.current_patch, &out) == M55_PRESET_IMPORT_CABLE_DUPLICATE);
    assert(memcmp(&out, &before, sizeof out) == 0);

    in = valid_input(); in.master = NAN;
    assert(m55_preset_import_dsp(&in, &engine.current_patch, &out) == M55_PRESET_IMPORT_NONFINITE);
    assert(memcmp(&out, &before, sizeof out) == 0);
    in = valid_input(); in.wave[1] = 99;
    assert(m55_preset_import_dsp(&in, &engine.current_patch, &out) == M55_PRESET_IMPORT_ENUM);
    in = valid_input(); in.cable_count = M55_MAX_CABLES + 1;
    assert(m55_preset_import_dsp(&in, &engine.current_patch, &out) == M55_PRESET_IMPORT_CABLE_COUNT);
    in = valid_input(); in.cable_count = 1;
    in.cables[0] = (m55_cable_t){ M55_SRC_NOISE, M55_DST_VCO1_PWM, M55_SIG_AUDIO, 1.0f, true };
    assert(m55_preset_import_dsp(&in, &engine.current_patch, &out) == M55_PRESET_IMPORT_CABLE_INVALID);
    in = valid_input(); in.attack = INFINITY;
    assert(m55_preset_import_dsp(&in, &engine.current_patch, &out) == M55_PRESET_IMPORT_NONFINITE);

    /* Exercise every JSON fixture through the native typed DSP conversion. */
    for (unsigned n = 0; n < 17u; ++n) {
        m55_patch_t converted;
        m55_preset_import_result_t result =
            m55_preset_import_dsp(&native_presets[n], &engine.current_patch, &converted);
        if (result != M55_PRESET_IMPORT_OK) {
            fprintf(stderr, "native JSON adapter fixture %s rejected: %d\\n",
                    native_preset_ids[n], (int)result);
            return 10;
        }
        assert(strcmp(converted.name, native_preset_ids[n] == NULL ? "" : native_presets[n].name) == 0);
        assert(converted.cable_count == native_presets[n].cable_count);
    }
    puts("17 JSON fixtures: native DSP adapter conversion 17/17 passed");

    puts("native preset DSP import: strict validation and failure atomicity passed");
    return 0;
}
