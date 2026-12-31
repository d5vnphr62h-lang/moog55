#include "m55_dsp.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static m55_patch_t duo_patch(void)
{
    m55_patch_t p;
    memset(&p, 0, sizeof p);
    strcpy(p.name, "952 DUO TEST");
    p.poly_mode = false; /* DUO must be independent of the general 8-voice mode. */
    p.master_gain = 0.75f;
    p.vco_wave[0] = p.vco_wave[1] = p.vco_wave[2] = M55_WAVE_SAW;
    p.vco_base_hz[0] = 110.0f; p.vco_base_hz[1] = 220.0f; p.vco_base_hz[2] = 330.0f;
    p.vco_pw[0] = p.vco_pw[1] = p.vco_pw[2] = 0.5f;
    p.mix[0] = p.mix[1] = p.mix[2] = 1.0f;
    p.noise_mode = M55_NOISE_WHITE;
    p.env_model = M55_ENV_MODEL_LEGACY_ADSR;
    p.env_attack_s = 0.01f; p.env_decay_s = 0.1f; p.env_sustain = 0.7f; p.env_release_s = 0.2f;
    p.vcf_cutoff_hz = 1200.0f; p.vcf_resonance = 0.2f;
    p.vca_base_gain = 1.0f; p.vca_exponential = true;
    p.m55_952_mode = M55_952_DUO;
    p.m55_952_priority = M55_952_PRIO_LOW;
    p.m55_952_retrig_rule = M55_952_RETRIG_NONE;
    return p;
}

static void send(m55_engine_t *e, m55_evt_type_t type, uint8_t note, uint8_t velocity, uint16_t channel)
{
    m55_event_t ev;
    memset(&ev, 0, sizeof ev);
    ev.type = type; ev.note = note; ev.velocity = velocity; ev.param_id = channel;
    assert(m55_engine_push_event(e, ev));
    float out[8];
    m55_engine_render_f32(e, out, 1u);
    for (unsigned i = 0; i < 1u; ++i) assert(isfinite(out[i]));
}

static void test_two_independent_voice_slots_with_poly_mode_off(void)
{
    m55_engine_t e;
    m55_patch_t p = duo_patch();
    m55_engine_init(&e, 48000.0f);
    m55_engine_set_patch(&e, &p);

    send(&e, M55_EVT_NOTE_ON, 48u, 100u, 0u);
    assert(e.voices[0].gate && e.voices[0].active_note == 48u);
    assert(!e.voices[1].gate);

    send(&e, M55_EVT_NOTE_ON, 72u, 110u, 0u);
    assert(e.voices[0].gate && e.voices[0].active_note == 48u);
    assert(e.voices[1].gate && e.voices[1].active_note == 72u);

    /* A third event cannot create a third active voice in DUO mode. */
    send(&e, M55_EVT_NOTE_ON, 60u, 90u, 0u);
    assert((unsigned)e.voices[0].gate + (unsigned)e.voices[1].gate <= 2u);
    for (unsigned i = 2u; i < M55_MAX_VOICES; ++i) assert(!e.voices[i].gate);
}

static void test_channel_addressed_pitch_handoff_isolated(void)
{
    m55_engine_t e;
    m55_patch_t p = duo_patch();
    m55_engine_init(&e, 48000.0f);
    m55_engine_set_patch(&e, &p);
    send(&e, M55_EVT_NOTE_ON, 48u, 100u, 0u);
    send(&e, M55_EVT_NOTE_ON, 72u, 100u, 0u);

    const m55_env_stage_t a_stage = e.voices[0].env_stage;
    const m55_env_stage_t b_stage = e.voices[1].env_stage;
    send(&e, M55_EVT_NOTE_PITCH, 45u, 0u, 0u);
    assert(e.voices[0].active_note == 45u);
    assert(e.voices[1].active_note == 72u);
    assert(e.voices[0].gate && e.voices[1].gate);
    assert(e.voices[0].env_stage == a_stage && e.voices[1].env_stage == b_stage);

    send(&e, M55_EVT_NOTE_PITCH, 76u, 0u, 1u);
    assert(e.voices[0].active_note == 45u);
    assert(e.voices[1].active_note == 76u);
    assert(e.voices[0].gate && e.voices[1].gate);
}

