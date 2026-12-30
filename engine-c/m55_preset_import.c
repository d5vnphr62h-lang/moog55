#include "m55_preset_import.h"
#include <math.h>
#include <string.h>

static int finite_range(float x, float lo, float hi)
{
    return isfinite(x) && x >= lo && x <= hi;
}

static int terminated_name(const char *s, size_t *length)
{
    size_t n = 0;
    if (!s) return 0;
    while (n < 16u && s[n]) ++n;
    if (n == 0u || n > 15u) return 0;
    *length = n;
    return 1;
}

m55_preset_import_result_t m55_preset_import_dsp(
    const m55_preset_dsp_input_t *in,
    const m55_patch_t *base,
    m55_patch_t *out)
{
    m55_patch_t candidate;
    size_t name_len;
    unsigned i, j;

    if (!in || !base || !out) return M55_PRESET_IMPORT_NULL;
    if (!terminated_name(in->name, &name_len)) return M55_PRESET_IMPORT_NAME;
    if (in->octave < -2 || in->octave > 2 ||
        in->noise_mode < 0 || in->noise_mode >= M55_NOISE_COUNT ||
        in->lfo_wave < 0 || in->lfo_wave > 3 ||
        in->env_model < M55_ENV_MODEL_LEGACY_ADSR ||
        in->env_model > M55_ENV_MODEL_911_DUAL)
        return M55_PRESET_IMPORT_ENUM;
    if (in->cable_count > M55_MAX_CABLES) return M55_PRESET_IMPORT_CABLE_COUNT;

    if (!finite_range(in->master, 0.0f, 2.0f) ||
        !finite_range(in->noise_mix, 0.0f, 2.0f) ||
        !finite_range(in->lfo_hz, 0.0f, 30.0f) ||
        !finite_range(in->lfo_pitch, 0.0f, 2.0f) ||
        !finite_range(in->lfo_amp, 0.0f, 2.0f) ||
        !finite_range(in->attack, 0.0f, 10.0f) ||
        !finite_range(in->decay, 0.0f, 10.0f) ||
        !finite_range(in->sustain, 0.0f, 1.0f) ||
        !finite_range(in->release, 0.0f, 10.0f) ||
        !finite_range(in->cutoff, 1.0f, 20000.0f) ||
        !finite_range(in->resonance, 0.0f, 1.0f) ||
        !finite_range(in->vca_gain, 0.0f, 2.0f) ||
        !finite_range(in->glide, 0.0f, 5.0f))
        return M55_PRESET_IMPORT_NONFINITE;

    for (i = 0; i < 3u; ++i) {
        if (in->wave[i] < 0 || in->wave[i] >= M55_WAVE_COUNT)
            return M55_PRESET_IMPORT_ENUM;
        if (!finite_range(in->base_hz[i], 1.0f, 20000.0f) ||
            !finite_range(in->fine_cents[i], -1200.0f, 1200.0f) ||
            !finite_range(in->pulse_width[i], 0.01f, 0.99f) ||
            !finite_range(in->fm_index[i], 0.0f, 2.0f) ||
            !finite_range(in->mix[i], 0.0f, 2.0f))
            return M55_PRESET_IMPORT_RANGE;
    }

    {
        const m55_911_params_t *eg[2] = { &in->eg_a, &in->eg_b };
        for (i = 0; i < 2u; ++i) {
            const m55_911_params_t *p = eg[i];
            const float values[5] = { p->delay_s, p->attack_s, p->decay_s, p->sustain, p->release_s };
            unsigned k;
            for (k = 0; k < 5u; ++k)
                if (!isfinite(values[k])) return M55_PRESET_IMPORT_NONFINITE;
            if (p->delay_s < 0.0f || p->delay_s > 10.0f ||
                p->attack_s < 0.0f || p->attack_s > 10.0f ||
                p->decay_s < 0.0f || p->decay_s > 10.0f ||
                p->sustain < 0.0f || p->sustain > 1.0f ||
                p->release_s < 0.0f || p->release_s > 10.0f)
                return M55_PRESET_IMPORT_RANGE;
        }
    }

    for (i = 0; i < in->cable_count; ++i) {
        const m55_cable_t *c = &in->cables[i];
        if (c->src >= M55_SRC_COUNT || c->dst >= M55_DST_COUNT ||
            c->sig_type < M55_SIG_AUDIO || c->sig_type >= M55_SIG_COUNT ||
            !finite_range(c->amount, -1.0f, 1.0f) ||
            !m55_cable_compatible((m55_src_t)c->src, (m55_dst_t)c->dst, c->sig_type))
            return M55_PRESET_IMPORT_CABLE_INVALID;
        for (j = 0; j < i; ++j) {
            const m55_cable_t *prior = &in->cables[j];
            if (prior->src == c->src && prior->dst == c->dst &&
                prior->sig_type == c->sig_type)
                return M55_PRESET_IMPORT_CABLE_DUPLICATE;
        }
    }

    candidate = *base;
    memset(candidate.name, 0, sizeof candidate.name);
    memcpy(candidate.name, in->name, name_len);
    candidate.poly_mode = in->poly;
    candidate.octave_shift = (int8_t)in->octave;
    candidate.master_gain = in->master;
    for (i = 0; i < 3u; ++i) {
        candidate.vco_wave[i] = (m55_wave_t)in->wave[i];
        candidate.vco_base_hz[i] = in->base_hz[i];
        candidate.vco_fine_cents[i] = in->fine_cents[i];
        candidate.vco_pw[i] = in->pulse_width[i];
        candidate.vco_fm_index[i] = in->fm_index[i];
        candidate.mix[i] = in->mix[i];
    }
    candidate.noise_mix = in->noise_mix;
    candidate.noise_mode = (m55_noise_mode_t)in->noise_mode;
    candidate.lfo_rate_hz = in->lfo_hz;
    candidate.lfo_wave = (uint8_t)in->lfo_wave;
    candidate.lfo_pitch = in->lfo_pitch;
    candidate.lfo_amp = in->lfo_amp;
    candidate.env_attack_s = in->attack;
    candidate.env_decay_s = in->decay;
    candidate.env_sustain = in->sustain;
    candidate.env_release_s = in->release;
    candidate.vcf_cutoff_hz = in->cutoff;
    candidate.vcf_resonance = in->resonance;
    candidate.vca_exponential = in->vca_exponential;
    candidate.vca_base_gain = in->vca_gain;
    candidate.glide_s = in->glide;
    candidate.env_model = (m55_env_model_t)in->env_model;
    candidate.eg_a_params = in->eg_a;
    candidate.eg_b_params = in->eg_b;
    candidate.cable_count = in->cable_count;
    memset(candidate.cables, 0, sizeof candidate.cables);
    for (i = 0; i < in->cable_count; ++i) {
        candidate.cables[i] = in->cables[i];
        candidate.cables[i].enabled = true;
    }
    *out = candidate;
    return M55_PRESET_IMPORT_OK;
}
