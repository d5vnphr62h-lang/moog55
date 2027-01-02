/* Generated from canonical numbered factory JSON. Do not edit by hand.
 * Run python3 firmware/generate_factory_patches.py to regenerate.
 * FX, sequencer and arpeggiator data are ported by their dedicated firmware modules. */
#include "factory_patches.h"
static const m55_patch_t FACTORY[M55_FACTORY_PATCH_COUNT] = {
    {
      .name = "LUCKY MAN", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_TRIANGLE, M55_WAVE_TRIANGLE, M55_WAVE_TRIANGLE }, .vco_base_hz = { 440.0f, 440.0f, 440.0f },
      .vco_fine_cents = { -6.0f, 0.0f, 7.0f }, .vco_pw = { 0.5f, 0.5f, 0.5f },
      .vco_fm_index = { 0.0f, 0.0f, 0.0f }, .mix = { 1.0f, 1.0f, 1.0f },
      .noise_mix = 0.0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 4.0f, .lfo_wave = 0, .lfo_pitch = 0.0f, .lfo_amp = 0.0f,
      .env_attack_s = 0.18f, .env_decay_s = 0.3f, .env_sustain = 1.0f, .env_release_s = 1.6f,
      .vcf_cutoff_hz = 18000.0f, .vcf_resonance = 0.85f, .vca_exponential = false, .vca_base_gain = 0.8f,
      .glide_s = 0.08f, .cable_count = 0, .cables = { {0} }
    },
    {
      .name = "TOMITA CHOIR", .poly_mode = true, .octave_shift = -1, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_SAW, M55_WAVE_SAW, M55_WAVE_SAW }, .vco_base_hz = { 440.0f, 440.0f, 440.0f },
      .vco_fine_cents = { -8.0f, 8.0f, 0.0f }, .vco_pw = { 0.5f, 0.5f, 0.5f },
      .vco_fm_index = { 0.0f, 0.0f, 0.0f }, .mix = { 1.0f, 1.0f, 0.0f },
      .noise_mix = 0.0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 0.25f, .lfo_wave = 0, .lfo_pitch = 0.02f, .lfo_amp = 0.0f,
      .env_attack_s = 0.5f, .env_decay_s = 0.5f, .env_sustain = 1.0f, .env_release_s = 1.25f,
      .vcf_cutoff_hz = 18000.0f, .vcf_resonance = 0.77f, .vca_exponential = false, .vca_base_gain = 0.8f,
      .glide_s = 0.0f, .cable_count = 1, .cables = { { M55_SRC_LFO_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.12f, true } }
    },
    {
      .name = "FRANKEN SWOOSH", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_SAW, M55_WAVE_SAW, M55_WAVE_SAW }, .vco_base_hz = { 440.0f, 440.0f, 440.0f },
      .vco_fine_cents = { 0.0f, 0.0f, 0.0f }, .vco_pw = { 0.5f, 0.5f, 0.5f },
      .vco_fm_index = { 0.0f, 0.0f, 0.0f }, .mix = { 0.5f, 0.0f, 0.0f },
      .noise_mix = 1.2f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 4.0f, .lfo_wave = 0, .lfo_pitch = 0.0f, .lfo_amp = 0.0f,
      .env_attack_s = 1.1f, .env_decay_s = 1.4f, .env_sustain = 0.0f, .env_release_s = 0.8f,
      .vcf_cutoff_hz = 136.0f, .vcf_resonance = 0.68f, .vca_exponential = false, .vca_base_gain = 0.8f,
      .glide_s = 0.0f, .cable_count = 1, .cables = { { M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 1.0f, true } }
    },
    {
      .name = "POP CORN", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_RECT, M55_WAVE_RECT, M55_WAVE_RECT }, .vco_base_hz = { 440.0f, 440.0f, 440.0f },
      .vco_fine_cents = { 0.0f, 0.0f, 0.0f }, .vco_pw = { 0.3f, 0.5f, 0.5f },
      .vco_fm_index = { 0.0f, 0.0f, 0.0f }, .mix = { 1.0f, 0.0f, 0.0f },
      .noise_mix = 0.0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 4.0f, .lfo_wave = 0, .lfo_pitch = 0.0f, .lfo_amp = 0.0f,
      .env_attack_s = 0.002f, .env_decay_s = 0.16f, .env_sustain = 0.0f, .env_release_s = 0.08f,
      .vcf_cutoff_hz = 452.0f, .vcf_resonance = 0.39f, .vca_exponential = true, .vca_base_gain = 0.8f,
      .glide_s = 0.0f, .cable_count = 1, .cables = { { M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.8f, true } }
    },
    {
      .name = "ALIEN DRONE", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_SAW, M55_WAVE_SAW, M55_WAVE_TRIANGLE }, .vco_base_hz = { 220.0f, 440.0f, 880.0f },
      .vco_fine_cents = { -20.0f, 0.0f, 35.0f }, .vco_pw = { 0.5f, 0.5f, 0.5f },
      .vco_fm_index = { 0.6f, 0.0f, 0.0f }, .mix = { 1.0f, 1.0f, 1.0f },
      .noise_mix = 0.2f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 0.15f, .lfo_wave = 1, .lfo_pitch = 0.04f, .lfo_amp = 0.0f,
      .env_attack_s = 1.5f, .env_decay_s = 1.0f, .env_sustain = 1.0f, .env_release_s = 3.0f,
      .vcf_cutoff_hz = 303.0f, .vcf_resonance = 0.47f, .vca_exponential = false, .vca_base_gain = 0.8f,
      .glide_s = 0.0f, .cable_count = 2, .cables = { { M55_SRC_LFO_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.5f, true }, { M55_SRC_VCO2_OUT, M55_DST_VCO1_LIN_FM, M55_SIG_AUDIO, 0.3f, true } }
    },
    {
      .name = "MONO GLIDE", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_SAW, M55_WAVE_SAW, M55_WAVE_SAW }, .vco_base_hz = { 440.0f, 440.0f, 440.0f },
      .vco_fine_cents = { -5.0f, 5.0f, 0.0f }, .vco_pw = { 0.5f, 0.5f, 0.5f },
      .vco_fm_index = { 0.0f, 0.0f, 0.0f }, .mix = { 1.0f, 1.0f, 0.0f },
      .noise_mix = 0.0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 5.5f, .lfo_wave = 1, .lfo_pitch = 0.03f, .lfo_amp = 0.0f,
      .env_attack_s = 0.01f, .env_decay_s = 0.25f, .env_sustain = 0.6f, .env_release_s = 0.3f,
      .vcf_cutoff_hz = 1123.0f, .vcf_resonance = 0.3f, .vca_exponential = false, .vca_base_gain = 0.8f,
      .glide_s = 0.25f, .cable_count = 1, .cables = { { M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.5f, true } }
    },
    {
      .name = "MODULAR FX", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_RECT, M55_WAVE_SINE, M55_WAVE_TRIANGLE }, .vco_base_hz = { 440.0f, 440.0f, 880.0f },
      .vco_fine_cents = { 0.0f, 0.0f, 0.0f }, .vco_pw = { 0.5f, 0.5f, 0.5f },
      .vco_fm_index = { 0.0f, 0.8f, 0.0f }, .mix = { 1.0f, 0.8f, 0.0f },
      .noise_mix = 0.15f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 6.0f, .lfo_wave = 3, .lfo_pitch = 0.0f, .lfo_amp = 0.0f,
      .env_attack_s = 0.005f, .env_decay_s = 0.4f, .env_sustain = 0.4f, .env_release_s = 0.4f,
      .vcf_cutoff_hz = 1553.0f, .vcf_resonance = 0.51f, .vca_exponential = false, .vca_base_gain = 0.8f,
      .glide_s = 0.0f, .cable_count = 3, .cables = { { M55_SRC_LFO_OUT, M55_DST_VCO1_1V_OCT, M55_SIG_CV, 0.35f, true }, { M55_SRC_VCO3_OUT, M55_DST_VCO2_LIN_FM, M55_SIG_AUDIO, 0.6f, true }, { M55_SRC_LFO_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.4f, true } }
    },
    {
      .name = "ENGINE IN G", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_SAW, M55_WAVE_SAW, M55_WAVE_SAW }, .vco_base_hz = { 110.0f, 220.0f, 110.0f },
      .vco_fine_cents = { -4.0f, 3.0f, 0.0f }, .vco_pw = { 0.5f, 0.5f, 0.5f },
      .vco_fm_index = { 0.0f, 0.0f, 0.0f }, .mix = { 1.0f, 1.0f, 1.0f },
      .noise_mix = 0.0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 3.5f, .lfo_wave = 0, .lfo_pitch = 0.0f, .lfo_amp = 0.85f,
      .env_attack_s = 0.05f, .env_decay_s = 0.3f, .env_sustain = 1.0f, .env_release_s = 0.4f,
      .vcf_cutoff_hz = 254.0f, .vcf_resonance = 0.43f, .vca_exponential = false, .vca_base_gain = 0.8f,
      .glide_s = 0.0f, .cable_count = 0, .cables = { {0} }
    },
    {
      .name = "LEAD SEQ", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_SAW, M55_WAVE_RECT, M55_WAVE_SAW }, .vco_base_hz = { 440.0f, 440.0f, 440.0f },
      .vco_fine_cents = { 0.0f, 6.0f, 0.0f }, .vco_pw = { 0.5f, 0.4f, 0.5f },
      .vco_fm_index = { 0.0f, 0.0f, 0.0f }, .mix = { 1.0f, 0.7f, 0.0f },
      .noise_mix = 0.0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 4.0f, .lfo_wave = 0, .lfo_pitch = 0.0f, .lfo_amp = 0.0f,
      .env_attack_s = 0.004f, .env_decay_s = 0.22f, .env_sustain = 0.2f, .env_release_s = 0.12f,
      .vcf_cutoff_hz = 706.0f, .vcf_resonance = 0.34f, .vca_exponential = true, .vca_base_gain = 0.8f,
      .glide_s = 0.0f, .cable_count = 1, .cables = { { M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.7f, true } }
    },
    {
      .name = "EPIC BRASS", .poly_mode = true, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_SAW, M55_WAVE_SAW, M55_WAVE_SAW }, .vco_base_hz = { 440.0f, 440.0f, 440.0f },
      .vco_fine_cents = { -9.0f, 0.0f, 9.0f }, .vco_pw = { 0.5f, 0.5f, 0.5f },
      .vco_fm_index = { 0.0f, 0.0f, 0.0f }, .mix = { 1.0f, 1.0f, 1.0f },
      .noise_mix = 0.0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 4.0f, .lfo_wave = 0, .lfo_pitch = 0.0f, .lfo_amp = 0.0f,
      .env_attack_s = 0.12f, .env_decay_s = 0.4f, .env_sustain = 0.75f, .env_release_s = 0.25f,
      .vcf_cutoff_hz = 352.0f, .vcf_resonance = 0.17f, .vca_exponential = false, .vca_base_gain = 0.8f,
      .glide_s = 0.0f, .cable_count = 1, .cables = { { M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.7f, true } }
    },
    {
      .name = "KARN EVIL 9 SEQ", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_SAW, M55_WAVE_RECT, M55_WAVE_SAW }, .vco_base_hz = { 440.0f, 220.0f, 440.0f },
      .vco_fine_cents = { 0.0f, 5.0f, 0.0f }, .vco_pw = { 0.5f, 0.35f, 0.5f },
      .vco_fm_index = { 0.0f, 0.0f, 0.0f }, .mix = { 1.0f, 0.8f, 0.0f },
      .noise_mix = 0.0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 4.0f, .lfo_wave = 0, .lfo_pitch = 0.0f, .lfo_amp = 0.0f,
      .env_attack_s = 0.003f, .env_decay_s = 0.2f, .env_sustain = 0.3f, .env_release_s = 0.15f,
      .vcf_cutoff_hz = 757.0f, .vcf_resonance = 0.43f, .vca_exponential = false, .vca_base_gain = 0.8f,
      .glide_s = 0.0f, .cable_count = 2, .cables = { { M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.7f, true }, { M55_SRC_EXT1, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.6f, true } }
    },
    {
      .name = "TD SCHULZE SEQ", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_SAW, M55_WAVE_TRIANGLE, M55_WAVE_RECT }, .vco_base_hz = { 440.0f, 220.0f, 440.0f },
      .vco_fine_cents = { 0.0f, 4.0f, -6.0f }, .vco_pw = { 0.5f, 0.5f, 0.4f },
      .vco_fm_index = { 0.0f, 0.0f, 0.0f }, .mix = { 1.0f, 1.0f, 1.0f },
      .noise_mix = 0.0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 0.07f, .lfo_wave = 1, .lfo_pitch = 0.0f, .lfo_amp = 0.0f,
      .env_attack_s = 0.01f, .env_decay_s = 0.3f, .env_sustain = 0.5f, .env_release_s = 0.4f,
      .vcf_cutoff_hz = 452.0f, .vcf_resonance = 0.43f, .vca_exponential = false, .vca_base_gain = 0.8f,
      .glide_s = 0.0f, .cable_count = 2, .cables = { { M55_SRC_LFO_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.5f, true }, { M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.4f, true } }
    },
    {
      .name = "PULSE VAR", .poly_mode = false, .octave_shift = -1, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_SAW, M55_WAVE_RECT, M55_WAVE_SAW }, .vco_base_hz = { 440.0f, 880.0f, 440.0f },
      .vco_fine_cents = { 0.0f, 7.0f, 0.0f }, .vco_pw = { 0.5f, 0.35f, 0.5f },
      .vco_fm_index = { 0.0f, 0.0f, 0.0f }, .mix = { 0.95f, 0.22f, 0.0f },
      .noise_mix = 0.0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 2.0f, .lfo_wave = 1, .lfo_pitch = 0.0f, .lfo_amp = 0.0f,
      .env_attack_s = 0.004f, .env_decay_s = 0.42f, .env_sustain = 0.22f, .env_release_s = 0.18f,
      .vcf_cutoff_hz = 1850.0f, .vcf_resonance = 0.28f, .vca_exponential = true, .vca_base_gain = 0.85f,
      .glide_s = 0.02f, .cable_count = 1, .cables = { { M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.45f, true } }
    },
    {
      .name = "SOLAR BRASS VAR", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_SAW, M55_WAVE_RECT, M55_WAVE_SAW }, .vco_base_hz = { 440.0f, 440.0f, 440.0f },
      .vco_fine_cents = { -18.0f, 22.0f, 0.0f }, .vco_pw = { 0.5f, 0.62f, 0.5f },
      .vco_fm_index = { 0.0f, 0.0f, 0.0f }, .mix = { 0.85f, 0.72f, 0.0f },
      .noise_mix = 0.0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 3.8f, .lfo_wave = 1, .lfo_pitch = 0.06f, .lfo_amp = 0.0f,
      .env_attack_s = 0.45f, .env_decay_s = 0.6f, .env_sustain = 0.75f, .env_release_s = 0.7f,
      .vcf_cutoff_hz = 920.0f, .vcf_resonance = 0.22f, .vca_exponential = false, .vca_base_gain = 0.85f,
      .glide_s = 0.08f, .cable_count = 2, .cables = { { M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.55f, true }, { M55_SRC_LFO_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.12f, true } }
    },
    {
      .name = "REACTOR PULSE", .poly_mode = false, .octave_shift = -1, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_RECT, M55_WAVE_SAW, M55_WAVE_SAW }, .vco_base_hz = { 440.0f, 880.0f, 440.0f },
      .vco_fine_cents = { 0.0f, 7.0f, 0.0f }, .vco_pw = { 0.3f, 0.5f, 0.5f },
      .vco_fm_index = { 0.0f, 0.0f, 0.0f }, .mix = { 0.9f, 0.6f, 0.0f },
      .noise_mix = 0.0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 0.3f, .lfo_wave = 1, .lfo_pitch = 0.0f, .lfo_amp = 0.0f,
      .env_attack_s = 0.003f, .env_decay_s = 0.18f, .env_sustain = 0.4f, .env_release_s = 0.12f,
      .vcf_cutoff_hz = 1100.0f, .vcf_resonance = 0.34f, .vca_exponential = true, .vca_base_gain = 0.88f,
      .glide_s = 0.02f, .cable_count = 2, .cables = { { M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.45f, true }, { M55_SRC_LFO_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.12f, true } }
    },
    {
      .name = "REACTOR BASS", .poly_mode = false, .octave_shift = -2, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_SAW, M55_WAVE_RECT, M55_WAVE_SAW }, .vco_base_hz = { 440.0f, 880.0f, 440.0f },
      .vco_fine_cents = { 0.0f, -6.0f, 0.0f }, .vco_pw = { 0.5f, 0.45f, 0.5f },
      .vco_fm_index = { 0.0f, 0.0f, 0.0f }, .mix = { 1.0f, 0.7f, 0.0f },
      .noise_mix = 0.0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 1.0f, .lfo_wave = 1, .lfo_pitch = 0.0f, .lfo_amp = 0.0f,
      .env_attack_s = 0.002f, .env_decay_s = 0.22f, .env_sustain = 0.45f, .env_release_s = 0.09f,
      .vcf_cutoff_hz = 650.0f, .vcf_resonance = 0.3f, .vca_exponential = true, .vca_base_gain = 0.9f,
      .glide_s = 0.02f, .cable_count = 1, .cables = { { M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.55f, true } }
    },
    {
      .name = "CHROME PLUCK", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_RECT, M55_WAVE_SAW, M55_WAVE_SAW }, .vco_base_hz = { 440.0f, 880.0f, 440.0f },
      .vco_fine_cents = { 0.0f, 9.0f, 0.0f }, .vco_pw = { 0.18f, 0.5f, 0.5f },
      .vco_fm_index = { 0.0f, 0.0f, 0.0f }, .mix = { 0.9f, 0.7f, 0.0f },
      .noise_mix = 0.0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 5.5f, .lfo_wave = 1, .lfo_pitch = 0.025f, .lfo_amp = 0.0f,
      .env_attack_s = 0.002f, .env_decay_s = 0.45f, .env_sustain = 0.3f, .env_release_s = 0.35f,
      .vcf_cutoff_hz = 1500.0f, .vcf_resonance = 0.55f, .vca_exponential = true, .vca_base_gain = 0.86f,
      .glide_s = 0.02f, .cable_count = 1, .cables = { { M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.5f, true } }
    },
    {
      .name = "AFTERGLOW PAD", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_SAW, M55_WAVE_SAW, M55_WAVE_SAW }, .vco_base_hz = { 440.0f, 880.0f, 440.0f },
      .vco_fine_cents = { -8.0f, 8.0f, 0.0f }, .vco_pw = { 0.5f, 0.35f, 0.5f },
      .vco_fm_index = { 0.0f, 0.0f, 0.0f }, .mix = { 0.8f, 0.8f, 0.0f },
      .noise_mix = 0.03f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 0.2f, .lfo_wave = 1, .lfo_pitch = 0.008f, .lfo_amp = 0.0f,
      .env_attack_s = 0.9f, .env_decay_s = 1.2f, .env_sustain = 0.8f, .env_release_s = 1.6f,
      .vcf_cutoff_hz = 900.0f, .vcf_resonance = 0.22f, .vca_exponential = true, .vca_base_gain = 0.82f,
      .glide_s = 0.02f, .cable_count = 2, .cables = { { M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.3f, true }, { M55_SRC_LFO_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.25f, true } }
    },
    {
      .name = "LONG ARC BASS", .poly_mode = false, .octave_shift = -2, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_SAW, M55_WAVE_TRIANGLE, M55_WAVE_SAW }, .vco_base_hz = { 440.0f, 880.0f, 440.0f },
      .vco_fine_cents = { 0.0f, -4.0f, 0.0f }, .vco_pw = { 0.5f, 0.35f, 0.5f },
      .vco_fm_index = { 0.0f, 0.0f, 0.0f }, .mix = { 0.85f, 0.9f, 0.0f },
      .noise_mix = 0.015f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 1.0f, .lfo_wave = 1, .lfo_pitch = 0.0f, .lfo_amp = 0.0f,
      .env_attack_s = 0.006f, .env_decay_s = 0.6f, .env_sustain = 0.5f, .env_release_s = 0.14f,
      .vcf_cutoff_hz = 520.0f, .vcf_resonance = 0.18f, .vca_exponential = true, .vca_base_gain = 0.92f,
      .glide_s = 0.02f, .cable_count = 1, .cables = { { M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.34f, true } }
    },
    {
      .name = "RAINGLASS GTR", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_RECT, M55_WAVE_TRIANGLE, M55_WAVE_SAW }, .vco_base_hz = { 440.0f, 880.0f, 440.0f },
      .vco_fine_cents = { 0.0f, 3.0f, 0.0f }, .vco_pw = { 0.22f, 0.5f, 0.5f },
      .vco_fm_index = { 0.0f, 0.0f, 0.0f }, .mix = { 0.6f, 0.9f, 0.0f },
      .noise_mix = 0.0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 5.0f, .lfo_wave = 1, .lfo_pitch = 0.008f, .lfo_amp = 0.0f,
      .env_attack_s = 0.003f, .env_decay_s = 0.9f, .env_sustain = 0.22f, .env_release_s = 0.3f,
      .vcf_cutoff_hz = 1300.0f, .vcf_resonance = 0.2f, .vca_exponential = true, .vca_base_gain = 0.92f,
      .glide_s = 0.02f, .cable_count = 1, .cables = { { M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.36f, true } }
    },
    {
      .name = "M55 PIANO", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_TRIANGLE, M55_WAVE_RECT, M55_WAVE_SINE }, .vco_base_hz = { 440.0f, 440.0f, 880.0f },
      .vco_fine_cents = { 0.0f, 3.0f, -2.0f }, .vco_pw = { 0.5f, 0.28f, 0.5f },
      .vco_fm_index = { 0.0f, 0.0f, 0.0f }, .mix = { 1.0f, 0.35f, 0.3f },
      .noise_mix = 0.0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 5.0f, .lfo_wave = 1, .lfo_pitch = 0.0f, .lfo_amp = 0.0f,
      .env_attack_s = 0.002f, .env_decay_s = 1.4f, .env_sustain = 0.0f, .env_release_s = 0.35f,
      .vcf_cutoff_hz = 900.0f, .vcf_resonance = 0.1f, .vca_exponential = true, .vca_base_gain = 0.92f,
      .glide_s = 0.02f, .cable_count = 1, .cables = { { M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.6f, true } }
    },
    {
      .name = "SYNTH LEAD", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_SAW, M55_WAVE_RECT, M55_WAVE_SAW }, .vco_base_hz = { 440.0f, 440.0f, 220.0f },
      .vco_fine_cents = { -6.0f, 6.0f, 0.0f }, .vco_pw = { 0.5f, 0.5f, 0.5f },
      .vco_fm_index = { 0.0f, 0.0f, 0.0f }, .mix = { 0.8f, 0.6f, 0.5f },
      .noise_mix = 0.0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 5.5f, .lfo_wave = 1, .lfo_pitch = 0.008f, .lfo_amp = 0.0f,
      .env_attack_s = 0.005f, .env_decay_s = 0.3f, .env_sustain = 0.75f, .env_release_s = 0.18f,
      .vcf_cutoff_hz = 2200.0f, .vcf_resonance = 0.4f, .vca_exponential = true, .vca_base_gain = 0.92f,
      .glide_s = 0.02f, .cable_count = 1, .cables = { { M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.35f, true } }
    },
    {
      .name = "VIOLIN", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_SAW, M55_WAVE_RECT, M55_WAVE_SINE }, .vco_base_hz = { 440.0f, 440.0f, 440.0f },
      .vco_fine_cents = { 0.0f, 5.0f, 0.0f }, .vco_pw = { 0.5f, 0.35f, 0.5f },
      .vco_fm_index = { 0.0f, 0.0f, 0.0f }, .mix = { 0.9f, 0.35f, 0.0f },
      .noise_mix = 0.0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 5.8f, .lfo_wave = 1, .lfo_pitch = 0.012f, .lfo_amp = 0.0f,
      .env_attack_s = 0.18f, .env_decay_s = 0.4f, .env_sustain = 0.85f, .env_release_s = 0.3f,
      .vcf_cutoff_hz = 2400.0f, .vcf_resonance = 0.18f, .vca_exponential = true, .vca_base_gain = 0.92f,
      .glide_s = 0.02f, .cable_count = 1, .cables = { { M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.2f, true } }
    },
    {
      .name = "CELLO", .poly_mode = false, .octave_shift = -1, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_SAW, M55_WAVE_RECT, M55_WAVE_SINE }, .vco_base_hz = { 440.0f, 440.0f, 440.0f },
      .vco_fine_cents = { 0.0f, -5.0f, 0.0f }, .vco_pw = { 0.5f, 0.4f, 0.5f },
      .vco_fm_index = { 0.0f, 0.0f, 0.0f }, .mix = { 0.9f, 0.45f, 0.0f },
      .noise_mix = 0.0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 5.0f, .lfo_wave = 1, .lfo_pitch = 0.01f, .lfo_amp = 0.0f,
      .env_attack_s = 0.14f, .env_decay_s = 0.5f, .env_sustain = 0.85f, .env_release_s = 0.35f,
      .vcf_cutoff_hz = 1100.0f, .vcf_resonance = 0.2f, .vca_exponential = true, .vca_base_gain = 0.92f,
      .glide_s = 0.02f, .cable_count = 1, .cables = { { M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.22f, true } }
    },
    {
      .name = "E GUITAR", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_RECT, M55_WAVE_SAW, M55_WAVE_TRIANGLE }, .vco_base_hz = { 440.0f, 440.0f, 880.0f },
      .vco_fine_cents = { 0.0f, 4.0f, 0.0f }, .vco_pw = { 0.2f, 0.5f, 0.5f },
      .vco_fm_index = { 0.0f, 0.0f, 0.0f }, .mix = { 0.6f, 0.5f, 0.6f },
      .noise_mix = 0.0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 5.0f, .lfo_wave = 1, .lfo_pitch = 0.0f, .lfo_amp = 0.0f,
      .env_attack_s = 0.002f, .env_decay_s = 1.1f, .env_sustain = 0.1f, .env_release_s = 0.25f,
      .vcf_cutoff_hz = 1400.0f, .vcf_resonance = 0.25f, .vca_exponential = true, .vca_base_gain = 0.92f,
      .glide_s = 0.02f, .cable_count = 1, .cables = { { M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.45f, true } }
    },
    {
      .name = "TRUMPET", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_SAW, M55_WAVE_SAW, M55_WAVE_SINE }, .vco_base_hz = { 440.0f, 440.0f, 440.0f },
      .vco_fine_cents = { 0.0f, 4.0f, 0.0f }, .vco_pw = { 0.5f, 0.5f, 0.5f },
      .vco_fm_index = { 0.0f, 0.0f, 0.0f }, .mix = { 0.9f, 0.6f, 0.0f },
      .noise_mix = 0.0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 5.2f, .lfo_wave = 1, .lfo_pitch = 0.006f, .lfo_amp = 0.0f,
      .env_attack_s = 0.06f, .env_decay_s = 0.25f, .env_sustain = 0.75f, .env_release_s = 0.12f,
      .vcf_cutoff_hz = 700.0f, .vcf_resonance = 0.2f, .vca_exponential = true, .vca_base_gain = 0.92f,
      .glide_s = 0.02f, .cable_count = 1, .cables = { { M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.65f, true } }
    },
    {
      .name = "SAXOPHONE", .poly_mode = false, .octave_shift = -1, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_RECT, M55_WAVE_SAW, M55_WAVE_SINE }, .vco_base_hz = { 440.0f, 440.0f, 440.0f },
      .vco_fine_cents = { 0.0f, -6.0f, 0.0f }, .vco_pw = { 0.3f, 0.5f, 0.5f },
      .vco_fm_index = { 0.0f, 0.0f, 0.0f }, .mix = { 0.8f, 0.55f, 0.0f },
      .noise_mix = 0.07f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 4.8f, .lfo_wave = 1, .lfo_pitch = 0.012f, .lfo_amp = 0.0f,
      .env_attack_s = 0.045f, .env_decay_s = 0.3f, .env_sustain = 0.7f, .env_release_s = 0.16f,
      .vcf_cutoff_hz = 850.0f, .vcf_resonance = 0.42f, .vca_exponential = true, .vca_base_gain = 0.92f,
      .glide_s = 0.02f, .cable_count = 1, .cables = { { M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.45f, true } }
    },
    {
      .name = "FLUTE", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_TRIANGLE, M55_WAVE_SINE, M55_WAVE_SINE }, .vco_base_hz = { 440.0f, 880.0f, 440.0f },
      .vco_fine_cents = { 0.0f, 0.0f, 0.0f }, .vco_pw = { 0.5f, 0.5f, 0.5f },
      .vco_fm_index = { 0.0f, 0.0f, 0.0f }, .mix = { 0.9f, 0.4f, 0.0f },
      .noise_mix = 0.09f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 5.0f, .lfo_wave = 1, .lfo_pitch = 0.008f, .lfo_amp = 0.05f,
      .env_attack_s = 0.09f, .env_decay_s = 0.2f, .env_sustain = 0.85f, .env_release_s = 0.18f,
      .vcf_cutoff_hz = 2600.0f, .vcf_resonance = 0.05f, .vca_exponential = true, .vca_base_gain = 0.92f,
      .glide_s = 0.02f, .cable_count = 1, .cables = { { M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.15f, true } }
    },
    {
      .name = "CLARINET", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_RECT, M55_WAVE_TRIANGLE, M55_WAVE_SINE }, .vco_base_hz = { 440.0f, 440.0f, 440.0f },
      .vco_fine_cents = { 0.0f, 0.0f, 0.0f }, .vco_pw = { 0.5f, 0.5f, 0.5f },
      .vco_fm_index = { 0.0f, 0.0f, 0.0f }, .mix = { 0.8f, 0.35f, 0.0f },
      .noise_mix = 0.0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 4.5f, .lfo_wave = 1, .lfo_pitch = 0.004f, .lfo_amp = 0.0f,
      .env_attack_s = 0.05f, .env_decay_s = 0.2f, .env_sustain = 0.85f, .env_release_s = 0.15f,
      .vcf_cutoff_hz = 1300.0f, .vcf_resonance = 0.12f, .vca_exponential = true, .vca_base_gain = 0.92f,
      .glide_s = 0.02f, .cable_count = 1, .cables = { { M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.2f, true } }
    },
    {
      .name = "ORGAN", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_SINE, M55_WAVE_SINE, M55_WAVE_SINE }, .vco_base_hz = { 440.0f, 880.0f, 1320.0f },
      .vco_fine_cents = { 0.0f, 0.0f, 0.0f }, .vco_pw = { 0.5f, 0.5f, 0.5f },
      .vco_fm_index = { 0.0f, 0.0f, 0.0f }, .mix = { 0.9f, 0.6f, 0.4f },
      .noise_mix = 0.0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 6.2f, .lfo_wave = 1, .lfo_pitch = 0.006f, .lfo_amp = 0.08f,
      .env_attack_s = 0.004f, .env_decay_s = 0.1f, .env_sustain = 1.0f, .env_release_s = 0.06f,
      .vcf_cutoff_hz = 5000.0f, .vcf_resonance = 0.0f, .vca_exponential = true, .vca_base_gain = 0.92f,
      .glide_s = 0.02f, .cable_count = 1, .cables = { { M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.05f, true } }
    },
    {
      .name = "DISCO CIRCUIT", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_SAW, M55_WAVE_RECT, M55_WAVE_SAW }, .vco_base_hz = { 220.0f, 440.0f, 440.0f },
      .vco_fine_cents = { 0.0f, 6.0f, -5.0f }, .vco_pw = { 0.5f, 0.35f, 0.5f },
      .vco_fm_index = { 0.0f, 0.0f, 0.0f }, .mix = { 1.0f, 1.0f, 1.0f },
      .noise_mix = 0.0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 4.0f, .lfo_wave = 0, .lfo_pitch = 0.0f, .lfo_amp = 0.0f,
      .env_attack_s = 0.004f, .env_decay_s = 0.14f, .env_sustain = 0.0f, .env_release_s = 0.08f,
      .vcf_cutoff_hz = 280.0f, .vcf_resonance = 0.42f, .vca_exponential = false, .vca_base_gain = 0.8f,
      .glide_s = 0.0f, .cable_count = 0, .cables = { {0} }
    },
    {
      .name = "CHARIOTS FIRE", .poly_mode = true, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_SAW, M55_WAVE_SAW, M55_WAVE_RECT }, .vco_base_hz = { 440.0f, 440.0f, 220.0f },
      .vco_fine_cents = { 0.0f, 11.0f, -7.0f }, .vco_pw = { 0.5f, 0.5f, 0.5f },
      .vco_fm_index = { 0.0f, 0.0f, 0.0f }, .mix = { 1.0f, 1.0f, 1.0f },
      .noise_mix = 0.02f, .noise_mode = M55_NOISE_PINK,
      .lfo_rate_hz = 4.0f, .lfo_wave = 0, .lfo_pitch = 0.0f, .lfo_amp = 0.0f,
      .env_attack_s = 0.14f, .env_decay_s = 0.45f, .env_sustain = 0.85f, .env_release_s = 0.75f,
      .vcf_cutoff_hz = 420.0f, .vcf_resonance = 0.25f, .vca_exponential = false, .vca_base_gain = 0.8f,
      .glide_s = 0.0f, .cable_count = 0, .cables = { {0} }
    },
    {
      .name = "SHINE ON", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_SAW, M55_WAVE_TRIANGLE, M55_WAVE_SINE }, .vco_base_hz = { 440.0f, 440.0f, 440.0f },
      .vco_fine_cents = { 0.0f, 8.5f, 0.0f }, .vco_pw = { 0.5f, 0.5f, 0.5f },
      .vco_fm_index = { 0.0f, 0.0f, 0.0f }, .mix = { 1.0f, 1.0f, 0.0f },
      .noise_mix = 0.0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 4.0f, .lfo_wave = 0, .lfo_pitch = 0.0f, .lfo_amp = 0.0f,
      .env_attack_s = 0.18f, .env_decay_s = 0.65f, .env_sustain = 0.85f, .env_release_s = 0.9f,
      .vcf_cutoff_hz = 1450.0f, .vcf_resonance = 0.22f, .vca_exponential = false, .vca_base_gain = 0.8f,
      .glide_s = 0.0f, .cable_count = 1, .cables = { { M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.4f, true } }
    },
    {
      .name = "AUTOBAHN", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_SAW, M55_WAVE_RECT, M55_WAVE_SINE }, .vco_base_hz = { 440.0f, 440.0f, 440.0f },
      .vco_fine_cents = { 0.0f, 3.5f, 0.0f }, .vco_pw = { 0.5f, 0.5f, 0.5f },
      .vco_fm_index = { 0.0f, 0.0f, 0.0f }, .mix = { 1.0f, 1.0f, 0.0f },
      .noise_mix = 0.0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 4.0f, .lfo_wave = 0, .lfo_pitch = 0.0f, .lfo_amp = 0.0f,
      .env_attack_s = 0.003f, .env_decay_s = 0.17f, .env_sustain = 0.3f, .env_release_s = 0.095f,
      .vcf_cutoff_hz = 1650.0f, .vcf_resonance = 0.34f, .vca_exponential = false, .vca_base_gain = 0.8f,
      .glide_s = 0.0f, .cable_count = 1, .cables = { { M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.58f, true } }
    },
    {
      .name = "CARS", .poly_mode = false, .octave_shift = 0, .master_gain = 0.75f,
      .vco_wave = { M55_WAVE_SAW, M55_WAVE_RECT, M55_WAVE_SINE }, .vco_base_hz = { 440.0f, 440.0f, 440.0f },
      .vco_fine_cents = { 0.0f, 6.5f, 0.0f }, .vco_pw = { 0.5f, 0.45f, 0.5f },
      .vco_fm_index = { 0.0f, 0.0f, 0.0f }, .mix = { 1.0f, 1.0f, 0.0f },
      .noise_mix = 0.0f, .noise_mode = M55_NOISE_WHITE,
      .lfo_rate_hz = 4.0f, .lfo_wave = 0, .lfo_pitch = 0.0f, .lfo_amp = 0.0f,
      .env_attack_s = 0.004f, .env_decay_s = 0.22f, .env_sustain = 0.6f, .env_release_s = 0.14f,
      .vcf_cutoff_hz = 2400.0f, .vcf_resonance = 0.25f, .vca_exponential = false, .vca_base_gain = 0.8f,
      .glide_s = 0.0f, .cable_count = 1, .cables = { { M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.42f, true } }
    }
};
static const char *const FACTORY_NAMES[M55_FACTORY_PATCH_COUNT] = {
  "LUCKY MAN", "TOMITA CHOIR", "FRANKEN SWOOSH", "POP CORN", "ALIEN DRONE", "MONO GLIDE", "MODULAR FX", "ENGINE IN G", "LEAD SEQ", "EPIC BRASS", "KARN EVIL 9 SEQ", "TD SCHULZE SEQ", "PULSE VAR", "SOLAR BRASS VAR", "REACTOR PULSE", "REACTOR BASS", "CHROME PLUCK", "AFTERGLOW PAD", "LONG ARC BASS", "RAINGLASS GTR", "M55 PIANO", "SYNTH LEAD", "VIOLIN", "CELLO", "E GUITAR", "TRUMPET", "SAXOPHONE", "FLUTE", "CLARINET", "ORGAN", "DISCO CIRCUIT", "CHARIOTS FIRE", "SHINE ON", "AUTOBAHN", "CARS"
};
bool m55_factory_patch_get(unsigned index, m55_patch_t *out)
{
    if (!out || index >= M55_FACTORY_PATCH_COUNT) return false;
    *out = FACTORY[index];
    out->m55_952_mode = M55_952_OFF;
    out->m55_952_priority = M55_952_PRIO_LOW;
    out->m55_952_retrig_rule = M55_952_RETRIG_ANY_NEW_KEY;
    return true;
}
const char *m55_factory_patch_name(unsigned index)
{
    return index < M55_FACTORY_PATCH_COUNT ? FACTORY_NAMES[index] : "INVALID";
}