static void test_note_off_is_channel_independent(void)
{
    m55_engine_t e;
    m55_patch_t p = duo_patch();
    m55_engine_init(&e, 48000.0f);
    m55_engine_set_patch(&e, &p);
    send(&e, M55_EVT_NOTE_ON, 48u, 100u, 0u);
    send(&e, M55_EVT_NOTE_ON, 72u, 100u, 0u);
    send(&e, M55_EVT_NOTE_OFF, 48u, 0u, 0u);
    assert(!e.voices[0].gate);
    assert(e.voices[1].gate && e.voices[1].active_note == 72u);
}

static void test_survivor_handoff_after_channel_release(void)
{
    m55_engine_t e;
    m55_patch_t p = duo_patch();
    m55_engine_init(&e, 48000.0f);
    m55_engine_set_patch(&e, &p);
    send(&e, M55_EVT_NOTE_ON, 60u, 100u, 0u);
    send(&e, M55_EVT_NOTE_ON, 72u, 100u, 0u);

    /* Release channel B before handing its surviving pitch to channel A.
     * A Note Off keyed only by pitch would otherwise close both channels. */
    send(&e, M55_EVT_NOTE_OFF, 72u, 0u, 0u);
    send(&e, M55_EVT_NOTE_PITCH, 72u, 0u, 0u);
    assert(e.voices[0].gate && e.voices[0].active_note == 72u);
    assert(!e.voices[1].gate);
}

static void render_frames(m55_engine_t *e, unsigned frames)
{
    float out[512];
    assert(frames <= 512u);
    m55_engine_render_f32(e, out, frames);
    for (unsigned i = 0u; i < frames; ++i) assert(isfinite(out[i]));
}

static void test_duo_legacy_adsr_state_isolation(void)
{
    m55_engine_t e;
    m55_patch_t p = duo_patch();
    p.env_model = M55_ENV_MODEL_LEGACY_ADSR;
    p.env_attack_s = 0.02f;
    p.env_decay_s = 0.10f;
    p.env_sustain = 0.5f;
    p.env_release_s = 0.20f;
    m55_engine_init(&e, 48000.0f);
    m55_engine_set_patch(&e, &p);

    send(&e, M55_EVT_NOTE_ON, 48u, 100u, 0u);
    send(&e, M55_EVT_NOTE_ON, 72u, 100u, 0u);
    render_frames(&e, 16u);
    assert(e.voices[0].gate && e.voices[1].gate);
    assert(e.voices[0].env_level > 0.0f && e.voices[1].env_level > 0.0f);

    send(&e, M55_EVT_NOTE_OFF, 48u, 0u, 0u);
    render_frames(&e, 1u);
    assert(!e.voices[0].gate && e.voices[0].env_stage == M55_ENV_RELEASE);
    assert(e.voices[1].gate && e.voices[1].env_stage == M55_ENV_ATTACK);
    assert(e.voices[1].env_level > 0.0f);
}

