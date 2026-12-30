#ifndef M55_DSP_H
#define M55_DSP_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "modules/m55_902.h"
#include "modules/m55_984.h"
#include "modules/m55_911.h"
#include "modules/m55_904a.h"
#include "modules/m55_921.h"
#ifdef __cplusplus
#include <atomic>
typedef std::atomic<unsigned> m55_atomic_uint; /* C++ <stdatomic.h> is only valid from C++23 */
#elif defined(PLAT_HOST) || defined(__linux__) || defined(__APPLE__)
#include <stdatomic.h>
typedef atomic_uint m55_atomic_uint;
#else
/* The PI32v2 app is single-core: main-loop input is the sole SPSC producer
 * and the audio callback is its sole interrupt-context consumer. Aligned
 * 32-bit volatile loads/stores plus compiler barriers are sufficient here;
 * the target toolchain has no lock-free C11 atomic runtime. Do not enable
 * fm1-base CPU2 or add another queue producer without replacing this path. */
typedef volatile uint32_t m55_atomic_uint;
#define memory_order_relaxed 0
#define memory_order_acquire 1
#define memory_order_release 2
static inline unsigned m55_target_atomic_load(const m55_atomic_uint *p, int order)
{
    const unsigned value = *p;
    if (order == memory_order_acquire)
        __asm__ volatile("" ::: "memory");
    return value;
}
static inline void m55_target_atomic_store(m55_atomic_uint *p, unsigned value, int order)
{
    if (order == memory_order_release)
        __asm__ volatile("" ::: "memory");
    *p = value;
    if (order == memory_order_release)
        __asm__ volatile("" ::: "memory");
}
#define atomic_init(p, value) (*(p) = (value))
#define atomic_load_explicit(p, order) m55_target_atomic_load((p), (order))
#define atomic_store_explicit(p, value, order) m55_target_atomic_store((p), (value), (order))
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define M55_MAX_VOICES 8
#define M55_MAX_CABLES 12
#define M55_MONITOR_CHANNELS 6u
#define M55_MONITOR_SAMPLES 64u
#define M55_EVENT_QUEUE_CAP 128u
#define M55_EVENT_QUEUE_CRITICAL_RESERVE 16u
#define M55_PATCH_QUEUE_CAP 8u
#define M55_FX_QUEUE_CAP 4u
#define M55_DELAY_MAX_SAMPLES 57601u /* 1.2 s at 48 kHz, with one wrap guard sample */
#define M55_REVERB_COMB1_SAMPLES 1493u
#define M55_REVERB_COMB2_SAMPLES 1601u
#define M55_REVERB_COMB3_SAMPLES 1747u
#define M55_REVERB_COMB4_SAMPLES 1867u
#define M55_REVERB_AP1_SAMPLES 225u
#define M55_REVERB_AP2_SAMPLES 556u
#define M55_LIN_FM_MAX_HZ 240.0f
#define M55_VCF_MOD_OCTAVES 4.0f

