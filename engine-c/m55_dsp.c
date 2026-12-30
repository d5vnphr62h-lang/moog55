#include "m55_dsp.h"
#include <math.h>
#include <string.h>
#include <limits.h>

/* Keep the legacy patch waveform ABI aligned with the extracted 921 kernel. */
_Static_assert((int)M55_WAVE_SINE == (int)M55_921_SINE, "921 sine enum mismatch");
_Static_assert((int)M55_WAVE_TRIANGLE == (int)M55_921_TRIANGLE, "921 triangle enum mismatch");
_Static_assert((int)M55_WAVE_SAW == (int)M55_921_SAW, "921 saw enum mismatch");
_Static_assert((int)M55_WAVE_RECT == (int)M55_921_PULSE, "921 pulse enum mismatch");

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static float clamp_finite(float x, float lo, float hi, float fallback) {
    if (!isfinite(x)) return fallback;
    return x < lo ? lo : (x > hi ? hi : x);
}
static float wrap_phase(float x) {
    if (!isfinite(x)) return 0.0f;
    x = fmodf(x, 1.0f);
    return x < 0.0f ? x + 1.0f : x;
}
static uint32_t random_u32(uint32_t *state) {
    uint32_t x = *state ? *state : 0x55921A04u;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5; *state = x; return x;
}
static float noise_sample(m55_engine_t *e, m55_noise_mode_t mode) {
    const float white = (float)(random_u32(&e->rng_state) & 0x00ffffffu) / 8388608.0f - 1.0f;
    if (mode == M55_NOISE_WHITE) return white;
    e->pink_b[0] = 0.99886f * e->pink_b[0] + white * 0.0555179f;
    e->pink_b[1] = 0.99332f * e->pink_b[1] + white * 0.0750759f;
    e->pink_b[2] = 0.96900f * e->pink_b[2] + white * 0.1538520f;
    e->pink_b[3] = 0.86650f * e->pink_b[3] + white * 0.3104856f;
    e->pink_b[4] = 0.55000f * e->pink_b[4] + white * 0.5329522f;
    e->pink_b[5] = -0.7616f * e->pink_b[5] - white * 0.0168980f;
    const float y = (e->pink_b[0] + e->pink_b[1] + e->pink_b[2] + e->pink_b[3] + e->pink_b[4] + e->pink_b[5] + e->pink_b[6] + white * 0.5362f) * 0.11f;
    e->pink_b[6] = white * 0.115926f;
    return clamp_finite(y, -1.25f, 1.25f, 0.0f);
}

bool m55_cable_compatible(uint8_t src, uint8_t dst, m55_sig_type_t type) {
    if (src >= M55_SRC_COUNT || dst >= M55_DST_COUNT || type < M55_SIG_AUDIO || type >= M55_SIG_COUNT) return false;
    switch (type) {
        case M55_SIG_AUDIO:
            return (src == M55_SRC_VCO1_OUT || src == M55_SRC_VCO2_OUT || src == M55_SRC_VCO3_OUT || src == M55_SRC_NOISE || src == M55_SRC_VCF_OUT) &&
                   (dst == M55_DST_VCO1_LIN_FM || dst == M55_DST_VCO2_LIN_FM || dst == M55_DST_VCO3_LIN_FM || dst == M55_DST_VCF_CUTOFF || dst == M55_DST_VCA_GAIN);
        case M55_SIG_CV:
            /* LFO is global; voice-derived sources use voice 0 as the documented global modulation tap. */
            if (dst == M55_DST_LFO_RATE) return src == M55_SRC_LFO_OUT || src == M55_SRC_EG1_OUT ||
                src == M55_SRC_VCF_OUT || src == M55_SRC_TRIG1 || src == M55_SRC_EXT1 || src == M55_SRC_EXT2 || src == M55_SRC_VCO1_OUT ||
                src == M55_SRC_VCO2_OUT || src == M55_SRC_VCO3_OUT;
            return (src == M55_SRC_LFO_OUT || src == M55_SRC_EG1_OUT || src == M55_SRC_EG2_OUT || src == M55_SRC_VCO1_OUT || src == M55_SRC_VCO2_OUT || src == M55_SRC_VCO3_OUT || src == M55_SRC_VCF_OUT || src == M55_SRC_EXT1 || src == M55_SRC_EXT2) &&
                   (dst == M55_DST_VCO1_1V_OCT || dst == M55_DST_VCO2_1V_OCT || dst == M55_DST_VCO3_1V_OCT || dst == M55_DST_VCO1_PWM || dst == M55_DST_VCO2_PWM || dst == M55_DST_VCO3_PWM || dst == M55_DST_VCF_CUTOFF || dst == M55_DST_VCA_GAIN) &&
                   (src != M55_SRC_EG2_OUT || dst == M55_DST_VCA_GAIN);
        case M55_SIG_GATE:
            return (src == M55_SRC_LFO_OUT || src == M55_SRC_EG1_OUT || src == M55_SRC_TRIG1) &&
                   (dst == M55_DST_VCF_CUTOFF || dst == M55_DST_VCA_GAIN || dst == M55_DST_LFO_RATE);
        case M55_SIG_TRIGGER:
            if (dst == M55_DST_VCO2_SYNC) return src == M55_SRC_VCO1_OUT;
            if (dst == M55_DST_VCO3_SYNC) return src == M55_SRC_VCO1_OUT || src == M55_SRC_VCO2_OUT;
            return (src == M55_SRC_LFO_OUT || src == M55_SRC_EG1_OUT || src == M55_SRC_TRIG1) &&
                   (dst == M55_DST_VCF_CUTOFF || dst == M55_DST_VCA_GAIN || dst == M55_DST_LFO_RATE);
        default: return false;
    }
}

