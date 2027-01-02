#include "m55_dsp.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stddef.h>

#define SAMPLE_RATE 48000.0f
#define MEASURE_FRAMES 24000u

static void render_frames(m55_engine_t *e, size_t frames) {
    float block[256];
    while (frames) {
        const size_t n = frames > 256u ? 256u : frames;
        m55_engine_render_f32(e, block, n);
        for (size_t i = 0; i < n; ++i) {
            assert(isfinite(block[i]));
            assert(block[i] >= -1.0f && block[i] <= 1.0f);
        }
        frames -= n;
    }
}

static float estimate_frequency(m55_engine_t *e) {
    float block[256];
    float previous = 0.0f;
    size_t crossings = 0;
    size_t measured = 0;

    /* Allow the short attack/filter transient to settle before measuring. */
    render_frames(e, 1024u);

    while (measured < MEASURE_FRAMES) {
        const size_t n = (MEASURE_FRAMES - measured) > 256u ? 256u : (MEASURE_FRAMES - measured);
        m55_engine_render_f32(e, block, n);
        for (size_t i = 0; i < n; ++i) {
            assert(isfinite(block[i]));
            assert(block[i] >= -1.0f && block[i] <= 1.0f);
            if (previous <= 0.0f && block[i] > 0.0f) ++crossings;
            previous = block[i];
        }
        measured += n;
    }
    return (float)crossings * SAMPLE_RATE / (float)MEASURE_FRAMES;
}

static float render_single_oscillator_frequency(
    unsigned oscillator,
    bool add_cable,
    m55_src_t source,
    m55_dst_t destination,
    float ext1,
    float ext2
) {
    m55_engine_t engine;
    m55_engine_init(&engine, SAMPLE_RATE);
    m55_patch_t patch = engine.current_patch;

    patch.poly_mode = false;
    patch.master_gain = 1.0f;
    patch.mix[0] = oscillator == 0u ? 1.0f : 0.0f;
    patch.mix[1] = oscillator == 1u ? 1.0f : 0.0f;
    patch.mix[2] = oscillator == 2u ? 1.0f : 0.0f;
    patch.noise_mix = 0.0f;
    patch.vcf_cutoff_hz = 18000.0f;
    patch.vcf_resonance = 0.0f;
    patch.vca_base_gain = 1.0f;
    patch.vca_exponential = false;
    patch.env_attack_s = 0.001f;
    patch.env_decay_s = 0.001f;
    patch.env_sustain = 1.0f;
    patch.env_release_s = 0.01f;
    patch.lfo_pitch = 0.0f;
    patch.lfo_amp = 0.0f;
    patch.glide_s = 0.0f;
    for (unsigned i = 0; i < 3u; ++i) {
        patch.vco_wave[i] = M55_WAVE_SINE;
        patch.vco_base_hz[i] = 440.0f;
        patch.vco_fine_cents[i] = 0.0f;
        patch.vco_pw[i] = 0.5f;
        patch.vco_fm_index[i] = 0.0f;
    }

    patch.cable_count = add_cable ? 1u : 0u;
    if (add_cable) {
        patch.cables[0] = (m55_cable_t){
            .src = (uint8_t)source,
            .dst = (uint8_t)destination,
            .sig_type = M55_SIG_CV,
            .amount = 1.0f,
            .enabled = true
        };
    }

    assert(m55_engine_try_set_patch(&engine, &patch));
    render_frames(&engine, 1u);
    engine.ext[0] = ext1;
    engine.ext[1] = ext2;
    assert(m55_engine_push_event(&engine, (m55_event_t){
        .type = M55_EVT_NOTE_ON,
        .note = 69u,
        .velocity = 127u
    }));
    render_frames(&engine, 1u);
    return estimate_frequency(&engine);
}

static void test_ext1_to_vco2_1v_oct(void) {
    assert(m55_cable_compatible(M55_SRC_EXT1, M55_DST_VCO2_1V_OCT, M55_SIG_CV));
    const float baseline = render_single_oscillator_frequency(
        1u, false, M55_SRC_EXT1, M55_DST_VCO2_1V_OCT, 0.5f, 0.0f);
    const float candidate = render_single_oscillator_frequency(
        1u, true, M55_SRC_EXT1, M55_DST_VCO2_1V_OCT, 0.5f, 0.0f);
    const float removed = render_single_oscillator_frequency(
        1u, false, M55_SRC_EXT1, M55_DST_VCO2_1V_OCT, 0.5f, 0.0f);
    const float unrelated = render_single_oscillator_frequency(
        0u, true, M55_SRC_EXT1, M55_DST_VCO2_1V_OCT, 0.5f, 0.0f);

    assert(fabsf(baseline - 440.0f) < 3.0f);
    assert(fabsf(candidate - 440.0f * exp2f(0.5f)) < 3.0f);
    assert(fabsf(removed - baseline) < 0.5f);
    assert(fabsf(unrelated - 440.0f) < 3.0f);
    printf("PASS: EXT1 CV -> VCO2 1V/oct renderer effect (%.1f Hz -> %.1f Hz; removal %.1f Hz)\n",
           baseline, candidate, removed);
}

static void test_ext2_to_vco3_1v_oct(void) {
    assert(m55_cable_compatible(M55_SRC_EXT2, M55_DST_VCO3_1V_OCT, M55_SIG_CV));
    const float baseline = render_single_oscillator_frequency(
        2u, false, M55_SRC_EXT2, M55_DST_VCO3_1V_OCT, 0.0f, 0.5f);
    const float candidate = render_single_oscillator_frequency(
        2u, true, M55_SRC_EXT2, M55_DST_VCO3_1V_OCT, 0.0f, 0.5f);
    const float removed = render_single_oscillator_frequency(
        2u, false, M55_SRC_EXT2, M55_DST_VCO3_1V_OCT, 0.0f, 0.5f);
    const float unrelated = render_single_oscillator_frequency(
        0u, true, M55_SRC_EXT2, M55_DST_VCO3_1V_OCT, 0.0f, 0.5f);

    assert(fabsf(baseline - 440.0f) < 3.0f);
    assert(fabsf(candidate - 440.0f * exp2f(0.5f)) < 3.0f);
    assert(fabsf(removed - baseline) < 0.5f);
    assert(fabsf(unrelated - 440.0f) < 3.0f);
    printf("PASS: EXT2 CV -> VCO3 1V/oct renderer effect (%.1f Hz -> %.1f Hz; removal %.1f Hz)\n",
           baseline, candidate, removed);
}

int main(void) {
    test_ext1_to_vco2_1v_oct();
    test_ext2_to_vco3_1v_oct();
    puts("M55 960 external-CV renderer route tests passed.");
    return 0;
}