static void test_duo_dual_911_state_isolation(void)
{
    m55_engine_t e;
    m55_patch_t p = duo_patch();
    p.env_model = M55_ENV_MODEL_911_DUAL;
    p.eg_a_params = (m55_911_params_t){ .delay_s=0.0f, .attack_s=0.002f,
        .decay_s=0.004f, .sustain=0.2f, .release_s=0.010f };
    p.eg_b_params = (m55_911_params_t){ .delay_s=0.0f, .attack_s=0.010f,
        .decay_s=0.020f, .sustain=0.8f, .release_s=0.050f };
    m55_engine_init(&e, 48000.0f);
    m55_engine_set_patch(&e, &p);

    send(&e, M55_EVT_NOTE_ON, 48u, 100u, 0u);
    send(&e, M55_EVT_NOTE_ON, 72u, 100u, 0u);
    render_frames(&e, 300u);
    for (unsigned voice = 0u; voice < 2u; ++voice) {
        assert(e.voices[voice].gate);
        assert(e.voices[voice].eg_a_state.stage != e.voices[voice].eg_b_state.stage);
        assert(e.voices[voice].eg_a_level != e.voices[voice].eg_b_level);
    }

    const m55_911_stage_t survivor_a_stage = e.voices[1].eg_a_state.stage;
    const m55_911_stage_t survivor_b_stage = e.voices[1].eg_b_state.stage;
    /* Control engine: identical state, but the other key stays held. The
     * survivor's envelopes keep running, so compare with this, not with the past. */
    static m55_engine_t control;
    control = e;
    send(&e, M55_EVT_NOTE_OFF, 48u, 0u, 0u);
    render_frames(&e, 1u);
    render_frames(&control, 2u); /* send() renders one frame itself */

    assert(!e.voices[0].gate);
    assert(e.voices[0].eg_a_state.stage == M55_911_RELEASE);
    assert(e.voices[0].eg_b_state.stage == M55_911_RELEASE);
    assert(e.voices[1].gate);
    assert(e.voices[1].eg_a_state.stage == survivor_a_stage);
    assert(e.voices[1].eg_b_state.stage == survivor_b_stage);
    assert(e.voices[1].eg_a_level == control.voices[1].eg_a_level);
    assert(e.voices[1].eg_b_level == control.voices[1].eg_b_level);
}

static void test_voice_record_size_and_engine_bound(void)
{
    /* The eight slots are pre-existing storage; DUO uses only the first two. */
    assert(sizeof(m55_voice_t) <= 160u);
    assert(sizeof(m55_engine_t) < 400000u);
    printf("952 DUO sizeof(m55_voice_t)=%lu sizeof(m55_engine_t)=%lu\n",
           (unsigned long)sizeof(m55_voice_t), (unsigned long)sizeof(m55_engine_t));
}

/* Slot-addressed notes must stay on their voice even when the other voice is idle
 * and this one is still releasing (formerly swapped channels and stuck a note). */
static void test_slot_addressing_survives_release_tails(void)
{
    m55_engine_t e;
    m55_patch_t p = duo_patch();
    m55_engine_init(&e, 48000.0f);
    m55_engine_set_patch(&e, &p);
    send(&e, M55_EVT_NOTE_ON, 48u, 100u, 1u);
    send(&e, M55_EVT_NOTE_OFF, 48u, 0u, 1u);
    send(&e, M55_EVT_NOTE_ON, 50u, 100u, 1u);
    assert(e.voices[0].gate && e.voices[0].active_note == 50u);
    send(&e, M55_EVT_NOTE_ON, 70u, 100u, 2u);
    send(&e, M55_EVT_NOTE_PITCH, 40u, 0u, 0u);
    assert(e.voices[0].active_note == 40u && e.voices[1].active_note == 70u);
    send(&e, M55_EVT_NOTE_OFF, 70u, 0u, 2u);
    send(&e, M55_EVT_NOTE_OFF, 40u, 0u, 1u);
    assert(!e.voices[0].gate && !e.voices[1].gate);
}

int main(void)
{
    test_slot_addressing_survives_release_tails();
    test_two_independent_voice_slots_with_poly_mode_off();
    test_channel_addressed_pitch_handoff_isolated();
    test_note_off_is_channel_independent();
    test_survivor_handoff_after_channel_release();
    test_duo_legacy_adsr_state_isolation();
    test_duo_dual_911_state_isolation();
    test_voice_record_size_and_engine_bound();
    puts("952 DUO DSP tests passed");
    return 0;
}