static m55_patch_t sanitize_patch(const m55_patch_t *src) {
    m55_patch_t p = *src;
    p.name[sizeof(p.name) - 1] = '\0';
    p.octave_shift = (int8_t)clamp_finite((float)p.octave_shift, -4.0f, 4.0f, 0.0f);
    p.master_gain = clamp_finite(p.master_gain, 0.0f, 2.0f, 0.0f);
    p.lfo_rate_hz = clamp_finite(p.lfo_rate_hz, 0.01f, 30.0f, 4.0f);
    if ((int)p.noise_mode < 0 || p.noise_mode >= M55_NOISE_COUNT) p.noise_mode = M55_NOISE_WHITE;
    p.env_attack_s = clamp_finite(p.env_attack_s, 0.0005f, 10.0f, 0.01f);
    p.env_decay_s = clamp_finite(p.env_decay_s, 0.001f, 10.0f, 0.2f);
    p.env_sustain = clamp_finite(p.env_sustain, 0.0f, 1.0f, 0.0f);
    p.env_release_s = clamp_finite(p.env_release_s, 0.001f, 10.0f, 0.25f);
    if (p.env_model != M55_ENV_MODEL_911_DUAL) p.env_model = M55_ENV_MODEL_LEGACY_ADSR;
    if (p.m55_952_mode < M55_952_OFF || p.m55_952_mode > M55_952_DUO) p.m55_952_mode = M55_952_OFF;
    if (p.m55_952_priority < M55_952_PRIO_LOW || p.m55_952_priority > M55_952_PRIO_LAST)
        p.m55_952_priority = M55_952_PRIO_LOW;
    if (p.m55_952_retrig_rule < M55_952_RETRIG_NONE ||
        p.m55_952_retrig_rule > M55_952_RETRIG_NEW_EXTREME)
        p.m55_952_retrig_rule = M55_952_RETRIG_ANY_NEW_KEY;
    p.eg_a_params.delay_s = clamp_finite(p.eg_a_params.delay_s, 0.0f, 10.0f, 0.0f);
    p.eg_a_params.attack_s = clamp_finite(p.eg_a_params.attack_s, 0.0f, 10.0f, p.env_attack_s);
    p.eg_a_params.decay_s = clamp_finite(p.eg_a_params.decay_s, 0.0f, 10.0f, p.env_decay_s);
    p.eg_a_params.sustain = clamp_finite(p.eg_a_params.sustain, 0.0f, 1.0f, p.env_sustain);
    p.eg_a_params.release_s = clamp_finite(p.eg_a_params.release_s, 0.0f, 10.0f, p.env_release_s);
    p.eg_b_params.delay_s = clamp_finite(p.eg_b_params.delay_s, 0.0f, 10.0f, 0.0f);
    p.eg_b_params.attack_s = clamp_finite(p.eg_b_params.attack_s, 0.0f, 10.0f, p.env_attack_s);
    p.eg_b_params.decay_s = clamp_finite(p.eg_b_params.decay_s, 0.0f, 10.0f, p.env_decay_s);
    p.eg_b_params.sustain = clamp_finite(p.eg_b_params.sustain, 0.0f, 1.0f, p.env_sustain);
    p.eg_b_params.release_s = clamp_finite(p.eg_b_params.release_s, 0.0f, 10.0f, p.env_release_s);
    p.vcf_cutoff_hz = clamp_finite(p.vcf_cutoff_hz, 20.0f, 18000.0f, 1000.0f);
    p.vcf_resonance = clamp_finite(p.vcf_resonance, 0.0f, 0.96f, 0.0f);
    p.vca_base_gain = clamp_finite(p.vca_base_gain, 0.0f, 2.0f, 0.0f);
    p.lfo_wave = (uint8_t)clamp_finite((float)p.lfo_wave, 0.0f, 3.0f, 0.0f);
    p.lfo_pitch = clamp_finite(p.lfo_pitch, 0.0f, 2.0f, 0.0f);
    p.lfo_amp = clamp_finite(p.lfo_amp, 0.0f, 2.0f, 0.0f);
    p.glide_s = clamp_finite(p.glide_s, 0.0f, 5.0f, 0.0f);
    p.noise_mix = clamp_finite(p.noise_mix, 0.0f, 2.0f, 0.0f);
    for (int i = 0; i < 3; ++i) p.mix[i] = clamp_finite(p.mix[i], 0.0f, 2.0f, 1.0f);
    if (p.cable_count > M55_MAX_CABLES) p.cable_count = M55_MAX_CABLES;
    for (int i = 0; i < 3; ++i) {
        if ((int)p.vco_wave[i] < 0 || p.vco_wave[i] >= M55_WAVE_COUNT) p.vco_wave[i] = M55_WAVE_SAW;
        p.vco_base_hz[i] = clamp_finite(p.vco_base_hz[i], 1.0f, 10000.0f, 440.0f);
        p.vco_fine_cents[i] = clamp_finite(p.vco_fine_cents[i], -100.0f, 100.0f, 0.0f);
        p.vco_pw[i] = clamp_finite(p.vco_pw[i], 0.05f, 0.95f, 0.5f);
        p.vco_fm_index[i] = clamp_finite(p.vco_fm_index[i], 0.0f, 16.0f, 0.0f);
    }
    uint8_t kept = 0;
    for (uint8_t i = 0; i < p.cable_count; ++i) {
        m55_cable_t c = p.cables[i];
        if (!c.enabled || !m55_cable_compatible(c.src, c.dst, c.sig_type)) continue;
        c.amount = clamp_finite(c.amount, -1.0f, 1.0f, 0.0f);
        p.cables[kept++] = c;
    }
    p.cable_count = kept;
    return p;
}

static m55_fx_params_t sanitize_fx(const m55_fx_params_t *src)
{
    m55_fx_params_t fx = *src;
    fx.drive = clamp_finite(fx.drive, 0.0f, 1.0f, 0.0f);
    fx.delay_mix = clamp_finite(fx.delay_mix, 0.0f, 1.0f, 0.0f);
    fx.delay_time_s = clamp_finite(fx.delay_time_s, 0.01f, 1.2f, 0.35f);
    fx.delay_feedback = clamp_finite(fx.delay_feedback, 0.0f, 0.9f, 0.0f);
    fx.reverb_mix = clamp_finite(fx.reverb_mix, 0.0f, 1.0f, 0.0f);
    fx.reverb_decay_s = clamp_finite(fx.reverb_decay_s, 0.1f, 6.0f, 2.0f);
    return fx;
}

float m55_note_to_freq_1v_oct(float note, int8_t octave, float cents, float cv_octaves, float base_hz) {
    const float base = (isfinite(base_hz) && base_hz > 1.0f && base_hz < 10000.0f) ? base_hz : 440.0f;
    const float semitones = (note - 69.0f) + clamp_finite((float)octave, -4.0f, 4.0f, 0.0f) * 12.0f + clamp_finite(cents, -100.0f, 100.0f, 0.0f);
    const float hz = base * exp2f(semitones / 12.0f + clamp_finite(cv_octaves, -8.0f, 8.0f, 0.0f));
    return clamp_finite(hz, 0.01f, 20000.0f, 440.0f);
}

