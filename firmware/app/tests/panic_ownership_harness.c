/*
 * Test-only characterization of the real app-level queue-exhaustion panic path.
 * Includes app.c so the harness exercises its actual static ownership and panic
 * functions; no production implementation is copied or reimplemented.
 *
 * This test deliberately records the current ownership-recovery finding. It
 * does not claim that the race/timing behavior has been validated.
 */
#include "app.h"

/* Minimal display shims needed because app.c is included as a translation unit.
 * The test never calls the UI, but app.c's full function bodies must parse. */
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

uint32_t plat_lock(void)
{
    return 0u;
}

void plat_unlock(uint32_t state)
{
    (void)state;
}

static int fail(const char *message)
{
    fprintf(stderr, "FAIL M55-PANIC-OWN-01: %s\n", message);
    return 1;
}

int main(void)
{
    m55_event_t filler;
    int32_t audio_scratch[2] = {0, 0};
    unsigned filled = 0u;
    unsigned before;
    unsigned tail;

    memset(&engine, 0, sizeof engine);
    memset(note_owners, 0, sizeof note_owners);
    memset(midi_output_owners, 0, sizeof midi_output_owners);
    panic_pending = 0u;
    last_note = 61;

    /* Two held pitches from one source. Pitch 61 remains owned across panic. */
    if (!owner_change(60u, 0u, 1, 100u))
        return fail("could not establish triggering pitch ownership");
    if (!owner_change(61u, 0u, 1, 100u))
        return fail("could not establish surviving pitch ownership");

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

    /* The final release for pitch 60 now fails and requests global panic. */
    if (owner_change(60u, 0u, 0, 0u) != 0)
        return fail("expected final Note Off enqueue to fail");
    if (!panic_pending)
        return fail("queue exhaustion did not request audio panic");

    /* Exercise the actual app_render panic boundary without advancing DSP. */
    app_render(audio_scratch, 0u, 4096u);

    if (panic_pending)
        return fail("app_render did not consume panic_pending");
    if (engine.voices[0].gate)
        return fail("panic did not close the active voice gate");
    if (owner_any(60u))
        return fail("triggering pitch ownership was not cleared");
    if (!owner_any(61u))
        return fail("expected the current source-review finding was not reproduced");

    /* A repeated Note On for the still-owned pitch is treated as a duplicate. */
    before = atomic_load_explicit(&engine.evt_head, memory_order_relaxed);
    if (!owner_change(61u, 0u, 1, 100u))
        return fail("duplicate Note On returned an unexpected failure");
    if (atomic_load_explicit(&engine.evt_head, memory_order_relaxed) != before)
        return fail("duplicate Note On unexpectedly entered the queue");

    /* An explicit release followed by a fresh Note On restores queue admission. */
    if (!owner_change(61u, 0u, 0, 0u))
        return fail("release after panic was not admitted");
    if (!owner_change(61u, 0u, 1, 100u))
        return fail("fresh Note On after release was not admitted");

    tail = atomic_load_explicit(&engine.evt_tail, memory_order_relaxed);
    if (engine.evt_ring[tail].type != M55_EVT_NOTE_OFF ||
        engine.evt_ring[(tail + 1u) % M55_EVENT_QUEUE_CAP].type != M55_EVT_NOTE_ON)
        return fail("release/retrigger queue sequence was not Note Off then Note On");

    printf("EXPECTED FINDING M55-PANIC-OWN-01: queue-exhaustion panic closes audio gates, "
           "but leaves another pitch owned; its duplicate Note On is not re-queued "
           "until an explicit Note Off arrives (filled=%u).\n", filled);
    printf("LIMITATION: deterministic single-thread host characterization only; "
           "no ISR/main-loop race or target timing claim.\n");
    return 0;
}