typedef enum { M55_WAVE_SINE, M55_WAVE_TRIANGLE, M55_WAVE_SAW, M55_WAVE_RECT, M55_WAVE_COUNT } m55_wave_t;
typedef enum { M55_NOISE_WHITE, M55_NOISE_PINK, M55_NOISE_COUNT } m55_noise_mode_t;
typedef enum { M55_ENV_IDLE, M55_ENV_ATTACK, M55_ENV_DECAY, M55_ENV_SUSTAIN, M55_ENV_RELEASE } m55_env_stage_t;
typedef enum { M55_ENV_MODEL_LEGACY_ADSR = 0, M55_ENV_MODEL_911_DUAL = 1 } m55_env_model_t;
typedef enum { M55_952_OFF = 0, M55_952_MONO_RETRIG = 1, M55_952_DUO = 2 } m55_952_mode_t;
typedef enum { M55_952_PRIO_LOW = 0, M55_952_PRIO_HIGH = 1, M55_952_PRIO_LAST = 2 } m55_952_priority_t;
typedef enum { M55_952_RETRIG_NONE = 0, M55_952_RETRIG_ANY_NEW_KEY = 1, M55_952_RETRIG_NEW_EXTREME = 2 } m55_952_retrig_rule_t;
typedef enum { M55_SRC_VCO1_OUT, M55_SRC_VCO2_OUT, M55_SRC_VCO3_OUT, M55_SRC_LFO_OUT, M55_SRC_EG1_OUT, M55_SRC_NOISE, M55_SRC_VCF_OUT, M55_SRC_TRIG1, M55_SRC_EXT1, M55_SRC_EXT2, M55_SRC_EG2_OUT, M55_SRC_COUNT } m55_src_t;
typedef enum { M55_DST_VCO1_1V_OCT, M55_DST_VCO1_LIN_FM, M55_DST_VCO2_1V_OCT, M55_DST_VCO2_LIN_FM, M55_DST_VCO3_1V_OCT, M55_DST_VCF_CUTOFF, M55_DST_VCA_GAIN, M55_DST_LFO_RATE, M55_DST_VCO1_PWM, M55_DST_VCO2_PWM, M55_DST_VCO3_PWM, M55_DST_VCO3_LIN_FM, M55_DST_VCO2_SYNC, M55_DST_VCO3_SYNC, M55_DST_COUNT } m55_dst_t;
typedef enum { M55_SIG_AUDIO, M55_SIG_CV, M55_SIG_GATE, M55_SIG_TRIGGER, M55_SIG_COUNT } m55_sig_type_t;
typedef enum { M55_EVT_NOTE_ON=1, M55_EVT_NOTE_OFF=2, M55_EVT_PARAM=3, M55_EVT_BEND=4 /* value = semitones */, M55_EVT_EXT=5 /* param_id 0/1, value -1..1 */, M55_EVT_NOTE_PITCH=6 /* param_id selects DUO channel 0/1; mono uses channel 0 */ } m55_evt_type_t;

typedef struct { m55_evt_type_t type; uint8_t note, velocity; uint16_t param_id; float value; } m55_event_t;
typedef struct { uint8_t src, dst; m55_sig_type_t sig_type; float amount; bool enabled; } m55_cable_t;
typedef struct {
    float drive;              /* 0..1, normalized tanh waveshaper */
    float delay_mix;          /* reserved for the native delay port */
    float delay_time_s;       /* reserved for the native delay port */
    float delay_feedback;     /* reserved for the native delay port */
    float reverb_mix;         /* reserved for the native reverb port */
    float reverb_decay_s;     /* reserved for the native reverb port */
} m55_fx_params_t;