static bool pop_event(m55_engine_t *e, m55_event_t *out) {
    const unsigned tail = atomic_load_explicit(&e->evt_tail, memory_order_relaxed);
    const unsigned head = atomic_load_explicit(&e->evt_head, memory_order_acquire);
    if (tail == head) return false;
    *out = e->evt_ring[tail];
    atomic_store_explicit(&e->evt_tail, (tail + 1u) % M55_EVENT_QUEUE_CAP, memory_order_release);
    return true;
}
static void reset_filter(m55_voice_t *v) {
    m55_904a_reset(&v->vcf);
}
static bool age_is_older(uint32_t a, uint32_t b) {
    /* Serial-number arithmetic: valid while compared ages differ by less than 2^31 events. */
    return a != b && (uint32_t)(b - a) < 0x80000000u;
}
static int patch_voice_limit(const m55_patch_t *p)
{
    if (p->m55_952_mode == M55_952_DUO) return 2;
    return p->poly_mode ? M55_MAX_VOICES : 1;
}
/* DUO only: param_id 1/2 addresses voice 0/1; 0 keeps automatic allocation. */
static void note_on(m55_engine_t *e, const m55_patch_t *p, uint8_t note, uint8_t velocity, uint16_t slot) {
    int index = 0;
    const int voice_limit = patch_voice_limit(p);
    if (p->m55_952_mode == M55_952_DUO && (slot == 1u || slot == 2u)) {
        index = (int)slot - 1;
    } else if (voice_limit > 1) {
        index = -1;
        for (int i = 0; i < voice_limit; ++i) {
            if (!e->voices[i].gate && (p->env_model == M55_ENV_MODEL_911_DUAL
                ? (e->voices[i].eg_a_state.stage == M55_911_IDLE && e->voices[i].eg_b_state.stage == M55_911_IDLE)
                : e->voices[i].env_stage == M55_ENV_IDLE)) { index = i; break; }
        }
        if (index < 0) { /* prefer the oldest voice that is already releasing, else the oldest held one */
            for (int i = 0; i < voice_limit; ++i)
                if (!e->voices[i].gate && (index < 0 || age_is_older(e->voices[i].age, e->voices[index].age))) index = i;
            if (index < 0) {
                index = 0;
                for (int i = 1; i < voice_limit; ++i) if (age_is_older(e->voices[i].age, e->voices[index].age)) index = i;
            }
        }
    }
    m55_voice_t *v = &e->voices[index];
    const bool was_idle = p->env_model == M55_ENV_MODEL_911_DUAL
        ? (v->eg_a_state.stage == M55_911_IDLE && v->eg_b_state.stage == M55_911_IDLE)
        : v->env_stage == M55_ENV_IDLE;
    if (was_idle) {
        reset_filter(v);
        memset(v->phase, 0, sizeof(v->phase));
        memset(v->prev_osc_sample, 0, sizeof(v->prev_osc_sample));
        if (p->env_model == M55_ENV_MODEL_911_DUAL) {
            m55_911_init(&v->eg_a_state);
            m55_911_init(&v->eg_b_state);
            v->eg_a_level = v->eg_b_level = 0.0f;
        }
    }
    /* glide: mono glides from the last pitch, poly only when a voice is stolen */
    if (!(p->glide_s > 0.0f) || !v->pitch_set || (voice_limit > 1 && was_idle)) v->pitch = (float)note;
    v->pitch_set = true;
    v->active_note = note;
    v->velocity = (float)velocity / 127.0f;
    v->gate = true;
    v->env_stage = M55_ENV_ATTACK; /* env_level continues (no click); idle voices are already 0 */
    v->release_start_level = 0.0f;
    if (p->env_model == M55_ENV_MODEL_911_DUAL) {
        /* A fresh note-on is a new trigger edge even if the previous 1 ms pulse is active. */
        v->eg_a_state.trigger_prev = false;
        v->eg_b_state.trigger_prev = false;
    }
    v->trig_samples_rem = (uint32_t)fmaxf(1.0f, floorf(0.001f * e->sample_rate + 0.5f));
    v->age = ++e->voice_clock;
}
static void note_off(m55_engine_t *e, const m55_patch_t *p, uint8_t note, uint16_t slot) {
    const int count = patch_voice_limit(p);
    for (int i = 0; i < count; ++i) {
        m55_voice_t *v = &e->voices[i];
        if (p->m55_952_mode == M55_952_DUO && slot != 0u && slot != (uint16_t)(i + 1)) continue;
        if (v->gate && v->active_note == note) {
            v->gate = false;
            if (v->env_stage != M55_ENV_IDLE && v->env_stage != M55_ENV_RELEASE) {
                v->release_start_level = clamp_finite(v->env_level, 0.0f, 1.0f, 0.0f);
                v->env_stage = M55_ENV_RELEASE;
            }
        }
    }
}
static float envelope_step(m55_voice_t *v, const m55_patch_t *p, float dt) {
    const float attack = clamp_finite(p->env_attack_s, 0.0005f, 10.0f, 0.01f);
    const float decay = clamp_finite(p->env_decay_s, 0.001f, 10.0f, 0.2f);
    const float sustain = clamp_finite(p->env_sustain, 0.0f, 1.0f, 0.0f);
    const float release = clamp_finite(p->env_release_s, 0.001f, 10.0f, 0.25f);
    const float step = clamp_finite(dt, 0.0f, 0.01f, 1.0f / 48000.0f);

    if (!v->gate && v->env_stage != M55_ENV_IDLE && v->env_stage != M55_ENV_RELEASE) {
        v->release_start_level = clamp_finite(v->env_level, 0.0f, 1.0f, 0.0f);
        v->env_stage = M55_ENV_RELEASE;
    }
    switch (v->env_stage) {
        case M55_ENV_ATTACK:
            v->env_level += step / attack;
            if (v->env_level >= 1.0f) { v->env_level = 1.0f; v->env_stage = M55_ENV_DECAY; }
            break;
        case M55_ENV_DECAY:
            v->env_level -= (1.0f - sustain) * step / decay;
            if (v->env_level <= sustain) { v->env_level = sustain; v->env_stage = M55_ENV_SUSTAIN; }
            break;
        case M55_ENV_SUSTAIN: v->env_level = sustain; break;
        case M55_ENV_RELEASE:
            v->env_level -= v->release_start_level * step / release;
            if (v->env_level <= 0.0001f || !isfinite(v->env_level)) {
                v->env_level = 0.0f; v->release_start_level = 0.0f; v->env_stage = M55_ENV_IDLE;
            }
            break;
        default: v->env_level = 0.0f; break;
    }
    return clamp_finite(v->env_level, 0.0f, 1.0f, 0.0f);
}

