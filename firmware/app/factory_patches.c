/* Generated from the canonical patches/01..12 JSON bank. Do not edit by hand.
 * Source of truth: patches/*.json. Regenerate this table when patch schema changes.
 * All values are project-owned patch data; no external firmware code is copied. */
#include "factory_patches.h"
static const m55_patch_t FACTORY[M55_FACTORY_PATCH_COUNT] = {
    {
      .name = "LUCKY MAN", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_TRIANGLE, M55_WAVE_TRIANGLE, M55_WAVE_TRIANGLE }, .vco_base_hz = { 440f, 440f, 440f },
      .vco_fine_cents = { -6f, 0f, 7f }, .vco_pw = { 0.5f, 0.5f, 0.5f },
      .vco_fm_index = { 0f, 0f, 0f }, .mix = { 1f, 1f, 1f },
      .noise_mix = 0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 4f, .lfo_wave = 0, .lfo_pitch = 0f, .lfo_amp = 0f,
      .env_attack_s = 0.18f, .env_decay_s = 0.3f, .env_sustain = 1f, .env_release_s = 1.6f,
      .vcf_cutoff_hz = 18000f, .vcf_resonance = 0.85f, .vca_exponential = false, .vca_base_gain = 0.8f,
      .glide_s = 0.08f, .cable_count = 0, .cables = {  }
    },
    {
      .name = "TOMITA CHOIR", .poly_mode = true, .octave_shift = -1, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_SAW, M55_WAVE_SAW, M55_WAVE_SAW }, .vco_base_hz = { 440f, 440f, 440f },
      .vco_fine_cents = { -8f, 8f, 0f }, .vco_pw = { 0.5f, 0.5f, 0.5f },
      .vco_fm_index = { 0f, 0f, 0f }, .mix = { 1f, 1f, 0f },
      .noise_mix = 0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 0.25f, .lfo_wave = 0, .lfo_pitch = 0.02f, .lfo_amp = 0f,
      .env_attack_s = 0.5f, .env_decay_s = 0.5f, .env_sustain = 1f, .env_release_s = 1.25f,
      .vcf_cutoff_hz = 18000f, .vcf_resonance = 0.77f, .vca_exponential = false, .vca_base_gain = 0.8f,
      .glide_s = 0f, .cable_count = 1, .cables = { { M55_SRC_LFO_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.12f, true } }
    },
    {
      .name = "FRANKEN SWOOSH", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_SAW, M55_WAVE_SAW, M55_WAVE_SAW }, .vco_base_hz = { 440f, 440f, 440f },
      .vco_fine_cents = { 0f, 0f, 0f }, .vco_pw = { 0.5f, 0.5f, 0.5f },
      .vco_fm_index = { 0f, 0f, 0f }, .mix = { 0.5f, 0f, 0f },
      .noise_mix = 1.2f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 4f, .lfo_wave = 0, .lfo_pitch = 0f, .lfo_amp = 0f,
      .env_attack_s = 1.1f, .env_decay_s = 1.4f, .env_sustain = 0f, .env_release_s = 0.8f,
      .vcf_cutoff_hz = 136f, .vcf_resonance = 0.68f, .vca_exponential = false, .vca_base_gain = 0.8f,
      .glide_s = 0f, .cable_count = 1, .cables = { { M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 1f, true } }
    },
    {
      .name = "POP CORN", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_RECT, M55_WAVE_RECT, M55_WAVE_RECT }, .vco_base_hz = { 440f, 440f, 440f },
      .vco_fine_cents = { 0f, 0f, 0f }, .vco_pw = { 0.3f, 0.5f, 0.5f },
      .vco_fm_index = { 0f, 0f, 0f }, .mix = { 1f, 0f, 0f },
      .noise_mix = 0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 4f, .lfo_wave = 0, .lfo_pitch = 0f, .lfo_amp = 0f,
      .env_attack_s = 0.002f, .env_decay_s = 0.16f, .env_sustain = 0f, .env_release_s = 0.08f,
      .vcf_cutoff_hz = 452f, .vcf_resonance = 0.39f, .vca_exponential = true, .vca_base_gain = 0.8f,
      .glide_s = 0f, .cable_count = 1, .cables = { { M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.8f, true } }
    },
    {
      .name = "ALIEN DRONE", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_SAW, M55_WAVE_SAW, M55_WAVE_TRIANGLE }, .vco_base_hz = { 220f, 440f, 880f },
      .vco_fine_cents = { -20f, 0f, 35f }, .vco_pw = { 0.5f, 0.5f, 0.5f },
      .vco_fm_index = { 0.6f, 0f, 0f }, .mix = { 1f, 1f, 1f },
      .noise_mix = 0.2f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 0.15f, .lfo_wave = 1, .lfo_pitch = 0.04f, .lfo_amp = 0f,
      .env_attack_s = 1.5f, .env_decay_s = 1f, .env_sustain = 1f, .env_release_s = 3f,
      .vcf_cutoff_hz = 303f, .vcf_resonance = 0.47f, .vca_exponential = false, .vca_base_gain = 0.8f,
      .glide_s = 0f, .cable_count = 2, .cables = { { M55_SRC_LFO_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.5f, true }, { M55_SRC_VCO2_OUT, M55_DST_VCO1_LIN_FM, M55_SIG_AUDIO, 0.3f, true } }
    },
    {
      .name = "MONO GLIDE", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_SAW, M55_WAVE_SAW, M55_WAVE_SAW }, .vco_base_hz = { 440f, 440f, 440f },
      .vco_fine_cents = { -5f, 5f, 0f }, .vco_pw = { 0.5f, 0.5f, 0.5f },
      .vco_fm_index = { 0f, 0f, 0f }, .mix = { 1f, 1f, 0f },
      .noise_mix = 0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 5.5f, .lfo_wave = 1, .lfo_pitch = 0.03f, .lfo_amp = 0f,
      .env_attack_s = 0.01f, .env_decay_s = 0.25f, .env_sustain = 0.6f, .env_release_s = 0.3f,
      .vcf_cutoff_hz = 1123f, .vcf_resonance = 0.3f, .vca_exponential = false, .vca_base_gain = 0.8f,
      .glide_s = 0.25f, .cable_count = 1, .cables = { { M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.5f, true } }
    },
    {
      .name = "MODULAR FX", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_RECT, M55_WAVE_SINE, M55_WAVE_TRIANGLE }, .vco_base_hz = { 440f, 440f, 880f },
      .vco_fine_cents = { 0f, 0f, 0f }, .vco_pw = { 0.5f, 0.5f, 0.5f },
      .vco_fm_index = { 0f, 0.8f, 0f }, .mix = { 1f, 0.8f, 0f },
      .noise_mix = 0.15f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 6f, .lfo_wave = 3, .lfo_pitch = 0f, .lfo_amp = 0f,
      .env_attack_s = 0.005f, .env_decay_s = 0.4f, .env_sustain = 0.4f, .env_release_s = 0.4f,
      .vcf_cutoff_hz = 1553f, .vcf_resonance = 0.51f, .vca_exponential = false, .vca_base_gain = 0.8f,
      .glide_s = 0f, .cable_count = 3, .cables = { { M55_SRC_LFO_OUT, M55_DST_VCO1_1V_OCT, M55_SIG_CV, 0.35f, true }, { M55_SRC_VCO3_OUT, M55_DST_VCO2_LIN_FM, M55_SIG_AUDIO, 0.6f, true }, { M55_SRC_LFO_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.4f, true } }
    },
    {
      .name = "ENGINE IN G", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_SAW, M55_WAVE_SAW, M55_WAVE_SAW }, .vco_base_hz = { 110f, 220f, 110f },
      .vco_fine_cents = { -4f, 3f, 0f }, .vco_pw = { 0.5f, 0.5f, 0.5f },
      .vco_fm_index = { 0f, 0f, 0f }, .mix = { 1f, 1f, 1f },
      .noise_mix = 0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 3.5f, .lfo_wave = 0, .lfo_pitch = 0f, .lfo_amp = 0.85f,
      .env_attack_s = 0.05f, .env_decay_s = 0.3f, .env_sustain = 1f, .env_release_s = 0.4f,
      .vcf_cutoff_hz = 254f, .vcf_resonance = 0.43f, .vca_exponential = false, .vca_base_gain = 0.8f,
      .glide_s = 0f, .cable_count = 0, .cables = {  }
    },
    {
      .name = "LEAD SEQ", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_SAW, M55_WAVE_RECT, M55_WAVE_SAW }, .vco_base_hz = { 440f, 440f, 440f },
      .vco_fine_cents = { 0f, 6f, 0f }, .vco_pw = { 0.5f, 0.4f, 0.5f },
      .vco_fm_index = { 0f, 0f, 0f }, .mix = { 1f, 0.7f, 0f },
      .noise_mix = 0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 4f, .lfo_wave = 0, .lfo_pitch = 0f, .lfo_amp = 0f,
      .env_attack_s = 0.004f, .env_decay_s = 0.22f, .env_sustain = 0.2f, .env_release_s = 0.12f,
      .vcf_cutoff_hz = 706f, .vcf_resonance = 0.34f, .vca_exponential = true, .vca_base_gain = 0.8f,
      .glide_s = 0f, .cable_count = 1, .cables = { { M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.7f, true } }
    },
    {
      .name = "EPIC BRASS", .poly_mode = true, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_SAW, M55_WAVE_SAW, M55_WAVE_SAW }, .vco_base_hz = { 440f, 440f, 440f },
      .vco_fine_cents = { -9f, 0f, 9f }, .vco_pw = { 0.5f, 0.5f, 0.5f },
      .vco_fm_index = { 0f, 0f, 0f }, .mix = { 1f, 1f, 1f },
      .noise_mix = 0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 4f, .lfo_wave = 0, .lfo_pitch = 0f, .lfo_amp = 0f,
      .env_attack_s = 0.12f, .env_decay_s = 0.4f, .env_sustain = 0.75f, .env_release_s = 0.25f,
      .vcf_cutoff_hz = 352f, .vcf_resonance = 0.17f, .vca_exponential = false, .vca_base_gain = 0.8f,
      .glide_s = 0f, .cable_count = 1, .cables = { { M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.7f, true } }
    },
    {
      .name = "KARN EVIL 9 SEQ", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_SAW, M55_WAVE_RECT, M55_WAVE_SAW }, .vco_base_hz = { 440f, 220f, 440f },
      .vco_fine_cents = { 0f, 5f, 0f }, .vco_pw = { 0.5f, 0.35f, 0.5f },
      .vco_fm_index = { 0f, 0f, 0f }, .mix = { 1f, 0.8f, 0f },
      .noise_mix = 0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 4f, .lfo_wave = 0, .lfo_pitch = 0f, .lfo_amp = 0f,
      .env_attack_s = 0.003f, .env_decay_s = 0.2f, .env_sustain = 0.3f, .env_release_s = 0.15f,
      .vcf_cutoff_hz = 757f, .vcf_resonance = 0.43f, .vca_exponential = false, .vca_base_gain = 0.8f,
      .glide_s = 0f, .cable_count = 2, .cables = { { M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.7f, true }, { M55_SRC_EXT1, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.6f, true } }
    },
    {
      .name = "TD SCHULZE SEQ", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_SAW, M55_WAVE_TRIANGLE, M55_WAVE_RECT }, .vco_base_hz = { 440f, 220f, 440f },
      .vco_fine_cents = { 0f, 4f, -6f }, .vco_pw = { 0.5f, 0.5f, 0.4f },
      .vco_fm_index = { 0f, 0f, 0f }, .mix = { 1f, 1f, 1f },
      .noise_mix = 0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 0.07f, .lfo_wave = 1, .lfo_pitch = 0f, .lfo_amp = 0f,
      .env_attack_s = 0.01f, .env_decay_s = 0.3f, .env_sustain = 0.5f, .env_release_s = 0.4f,
      .vcf_cutoff_hz = 452f, .vcf_resonance = 0.43f, .vca_exponential = false, .vca_base_gain = 0.8f,
      .glide_s = 0f, .cable_count = 2, .cables = { { M55_SRC_LFO_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.5f, true }, { M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.4f, true } }
    }
};
static const char *const FACTORY_NAMES[M55_FACTORY_PATCH_COUNT] = {
  "LUCKY MAN", "TOMITA CHOIR", "FRANKEN SWOOSH", "POP CORN", "ALIEN DRONE", "MONO GLIDE", "MODULAR FX", "ENGINE IN G", "LEAD SEQ", "EPIC BRASS", "KARN EVIL 9 SEQ", "TD SCHULZE SEQ"
};
bool m55_factory_patch_get(unsigned index, m55_patch_t *out)
{
    if (!out || index >= M55_FACTORY_PATCH_COUNT) return false;
    *out = FACTORY[index];
    return true;
}
const char *m55_factory_patch_name(unsigned index)
{
    return index < M55_FACTORY_PATCH_COUNT ? FACTORY_NAMES[index] : "INVALID";
}
