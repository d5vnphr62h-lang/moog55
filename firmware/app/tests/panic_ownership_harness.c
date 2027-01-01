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
static uint32_t lcd_last_hash;
static uint32_t lcd_bottom_hash;
static uint32_t lcd_octave_hash;
static unsigned lcd_blit_count;
static void lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *pixels)
{
    uint32_t hash = 2166136261u, bottom = 2166136261u, octave = 2166136261u, i;
    (void)x; (void)y;
    if (pixels) for (i = 0u; i < w * h; ++i) {
        hash ^= pixels[i];
        hash *= 16777619u;
        if (w && i / w >= 205u) {
            bottom ^= pixels[i];
            bottom *= 16777619u;
        }
        /* HOME and module views render the octave indicator in the top-right. */
        if (w && i / w < 24u && i % w >= 190u) {
            octave ^= pixels[i];
            octave *= 16777619u;
        }
    }
    lcd_last_hash = hash;
    lcd_bottom_hash = bottom;
    lcd_octave_hash = octave;
    ++lcd_blit_count;
}
static void lcd_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t color)
{
    (void)x; (void)y; (void)w; (void)h; (void)color;
}

#include "gfx.c"
#include "../app.c"
#include "../../../engine-c/modules/m55_952_ctrl.c"

#include <stdio.h>
#include <stdlib.h>

static uint32_t last_midi_packet;
static uint32_t last_midi_destinations;
static unsigned midi_send_count;
static uint8_t midi_note_off_seen[128];
static m55_saved_patch_t test_user_slots[M55_USER_PATCH_COUNT];
static uint8_t test_user_slot_valid[M55_USER_PATCH_COUNT];
static m55_patch_t test_factory_patches[M55_FACTORY_PATCH_COUNT];
static m55_patch_aux_t test_factory_aux[M55_TOTAL_BUILTIN_PATCHES];

uint32_t plat_lock(void)
{
    return 0u;
}

void plat_unlock(uint32_t state)
{
    (void)state;
}

uint32_t plat_ms(void)
{
    return 0u;
}

uint32_t touch_keys(void)
{
    return 0u;
}

void plat_midi_send(uint32_t packet, uint32_t destinations)
{
    last_midi_packet = packet;
    last_midi_destinations = destinations;
    if (((packet >> 8) & 0xF0u) == 0x80u)
        midi_note_off_seen[(packet >> 16) & 0x7Fu] = 1u;
    ++midi_send_count;
}

int plat_store_save(uint32_t obj, const void *src, uint32_t len)
{
    (void)obj; (void)src; (void)len;
    return 0;
}

m55_user_slot_status_t m55_user_patch_status(uint8_t slot)
{
    if (slot >= M55_USER_PATCH_COUNT) return M55_USER_SLOT_CORRUPT;
    return test_user_slot_valid[slot] ? M55_USER_SLOT_VALID : M55_USER_SLOT_EMPTY;
}

int m55_user_patch_load(uint8_t slot, m55_saved_patch_t *out)
{
    if (slot >= M55_USER_PATCH_COUNT || !test_user_slot_valid[slot] || !out) return 0;
    memcpy(out, &test_user_slots[slot], sizeof *out);
    return 1;
}

int m55_user_patch_save(uint8_t slot, const m55_saved_patch_t *patch)
{
    if (slot >= M55_USER_PATCH_COUNT || !patch) return -1;
    memcpy(&test_user_slots[slot], patch, sizeof *patch);
    test_user_slot_valid[slot] = 1u;
    return 0;
}

bool m55_factory_patch_get(unsigned index, m55_patch_t *out)
{
    if (index >= M55_FACTORY_PATCH_COUNT || !out) return false;
    memcpy(out, &test_factory_patches[index], sizeof *out);
    return true;
}