void m55_engine_init(m55_engine_t *e, float sample_rate) {
    if (!e) return;
    memset(e, 0, sizeof(*e));
    e->calibrated = true;
    e->sample_rate = (isfinite(sample_rate) && sample_rate > 1000.0f && sample_rate <= 192000.0f) ? sample_rate : 48000.0f;
    e->rng_state = 0x55921A04u;
    atomic_init(&e->patch_head, 0u); atomic_init(&e->patch_tail, 0u);
    atomic_init(&e->fx_head, 0u); atomic_init(&e->fx_tail, 0u);
    atomic_init(&e->evt_head, 0u); atomic_init(&e->evt_tail, 0u);
    e->fx_current = (m55_fx_params_t){ .delay_time_s = 0.35f, .reverb_decay_s = 2.0f };
    e->drive_k = 1.0f; e->drive_norm = 1.0f;
    e->drive_prev_input = 0.0f; e->drive_prev_wet = 0.0f;
    e->delay_write = 0u; e->delay_samples = 1u; e->delay_rng = 0xD31A7E55u;
    e->delay_tone_state = 0.0f;
    e->delay_tone_alpha = 1.0f - expf(-2.0f * (float)M_PI * 3800.0f / e->sample_rate);
    e->reverb_damp_alpha = 1.0f - expf(-2.0f * (float)M_PI * 6500.0f / e->sample_rate);
    e->reverb_comb_feedback[0] = powf(10.0f, -3.0f * ((float)M55_REVERB_COMB1_SAMPLES / e->sample_rate) / 2.0f);
    e->reverb_comb_feedback[1] = powf(10.0f, -3.0f * ((float)M55_REVERB_COMB2_SAMPLES / e->sample_rate) / 2.0f);
    e->reverb_comb_feedback[2] = powf(10.0f, -3.0f * ((float)M55_REVERB_COMB3_SAMPLES / e->sample_rate) / 2.0f);
    e->reverb_comb_feedback[3] = powf(10.0f, -3.0f * ((float)M55_REVERB_COMB4_SAMPLES / e->sample_rate) / 2.0f);
    e->dropped_events = 0u; e->dropped_patches = 0u; e->dropped_fx = 0u;
    m55_patch_t p; memset(&p, 0, sizeof(p));
    (void)strncpy(p.name, "M55_INIT", sizeof(p.name) - 1u);
    p.poly_mode = true; p.master_gain = 0.75f;
    for (int i = 0; i < 3; ++i) {
        p.vco_wave[i] = i == 0 ? M55_WAVE_SAW : (i == 1 ? M55_WAVE_TRIANGLE : M55_WAVE_SINE);
        p.vco_base_hz[i] = 440.0f; p.vco_pw[i] = 0.5f; p.vco_fm_index[i] = 0.25f;
    }
    p.mix[0] = p.mix[1] = p.mix[2] = 1.0f;
    p.lfo_rate_hz = 4.0f; p.noise_mode = M55_NOISE_WHITE;
    p.env_attack_s = 0.01f; p.env_decay_s = 0.2f; p.env_sustain = 0.7f; p.env_release_s = 0.25f;
    p.env_model = M55_ENV_MODEL_LEGACY_ADSR;
    p.m55_952_mode = M55_952_OFF;
    p.m55_952_priority = M55_952_PRIO_LOW;
    p.m55_952_retrig_rule = M55_952_RETRIG_ANY_NEW_KEY;
    p.eg_a_params = (m55_911_params_t){ .delay_s=0.0f, .attack_s=0.01f, .decay_s=0.2f, .sustain=0.7f, .release_s=0.25f };
    p.eg_b_params = p.eg_a_params;
    p.vcf_cutoff_hz = 1800.0f; p.vcf_resonance = 0.25f; p.vca_exponential = true; p.vca_base_gain = 0.8f;
    p.cable_count = 1; p.cables[0] = (m55_cable_t){ M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.45f, true };
    e->current_patch = sanitize_patch(&p);
}
bool m55_engine_try_set_patch(m55_engine_t *e, const m55_patch_t *p) {
    if (!e || !p) return false;
    const unsigned head = atomic_load_explicit(&e->patch_head, memory_order_relaxed);
    const unsigned tail = atomic_load_explicit(&e->patch_tail, memory_order_acquire);
    const unsigned next = (head + 1u) % M55_PATCH_QUEUE_CAP;
    if (next == tail) {
        /* Drop counters are plain integers: the SPSC contract gives this
         * function exactly one producer, and only the producer reads them. */
        ++e->dropped_patches;
        return false;
    }
    e->patch_queue[head] = sanitize_patch(p);
    atomic_store_explicit(&e->patch_head, next, memory_order_release);
    return true;
}
bool m55_engine_try_set_fx(m55_engine_t *e, const m55_fx_params_t *fx)
{
    if (!e || !fx) return false;
    const unsigned head = atomic_load_explicit(&e->fx_head, memory_order_relaxed);
    const unsigned tail = atomic_load_explicit(&e->fx_tail, memory_order_acquire);
    const unsigned next = (head + 1u) % M55_FX_QUEUE_CAP;
    if (next == tail) {
        ++e->dropped_fx;
        return false;
    }
    e->fx_queue[head] = sanitize_fx(fx);
    atomic_store_explicit(&e->fx_head, next, memory_order_release);
    return true;
}
void m55_engine_set_patch(m55_engine_t *e, const m55_patch_t *p) { (void)m55_engine_try_set_patch(e, p); }
static bool engine_push_event_with_priority(m55_engine_t *e, m55_event_t event, bool critical_release)
{
    unsigned head, tail, used, free_slots, next;
    if (!e) return false;
    if (event.type == M55_EVT_BEND) { if (!isfinite(event.value)) return false; }
    else if (event.type == M55_EVT_EXT) { if (event.param_id > 1u || !isfinite(event.value)) return false; }
    else {
        if (event.type != M55_EVT_NOTE_ON && event.type != M55_EVT_NOTE_OFF &&
            event.type != M55_EVT_NOTE_PITCH) return false;
        if (event.note > 127u || (event.type == M55_EVT_NOTE_ON && event.velocity > 127u)) return false;
    }
    if (critical_release && event.type != M55_EVT_NOTE_OFF) return false;
    head = atomic_load_explicit(&e->evt_head, memory_order_relaxed);
    tail = atomic_load_explicit(&e->evt_tail, memory_order_acquire);
    used = (head + M55_EVENT_QUEUE_CAP - tail) % M55_EVENT_QUEUE_CAP;
    free_slots = (M55_EVENT_QUEUE_CAP - 1u) - used;
    /* Keep a fixed reserve for Note Off bursts and CC123. Non-critical Note
     * On/CV/bend traffic cannot consume these final queue entries. */
    if (!critical_release && free_slots <= M55_EVENT_QUEUE_CRITICAL_RESERVE) {
        ++e->dropped_events;
        return false;
    }
    next = (head + 1u) % M55_EVENT_QUEUE_CAP;
    if (next == tail) {
        ++e->dropped_events;
        return false;
    }
    e->evt_ring[head] = event;
    atomic_store_explicit(&e->evt_head, next, memory_order_release);
    return true;
}

