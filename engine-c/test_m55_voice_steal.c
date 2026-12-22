#include "m55_dsp.h"
#include <stdio.h>

static int send_event(m55_engine_t *e, m55_evt_type_t type, uint8_t note) {
    m55_event_t event = { .type = type, .note = note, .velocity = 100u };
    float sample[1];
    if (!m55_engine_push_event(e, event)) return 0;
    m55_engine_render_f32(e, sample, 1u);
    return 1;
}

static int test_releasing_voice_is_stolen_before_held_voice(void) {
    m55_engine_t e;
    m55_engine_init(&e, 48000.0f);
    m55_patch_t patch = e.current_patch;
    patch.poly_mode = true;
    patch.env_release_s = 2.0f;
    if (!m55_engine_try_set_patch(&e, &patch)) return 0;
    float sample[1];
    m55_engine_render_f32(&e, sample, 1u);

    for (uint8_t note = 50u; note < 58u; ++note)
        if (!send_event(&e, M55_EVT_NOTE_ON, note)) return 0;
    if (!send_event(&e, M55_EVT_NOTE_OFF, 57u)) return 0;
    if (!send_event(&e, M55_EVT_NOTE_ON, 90u)) return 0;

    if (e.voices[0].active_note != 50u || !e.voices[0].gate) {
        fprintf(stderr, "voice-steal contract: held voice 0 note 50 was not preserved (note=%u gate=%d)\n",
                (unsigned)e.voices[0].active_note, e.voices[0].gate ? 1 : 0);
        return 0;
    }
    if (e.voices[7].active_note != 90u || !e.voices[7].gate) {
        fprintf(stderr, "voice-steal contract: released voice 7 was not reused for note 90 (note=%u gate=%d)\n",
                (unsigned)e.voices[7].active_note, e.voices[7].gate ? 1 : 0);
        return 0;
    }
    return 1;
}

static int test_oldest_held_voice_is_fallback(void) {
    m55_engine_t e;
    m55_engine_init(&e, 48000.0f);
    m55_patch_t patch = e.current_patch;
    patch.poly_mode = true;
    if (!m55_engine_try_set_patch(&e, &patch)) return 0;
    float sample[1];
    m55_engine_render_f32(&e, sample, 1u);

    for (uint8_t note = 60u; note < 68u; ++note)
        if (!send_event(&e, M55_EVT_NOTE_ON, note)) return 0;
    if (!send_event(&e, M55_EVT_NOTE_ON, 90u)) return 0;

    if (e.voices[0].active_note != 90u || !e.voices[0].gate) {
        fprintf(stderr, "voice-steal fallback: oldest held voice was not selected (note=%u gate=%d)\n",
                (unsigned)e.voices[0].active_note, e.voices[0].gate ? 1 : 0);
        return 0;
    }
    for (int i = 1; i < M55_MAX_VOICES; ++i) {
        if (e.voices[i].active_note != (uint8_t)(60 + i) || !e.voices[i].gate) {
            fprintf(stderr, "voice-steal fallback: held voice %d changed unexpectedly\n", i);
            return 0;
        }
    }
    return 1;
}

int main(void) {
    if (!test_releasing_voice_is_stolen_before_held_voice()) return 1;
    if (!test_oldest_held_voice_is_fallback()) return 1;
    puts("voice stealing: release-first ownership and oldest-held fallback OK");
    return 0;
}