typedef struct {
    char name[16]; bool poly_mode; int8_t octave_shift; float master_gain;
    m55_wave_t vco_wave[3]; float vco_base_hz[3], vco_fine_cents[3], vco_pw[3], vco_fm_index[3];
    float lfo_rate_hz; m55_noise_mode_t noise_mode;
    float env_attack_s, env_decay_s, env_sustain, env_release_s;
    float vcf_cutoff_hz, vcf_resonance; bool vca_exponential; float vca_base_gain;
    uint8_t cable_count; m55_cable_t cables[M55_MAX_CABLES];
    /* v2 additions (ABI change: patches must now set mix[]; the engine default patch uses 1,1,1) */
    uint8_t lfo_wave;                 /* 0 sine 1 triangle 2 saw 3 square */
    float lfo_pitch, lfo_amp;         /* PMD 1.0 = +-0.5 octave; AMD 1.0 = full tremolo */
    float glide_s, noise_mix;         /* portamento seconds (0 = off); noise level into the mixer (0..2) */
    float mix[3];                     /* per-VCO level into the mixer */
    m55_env_model_t env_model;       /* zero preserves schema-1 legacy ADSR */
    m55_911_params_t eg_a_params;    /* EG-A: filter contour */
    m55_911_params_t eg_b_params;    /* EG-B: amplitude contour */
    /* Per-patch 952-inspired monophonic priority/retrigger configuration. */
    m55_952_mode_t m55_952_mode;
    m55_952_priority_t m55_952_priority;
    m55_952_retrig_rule_t m55_952_retrig_rule;
} m55_patch_t;
typedef struct {
    float phase[3], prev_osc_sample[3], env_level, release_start_level, pitch; bool pitch_set;
    m55_env_stage_t env_stage; uint8_t active_note; float velocity; bool gate;
    uint32_t trig_samples_rem, age; m55_904a_state_t vcf;
    m55_911_state_t eg_a_state, eg_b_state;
    float eg_a_level, eg_b_level;
} m55_voice_t;
typedef struct {
    float sample_rate; bool calibrated; /* v2: D5 filter calibration + D6 band-limited oscillators; false = v0.3.1 behaviour */
    m55_patch_t current_patch;
    m55_patch_t patch_queue[M55_PATCH_QUEUE_CAP]; m55_atomic_uint patch_head, patch_tail;
    m55_fx_params_t fx_current, fx_queue[M55_FX_QUEUE_CAP];
    m55_atomic_uint fx_head, fx_tail;
    float drive_k, drive_norm, drive_prev_input, drive_prev_wet;
    int16_t delay_buffer[M55_DELAY_MAX_SAMPLES]; /* 16-bit dithered mono delay; fixed, no allocation */
    uint32_t delay_write, delay_samples, delay_rng;
    float delay_tone_state, delay_tone_alpha;
    float reverb_comb1[M55_REVERB_COMB1_SAMPLES];
    float reverb_comb2[M55_REVERB_COMB2_SAMPLES];
    float reverb_comb3[M55_REVERB_COMB3_SAMPLES];
    float reverb_comb4[M55_REVERB_COMB4_SAMPLES];
    float reverb_ap1[M55_REVERB_AP1_SAMPLES];
    float reverb_ap2[M55_REVERB_AP2_SAMPLES];
    uint32_t reverb_comb_idx[4], reverb_ap_idx[2];
    float reverb_comb_lp[4], reverb_comb_feedback[4], reverb_damp_alpha;
    uint32_t dropped_fx;
    m55_event_t evt_ring[M55_EVENT_QUEUE_CAP]; m55_atomic_uint evt_head, evt_tail; uint32_t dropped_events, dropped_patches;
    m55_voice_t voices[M55_MAX_VOICES]; uint32_t voice_clock;
    float bend, ext[2]; float lfo_phase, lfo_prev_sample; uint32_t rng_state; float pink_b[7]; float last_mono_sample;
    /* Fixed-size oscilloscope telemetry. Audio thread writes; UI copies under
     * its platform audio-IRQ lock. Channels: VCO1/2/3, MIX, VCF, VCA/OUT. */
    float monitor_samples[M55_MONITOR_CHANNELS][M55_MONITOR_SAMPLES];
    float monitor_rms[M55_MONITOR_CHANNELS], monitor_peak[M55_MONITOR_CHANNELS];
    uint8_t monitor_write, monitor_count;
} m55_engine_t;

void m55_engine_init(m55_engine_t *eng, float sample_rate);
/* Both queues are SPSC: exactly one producer and one audio-thread consumer. */
bool m55_engine_try_set_patch(m55_engine_t *eng, const m55_patch_t *patch);
bool m55_engine_try_set_fx(m55_engine_t *eng, const m55_fx_params_t *fx);
void m55_engine_set_patch(m55_engine_t *eng, const m55_patch_t *patch);
bool m55_engine_push_event(m55_engine_t *eng, m55_event_t evt);
/* Note Off may consume the reserved queue capacity; only for critical releases. */
bool m55_engine_push_event_critical(m55_engine_t *eng, m55_event_t evt);
uint32_t m55_engine_get_dropped_events(const m55_engine_t *eng);
/* Audio-consumer context only: discard all queued events during a global panic.
 * The caller must exclude the SPSC producer until evt_tail is advanced; the
 * PI32v2 app does this by masking the audio interrupt across ownership+push.
 * The producer must never call this function. Returns the discarded count. */
uint32_t m55_engine_discard_pending_events(m55_engine_t *eng);
uint32_t m55_engine_get_dropped_patches(const m55_engine_t *eng);
bool m55_cable_compatible(uint8_t src, uint8_t dst, m55_sig_type_t sig_type);
float m55_note_to_freq_1v_oct(float midi_note, int8_t octave_shift, float fine_cents, float cv_octaves, float base_hz);
void m55_engine_render_f32(m55_engine_t *eng, float *out_mono, size_t num_frames);
/* Additive stereo API. Polyphonic voices are spread by MIDI pitch; mono API remains unchanged. */
void m55_engine_render_stereo_f32(m55_engine_t *eng, float *out_left, float *out_right, size_t num_frames);

#ifdef __cplusplus
}
#endif
#endif