bool m55_engine_push_event(m55_engine_t *e, m55_event_t event)
{
    /* Preserve the legacy API contract while automatically protecting releases. */
    return engine_push_event_with_priority(e, event, event.type == M55_EVT_NOTE_OFF);
}

bool m55_engine_push_event_critical(m55_engine_t *e, m55_event_t event)
{
    return engine_push_event_with_priority(e, event, true);
}
/* The SPSC producer alone updates these counters; a plain read is sufficient
 * for diagnostics and avoids adding an atomic read-modify-write to the audio path. */
uint32_t m55_engine_get_dropped_events(const m55_engine_t *e)
{
    return e ? e->dropped_events : 0u;
}
uint32_t m55_engine_get_dropped_patches(const m55_engine_t *e)
{
    return e ? e->dropped_patches : 0u;
}

uint32_t m55_engine_discard_pending_events(m55_engine_t *e)
{
    unsigned tail, head, pending;
    if (!e) return 0u;
    /* The audio thread owns evt_tail. On the single-core target this runs
     * inside that consumer context, so the main-loop producer is paused. */
    tail = atomic_load_explicit(&e->evt_tail, memory_order_relaxed);
    head = atomic_load_explicit(&e->evt_head, memory_order_acquire);
    pending = (head + M55_EVENT_QUEUE_CAP - tail) % M55_EVENT_QUEUE_CAP;
    atomic_store_explicit(&e->evt_tail, head, memory_order_release);
    return (uint32_t)pending;
}