bool m55_factory_aux_get(unsigned index, m55_patch_aux_t *out)
{
    if (index >= M55_TOTAL_BUILTIN_PATCHES || !out) return false;
    memcpy(out, &test_factory_aux[index], sizeof *out);
    return true;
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


static int test_952_app_owner_routing(void)
{
    unsigned tail;
    unsigned head;
    m55_event_t event;
    memset(note_owners, 0, sizeof note_owners);
    memset(midi_output_owners, 0, sizeof midi_output_owners);
    m55_engine_init(&engine, 44100.0f);
    engine.current_patch.poly_mode = false;
    ui_patch = engine.current_patch;
    ui_patch.m55_952_mode = M55_952_MONO_RETRIG;
    ui_patch.m55_952_priority = M55_952_PRIO_LOW;
    ui_patch.m55_952_retrig_rule = M55_952_RETRIG_ANY_NEW_KEY;
    m55_952_ctrl_init(&m55_952_ctrl);
    m55_952_runtime_active = 0u;
    m55_952_config_pending = 0u;
    m55_952_runtime_gate = 0u;
    m55_952_runtime_note = 0u;
    request_952_patch_config();
    if (!m55_952_runtime_active) return fail("patch-local 952 config did not activate without held owners");

    if (!owner_change(60u, 0u, 1, 100u)) return fail("952 first owner Note On failed");
    if (!owner_change(64u, 1u, 1, 100u)) return fail("952 second owner Note On failed");
    if (!owner_change(60u, 0u, 0, 0u)) return fail("952 active-priority Note Off failed");
    if (!owner_change(64u, 1u, 0, 0u)) return fail("952 final Note Off failed");

    tail = atomic_load_explicit(&engine.evt_tail, memory_order_relaxed);
    if (engine.evt_ring[tail].type != M55_EVT_NOTE_ON || engine.evt_ring[tail].note != 60u)
        return fail("952 first gate did not queue selected Note On");
    tail = (tail + 1u) % M55_EVENT_QUEUE_CAP;
    if (engine.evt_ring[tail].type != M55_EVT_NOTE_ON || engine.evt_ring[tail].note != 60u)
        return fail("ANY_NEW_KEY did not queue retrigger for the selected LOW-priority note");
    tail = (tail + 1u) % M55_EVENT_QUEUE_CAP;
    if (engine.evt_ring[tail].type != M55_EVT_NOTE_PITCH || engine.evt_ring[tail].note != 64u)
        return fail("priority handoff did not queue pitch-only update");
    tail = (tail + 1u) % M55_EVENT_QUEUE_CAP;
    if (engine.evt_ring[tail].type != M55_EVT_NOTE_OFF || engine.evt_ring[tail].note != 64u)
        return fail("final owner release did not queue critical Note Off");
    if (m55_952_runtime_gate || m55_952_ctrl.held_owner_count)
        return fail("952 controller retained stale gate/owner count");


    /* Two different transport/source tokens hold the same pitch. Releasing
     * one token (the app's CC123/disconnect cleanup primitive) must not cut
     * the other source's still-held pitch. */
    memset(note_owners, 0, sizeof note_owners);
    m55_engine_init(&engine, 44100.0f);
    engine.current_patch.poly_mode = false;
    ui_patch = engine.current_patch;
    ui_patch.m55_952_mode = M55_952_MONO_RETRIG;
    ui_patch.m55_952_priority = M55_952_PRIO_LOW;
    ui_patch.m55_952_retrig_rule = M55_952_RETRIG_ANY_NEW_KEY;
    m55_952_ctrl_init(&m55_952_ctrl);
    m55_952_runtime_active = 0u;
    m55_952_config_pending = 0u;
    m55_952_runtime_gate = 0u;
    m55_952_runtime_note = 0u;
    request_952_patch_config();
    if (!owner_change(60u, 0u, 1, 100u) ||
        !owner_change(60u, 16u, 1, 100u))
        return fail("same-pitch owners from separate transports were not admitted");
    tail = atomic_load_explicit(&engine.evt_tail, memory_order_relaxed);
    head = atomic_load_explicit(&engine.evt_head, memory_order_relaxed);
    if (engine.evt_ring[tail].type != M55_EVT_NOTE_ON ||
        head != (tail + 1u) % M55_EVENT_QUEUE_CAP)
        return fail("second source holding the same pitch created a duplicate/retrigger event");
    if (!owner_change(60u, 0u, 0, 0u))
        return fail("first transport owner release failed");
    if (!m55_952_runtime_gate || m55_952_ctrl.held_owner_count != 1u || !owner_any(60u))
        return fail("releasing one transport incorrectly cleared the other source's note");
    if (!owner_change(60u, 16u, 0, 0u))
        return fail("second transport owner release failed");
    if (m55_952_runtime_gate || m55_952_ctrl.held_owner_count || owner_any(60u))
        return fail("final transport release did not close the 952 gate");

    /* A patch change while notes are held is deferred until the old owners end. */
    ui_patch.m55_952_mode = M55_952_OFF;
    if (!owner_change(67u, 2u, 1, 100u)) return fail("legacy Note On before deferred config failed");
    request_952_patch_config();
    if (!m55_952_config_pending || !m55_952_runtime_active)
        return fail("patch-local 952 config was not deferred while a note was held");
    if (!owner_change(67u, 2u, 0, 0u)) return fail("legacy Note Off before deferred config failed");
    if (!m55_952_config_pending || !m55_952_config_drain_pending || !m55_952_runtime_active)
        return fail("deferred OFF config did not wait for the audio Note Off boundary");
    {
        int32_t audio[2] = {0, 0};
        app_render(audio, 1u, 4096u);
        apply_deferred_952_config_after_audio();
        flush_patch_update();
        app_render(audio, 1u, 4096u);
    }
    if (m55_952_config_pending || m55_952_runtime_active)
        return fail("deferred OFF config did not activate after audio release drain");

    (void)event;
    printf("PASS M55-952-APP-01: patch-local config, owner aggregation, retrigger, pitch-only handoff, final release and deferred patch change.\n");
    return 0;
}


static int test_duo_mode_change_waits_for_audio_release_drain(void)
{
    int32_t audio[2] = {0, 0};
    m55_patch_t candidate;

    memset(note_owners, 0, sizeof note_owners);
    memset(midi_output_owners, 0, sizeof midi_output_owners);
    memset(&engine, 0, sizeof engine);
    panic_pending = 0u;
    panic_ownership_reset_pending = 0u;
    panic_audio_pending = 0u;
    m55_952_config_pending = 0u;
    m55_952_config_drain_pending = 0u;
    m55_952_config_drain_complete = 0u;
    patch_pending = 0u;
    m55_engine_init(&engine, 44100.0f);
    ui_patch = engine.current_patch;
    ui_patch.poly_mode = false;
    ui_patch.m55_952_mode = M55_952_DUO;
    request_952_patch_config();
    flush_patch_update();
    app_render(audio, 1u, 4096u);
    if (engine.current_patch.m55_952_mode != M55_952_DUO)
        return fail("DUO mode was not installed before the transition test");

    if (!owner_change(48u, 0u, 1, 100u) || !owner_change(72u, 1u, 1, 100u))
        return fail("could not establish both DUO voice owners");
    app_render(audio, 1u, 4096u);
    if (!engine.voices[0].gate || !engine.voices[1].gate)
        return fail("both DUO voice gates were not active");

    candidate = ui_patch;
    candidate.m55_952_mode = M55_952_OFF;
    commit_ui_patch(&candidate);
    app_render(audio, 1u, 4096u);
    if (engine.current_patch.m55_952_mode != M55_952_DUO)
        return fail("engine voice limit changed before DUO Note Off events drained");

    if (!owner_change(48u, 0u, 0, 0u) || !owner_change(72u, 1u, 0, 0u))
        return fail("DUO Note Offs failed during deferred mode change");
    if (!m55_952_config_drain_pending || !m55_952_config_pending)
        return fail("DUO mode change did not wait for audio release drain");

    app_render(audio, 1u, 4096u);
    if (engine.voices[0].gate || engine.voices[1].gate)
        return fail("DUO Note Off events did not close both voice gates");
    if (!m55_952_config_drain_complete)
        return fail("audio render did not acknowledge the release drain");

    apply_deferred_952_config_after_audio();
    flush_patch_update();
    app_render(audio, 1u, 4096u);
    if (engine.current_patch.m55_952_mode != M55_952_OFF ||
        m55_952_config_pending || m55_952_config_drain_pending)
        return fail("OFF mode was not applied after both DUO gates released");

    printf("PASS M55-952-DUO-MODE-DRAIN-01: engine voice limit remains DUO through queued releases, then changes to OFF.\\n");
    return 0;
}

static int reset_duo_app_fixture(void)
{
    memset(note_owners, 0, sizeof note_owners);
    memset(midi_output_owners, 0, sizeof midi_output_owners);
    memset(arp_midi_owners, 0, sizeof arp_midi_owners);
    memset(arp_note_refcount, 0, sizeof arp_note_refcount);
    memset(&engine, 0, sizeof engine);
    panic_pending = 0u;
    panic_ownership_reset_pending = 0u;
    panic_audio_pending = 0u;
    m55_952_config_pending = 0u;
    m55_952_config_drain_pending = 0u;
    m55_952_config_drain_complete = 0u;
    patch_pending = 0u;
    m55_engine_init(&engine, 44100.0f);
    ui_patch = engine.current_patch;
    ui_patch.poly_mode = false;
    ui_patch.m55_952_mode = M55_952_DUO;
    request_952_patch_config();
    flush_patch_update();
    {
        int32_t audio[2] = {0, 0};
        app_render(audio, 1u, 4096u);
    }
    if (engine.current_patch.m55_952_mode != M55_952_DUO) {
        return fail("DUO app fixture did not install DUO mode");
    }
    return 0;
}

static int test_duo_cross_source_owner_overlap(void)
{
    int32_t audio[2] = {0, 0};
    if (reset_duo_app_fixture() != 0) return 1;

    /* Two independent MIDI source tokens own pitch 48; another source owns 72. */
    if (!owner_change(48u, 0u, 1, 100u) ||
        !owner_change(48u, 16u, 1, 100u) ||
        !owner_change(72u, 17u, 1, 100u))
        return fail("could not establish overlapping DUO source owners");
    app_render(audio, 1u, 4096u);
    if (!engine.voices[0].gate || engine.voices[0].active_note != 48u ||
        !engine.voices[1].gate || engine.voices[1].active_note != 72u)
        return fail("DUO did not allocate the two unique pitches to separate voices");

    if (!owner_change(48u, 0u, 0, 0u))
        return fail("first source release for shared pitch failed");
    if (!owner_any(48u) || !m55_952_duo_gate[0] || !m55_952_duo_gate[1])
        return fail("first source release cleared a pitch still owned by another source");

    if (!owner_change(48u, 16u, 0, 0u))
        return fail("final source release for low pitch failed");
    app_render(audio, 1u, 4096u);
    if (engine.voices[0].gate != true || engine.voices[0].active_note != 72u)
        return fail("surviving high pitch was not handed to DUO voice A");
    if (engine.voices[1].gate)
        return fail("released DUO voice B remained gated after survivor handoff");
    if (owner_any(48u) || !owner_any(72u))
        return fail("source ownership table disagreed with surviving DUO pitch");

    if (!owner_change(72u, 17u, 0, 0u))
        return fail("final surviving DUO pitch release failed");
    app_render(audio, 1u, 4096u);
    if (engine.voices[0].gate || engine.voices[1].gate)
        return fail("final DUO source release left a voice gated");

    puts("PASS M55-952-DUO-OWN-01: overlapping source ownership, deduplicated pitch, and survivor handoff.");
    return 0;
}

static int test_duo_queue_exhaustion_panic_recovery(void)
{
    m55_event_t filler;
    int32_t audio[2] = {0, 0};
    unsigned filled = 0u;
    if (reset_duo_app_fixture() != 0) return 1;
    memset(midi_note_off_seen, 0, sizeof midi_note_off_seen);
    midi_send_count = 0u;

    if (!owner_change(48u, 0u, 1, 100u) ||
        !owner_change(72u, 1u, 1, 100u))
        return fail("could not establish both DUO voices before queue exhaustion");
    app_render(audio, 1u, 4096u);
    if (!engine.voices[0].gate || !engine.voices[1].gate)
        return fail("both DUO gates were not active before queue exhaustion");
    send_owned_key_midi(48u, 0u, 100u, 1);
    send_owned_key_midi(72u, 1u, 100u, 1);
    if (!midi_output_any(48u) || !midi_output_any(72u))
        return fail("could not establish external MIDI ownership for both DUO pitches");

    memset(&filler, 0, sizeof filler);
    filler.type = M55_EVT_NOTE_OFF;
    filler.note = 1u;
    while (m55_engine_push_event_critical(&engine, filler)) ++filled;
    if (filled == 0u)
        return fail("could not saturate critical event queue");

    if (owner_change(48u, 0u, 0, 0u) != 0)
        return fail("expected DUO release publication to fail at full critical queue");
    if (!panic_pending || !panic_ownership_reset_pending || !panic_audio_pending)
        return fail("DUO critical release exhaustion did not arm panic barrier");

    app_render(audio, 1u, 4096u);
    if (panic_audio_pending)
        return fail("audio side did not complete DUO panic recovery");
    reset_note_ownership_after_panic();
    if (panic_pending || panic_audio_pending || panic_ownership_reset_pending)
        return fail("DUO panic barrier did not fully complete");
    if (engine.voices[0].gate || engine.voices[1].gate ||
        m55_952_duo_gate[0] || m55_952_duo_gate[1])
        return fail("DUO panic recovery left a stale voice gate or app channel owner");
    if (owner_any(48u) || owner_any(72u) || midi_output_any(48u) || midi_output_any(72u))
        return fail("DUO panic recovery left stale internal or external source ownership");
    if (!midi_note_off_seen[48u] || !midi_note_off_seen[72u])
        return fail("DUO panic did not emit external MIDI Note Off for both active pitches");
    if (last_midi_destinations != (TO_USB | TO_BLE))
        return fail("DUO panic Note Off did not target both external MIDI transports");

    puts("PASS M55-952-DUO-PANIC-01: critical release exhaustion closes both DUO voices, clears internal/external ownership, and emits both MIDI Note Offs.");
    return 0;
}



static int test_duo_source_disconnect_cleanup(void)
{
    int32_t audio[2] = {0, 0};
    unsigned tail;
    unsigned head;

    if (reset_duo_app_fixture() != 0) return 1;

    /* USB and BLE-host both own C3; BLE-host also owns C5. This models
     * independent channel tokens within the transport being disconnected. */
    if (!owner_change(48u, 0u, 1, 100u) ||
        !owner_change(48u, 16u, 1, 100u) ||
        !owner_change(72u, 17u, 1, 100u))
        return fail("could not establish DUO owners before source disconnect");
    app_render(audio, 1u, 4096u);
    if (!engine.voices[0].gate || engine.voices[0].active_note != 48u ||
        !engine.voices[1].gate || engine.voices[1].active_note != 72u)
        return fail("both DUO voices were not active before source disconnect");

    /* This is the exact cleanup path used by the BLE-host link-drop monitor. */
    midi_release_source_range(16u, 16u);
    if (owner_any(72u) || !owner_any(48u))
        return fail("BLE source disconnect did not clear only its own source tokens");
    tail = atomic_load_explicit(&engine.evt_tail, memory_order_relaxed);
    head = atomic_load_explicit(&engine.evt_head, memory_order_relaxed);
    if ((head + M55_EVENT_QUEUE_CAP - tail) % M55_EVENT_QUEUE_CAP != 1u ||
        engine.evt_ring[tail].type != M55_EVT_NOTE_OFF ||
        engine.evt_ring[tail].note != 72u ||
        engine.evt_ring[tail].param_id != 2u)
        return fail("BLE source disconnect did not queue only voice B Note Off");

    app_render(audio, 1u, 4096u);
    if (!engine.voices[0].gate || engine.voices[0].active_note != 48u ||
        engine.voices[1].gate)
        return fail("BLE disconnect released the surviving USB-owned DUO voice");

    /* The USB owner is still live; only its own disconnect may release C3. */
    midi_release_source_range(0u, 16u);
    if (owner_any(48u))
        return fail("USB disconnect left stale ownership for its final DUO pitch");
    tail = atomic_load_explicit(&engine.evt_tail, memory_order_relaxed);
    head = atomic_load_explicit(&engine.evt_head, memory_order_relaxed);
    if ((head + M55_EVENT_QUEUE_CAP - tail) % M55_EVENT_QUEUE_CAP != 1u ||
        engine.evt_ring[tail].type != M55_EVT_NOTE_OFF ||
        engine.evt_ring[tail].note != 48u ||
        engine.evt_ring[tail].param_id != 1u)
        return fail("USB disconnect did not queue only voice A Note Off");

    app_render(audio, 1u, 4096u);
    if (engine.voices[0].gate || engine.voices[1].gate)
        return fail("DUO gates remained active after both source disconnects");

    puts("PASS M55-952-DUO-DISCONNECT-01: transport-range cleanup releases only disconnected owners and preserves the surviving source voice.");
    return 0;
}



static int expect_duo_state(uint8_t low_gate, uint8_t low_note,
                            uint8_t high_gate, uint8_t high_note,
                            const char *context)
{
    int32_t audio[2] = {0, 0};
    app_render(audio, 1u, 4096u);
    if (engine.voices[0].gate != (low_gate != 0u) ||
        (low_gate && engine.voices[0].active_note != low_note))
        return fail(context);
    if (engine.voices[1].gate != (high_gate != 0u) ||
        (high_gate && engine.voices[1].active_note != high_note))
        return fail(context);
    if (m55_952_duo_gate[0] != low_gate || m55_952_duo_gate[1] != high_gate)
        return fail("DUO app channel gates disagree with expected LOW/HIGH state");
    return 0;
}

static int test_duo_extreme_reselection_and_release_orders(void)
{
    if (reset_duo_app_fixture() != 0) return 1;

    /* Three interior/extreme transitions: middle notes must not disturb either
     * channel; new extrema must update only their corresponding channel. */
    if (!owner_change(60u, 0u, 1, 100u) ||
        !owner_change(64u, 1u, 1, 100u) ||
        !owner_change(67u, 2u, 1, 100u) ||
        expect_duo_state(1u, 60u, 1u, 67u,
                         "initial three-note LOW/HIGH allocation was incorrect") != 0)
        return 1;
    if (!owner_change(55u, 3u, 1, 100u) ||
        expect_duo_state(1u, 55u, 1u, 67u,
                         "new lower extreme did not update only LOW") != 0)
        return 1;
    if (!owner_change(72u, 4u, 1, 100u) ||
        expect_duo_state(1u, 55u, 1u, 72u,
                         "new upper extreme did not update only HIGH") != 0)
        return 1;
    if (!owner_change(64u, 1u, 0, 0u) ||
        expect_duo_state(1u, 55u, 1u, 72u,
                         "middle-note release changed an active extreme") != 0)
        return 1;
    if (!owner_change(55u, 3u, 0, 0u) ||
        expect_duo_state(1u, 60u, 1u, 72u,
                         "LOW release did not reselect the next-lowest held pitch") != 0)
        return 1;
    if (!owner_change(72u, 4u, 0, 0u) ||
        expect_duo_state(1u, 60u, 1u, 67u,
                         "HIGH release did not reselect the next-highest held pitch") != 0)
        return 1;
    if (!owner_change(60u, 0u, 0, 0u) ||
        expect_duo_state(1u, 67u, 0u, 0u,
                         "one-note remainder did not move to LOW with HIGH released") != 0)
        return 1;
    if (!owner_change(67u, 2u, 0, 0u) ||
        expect_duo_state(0u, 0u, 0u, 0u,
                         "final release left a DUO voice gated") != 0)
        return 1;

    /* Reverse release ordering catches channel identity assumptions: release
     * HIGH first, then LOW, then the remaining note. */
    if (reset_duo_app_fixture() != 0) return 1;
    if (!owner_change(50u, 0u, 1, 100u) ||
        !owner_change(60u, 1u, 1, 100u) ||
        !owner_change(70u, 2u, 1, 100u) ||
        !owner_change(80u, 3u, 1, 100u) ||
        expect_duo_state(1u, 50u, 1u, 80u,
                         "four-note initial LOW/HIGH allocation was incorrect") != 0)
        return 1;
    if (!owner_change(80u, 3u, 0, 0u) ||
        expect_duo_state(1u, 50u, 1u, 70u,
                         "HIGH-first release did not select next-highest pitch") != 0)
        return 1;
    if (!owner_change(50u, 0u, 0, 0u) ||
        expect_duo_state(1u, 60u, 1u, 70u,
                         "LOW-second release did not select next-lowest pitch") != 0)
        return 1;
    if (!owner_change(60u, 1u, 0, 0u) ||
        expect_duo_state(1u, 70u, 0u, 0u,
                         "single survivor did not transfer from HIGH to LOW") != 0)
        return 1;
    if (!owner_change(70u, 2u, 0, 0u) ||
        expect_duo_state(0u, 0u, 0u, 0u,
                         "reverse-order final release left a DUO gate active") != 0)
        return 1;

    puts("PASS M55-952-DUO-ORDER-01: 3/4-note extreme reselection, middle-note stability, and both release orders.");
    return 0;
}


static int test_duo_back_to_back_transport_disconnects(void)
{
    int32_t audio[2] = {0, 0};
    unsigned tail, head, count;

    if (reset_duo_app_fixture() != 0) return 1;

    /* USB owns C3; BLE owns the same C3 plus C5. Disconnect both
     * transports before the audio callback consumes either release. */
    if (!owner_change(48u, 0u, 1, 100u) ||
        !owner_change(48u, 16u, 1, 100u) ||
        !owner_change(72u, 17u, 1, 100u))
        return fail("could not establish overlapping USB/BLE DUO ownership");
    if (expect_duo_state(1u, 48u, 1u, 72u,
                         "both DUO voices were not active before back-to-back disconnects") != 0)
        return 1;

    midi_release_source_range(16u, 16u);
    midi_release_source_range(0u, 16u);
    if (owner_any(48u) || owner_any(72u))
        return fail("back-to-back disconnect left stale source ownership");

    tail = atomic_load_explicit(&engine.evt_tail, memory_order_relaxed);
    head = atomic_load_explicit(&engine.evt_head, memory_order_relaxed);
    count = (head + M55_EVENT_QUEUE_CAP - tail) % M55_EVENT_QUEUE_CAP;
    if (count != 2u)
        return fail("back-to-back disconnect did not publish exactly two channel releases");
    if (engine.evt_ring[tail].type != M55_EVT_NOTE_OFF ||
        engine.evt_ring[tail].note != 72u ||
        engine.evt_ring[tail].param_id != 2u)
        return fail("BLE disconnect did not release only the HIGH channel first");
    tail = (tail + 1u) % M55_EVENT_QUEUE_CAP;
    if (engine.evt_ring[tail].type != M55_EVT_NOTE_OFF ||
        engine.evt_ring[tail].note != 48u ||
        engine.evt_ring[tail].param_id != 1u)
        return fail("USB disconnect did not release the remaining LOW channel second");

    app_render(audio, 1u, 4096u);
    if (engine.voices[0].gate || engine.voices[1].gate ||
        m55_952_duo_gate[0] || m55_952_duo_gate[1])
        return fail("back-to-back disconnect left a DUO voice or app channel gated");

    puts("PASS M55-952-DUO-DISCONNECT-02: back-to-back USB/BLE disconnects publish ordered channel releases without stale ownership.");
    return 0;
}

static void reset_home_test_fixture(void)
{
    /* The real app initializes the selected LCD palette before its first draw. */
    palette_set(0u);
    memset(&engine, 0, sizeof engine);
    m55_engine_init(&engine, 48000.0f);
    memcpy(&ui_patch, &engine.current_patch, sizeof ui_patch);
    memset(&ui_aux, 0, sizeof ui_aux);
    memcpy(&base_patch, &ui_patch, sizeof base_patch);
    memset(&base_aux, 0, sizeof base_aux);
    memset(home_module_snapshots, 0, sizeof home_module_snapshots);
    memset(test_user_slots, 0, sizeof test_user_slots);
    memset(test_user_slot_valid, 0, sizeof test_user_slot_valid);
    memset(test_factory_patches, 0, sizeof test_factory_patches);
    memset(test_factory_aux, 0, sizeof test_factory_aux);
    memset(note_owners, 0, sizeof note_owners);
    memset(midi_output_owners, 0, sizeof midi_output_owners);
    memset(arp_midi_owners, 0, sizeof arp_midi_owners);
    memset(arp_note_refcount, 0, sizeof arp_note_refcount);
    m55_952_ctrl_init(&m55_952_ctrl);
    m55_952_runtime_active = 0u;
    m55_952_runtime_duo_active = 0u;
    m55_952_config_pending = 0u;
    m55_952_config_drain_pending = 0u;
    m55_952_config_drain_complete = 0u;
    m55_952_runtime_gate = 0u;
    m55_952_runtime_note = 0u;
    patch_pending = 0u;
    fx_pending = 0u;
    panic_pending = 0u;
    panic_ownership_reset_pending = 0u;
    panic_audio_pending = 0u;
    seq_ui_mode = 0u;
    arp_enabled = 0u;
    preset_index = 0u;
    octave_shift = 0;
    edit_mode = 1u;
    home_view = 1u;
    home_cursor_set(HOME_MOD_VCO1, 0u);
}

static int test_home_cursor_order_and_algorithm_jump(void)
{
    static const uint8_t expected_module[13] = {
        HOME_MOD_VCO1, HOME_MOD_VCO2, HOME_MOD_VCO3, HOME_MOD_VCF,
        HOME_MOD_VCA, HOME_MOD_LFO, HOME_MOD_EG_A, HOME_MOD_EG_B,
        HOME_MOD_NOISE, HOME_MOD_KBD, HOME_MOD_MIX, HOME_MOD_FX, HOME_MOD_FX
    };
    static const uint8_t expected_stop[13] = {
        0u,0u,0u,0u,0u,0u,0u,0u,0u,0u,0u,0u,1u
    };
    unsigned i;
    reset_home_test_fixture();
    for (i = 1u; i < 13u; ++i) {
        navigate_select(1);
        if (home_cursor_module != expected_module[i] || home_cursor_stop != expected_stop[i])
            return fail("SELECT cursor order did not follow one-stop-per-module sequence");
    }
    navigate_select(1);
    if (home_cursor_module != HOME_MOD_VCO1 || home_cursor_stop != 0u)
        return fail("SELECT cursor did not wrap after the FX REVERB stop");
    navigate_select(-1);
    if (home_cursor_module != HOME_MOD_FX || home_cursor_stop != 1u || edit_page != PAGE_REVERB)
        return fail("reverse SELECT did not wrap to the FX REVERB stop");
    home_cursor_set(HOME_MOD_VCO2, 1u);
    navigate_algorithm(1);
    if (home_cursor_module != HOME_MOD_VCF || home_cursor_stop != 0u || edit_page != PAGE_VCF)
        return fail("ALGORITHM did not jump to the next module type to the next module type");
    home_cursor_set(HOME_MOD_EG_A, 1u);
    navigate_algorithm(1);
    if (home_cursor_module != HOME_MOD_NOISE || home_cursor_stop != 0u)
        return fail("ALGORITHM did not jump from envelope to noise");
    puts("PASS M55-HOME-CURSOR-01: 13 module stops, wrap in both directions, and ALGORITHM type jump.");
    return 0;
}

static int test_home_module_off_on_roundtrip(void)
{
    m55_patch_t before;
    m55_patch_aux_t aux_before;
    reset_home_test_fixture();
    ui_patch.cable_count = 2u;
    ui_patch.cables[0] = (m55_cable_t){ M55_SRC_VCO1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.25f, true };
    ui_patch.cables[1] = (m55_cable_t){ M55_SRC_VCO2_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.5f, false };
    ui_patch.mix[0] = 0.75f;
    memcpy(&before, &ui_patch, sizeof before);
    set_home_module_enabled(HOME_MOD_VCO1, 0);
    if (ui_patch.mix[0] != 0.0f || ui_patch.cables[0].enabled)
        return fail("SEL did not set VCO1 OFF and disable its outgoing cable");
    set_home_module_enabled(HOME_MOD_VCO1, 0);
    if (ui_patch.mix[0] != 0.0f || ui_patch.cables[0].enabled)
        return fail("repeated SEL OFF request changed an already-OFF VCO1");
    set_home_module_enabled(HOME_MOD_VCO1, 1);
    if (memcmp(&before, &ui_patch, sizeof before) != 0)
        return fail("SEL ON did not restore byte-identical VCO1 patch data");
    set_home_module_enabled(HOME_MOD_VCO1, 1);
    if (memcmp(&before, &ui_patch, sizeof before) != 0)
        return fail("VCO1 OFF then ON did not restore byte-identical patch data");

    reset_home_test_fixture();
    ui_patch.cable_count = 1u;
    ui_patch.cables[0] = (m55_cable_t){ M55_SRC_NOISE, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.4f, true };
    ui_patch.noise_mix = 0.63f;
    memcpy(&before, &ui_patch, sizeof before);
    set_home_module_enabled(HOME_MOD_NOISE, 0);
    if (ui_patch.noise_mix != 0.0f || ui_patch.cables[0].enabled)
        return fail("K1 left did not set NOISE OFF and disable its outgoing cable");
    set_home_module_enabled(HOME_MOD_NOISE, 1);
    if (memcmp(&before, &ui_patch, sizeof before) != 0)
        return fail("NOISE OFF then ON did not restore byte-identical patch data");

    reset_home_test_fixture();
    ui_patch.cable_count = 1u;
    ui_patch.cables[0] = (m55_cable_t){ M55_SRC_LFO_OUT, M55_DST_VCO1_1V_OCT, M55_SIG_CV, 0.3f, true };
    ui_patch.lfo_pitch = 0.37f;
    ui_patch.lfo_amp = 0.82f;
    memcpy(&before, &ui_patch, sizeof before);
    set_home_module_enabled(HOME_MOD_LFO, 0);
    if (ui_patch.lfo_pitch != 0.0f || ui_patch.lfo_amp != 0.0f || ui_patch.cables[0].enabled)
        return fail("K1 left did not set LFO OFF and disable its outgoing cable");
    set_home_module_enabled(HOME_MOD_LFO, 1);
    if (memcmp(&before, &ui_patch, sizeof before) != 0)
        return fail("LFO OFF then ON did not restore byte-identical patch data");

    reset_home_test_fixture();
    ui_aux.fx.drive = 0.42f;
    ui_aux.fx.delay_mix = 0.23f;
    ui_aux.fx.reverb_mix = 0.61f;
    memcpy(&aux_before, &ui_aux, sizeof aux_before);
    set_home_module_enabled(HOME_MOD_FX, 0);
    if (ui_aux.fx.drive != 0.0f || ui_aux.fx.delay_mix != 0.0f || ui_aux.fx.reverb_mix != 0.0f)
        return fail("K1 left did not set FX OFF and zero its mix levels");
    set_home_module_enabled(HOME_MOD_FX, 1);
    if (memcmp(&aux_before, &ui_aux, sizeof aux_before) != 0)
        return fail("FX OFF then ON did not restore byte-identical auxiliary patch data");
    puts("PASS M55-HOME-TOGGLE-01: VCO, NOISE, LFO and FX OFF/ON round trips restore byte-identical patch data.");
    return 0;
}

static int test_home_always_on_modules_ignore_k1(void)
{
    m55_patch_t before;
    m55_patch_aux_t aux_before;
    reset_home_test_fixture();
    ui_patch.mix[0] = 0.55f;
    ui_patch.noise_mix = 0.21f;
    ui_aux.fx.drive = 0.31f;
    memcpy(&before, &ui_patch, sizeof before);
    memcpy(&aux_before, &ui_aux, sizeof aux_before);
    set_home_module_enabled(HOME_MOD_VCF, 1); set_home_module_enabled(HOME_MOD_VCF, 0);
    set_home_module_enabled(HOME_MOD_VCA, 1); set_home_module_enabled(HOME_MOD_VCA, 0);
    set_home_module_enabled(HOME_MOD_EG_A, 1); set_home_module_enabled(HOME_MOD_EG_A, 0);
    set_home_module_enabled(HOME_MOD_EG_B, 1); set_home_module_enabled(HOME_MOD_EG_B, 0);
    set_home_module_enabled(HOME_MOD_KBD, 1); set_home_module_enabled(HOME_MOD_KBD, 0);
    set_home_module_enabled(HOME_MOD_MIX, 1); set_home_module_enabled(HOME_MOD_MIX, 0);
    if (memcmp(&before, &ui_patch, sizeof before) != 0 ||
        memcmp(&aux_before, &ui_aux, sizeof aux_before) != 0)
        return fail("ALWAYS ON module toggle changed patch data");
    puts("PASS M55-HOME-ALWAYS-ON-01: VCF, VCA, EG-A/B, KBD and MIX reject SEL toggles.");
    return 0;
}

static void seed_page_parameters(uint8_t page)
{
    ui_patch.vco_wave[0] = ui_patch.vco_wave[1] = ui_patch.vco_wave[2] = M55_WAVE_SINE;
    ui_patch.vco_base_hz[0] = ui_patch.vco_base_hz[1] = ui_patch.vco_base_hz[2] = 440.0f;
    ui_patch.vco_pw[0] = ui_patch.vco_pw[1] = ui_patch.vco_pw[2] = 0.5f;
    ui_patch.vco_fm_index[0] = ui_patch.vco_fm_index[1] = ui_patch.vco_fm_index[2] = 4.0f;
    ui_patch.noise_mix = 0.7f;
    ui_patch.noise_mode = M55_NOISE_WHITE;
    ui_patch.mix[0] = ui_patch.mix[1] = ui_patch.mix[2] = 0.7f;
    ui_patch.vcf_cutoff_hz = 1000.0f;
    ui_patch.vcf_resonance = 0.48f;
    ui_patch.env_model = M55_ENV_MODEL_LEGACY_ADSR;
    ui_patch.env_attack_s = 0.2f; ui_patch.env_decay_s = 0.4f;
    ui_patch.env_sustain = 0.5f; ui_patch.env_release_s = 0.6f;
    ui_patch.eg_a_params.attack_s = ui_patch.eg_b_params.attack_s = 0.2f;
    ui_patch.eg_a_params.decay_s = ui_patch.eg_b_params.decay_s = 0.4f;
    ui_patch.eg_a_params.sustain = ui_patch.eg_b_params.sustain = 0.5f;
    ui_patch.eg_a_params.release_s = ui_patch.eg_b_params.release_s = 0.6f;
    ui_patch.lfo_wave = 0u; ui_patch.lfo_rate_hz = 1.0f;
    ui_patch.lfo_pitch = 1.0f; ui_patch.lfo_amp = 1.0f;
    ui_patch.vca_exponential = false; ui_patch.vca_base_gain = 0.7f;
    ui_patch.glide_s = 1.5f; ui_patch.master_gain = 0.75f;
    ui_patch.m55_952_mode = M55_952_OFF;
    ui_patch.m55_952_priority = M55_952_PRIO_LOW;
    ui_patch.m55_952_retrig_rule = M55_952_RETRIG_NONE;
    ui_aux.fx.drive = 0.5f; ui_aux.fx.delay_mix = 0.5f;
    ui_aux.fx.delay_time = 0.4f; ui_aux.fx.delay_feedback = 0.4f;
    ui_aux.fx.reverb_mix = 0.5f; ui_aux.fx.reverb_decay = 2.0f;
    (void)page;
}

static void draw_parameter_page_for_test(void)
{
    uint8_t knob;
    cv_begin(240u, 240u, C_BLACK);
    for (knob = 0u; knob < 4u; ++knob) draw_parameter(knob);
    cv_blit(0u, 0u);
}

static int test_page_knob_engine_and_screen_feedback(void)
{
    const float linear_probe = adjust_web_linear(0.5f, 32, 0.0f, 1.0f);
    const float log_probe = adjust_web_log(1.0f, 32, 1.0f, 100.0f);
    static const uint8_t pages[] = {
        PAGE_VCO1, PAGE_VCO2, PAGE_VCO3, PAGE_MIX, PAGE_VCF, PAGE_EG,
        PAGE_EG_A, PAGE_EG_B, PAGE_LFO, PAGE_VCA, PAGE_FX, PAGE_REVERB,
        PAGE_952, PAGE_NOISE
    };
    int32_t audio[2] = {0, 0};
    unsigned pi, knob;
    if (linear_probe < 0.5499f || linear_probe > 0.5501f)
        return fail("linear knob scaling differs from web-player relative-64 response");
    if (log_probe < 1.2585f || log_probe > 1.2594f)
        return fail("log knob scaling differs from web-player normalized response");
    for (pi = 0u; pi < sizeof pages / sizeof pages[0]; ++pi) {
        const uint8_t page = pages[pi];
        reset_home_test_fixture();
        home_view = 0u;
        edit_mode = 0u; /* prove module-page knobs do not depend on an EDIT unlock */
        edit_page = page;
        seed_page_parameters(page);
        commit_ui_patch(&ui_patch);
        commit_ui_fx();
        app_render(audio, 1u, 4096u);
        for (knob = 0u; knob < 4u; ++knob) {
            char before_label[12] = "", before_value[16] = "";
            char after_label[12] = "", after_value[16] = "";
            m55_patch_t patch_before;
            m55_fx_params_t fx_before;
            uint32_t before_hash;
            const int fx_page = page == PAGE_FX || page == PAGE_REVERB;
            int32_t turns;
            parameter_label_value(page, (uint8_t)knob, before_label, before_value);
            draw_parameter_page_for_test();
            before_hash = lcd_last_hash;
            memcpy(&patch_before, &engine.current_patch, sizeof patch_before);
            memcpy(&fx_before, &engine.fx_current, sizeof fx_before);
            turns = (page == PAGE_VCO1 || page == PAGE_VCO2 || page == PAGE_VCO3) && knob == 0u ? 1 :
                    page == PAGE_NOISE && knob == 1u ? 1 :
                    page == PAGE_LFO && knob == 0u ? 1 :
                    page == PAGE_VCA && knob == 0u ? 1 :
                    page == PAGE_952 && knob < 3u ? 1 : 32;
            redraw = 0u;
            edit_parameter((uint8_t)knob, turns);
            if (before_label[0] && !redraw)
                return fail("used knob edit did not request a screen redraw");
            app_render(audio, 1u, 4096u);
            draw_parameter_page_for_test();
            parameter_label_value(page, (uint8_t)knob, after_label, after_value);
            if (!before_label[0]) {
                if (after_label[0] || after_value[0] || lcd_last_hash != before_hash)
                    return fail("unused knob was not blank and inert on a module page");
                if (memcmp(&patch_before, &engine.current_patch, sizeof patch_before) != 0 ||
                    memcmp(&fx_before, &engine.fx_current, sizeof fx_before) != 0)
                    return fail("unused knob changed an engine value");
                continue;
            }
            if (strcmp(before_value, after_value) == 0)
                return fail("used K1-K4 did not change the displayed parameter text");
            if (lcd_last_hash == before_hash)
                return fail("used K1-K4 did not change the rendered LCD frame");
            if (fx_page) {
                if (memcmp(&fx_before, &engine.fx_current, sizeof fx_before) == 0)
                    return fail("FX/Reverb knob changed text but not the engine FX value");
            } else if (memcmp(&patch_before, &engine.current_patch, sizeof patch_before) == 0) {
                return fail("module knob changed text but not the engine patch value");
            }
        }
    }
    puts("PASS M55-PAGE-KNOB-FEEDBACK-01: every used page knob changes engine state and LCD text; unused knobs remain blank and inert.");
    return 0;
}

static int test_home_knobs_edit_shown_values(void)
{
    int32_t audio[2] = {0, 0};
    uint8_t knob;
    reset_home_test_fixture();
    home_view = 1u;
    edit_mode = 0u;
    home_cursor_set(HOME_MOD_VCO1, 0u);
    seed_page_parameters(PAGE_VCO1);
    commit_ui_patch(&ui_patch);
    app_render(audio, 1u, 4096u);
    for (knob = 0u; knob < 4u; ++knob) {
        char before_label[12] = "", before_value[16] = "";
        char after_label[12] = "", after_value[16] = "";
        m55_patch_t patch_before;
        uint32_t before_hash, before_bottom_hash;
        parameter_label_value(PAGE_VCO1, knob, before_label, before_value);
        draw_home();
        before_hash = lcd_last_hash;
        before_bottom_hash = lcd_bottom_hash;
        memcpy(&patch_before, &engine.current_patch, sizeof patch_before);
        edit_parameter(knob, knob == 0u ? 1 : 32);
        app_render(audio, 1u, 4096u);
        draw_home();
        parameter_label_value(PAGE_VCO1, knob, after_label, after_value);
        if (!before_label[0] || strcmp(before_value, after_value) == 0)
            return fail("HOME K1-K4 did not change the shown parameter text");
        if (lcd_last_hash == before_hash || lcd_bottom_hash == before_bottom_hash) {
            printf("HOME LCD debug K%u page=%u cursor=%u selected=%u value=%s -> %s hash=%lu bottom=%lu/%lu\n",
                   (unsigned)(knob + 1u), (unsigned)edit_page, (unsigned)home_cursor_module,
                   (unsigned)home_selected_module, before_value, after_value,
                   (unsigned long)lcd_last_hash, (unsigned long)before_bottom_hash,
                   (unsigned long)lcd_bottom_hash);
            return fail("HOME K1-K4 did not change the rendered overview");
        }
        if (memcmp(&patch_before, &engine.current_patch, sizeof patch_before) == 0)
            return fail("HOME K1-K4 changed the screen but not the engine patch");
    }
    puts("PASS M55-HOME-KNOB-FEEDBACK-01: K1-K4 edit the four values shown on HOME.");
    return 0;
}

static int test_home_octave_indicator_visible(void)
{
    uint32_t zero_hash, up_hash;
    reset_home_test_fixture();
    home_view = 1u;
    draw_home();
    zero_hash = lcd_octave_hash;
    change_octave(1);
    draw_home();
    up_hash = lcd_octave_hash;
    if (octave_shift != 1)
        return fail("octave-up did not change the octave state");
    if (up_hash == zero_hash)
        return fail("HOME octave indicator pixels did not change after octave-up");
    change_octave(-1);
    draw_home();
    if (octave_shift != 0 || lcd_octave_hash != zero_hash)
        return fail("HOME octave indicator did not return to its zero-octave rendering");
    puts("PASS M55-HOME-OCTAVE-01: octave indicator is rendered and tracks octave up/down.");
    return 0;
}

static int test_home_save_prompt_visible(void)
{
    uint32_t before_hash;
    reset_home_test_fixture();
    home_view = 1u;
    preset_index = 0u;
    save_mode = 0u;
    text_copy(status_line, sizeof status_line, "READY");
    draw_home();
    before_hash = lcd_last_hash;
    save_current();
    if (!save_mode || strcmp(status_line, "SAVE TO USER SLOT?") != 0)
        return fail("first SAVE press did not set the HOME prompt");
    draw_home();
    if (lcd_last_hash == before_hash)
        return fail("first SAVE prompt did not change the HOME framebuffer");

    test_user_slot_valid[0] = 1u;
    preset_index = M55_USER_PRESET_FIRST;
    save_mode = 0u;
    save_current();
    if (save_mode != 2u || strcmp(status_line, "OVERWRITE USER 1?") != 0)
        return fail("first SAVE did not ask to overwrite USER 1");
    draw_home();
    before_hash = lcd_last_hash;
    save_current();
    if (save_mode != 0u || strcmp(status_line, "USER PATCH SAVED") != 0)
        return fail("second SAVE did not commit the selected overwrite");
    draw_home();
    if (lcd_last_hash == before_hash)
        return fail("overwrite completion did not change the HOME framebuffer");
    puts("PASS M55-HOME-SAVE-PROMPT-01: initial SAVE and overwrite confirmation are visible on HOME.");
    return 0;
}

static int test_home_module_knobs(void)
{
    reset_home_test_fixture();
    ui_patch.vco_wave[0] = M55_WAVE_SINE;
    ui_patch.vco_base_hz[0] = 100.0f;
    ui_patch.vco_pw[0] = 0.5f;
    ui_patch.vco_fm_index[0] = 0.2f;
    home_cursor_set(HOME_MOD_VCO1, 1u);
    edit_parameter(0u, 1); edit_parameter(1u, 1);
    edit_parameter(2u, 1); edit_parameter(3u, 1);
    if (ui_patch.vco_wave[0] == M55_WAVE_SINE || ui_patch.vco_base_hz[0] <= 100.0f ||
        ui_patch.vco_pw[0] <= 0.5f || ui_patch.vco_fm_index[0] <= 0.2f)
        return fail("VCO module K1-K4 did not edit all four values");

    home_cursor_set(HOME_MOD_NOISE, 1u);
    ui_patch.noise_mix = 0.2f;
    ui_patch.noise_mode = M55_NOISE_WHITE;
    edit_parameter(0u, 1); edit_parameter(1u, 1);
    if (ui_patch.noise_mix <= 0.2f || ui_patch.noise_mode == M55_NOISE_WHITE)
        return fail("NOISE K1/K2 did not edit level and mode");

    home_cursor_set(HOME_MOD_LFO, 1u);
    ui_patch.lfo_wave = 0u; ui_patch.lfo_rate_hz = 1.0f;
    ui_patch.lfo_pitch = 0.1f; ui_patch.lfo_amp = 0.1f;
    edit_parameter(0u, 1); edit_parameter(1u, 32);
    edit_parameter(2u, 32); edit_parameter(3u, 32);
    if (ui_patch.lfo_wave == 0u) return fail("LFO K1 did not change wave");
    if (ui_patch.lfo_rate_hz <= 1.0f) return fail("LFO K2 did not change rate");
    if (ui_patch.lfo_pitch <= 0.1f) return fail("LFO K3 did not change PMD");
    if (ui_patch.lfo_amp <= 0.1f) return fail("LFO K4 did not change AMD");

    home_cursor_set(HOME_MOD_FX, 0u);
    ui_aux.fx.drive = 0.2f; ui_aux.fx.delay_mix = 0.2f;
    ui_aux.fx.delay_time = 0.2f; ui_aux.fx.delay_feedback = 0.2f;
    edit_parameter(0u, 1); edit_parameter(1u, 1);
    edit_parameter(2u, 1); edit_parameter(3u, 1);
    if (ui_aux.fx.drive <= 0.2f || ui_aux.fx.delay_mix <= 0.2f ||
        ui_aux.fx.delay_time <= 0.2f || ui_aux.fx.delay_feedback <= 0.2f)
        return fail("FX K1-K4 did not edit all four values");

    home_cursor_set(HOME_MOD_FX, 1u);
    ui_aux.fx.reverb_mix = 0.2f; ui_aux.fx.reverb_decay = 1.0f;
    edit_parameter(0u, 1); edit_parameter(1u, 1);
    if (ui_aux.fx.reverb_mix <= 0.2f || ui_aux.fx.reverb_decay <= 1.0f)
        return fail("REVERB K1/K2 did not edit mix and decay");
    puts("PASS M55-HOME-KNOBS-01: K1-K4 edit the selected module values; FX has a REVERB stop.");
    return 0;
}

static int test_home_preset_change_restores_factory(void)
{
    reset_home_test_fixture();
    test_factory_patches[0] = engine.current_patch;
    test_factory_patches[0].mix[0] = 0.75f;
    test_factory_patches[0].cable_count = 1u;
    test_factory_patches[0].cables[0] = (m55_cable_t){ M55_SRC_VCO1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.5f, true };
    test_factory_patches[1] = engine.current_patch;
    test_factory_patches[1].mix[0] = 0.4f;
    test_factory_aux[0] = ui_aux;
    test_factory_aux[1] = ui_aux;
    select_preset(0, 0);
    set_home_module_enabled(HOME_MOD_VCO1, 0);
    if (ui_patch.mix[0] != 0.0f) return fail("K1 left did not set factory VCO1 OFF");
    select_preset(1, 0);
    if (ui_patch.mix[0] != 0.4f) return fail("changing preset did not load the new factory module value");
    select_preset(0, 0);
    if (ui_patch.mix[0] != 0.75f || ui_patch.cables[0].enabled == false)
        return fail("returning to the original preset did not restore its original module state");
    puts("PASS M55-HOME-PRESET-01: preset changes clear temporary OFF snapshots and reload factory state.");
    return 0;
}

static int test_home_save_off_then_reload(void)
{
    reset_home_test_fixture();
    ui_patch.mix[0] = 0.65f;
    ui_patch.cable_count = 1u;
    ui_patch.cables[0] = (m55_cable_t){ M55_SRC_VCO1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.35f, true };
    preset_index = M55_USER_PRESET_FIRST;
    save_target_slot = 0u;
    set_home_module_enabled(HOME_MOD_VCO1, 0);
    if (!home_module_is_off(HOME_MOD_VCO1)) return fail("K1 left did not set VCO1 OFF before user save");
    save_commit_target();
    if (!test_user_slot_valid[0] || test_user_slots[0].dsp.mix[0] != 0.0f ||
        test_user_slots[0].dsp.cables[0].enabled)
        return fail("SAVE while OFF did not persist the zero level and disabled cable");
    select_preset(M55_USER_PRESET_FIRST, 0);
    if (!home_module_is_off(HOME_MOD_VCO1) || home_module_snapshots[HOME_MOD_VCO1].valid)
        return fail("loading the saved OFF patch did not discard the volatile restore snapshot");
    set_home_module_enabled(HOME_MOD_VCO1, 1);
    if (ui_patch.mix[0] != 1.0f || !ui_patch.cables[0].enabled)
        return fail("ON after SAVE/reload did not use 1.0 fallback and restore the saved cable route");
    puts("PASS M55-HOME-SAVE-01: OFF state persists through user save/load; ON after reload uses the documented fallback.");
    return 0;
}

static int test_e7_modified_marker_lifecycle(void)
{
    m55_patch_t edited;
    uint32_t clean_hash, dirty_hash;
    reset_home_test_fixture();
    test_factory_patches[0] = engine.current_patch;
    test_factory_aux[0] = ui_aux;
    select_preset(0, 0);
    home_view = 1u;
    draw_home();
    clean_hash = lcd_last_hash;
    if (patch_modified)
        return fail("E7 preset selection did not clear the modified marker");
    edited = ui_patch;
    edited.master_gain += 0.125f;
    commit_ui_patch(&edited);
    if (!patch_modified)
        return fail("E7 committed patch edit did not set the modified marker");
    draw_home();
    dirty_hash = lcd_last_hash;
    if (dirty_hash == clean_hash)
        return fail("E7 dirty marker did not change the rendered HOME framebuffer");
    select_preset(0, 0);
    draw_home();
    if (patch_modified || lcd_last_hash != clean_hash)
        return fail("E7 HOME marker did not clear visually after reloading the preset");
    puts("PASS M55-E7-MODIFIED-MARKER-01: clean/dirty/clean HOME framebuffer lifecycle verified.");
    return 0;
}

static int test_e7_noop_edits_do_not_dirty_patch(void)
{
    reset_home_test_fixture();
    patch_modified = 0u;
    home_view = 0u;
    edit_page = PAGE_VCO1;
    ui_patch.vco_base_hz[0] = 2000.0f;
    edit_parameter(1u, 1);
    if (patch_modified) return fail("E7 upper-clamped VCO frequency no-op dirtied patch");
    ui_patch.vco_base_hz[0] = 20.0f;
    edit_parameter(1u, -1);
    if (patch_modified) return fail("E7 lower-clamped VCO frequency no-op dirtied patch");
    ui_patch.vca_exponential = 1u;
    edit_page = PAGE_VCA;
    edit_parameter(0u, 1);
    if (patch_modified) return fail("E7 repeated VCA curve selection dirtied patch");
    ui_aux.fx.drive = 1.0f;
    edit_page = PAGE_FX;
    edit_parameter(0u, 1);
    if (patch_modified) return fail("E7 upper-clamped FX drive no-op dirtied patch");
    ui_aux.fx.reverb_decay = 6.0f;
    edit_page = PAGE_REVERB;
    edit_parameter(1u, 1);
    if (patch_modified) return fail("E7 upper-clamped reverb decay no-op dirtied patch");
    puts("PASS M55-E7-NOOP-EDIT-01: clamped and idempotent edits do not set the dirty marker.");
    return 0;
}

static int test_e5_empty_pattern_releases_owned_gate(void)
{
    reset_home_test_fixture();
    seq_kind = M55_SEQ_PATTERN;
    ui_aux.seq.pattern = 0u;
    ui_aux.seq.patterns[0].length = 0u;
    seq_gate_note = 60u;
    seq_gate_active = 1u;
    if (!owner_change(60u, OWNER_SEQ_SOURCE, 1, 100u))
        return fail("E5 fixture could not establish sequencer note ownership");
    send_owned_key_midi(60u, OWNER_SEQ_SOURCE, 100u, 1);
    midi_note_off_seen[60u] = 0u;
    seq_start();
    if (seq_playing || seq_gate_active || owner_any(60u) || !midi_note_off_seen[60u])
        return fail("E5 empty-pattern PLAY failed to release sequencer owner and outbound MIDI Note Off");
    puts("PASS M55-E5-EMPTY-PATTERN-RELEASE-01: empty-pattern PLAY releases gate, owner and MIDI Note Off.");
    return 0;
}

static int test_e5_live_playback_isolated_from_selected_patch(void)
{
    reset_home_test_fixture();
    test_factory_patches[0] = engine.current_patch;
    test_factory_patches[1] = engine.current_patch;
    test_factory_aux[0] = ui_aux;
    test_factory_aux[0].seq.bpm = 111u;
    test_factory_aux[0].seq.patterns[0].length = 1u;
    test_factory_aux[0].seq.patterns[0].steps[0].note = 48u;
    test_factory_aux[1] = ui_aux;
    test_factory_aux[1].seq.bpm = 222u;
    test_factory_aux[1].seq.patterns[0].length = 1u;
    test_factory_aux[1].seq.patterns[0].steps[0].note = 72u;

    seq_kind = M55_SEQ_PATTERN;
    seq_ui_mode = 1u;
    select_preset(0, 0);
    seq_start();
    if (!seq_playing || playback_aux.seq.bpm != 111u ||
        playback_aux.seq.patterns[0].steps[0].note != 48u)
        return fail("E5 sequencer did not snapshot patch X at start");

    select_preset(1, 0);
    if (!seq_playing || preset_index != 1u || ui_aux.seq.bpm != 222u ||
        ui_aux.seq.patterns[0].steps[0].note != 72u)
        return fail("E5 preset Y selection stopped playback or failed to load Y");
    if (playback_aux.seq.bpm != 111u ||
        playback_aux.seq.patterns[0].steps[0].note != 48u)
        return fail("E5 running sequence was replaced by patch Y data");

    save_target_slot = 0u;
    save_commit_target();
    if (!test_user_slot_valid[0] || test_user_slots[0].aux.seq.bpm != 222u ||
        test_user_slots[0].aux.seq.patterns[0].steps[0].note != 72u)
        return fail("E5 SAVE while playing did not store selected patch Y sequence");

    seq_stop();
    if (seq_playing) return fail("E5 STOP did not stop the running sequence");
    seq_start();
    if (playback_aux.seq.bpm != 222u ||
        playback_aux.seq.patterns[0].steps[0].note != 72u)
        return fail("E5 restart after STOP did not use selected patch Y sequence");
    seq_stop();

    /* Selecting a patch with no pattern must not start stale or zero-length
     * playback after STOP/restart. */
    test_factory_aux[1].seq.patterns[0].length = 0u;
    select_preset(1, 0);
    seq_start();
    if (seq_playing || strcmp(status_line, "PATTERN EMPTY") != 0)
        return fail("E5 restart on selected patch with no pattern started playback");

    reset_home_test_fixture();
    test_factory_patches[0] = engine.current_patch;
    test_factory_patches[1] = engine.current_patch;
    test_factory_aux[0] = ui_aux;
    test_factory_aux[0].arp.bpm = 101u;
    test_factory_aux[1] = ui_aux;
    test_factory_aux[1].arp.bpm = 203u;
    select_preset(0, 0);
    arp_start();
    if (!arp_enabled || playback_aux.arp.bpm != 101u)
        return fail("E5 arpeggiator did not snapshot patch X at start");
    select_preset(1, 0);
    if (!arp_enabled || ui_aux.arp.bpm != 203u || playback_aux.arp.bpm != 101u)
        return fail("E5 preset Y selection stopped ARP or replaced its runtime settings");
    save_target_slot = 0u;
    save_commit_target();
    if (!test_user_slot_valid[0] || test_user_slots[0].aux.arp.bpm != 203u)
        return fail("E5 SAVE while ARP plays did not store selected patch Y settings");
    arp_stop();
    if (arp_enabled) return fail("E5 STOP did not stop the running arpeggiator");
    puts("PASS M55-E5-PLAYBACK-ISOLATION-01: SEQ/ARP keep patch X runtime data across patch Y selection; SAVE stores Y; restart uses Y.");
    return 0;
}

int main(void)
{
    if (test_home_cursor_order_and_algorithm_jump() != 0) return 1;
    if (test_home_module_off_on_roundtrip() != 0) return 1;
    if (test_home_always_on_modules_ignore_k1() != 0) return 1;
    if (test_home_module_knobs() != 0) return 1;
    if (test_home_save_prompt_visible() != 0) return 1;
    if (test_home_octave_indicator_visible() != 0) return 1;
    if (test_page_knob_engine_and_screen_feedback() != 0) return 1;
    if (test_home_knobs_edit_shown_values() != 0) return 1;
    if (test_home_preset_change_restores_factory() != 0) return 1;
    if (test_home_save_off_then_reload() != 0) return 1;
    if (test_e7_modified_marker_lifecycle() != 0) return 1;
    if (test_e7_noop_edits_do_not_dirty_patch() != 0) return 1;
    if (test_e5_empty_pattern_releases_owned_gate() != 0) return 1;
    if (test_e5_live_playback_isolated_from_selected_patch() != 0) return 1;
    if (test_duo_extreme_reselection_and_release_orders() != 0) return 1;
    if (test_duo_cross_source_owner_overlap() != 0) return 1;
    if (test_duo_queue_exhaustion_panic_recovery() != 0) return 1;
    if (test_duo_source_disconnect_cleanup() != 0) return 1;
    if (test_duo_back_to_back_transport_disconnects() != 0) return 1;
    if (test_952_app_owner_routing() != 0) return 1;
    if (test_duo_mode_change_waits_for_audio_release_drain() != 0) return 1;
    if (run_case(0) != 0) return 1;
    if (run_case(1) != 0) return 1;
    printf("LIMITATION: deterministic single-thread host ordering tests only; "
           "no true ISR/main-loop concurrency or target timing claim.\n");
    return 0;
}
