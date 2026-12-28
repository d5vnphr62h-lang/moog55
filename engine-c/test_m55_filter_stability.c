#include "m55_dsp.h"
#include <math.h>
#include <stdio.h>

int main(void) {
    const float rates[] = {22050.0f, 32000.0f, 44100.0f, 48000.0f, 96000.0f};
    const float resonance[] = {0.0f, 0.5f, 0.9f, 0.96f};
    const float cutoff[] = {1000.0f, 8000.0f, 18000.0f};
    unsigned failures = 0u;
    unsigned combinations = 0u;

    for (size_t r = 0; r < sizeof(rates) / sizeof(rates[0]); ++r) {
        for (size_t q = 0; q < sizeof(resonance) / sizeof(resonance[0]); ++q) {
            for (size_t c = 0; c < sizeof(cutoff) / sizeof(cutoff[0]); ++c) {
                m55_engine_t engine;
                m55_engine_init(&engine, rates[r]);
                m55_patch_t patch = engine.current_patch;
                patch.poly_mode = false;
                patch.cable_count = 0u;
                patch.vcf_cutoff_hz = cutoff[c];
                patch.vcf_resonance = resonance[q];
                patch.env_sustain = 1.0f;
                patch.env_attack_s = 0.001f;
                patch.vco_wave[0] = M55_WAVE_SAW;
                patch.vco_wave[1] = M55_WAVE_SAW;
                patch.vco_wave[2] = M55_WAVE_SAW;

                if (!m55_engine_try_set_patch(&engine, &patch)) return 2;
                float block[64];
                m55_engine_render_f32(&engine, block, 1u);
                if (!m55_engine_push_event(&engine, (m55_event_t){
                        .type = M55_EVT_NOTE_ON, .note = 60u, .velocity = 127u })) return 2;

                unsigned clamp_hits = 0u;
                unsigned states = 0u;
                float max_state = 0.0f;
                for (unsigned block_index = 0u; block_index < 200u; ++block_index) {
                    m55_engine_render_f32(&engine, block, 64u);
                    for (unsigned stage = 0u; stage < 4u; ++stage) {
                        const float state = fabsf(engine.voices[0].vcf.stage[stage]);
                        if (!isfinite(state)) {
                            fprintf(stderr, "FILTER_NONFINITE fs=%.0f cutoff=%.0f resonance=%.2f stage=%u\n",
                                    rates[r], cutoff[c], resonance[q], stage);
                            ++failures;
                        } else {
                            if (state > max_state) max_state = state;
                            if (state >= 1.999f) ++clamp_hits;
                        }
                        ++states;
                    }
                }
                ++combinations;
                if (clamp_hits != 0u) {
                    fprintf(stderr,
                            "FILTER_SATURATED fs=%.0f cutoff=%.0f resonance=%.2f clamp_hits=%u/%u max_state=%.6f\n",
                            rates[r], cutoff[c], resonance[q], clamp_hits, states, max_state);
                    ++failures;
                }
            }
        }
    }

    if (failures != 0u) {
        fprintf(stderr, "filter stability FAILED: %u failure(s) across %u combinations\n", failures, combinations);
        return 1;
    }
    printf("filter stability: %u calibrated combinations, no state saturation or non-finite values\n", combinations);
    return 0;
}