static void engine_render(m55_engine_t *e, float *out, float *out_left, float *out_right, size_t frames) {
    if (!e || (!out && (!out_left || !out_right))) return;
    const float fs = (isfinite(e->sample_rate) && e->sample_rate > 1000.0f && e->sample_rate <= 192000.0f) ? e->sample_rate : 48000.0f;
    const float dt = 1.0f / fs;
    /* Consume the latest effect settings at the audio-block boundary. The main
     * loop is the sole producer; this callback is the sole consumer. */
    {
        unsigned tail = atomic_load_explicit(&e->fx_tail, memory_order_relaxed);
        const unsigned head = atomic_load_explicit(&e->fx_head, memory_order_acquire);
        while (tail != head) {
            e->fx_current = e->fx_queue[tail];
            tail = (tail + 1u) % M55_FX_QUEUE_CAP;
        }
        atomic_store_explicit(&e->fx_tail, tail, memory_order_release);
        e->drive_k = 1.0f + 14.0f * e->fx_current.drive;
        e->drive_norm = e->fx_current.drive > 0.0001f ? tanhf(e->drive_k) : 1.0f;
        e->delay_samples = (uint32_t)(e->fx_current.delay_time_s * fs + 0.5f);
        if (e->delay_samples < 1u) e->delay_samples = 1u;
        if (e->delay_samples >= M55_DELAY_MAX_SAMPLES)
            e->delay_samples = M55_DELAY_MAX_SAMPLES - 1u;
        {
            const float decay = clamp_finite(e->fx_current.reverb_decay_s, 0.1f, 6.0f, 2.0f);
            e->reverb_comb_feedback[0] = powf(10.0f, -3.0f * ((float)M55_REVERB_COMB1_SAMPLES / fs) / decay);
            e->reverb_comb_feedback[1] = powf(10.0f, -3.0f * ((float)M55_REVERB_COMB2_SAMPLES / fs) / decay);
            e->reverb_comb_feedback[2] = powf(10.0f, -3.0f * ((float)M55_REVERB_COMB3_SAMPLES / fs) / decay);
            e->reverb_comb_feedback[3] = powf(10.0f, -3.0f * ((float)M55_REVERB_COMB4_SAMPLES / fs) / decay);
        }
    }
    for (size_t frame = 0; frame < frames; ++frame) {
        float monitor_vco[3] = {0.0f, 0.0f, 0.0f};
        float monitor_mix = 0.0f, monitor_vcf = 0.0f, monitor_vca = 0.0f;
        const unsigned pt = atomic_load_explicit(&e->patch_tail, memory_order_relaxed);
        const unsigned ph = atomic_load_explicit(&e->patch_head, memory_order_acquire);
        if (pt != ph) {
            e->current_patch = e->patch_queue[pt];
            atomic_store_explicit(&e->patch_tail, (pt + 1u) % M55_PATCH_QUEUE_CAP, memory_order_release);
        }
        const m55_patch_t *p = &e->current_patch;
        m55_event_t event;
        while (pop_event(e, &event)) {
            if (event.type == M55_EVT_NOTE_ON) {
                if (event.velocity == 0u) note_off(e, p, event.note, event.param_id);
                else note_on(e, p, event.note, event.velocity, event.param_id);
            } else if (event.type == M55_EVT_NOTE_OFF) note_off(e, p, event.note, event.param_id);
            else if (event.type == M55_EVT_NOTE_PITCH) {
                /* A priority handoff changes mono pitch without dropping gate
                 * or manufacturing a new envelope trigger edge. */
                if (p->m55_952_mode == M55_952_DUO) {
                    const unsigned channel = event.param_id;
                    if (channel < 2u && e->voices[channel].gate)
                        e->voices[channel].active_note = event.note;
                } else if (!p->poly_mode && e->voices[0].gate) {
                    e->voices[0].active_note = event.note;
                }
            }
            else if (event.type == M55_EVT_BEND) e->bend = clamp_finite(event.value, -24.0f, 24.0f, 0.0f);
            else if (event.type == M55_EVT_EXT) e->ext[event.param_id & 1u] = clamp_finite(event.value, -1.0f, 1.0f, 0.0f);
        }

        float lfo_mod = 0.0f;
        const bool dual_911 = p->env_model == M55_ENV_MODEL_911_DUAL;
        const float eg0 = dual_911 ? e->voices[0].eg_a_level : e->voices[0].env_level;
        for (uint8_t c = 0; c < p->cable_count; ++c) {
            const m55_cable_t *cable = &p->cables[c];
            if (!cable->enabled || cable->dst != M55_DST_LFO_RATE || !m55_cable_compatible(cable->src, cable->dst, cable->sig_type)) continue;
            float source = 0.0f;
            if (cable->src == M55_SRC_EG1_OUT) source = eg0;
            else if (cable->src == M55_SRC_LFO_OUT) source = e->lfo_prev_sample;
            else if (cable->src == M55_SRC_VCF_OUT) source = e->voices[0].vcf.output_prev;
            else if (cable->src == M55_SRC_TRIG1) source = e->voices[0].trig_samples_rem ? 1.0f : 0.0f;
            else if (cable->src == M55_SRC_EXT1) source = e->ext[0];
            else if (cable->src == M55_SRC_EXT2) source = e->ext[1];
            else if (cable->src == M55_SRC_VCO1_OUT) source = e->voices[0].prev_osc_sample[0];
            else if (cable->src == M55_SRC_VCO2_OUT) source = e->voices[0].prev_osc_sample[1];
            else if (cable->src == M55_SRC_VCO3_OUT) source = e->voices[0].prev_osc_sample[2];
            lfo_mod += clamp_finite(source, -1.25f, 1.25f, 0.0f) * clamp_finite(cable->amount, -1.0f, 1.0f, 0.0f) * 4.0f;
        }
        const float lfo_hz = clamp_finite(p->lfo_rate_hz + lfo_mod, 0.01f, 30.0f, 4.0f);
        e->lfo_phase = wrap_phase(e->lfo_phase + lfo_hz * dt);
        float lfo;
        switch (p->lfo_wave) {
            case 1: lfo = 1.0f - 4.0f * fabsf(e->lfo_phase - 0.5f); break;
            case 2: lfo = 2.0f * e->lfo_phase - 1.0f; break;
            case 3: lfo = e->lfo_phase < 0.5f ? 1.0f : -1.0f; break;
            default: lfo = sinf(2.0f * (float)M_PI * e->lfo_phase); break;
        }
        e->lfo_prev_sample = lfo;
        const float noise = noise_sample(e, p->noise_mode);
        float mix = 0.0f, mix_left = 0.0f, mix_right = 0.0f;
        int active = 0;
        const int voice_limit = patch_voice_limit(p);

        for (int vi = 0; vi < voice_limit; ++vi) {
            m55_voice_t *v = &e->voices[vi];
            const float trigger = v->trig_samples_rem ? 1.0f : 0.0f;
            if (v->trig_samples_rem) --v->trig_samples_rem;
            const float env = dual_911 ? 0.0f : envelope_step(v, p, dt);
            const float eg_a = dual_911 ? m55_911_process(&v->eg_a_state, &p->eg_a_params, v->gate, trigger > 0.0f, dt) : env;
            const float eg_b = dual_911 ? m55_911_process(&v->eg_b_state, &p->eg_b_params, v->gate, trigger > 0.0f, dt) : env;
            v->eg_a_level = eg_a;
            v->eg_b_level = eg_b;
            if (dual_911) {
                if (v->eg_a_state.stage == M55_911_IDLE && v->eg_b_state.stage == M55_911_IDLE && !v->gate) continue;
            } else if (v->env_stage == M55_ENV_IDLE && !v->gate) continue;
            ++active;
            float cv[3] = {0.0f, 0.0f, 0.0f}, fm[3] = {0.0f, 0.0f, 0.0f}, pw_mod[3] = {0.0f, 0.0f, 0.0f};
            float cutoff_mod = 0.0f, gain_mod = 0.0f;
            bool sync_vco2_from_vco1 = false, sync_vco3_from_vco1 = false, sync_vco3_from_vco2 = false;
            for (uint8_t c = 0; c < p->cable_count; ++c) {
                const m55_cable_t *cable = &p->cables[c];
                if (!cable->enabled || cable->dst == M55_DST_LFO_RATE || !m55_cable_compatible(cable->src, cable->dst, cable->sig_type)) continue;
                if (cable->sig_type == M55_SIG_TRIGGER && fabsf(cable->amount) > 1.0e-6f) {
                    if (cable->dst == M55_DST_VCO2_SYNC && cable->src == M55_SRC_VCO1_OUT) sync_vco2_from_vco1 = true;
                    if (cable->dst == M55_DST_VCO3_SYNC && cable->src == M55_SRC_VCO1_OUT) sync_vco3_from_vco1 = true;
                    if (cable->dst == M55_DST_VCO3_SYNC && cable->src == M55_SRC_VCO2_OUT) sync_vco3_from_vco2 = true;
                    if (cable->dst == M55_DST_VCO2_SYNC || cable->dst == M55_DST_VCO3_SYNC) continue;
                }
                float source = 0.0f;
                switch (cable->src) {
                    case M55_SRC_VCO1_OUT: source = v->prev_osc_sample[0]; break;
                    case M55_SRC_VCO2_OUT: source = v->prev_osc_sample[1]; break;
                    case M55_SRC_VCO3_OUT: source = v->prev_osc_sample[2]; break;
                    case M55_SRC_LFO_OUT: source = lfo; break;
                    case M55_SRC_EG1_OUT: source = eg_a; break;
                    case M55_SRC_EG2_OUT: source = eg_b; break;
                    case M55_SRC_NOISE: source = noise; break;
                    case M55_SRC_VCF_OUT: source = v->vcf.output_prev; break;
                    case M55_SRC_TRIG1: source = trigger; break;
                    case M55_SRC_EXT1: source = e->ext[0]; break;
                    case M55_SRC_EXT2: source = e->ext[1]; break;
                    default: continue;
                }
                const float value = source * cable->amount;
                switch (cable->dst) {
                    case M55_DST_VCO1_1V_OCT: cv[0] += value; break;
                    case M55_DST_VCO2_1V_OCT: cv[1] += value; break;
                    case M55_DST_VCO3_1V_OCT: cv[2] += value; break;
                    case M55_DST_VCO1_LIN_FM: fm[0] += value * p->vco_fm_index[0] * M55_LIN_FM_MAX_HZ; break;
                    case M55_DST_VCO2_LIN_FM: fm[1] += value * p->vco_fm_index[1] * M55_LIN_FM_MAX_HZ; break;
                    case M55_DST_VCO3_LIN_FM: fm[2] += value * p->vco_fm_index[2] * M55_LIN_FM_MAX_HZ; break;
                    case M55_DST_VCO1_PWM: pw_mod[0] += value * 0.45f; break;
                    case M55_DST_VCO2_PWM: pw_mod[1] += value * 0.45f; break;
                    case M55_DST_VCO3_PWM: pw_mod[2] += value * 0.45f; break;
                    case M55_DST_VCF_CUTOFF: cutoff_mod += value * M55_VCF_MOD_OCTAVES; break;
                    case M55_DST_VCA_GAIN: gain_mod += value; break;
                    default: break;
                }
            }
            if (p->glide_s > 0.0f) v->pitch += ((float)v->active_note - v->pitch) * (1.0f - expf(-dt * 4.0f / p->glide_s));
            else v->pitch = (float)v->active_note;
            const float pm = lfo * p->lfo_pitch * 0.5f;
            float oscillator_sum = 0.0f;
            float phase_step[3];
            for (int osc_index = 0; osc_index < 3; ++osc_index) {
                float frequency = m55_note_to_freq_1v_oct(v->pitch + e->bend, p->octave_shift, p->vco_fine_cents[osc_index], cv[osc_index] + pm, p->vco_base_hz[osc_index]);
                frequency = clamp_finite(frequency + fm[osc_index], 0.01f, 0.45f * fs, 440.0f);
                phase_step[osc_index] = frequency / fs;
            }
            bool master_wrap[3] = { false, false, false };
            for (int osc_index = 0; osc_index < 3; ++osc_index) {
                if (osc_index == 1 && sync_vco2_from_vco1 && master_wrap[0]) v->phase[1] = 0.0f;
                if (osc_index == 2 && ((sync_vco3_from_vco1 && master_wrap[0]) || (sync_vco3_from_vco2 && master_wrap[1]))) v->phase[2] = 0.0f;
                const float phase_before = v->phase[osc_index];
                const float next_phase = phase_before + phase_step[osc_index];
                master_wrap[osc_index] = next_phase >= 1.0f;
                const float pulse_width = clamp_finite(p->vco_pw[osc_index] + pw_mod[osc_index], 0.05f, 0.95f, p->vco_pw[osc_index]);
                const float sample = m55_921_process(phase_before, phase_step[osc_index], (uint8_t)p->vco_wave[osc_index], pulse_width, e->calibrated);
                v->prev_osc_sample[osc_index] = sample;
                monitor_vco[osc_index] += sample;
                v->phase[osc_index] = wrap_phase(next_phase);
                /* 984 input is assembled from the oscillator taps below. */
            }
            oscillator_sum = m55_984_process_sample(
                v->prev_osc_sample[0] * p->mix[0],
                v->prev_osc_sample[1] * p->mix[1],
                v->prev_osc_sample[2] * p->mix[2],
                noise * p->noise_mix) / 3.0f;
            monitor_mix += oscillator_sum;
            const float cutoff = clamp_finite(p->vcf_cutoff_hz * exp2f(clamp_finite(cutoff_mod, -8.0f, 8.0f, 0.0f)), 20.0f, 18000.0f, 1000.0f);
            const float filtered = m55_904a_process(&v->vcf, oscillator_sum, cutoff, p->vcf_resonance, fs, e->calibrated);
            monitor_vcf += filtered;
            float gain = m55_902_gain(
                p->vca_base_gain, dual_911 ? eg_b : env, v->velocity, gain_mod, p->vca_exponential);
            if (p->lfo_amp > 0.0f) gain *= 1.0f - p->lfo_amp * 0.5f * (1.0f + lfo);
            {
                const float voice_sample = filtered * gain;
                monitor_vca += voice_sample;
                mix += voice_sample;
                if (out_left && out_right) {
                    /* Pitch-spread poly voices across a conservative stereo field.
                     * Mono mode stays centred. L/R gains sum to 2, preserving the
                     * mono fold-down before the shared centred FX return. */
                    const float pan = p->poly_mode
                        ? clamp_finite(((float)v->active_note - 60.0f) / 72.0f, -0.5f, 0.5f, 0.0f)
                        : 0.0f;
                    mix_left += voice_sample * (1.0f - pan);
                    mix_right += voice_sample * (1.0f + pan);
                }
            }
        }
        const float voice_norm = active ? 1.0f / sqrtf((float)active) : 0.0f;
        const float normalized = mix * voice_norm;
        const float dry = clamp_finite(normalized * p->master_gain, -1.0f, 1.0f, 0.0f);
        /* Keep the pre-FX stereo side finite but do not clip L/R independently:
         * independent clipping breaks the mono fold-down at high poly peaks. */
        const float dry_left = clamp_finite(mix_left * voice_norm * p->master_gain, -8.0f, 8.0f, 0.0f);
        const float dry_right = clamp_finite(mix_right * voice_norm * p->master_gain, -8.0f, 8.0f, 0.0f);
        float output = dry;
        if (e->fx_current.drive > 0.0001f) {
            /* 2x linear upsampling into tanh, followed by a 3-tap low-pass
             * decimator. This is a compact alias-reduction approximation of
             * the webplayer's WaveShaperNode oversample='2x'. */
            const float midpoint = 0.5f * (e->drive_prev_input + dry);
            const float mid_wet = tanhf(e->drive_k * midpoint) / e->drive_norm;
            const float current_wet = tanhf(e->drive_k * dry) / e->drive_norm;
            output = clamp_finite(0.25f * e->drive_prev_wet +
                                  0.5f * mid_wet + 0.25f * current_wet,
                                  -1.0f, 1.0f, 0.0f);
            e->drive_prev_input = dry;
            e->drive_prev_wet = current_wet;
        } else {
            e->drive_prev_input = dry;
            e->drive_prev_wet = dry;
        }
        /* Fixed 1.2 s mono delay. The 16-bit ring is dithered on write to
         * keep memory bounded; feedback passes through a 3.8 kHz one-pole tone
         * stage, matching the webplayer's low-pass feedback loop. */
        {
            uint32_t read = e->delay_write + M55_DELAY_MAX_SAMPLES - e->delay_samples;
            if (read >= M55_DELAY_MAX_SAMPLES) read -= M55_DELAY_MAX_SAMPLES;
            const float delayed = (float)e->delay_buffer[read] * (1.0f / 32768.0f);
            e->delay_tone_state += e->delay_tone_alpha * (delayed - e->delay_tone_state);
            const float delay_mix = e->fx_current.delay_mix;
            const float feedback = e->fx_current.delay_feedback;
            const float feedback_input = clamp_finite(output + e->delay_tone_state * feedback,
                                                       -1.0f, 1.0f, 0.0f);
            const uint32_t r1 = random_u32(&e->delay_rng);
            const uint32_t r2 = random_u32(&e->delay_rng);
            const float dither = ((float)(r1 & 0xFFFFu) - (float)(r2 & 0xFFFFu)) * (1.0f / 65536.0f);
            int32_t stored = (int32_t)(feedback_input * 32767.0f + dither);
            if (stored > 32767) stored = 32767;
            if (stored < -32768) stored = -32768;
            e->delay_buffer[e->delay_write] = (int16_t)stored;
            if (delay_mix > 0.0001f)
                output = clamp_finite(output * (1.0f - 0.35f * delay_mix) +
                                      e->delay_tone_state * delay_mix,
                                      -1.0f, 1.0f, 0.0f);
            ++e->delay_write;
            if (e->delay_write >= M55_DELAY_MAX_SAMPLES) e->delay_write = 0u;
        }
        /* Lightweight Schroeder-style mono reverb. Four fixed comb lines feed
         * two all-pass diffusers; no allocation or variable-size memory. */
        {
            float wet = 0.0f;
            float delayed;
            delayed = e->reverb_comb1[e->reverb_comb_idx[0]];
            e->reverb_comb_lp[0] += e->reverb_damp_alpha * (delayed - e->reverb_comb_lp[0]);
            e->reverb_comb1[e->reverb_comb_idx[0]] = clamp_finite(output + e->reverb_comb_lp[0] * e->reverb_comb_feedback[0], -2.0f, 2.0f, 0.0f);
            if (++e->reverb_comb_idx[0] >= M55_REVERB_COMB1_SAMPLES) e->reverb_comb_idx[0] = 0u;
            wet += delayed;

            delayed = e->reverb_comb2[e->reverb_comb_idx[1]];
            e->reverb_comb_lp[1] += e->reverb_damp_alpha * (delayed - e->reverb_comb_lp[1]);
            e->reverb_comb2[e->reverb_comb_idx[1]] = clamp_finite(output + e->reverb_comb_lp[1] * e->reverb_comb_feedback[1], -2.0f, 2.0f, 0.0f);
            if (++e->reverb_comb_idx[1] >= M55_REVERB_COMB2_SAMPLES) e->reverb_comb_idx[1] = 0u;
            wet += delayed;

            delayed = e->reverb_comb3[e->reverb_comb_idx[2]];
            e->reverb_comb_lp[2] += e->reverb_damp_alpha * (delayed - e->reverb_comb_lp[2]);
            e->reverb_comb3[e->reverb_comb_idx[2]] = clamp_finite(output + e->reverb_comb_lp[2] * e->reverb_comb_feedback[2], -2.0f, 2.0f, 0.0f);
            if (++e->reverb_comb_idx[2] >= M55_REVERB_COMB3_SAMPLES) e->reverb_comb_idx[2] = 0u;
            wet += delayed;

            delayed = e->reverb_comb4[e->reverb_comb_idx[3]];
            e->reverb_comb_lp[3] += e->reverb_damp_alpha * (delayed - e->reverb_comb_lp[3]);
            e->reverb_comb4[e->reverb_comb_idx[3]] = clamp_finite(output + e->reverb_comb_lp[3] * e->reverb_comb_feedback[3], -2.0f, 2.0f, 0.0f);
            if (++e->reverb_comb_idx[3] >= M55_REVERB_COMB4_SAMPLES) e->reverb_comb_idx[3] = 0u;
            wet = 0.25f * (wet + delayed);

            {
                const float ap = -0.7f * wet + e->reverb_ap1[e->reverb_ap_idx[0]];
                e->reverb_ap1[e->reverb_ap_idx[0]] = wet + 0.7f * ap;
                if (++e->reverb_ap_idx[0] >= M55_REVERB_AP1_SAMPLES) e->reverb_ap_idx[0] = 0u;
                wet = ap;
            }
            {
                const float ap = -0.7f * wet + e->reverb_ap2[e->reverb_ap_idx[1]];
                e->reverb_ap2[e->reverb_ap_idx[1]] = wet + 0.7f * ap;
                if (++e->reverb_ap_idx[1] >= M55_REVERB_AP2_SAMPLES) e->reverb_ap_idx[1] = 0u;
                wet = ap;
            }
            output = clamp_finite(output * (1.0f - 0.25f * e->fx_current.reverb_mix) +
                                  wet * e->fx_current.reverb_mix,
                                  -1.0f, 1.0f, 0.0f);
        }
        {
            const float norm = voice_norm;
            const float taps[M55_MONITOR_CHANNELS] = {
                monitor_vco[0] * norm, monitor_vco[1] * norm, monitor_vco[2] * norm,
                monitor_mix * norm, monitor_vcf * norm, monitor_vca * norm, output
            };
            const uint8_t slot = e->monitor_write;
            for (uint8_t channel = 0u; channel < M55_MONITOR_CHANNELS; ++channel) {
                const float sample = clamp_finite(taps[channel], -4.0f, 4.0f, 0.0f);
                e->monitor_samples[channel][slot] = sample;
                e->monitor_rms[channel] += (sample * sample - e->monitor_rms[channel]) * (1.0f / (float)M55_MONITOR_SAMPLES);
                if (fabsf(sample) > e->monitor_peak[channel]) e->monitor_peak[channel] = fabsf(sample);
                else e->monitor_peak[channel] *= 0.995f;
            }
            e->monitor_write = (uint8_t)((slot + 1u) % M55_MONITOR_SAMPLES);
            if (e->monitor_count < M55_MONITOR_SAMPLES) ++e->monitor_count;
        }
        e->last_mono_sample = output;
        if (out) out[frame] = output;
        if (out_left && out_right) {
            /* Preserve the mono API exactly after the shared mono FX return.
             * Limit only the stereo side as the centre approaches full scale. */
            const float side = 0.5f * (dry_right - dry_left);
            const float side_limit = 1.0f - fabsf(output);
            const float bounded_side = clamp_finite(side, -side_limit, side_limit, 0.0f);
            out_left[frame] = output - bounded_side;
            out_right[frame] = output + bounded_side;
        }
    }
}

void m55_engine_render_f32(m55_engine_t *e, float *out, size_t frames)
{
    engine_render(e, out, NULL, NULL, frames);
}

void m55_engine_render_stereo_f32(m55_engine_t *e, float *left, float *right, size_t frames)
{
    engine_render(e, NULL, left, right, frames);
}
