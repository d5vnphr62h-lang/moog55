/*
 * Test-only regression harness for the real app-level queue-exhaustion panic.
 * Includes app.c so ownership, reset and audio-boundary code are exercised
 * directly rather than copied into a test reimplementation.
 *
 * The two orderings below characterize main-loop reset before/after the audio
 * callback consumes panic. They are deterministic host tests, not an ISR race
 * or target timing validation.
 */
#include "app.h"

static void lcd_sync(void) {}
static void lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *pixels)
{
    (void)x; (void)y; (void)w; (void)h; (void)pixels;
}
static void lcd_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t color)
{
    (void)x; (void)y; (void)w; (void)h; (void)color;
}

#include "gfx.c"
#include "../app.c"

#include <stdio.h>
#include <stdlib.h>

static uint32_t last_midi_packet;
static uint32_t last_midi_destinations;
static unsigned midi_send_count;

uint32_t plat_lock(void)
{
    return 0u;
}

void plat_unlock(uint32_t state)
{
    (void)state;
}

uint32_t touch_keys(void)
{
    return 0u;
}

void plat_midi_send(uint32_t packet, uint32_t destinations)
{
    last_midi_packet = packet;
    last_midi_destinations = destinations;
    ++midi_send_count;
}

static int fail(const char *message)
{
    fprintf(stderr, "FAIL M55-PANIC-OWN-01: %s\n", message);
    return 1;
}

static int run_case(int reset_before_audio)
{
    m55_event_t filler;
    int32_t audio_scratch[2] = {0, 0};
    unsigned filled = 0u;
    unsigned before;
    unsigned tail;
    unsigned midi_before;

    memset(&engine, 0, sizeof engine);
    memset(note_owners, 0, sizeof note_owners);
    memset(midi_output_owners, 0, sizeof midi_output_owners);
    memset(arp_midi_owners, 0, sizeof arp_midi_owners);
    memset(arp_note_refcount, 0, sizeof arp_note_refcount);
    panic_pending = 0u;
    panic_ownership_reset_pending = 0u;
    panic_audio_pending = 0u;
    last_note = -1;
    midi_send_count = 0u;

    /* Two held pitches from one source; pitch 61 is also sent to external MIDI. */
    if (!owner_change(60u, 0u, 1, 100u))
        return fail("could not establish triggering pitch ownership");
    if (!owner_change(61u, 0u, 1, 100u))
        return fail("could not establish surviving pitch ownership");
    send_owned_key_midi(61u, 0u, 100u, 1);
    if (!midi_output_any(61u))
        return fail("could not establish external MIDI ownership");

    engine.voices[0].active_note = 61u;
    engine.voices[0].gate = true;
    engine.voices[0].env_stage = M55_ENV_ATTACK;

    /* Fill every remaining critical slot with valid Note Off events. */
    memset(&filler, 0, sizeof filler);
    filler.type = M55_EVT_NOTE_OFF;
    filler.note = 1u;
    while (m55_engine_push_event_critical(&engine, filler))
        ++filled;
    if (filled == 0u)
        return fail("could not saturate the event queue");

    if (owner_change(60u, 0u, 0, 0u) != 0)
        return fail("expected final Note Off enqueue to fail");
    if (!panic_pending || !panic_ownership_reset_pending || !panic_audio_pending)
        return fail("queue exhaustion did not arm both sides of the panic barrier");

    if (reset_before_audio) {
        reset_note_ownership_after_panic();
        if (panic_ownership_reset_pending)
            return fail("main-loop ownership reset did not complete");
        if (!panic_audio_pending)
            return fail("main-loop reset cleared the audio half of the barrier");
        if (owner_change(61u, 0u, 1, 100u) != 0)
            return fail("new Note On was admitted before audio panic completed");
        app_render(audio_scratch, 0u, 4096u);
    } else {
        app_render(audio_scratch, 0u, 4096u);
        if (panic_audio_pending)
            return fail("audio callback did not complete its panic half");
        if (!panic_ownership_reset_pending)
            return fail("audio callback incorrectly cleared main-loop ownership reset");
        if (owner_change(61u, 0u, 1, 100u) != 0)
            return fail("new Note On was admitted before main-loop ownership reset");
        reset_note_ownership_after_panic();
    }

    if (panic_pending || panic_audio_pending || panic_ownership_reset_pending)
        return fail("panic barrier did not fully complete");
    if (engine.voices[0].gate)
        return fail("panic did not close the active voice gate");
    if (owner_any(60u) || owner_any(61u))
        return fail("main-loop reset left stale internal note ownership");
    if (midi_output_any(61u))
        return fail("main-loop reset left stale external MIDI ownership");

    if (midi_send_count < 2u ||
        ((last_midi_packet >> 8) & 0xFFu) != 0x80u ||
        ((last_midi_packet >> 16) & 0xFFu) != 61u)
        return fail("panic reset did not send external MIDI Note Off for held pitch");
    if (last_midi_destinations != (TO_USB | TO_BLE))
        return fail("external MIDI Note Off did not target both output transports");

    /* Once both halves complete, a fresh Note On must be accepted. */
    before = atomic_load_explicit(&engine.evt_head, memory_order_relaxed);
    if (!owner_change(61u, 0u, 1, 100u))
        return fail("fresh Note On was not admitted after panic recovery");
    if (atomic_load_explicit(&engine.evt_head, memory_order_relaxed) !=
        (before + 1u) % M55_EVENT_QUEUE_CAP)
        return fail("fresh Note On was not published after panic recovery");
    tail = atomic_load_explicit(&engine.evt_tail, memory_order_relaxed);
    if (engine.evt_ring[tail].type != M55_EVT_NOTE_ON ||
        engine.evt_ring[tail].note != 61u)
        return fail("post-panic queue did not contain the fresh Note On");

    midi_before = midi_send_count;
    send_owned_key_midi(61u, 0u, 100u, 1);
    if (midi_send_count != midi_before + 1u)
        return fail("external MIDI output did not recover after panic barrier");

    printf("PASS M55-PANIC-OWN-01: reset-before-audio=%u, stale internal/external "
           "ownership cleared, MIDI Note Off sent, new Note On admitted (filled=%u).\n",
           reset_before_audio ? 1u : 0u, filled);
    return 0;
}

int main(void)
{
    if (run_case(0) != 0) return 1;
    if (run_case(1) != 0) return 1;
    printf("LIMITATION: deterministic single-thread host ordering tests only; "
           "no true ISR/main-loop concurrency or target timing claim.\n");
    return 0;
}
