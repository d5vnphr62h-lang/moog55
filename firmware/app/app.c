/* M55 Pocket's first fm1-base application slice.
 * The M55 renderer remains canonical in ../../engine-c and is synchronized at build time. */
#include "app.h"
#include "m55_dsp.h"
#include "m55_patch_editor.h"
#include "modules/m55_952_ctrl.h"
#include "factory_patches.h"
#include "factory_aux.h"
#include "user_patches.h"
#include "settings.h"
#include "touch.h"
#include "s960_scheduler.h"
#include <string.h>

#define M55_PRESET_SLOT_COUNT (M55_TOTAL_BUILTIN_PATCHES + M55_USER_PATCH_COUNT)
#define M55_USER_PRESET_FIRST M55_TOTAL_BUILTIN_PATCHES
_Static_assert(M55_PRESET_SLOT_COUNT == M55_SETTINGS_NEW_PRESET_COUNT,
               "settings bank migration preset count must match the firmware bank");
_Static_assert(M55_INIT_PATCH_INDEX == M55_SETTINGS_INIT_INDEX,
               "settings bank v3 INIT index must match the firmware bank");
_Static_assert(M55_INIT_PATCH_INDEX == M55_SETTINGS_V2_INIT_INDEX + M55_SETTINGS_BANK_V3_SHIFT,
               "settings bank v2-to-v3 INIT migration must remain exact");
#define M55_SAVE_MODE_TIMEOUT_MS 10000u
#define OWNER_BYTES 12u
#define OWNER_TRS_BASE 48u
#define OWNER_LOCAL_BASE 64u
static m55_engine_t engine PLAT_POOL;
static m55_952_ctrl_t m55_952_ctrl;
static uint8_t m55_952_runtime_active;
static uint8_t m55_952_runtime_duo_active;
static uint8_t m55_952_config_pending;
static volatile uint8_t m55_952_config_drain_pending;
static volatile uint8_t m55_952_config_drain_complete;
static uint8_t m55_952_runtime_gate;
static uint8_t m55_952_runtime_note;
static uint8_t m55_952_duo_gate[2];
static uint8_t m55_952_duo_note[2];
static float render_left_buffer[APP_BLOCK] PLAT_POOL;
static float render_right_buffer[APP_BLOCK] PLAT_POOL;
static uint8_t note_owners[128][OWNER_BYTES] PLAT_POOL;
static uint8_t midi_output_owners[128][OWNER_BYTES] PLAT_POOL;
/* MIDI sources are temporarily re-routed through the arpeggiator while it is
 * active. Keep source ownership separate so overlapping USB/BLE/TRS notes
 * cannot remove one another from the held-note set. */
static uint8_t arp_midi_owners[128][OWNER_BYTES] PLAT_POOL;
static uint8_t arp_note_refcount[128] PLAT_POOL;
/* Shared main-loop/audio-ISR panic flag. fm1-base documents plat_lock as
 * nestable and safe inside app_render, including when interrupts are already off. */
static volatile uint8_t panic_pending;
/* Main-loop ownership reset and audio-thread queue flush form a two-sided
 * barrier. New note ownership is blocked until both sides have completed. */
static volatile uint8_t panic_ownership_reset_pending;
static volatile uint8_t panic_audio_pending;
static m55_patch_t base_patch;
static m55_patch_aux_t base_aux;
/* Main-loop-owned edit mirror. The audio thread sees changes only through the
 * engine's SPSC patch queue; app code never reads current_patch concurrently. */
static m55_patch_t ui_patch;
static m55_patch_aux_t ui_aux;
static uint8_t patch_pending;
static uint8_t fx_pending;
static uint8_t edit_page;
static uint8_t edit_mode;
static uint8_t home_view;
static uint8_t home_selected_module;
static uint8_t home_cursor_module;
static uint8_t home_cursor_stop;
static uint8_t cable_cursor;
static uint8_t matrix_return_page;
static uint8_t matrix_operation;
typedef struct {
    uint8_t valid;
    float levels[3];
    uint8_t cable_enabled[M55_MAX_CABLES];
} home_module_snapshot_t;
static home_module_snapshot_t home_module_snapshots[12];
static uint8_t user_save_ok;
static uint8_t save_mode;
static uint8_t save_target_slot;
static uint32_t save_mode_deadline_ms;
static uint8_t user_load_ok;
static uint8_t seq_ui_mode;
/* Sequencer selection and 960 state are global instrument state, not patch metadata. */
static uint8_t seq_kind = M55_SEQ_PATTERN;
static m55_s960_config_t s960_config;
/* Playback owns a snapshot of the selected patch's sequencer/ARP data. */
static m55_patch_aux_t playback_aux;
/* 1 while the shown patch is the one playback was started from. */
static uint8_t playback_linked;
static m55_s960_config_t playback_s960_config;
static uint8_t seq_toggle_count;
static uint8_t seq_settings_page;
/* Contextual Pattern-only tempo focus: K1 becomes BPM while active. */
static uint8_t seq_bpm_focus;
static uint8_t seq_recording;
static uint8_t seq_playing;
static uint8_t seq_cursor;
static uint8_t seq_play_step;
static uint8_t seq_gate_active;
static uint8_t s960_row, s960_cursor, s960_stop_after_gate;
static uint32_t s960_index;
static uint8_t seq_gate_note;
static uint32_t seq_next_tick;
static uint32_t seq_gate_off_tick;
#define OWNER_SEQ_SOURCE 91u
#define OWNER_ARP_SOURCE 92u
static uint8_t arp_enabled, arp_settings_page, arp_order_count, arp_latched_count;
static uint8_t arp_order[NKEYS], arp_latched[NKEYS], arp_step_index, arp_gate_active, arp_gate_note;
static uint32_t arp_next_tick, arp_gate_off_tick, arp_rng = 0x55A17EEDu;
static m55_settings_t settings;
static int settings_store(void);
static void commit_ui_fx(void);
static void commit_ui_patch(const m55_patch_t *candidate);
static uint32_t keys_prev, buttons_prev;
/* Connection snapshots are main-loop-owned. USB's platform generation changes
 * on a new host link; BLE exposes independent host/device link states. */
static uint32_t midi_usb_link_seen;
static uint8_t midi_ble_host_linked;
static uint8_t midi_ble_device_ready;
static uint8_t midi_ble_host_drop_pending;
static uint8_t midi_ble_device_drop_pending;
/* USB host playback is the exclusive audible source while the host's USB-audio
 * OUT alternate setting is active. The audio ISR reads this main-loop snapshot. */
static volatile uint8_t usb_host_audio_active;
static uint8_t usb_host_audio_previous;
static uint8_t usb_host_audio_seen;
static uint32_t midi_ble_host_drop_ms;
static uint32_t midi_ble_device_drop_ms;
#define MIDI_BLE_RELEASE_DEBOUNCE_MS 100u
static uint8_t key_note[NKEYS];
static uint8_t key_velocity[NKEYS];
static int32_t last_note = -1;
static uint8_t last_velocity = 100;
static uint8_t preset_index;
static uint8_t patch_modified;
static int8_t octave_shift;
static uint8_t redraw = 1;
static char status_line[24] = "READY";
/* HOME short press remains HOME navigation; a one-shot 800 ms hold opens the
 * Bluetooth connection screen and explicitly enables peripheral advertising. */
#define HOME_LONG_PRESS_MS 800u
static uint8_t home_press_active, home_long_fired, ble_pairing_screen;
static uint32_t home_press_ms;

static const char *const PRESET_NAMES[M55_PRESET_SLOT_COUNT] = {
    "LUCKY MAN", "TOMITA CHOIR", "FRANKEN SWOOSH", "POP CORN", "ALIEN DRONE", "MONO GLIDE", "MODULAR FX", "ENGINE IN G", "LEAD SEQ", "EPIC BRASS", "KARN EVIL 9 SEQ", "TD SCHULZE SEQ", "PULSE VAR", "SOLAR BRASS VAR", "REACTOR PULSE", "REACTOR BASS", "CHROME PLUCK", "AFTERGLOW PAD", "LONG ARC BASS", "RAINGLASS GTR", "M55 PIANO", "SYNTH LEAD", "VIOLIN", "CELLO", "E GUITAR", "TRUMPET", "SAXOPHONE", "FLUTE", "CLARINET", "ORGAN", "DISCO CIRCUIT", "CHARIOTS FIRE", "SHINE ON", "AUTOBAHN", "CARS", "M55 INIT", "USER 1", "USER 2", "USER 3", "USER 4", "USER 5", "USER 6", "USER 7", "USER 8"
};

static void text_copy(char *dst, uint32_t cap, const char *src)
{
    uint32_t i = 0;
    if (!cap) return;
    if (!src) src = "";
    while (i + 1u < cap && src[i]) {
        dst[i] = src[i];
        ++i;
    }
    dst[i] = 0;
}

static void update_usb_host_audio_mode(void)
{
    plat_usb_audio_stats_t stats;
    uint8_t active;
    plat_usb_audio_stats(&stats);
    active = (uint8_t)(stats.out_alt != 0u);
    usb_host_audio_active = active;
    if (!usb_host_audio_seen || active != usb_host_audio_previous) {
        usb_host_audio_previous = active;
        usb_host_audio_seen = 1u;
        text_copy(status_line, sizeof status_line, active ? "USB AUDIO" : "M55 AUDIO");
        redraw = 1u;
    }
}

static int owner_any(uint8_t note)
{
    uint32_t i;
    for (i = 0; i < OWNER_BYTES; ++i)
        if (note_owners[note][i]) return 1;
    return 0;
}


static void request_audio_panic(void);

static int any_note_owner(void)
{
    uint32_t note;
    for (note = 0u; note < 128u; ++note)
        if (owner_any((uint8_t)note)) return 1;
    return 0;
}

static void apply_952_patch_config(void)
{
    m55_952_ctrl_reset(&m55_952_ctrl);
    if (ui_patch.m55_952_mode == M55_952_MONO_RETRIG)
        (void)m55_952_ctrl_configure(&m55_952_ctrl,
            M55_952_MONO_RETRIG, ui_patch.m55_952_priority,
            ui_patch.m55_952_retrig_rule);
    m55_952_runtime_active = (uint8_t)(ui_patch.m55_952_mode == M55_952_MONO_RETRIG);
    m55_952_runtime_duo_active = (uint8_t)(ui_patch.m55_952_mode == M55_952_DUO);
    m55_952_runtime_gate = 0u;
    m55_952_runtime_note = 0u;
    m55_952_duo_gate[0] = m55_952_duo_gate[1] = 0u;
    m55_952_duo_note[0] = m55_952_duo_note[1] = 0u;
    m55_952_config_pending = 0u;
    m55_952_config_drain_pending = 0u;
    m55_952_config_drain_complete = 0u;
    patch_pending = 1u;
}

static void request_952_patch_config(void)
{
    if (any_note_owner() || m55_952_config_drain_pending) {
        /* Keep the old engine voice limit and app routing until all current
         * Note Off events have crossed the audio boundary. Only then may the
         * new mode become visible to the renderer. */
        m55_952_config_pending = 1u;
        return;
    }
    apply_952_patch_config();
}

static void apply_deferred_952_config_after_audio(void)
{
    const uint32_t irq = plat_lock();
    if (m55_952_config_drain_pending && m55_952_config_drain_complete &&
        !any_note_owner())
        apply_952_patch_config();
    plat_unlock(irq);
}

static int queue_pitch_only(uint8_t note, uint16_t channel)
{
    m55_event_t event;
    memset(&event, 0, sizeof event);
    event.type = M55_EVT_NOTE_PITCH;
    event.note = note;
    event.param_id = channel;
    if (m55_engine_push_event(&engine, event)) return 1;
    /* A dropped pitch handoff would leave the sounding voice inconsistent
     * with the authoritative owner table. Recover through the existing panic. */
    request_audio_panic();
    return 0;
}

static void owner_set(uint8_t note, uint8_t source, int on)
{
    const uint8_t byte = (uint8_t)(source >> 3);
    const uint8_t bit = (uint8_t)(1u << (source & 7u));
    if (byte >= OWNER_BYTES) return;
    if (on) note_owners[note][byte] |= bit;
    else note_owners[note][byte] &= (uint8_t)~bit;
}

static void request_audio_panic(void)
{
    const uint32_t irq = plat_lock();
    panic_pending = 1u;
    panic_ownership_reset_pending = 1u;
    panic_audio_pending = 1u;
    plat_unlock(irq);
}

static int take_audio_panic(void)
{
    const uint32_t irq = plat_lock();
    const uint8_t pending = panic_pending;
    panic_pending = 0u;
    plat_unlock(irq);
    return pending != 0u;
}


static int queue_external_cv(uint8_t index, float value)
{
    m55_event_t event;
    int queued;
    uint32_t irq;
    if (index > 1u) return 0;
    memset(&event, 0, sizeof event);
    event.type = M55_EVT_EXT;
    event.param_id = index;
    event.value = value < -1.0f ? -1.0f : value > 1.0f ? 1.0f : value;
    /* Serialize the complete SPSC publication against the audio ISR. */
    irq = plat_lock();
    queued = m55_engine_push_event(&engine, event) ? 1 : 0;
    plat_unlock(irq);
    return queued;
}

static int queue_note_slot(uint8_t note, uint8_t velocity, int on, uint16_t slot)
{
    m55_event_t event;
    memset(&event, 0, sizeof event);
    event.type = on ? M55_EVT_NOTE_ON : M55_EVT_NOTE_OFF;
    event.note = note;
    event.velocity = on ? velocity : 0u;
    event.param_id = slot;
    if (on) {
        /* If the non-critical region is full, reject the new gate and leave
         * reserved queue capacity for subsequent releases. */
        return m55_engine_push_event(&engine, event) ? 1 : 0;
    }
    if (m55_engine_push_event_critical(&engine, event))
        return 1;
    /* Even the reserved release region can fill. Never silently strand a gate. */
    request_audio_panic();
    return 0;
}

static int queue_note(uint8_t note, uint8_t velocity, int on)
{
    return queue_note_slot(note, velocity, on, 0u);
}

/* Idempotent ownership: one engine gate per pitch, regardless of overlapping sources. */
static int owner_change(uint8_t note, uint8_t source, int on, uint8_t velocity)
{
    uint32_t irq = plat_lock();
    int result = 1;
    const int before = owner_any(note);
    const uint8_t byte = (uint8_t)(source >> 3);
    const uint8_t bit = (uint8_t)(1u << (source & 7u));
    /* Ownership mutation and its corresponding queue publication are one
     * transaction with respect to the audio ISR's global panic boundary.
     * Keep all new ownership blocked until both panic sides have completed. */
    if (panic_ownership_reset_pending || panic_audio_pending) {
        result = 0;
        goto done;
    }
    if (byte >= OWNER_BYTES) {
        result = 0;
        goto done;
    }
    if (on) {
        if (note_owners[note][byte] & bit) goto done; /* duplicate Note On from same source */
        owner_set(note, source, 1);
    } else {
        if (!(note_owners[note][byte] & bit)) goto done;
        owner_set(note, source, 0);
    }
    if (m55_952_runtime_active) {
        m55_952_output_t output;
        const uint8_t old_gate = m55_952_runtime_gate;
        const uint8_t old_note = m55_952_runtime_note;
        const int accepted = on
            ? m55_952_ctrl_note_on(&m55_952_ctrl, note)
            : m55_952_ctrl_note_off(&m55_952_ctrl, note);
        if (!accepted) {
            owner_set(note, source, on ? 0 : 1);
            result = 0;
            goto done;
        }
        m55_952_ctrl_take_output(&m55_952_ctrl, &output);
        if (!old_gate && output.gate) {
            if (!queue_note(output.active_note, velocity ? velocity : 100u, 1)) {
                (void)m55_952_ctrl_note_off(&m55_952_ctrl, note);
                owner_set(note, source, 0);
                result = 0;
                goto done;
            }
            last_note = output.active_note;
            last_velocity = velocity ? velocity : 100u;
        } else if (old_gate && !output.gate) {
            if (!queue_note(old_note, 0u, 0)) {
                result = 0;
                goto done;
            }
            if (last_note == old_note) last_note = -1;
        } else if (output.gate && output.trigger_rise) {
            if (!queue_note(output.active_note, velocity ? velocity : last_velocity, 1)) {
                (void)m55_952_ctrl_note_off(&m55_952_ctrl, note);
                owner_set(note, source, 0);
                result = 0;
                goto done;
            }
            last_note = output.active_note;
        } else if (output.gate && output.active_note != old_note) {
            if (!queue_pitch_only(output.active_note, 0u)) {
                result = 0;
                goto done;
            }
            last_note = output.active_note;
        }
        m55_952_runtime_gate = output.gate;
        m55_952_runtime_note = output.active_note;
    } else if (m55_952_runtime_duo_active) {
        uint8_t low = 0u, high = 0u;
        uint8_t count = 0u;
        uint32_t candidate;
        for (candidate = 0u; candidate < 128u; ++candidate) {
            if (!owner_any((uint8_t)candidate)) continue;
            if (count == 0u) low = (uint8_t)candidate;
            high = (uint8_t)candidate;
            if (count < 255u) ++count;
        }
        {
            const uint8_t next_gate[2] = {(uint8_t)(count >= 1u), (uint8_t)(count >= 2u)};
            const uint8_t next_note[2] = {low, high};
            uint8_t channel;
            /* Release disappearing channels first. This ordering is essential
             * when a one-note remainder moves from channel B to channel A:
             * the pitch handoff must not make both voices share one MIDI note
             * before the old B Note Off is consumed by the note-based engine. */
            for (channel = 0u; channel < 2u; ++channel) {
                if (m55_952_duo_gate[channel] && !next_gate[channel]) {
                    if (!queue_note_slot(m55_952_duo_note[channel], 0u, 0, (uint16_t)(channel + 1u))) {
                        result = 0;
                        goto done;
                    }
                }
            }
            for (channel = 0u; channel < 2u; ++channel) {
                if (m55_952_duo_gate[channel] && next_gate[channel] &&
                    m55_952_duo_note[channel] != next_note[channel]) {
                    if (!queue_pitch_only(next_note[channel], channel)) {
                        result = 0;
                        goto done;
                    }
                }
            }
            for (channel = 0u; channel < 2u; ++channel) {
                if (!m55_952_duo_gate[channel] && next_gate[channel]) {
                    if (!queue_note_slot(next_note[channel], velocity ? velocity : 100u, 1,
                                         (uint16_t)(channel + 1u))) {
                        request_audio_panic();
                        result = 0;
                        goto done;
                    }
                }
                m55_952_duo_gate[channel] = next_gate[channel];
                m55_952_duo_note[channel] = next_note[channel];
            }
        }
    } else {
        const int after = owner_any(note);
        if (!before && after) {
            if (!queue_note(note, velocity ? velocity : 100u, 1)) {
                owner_set(note, source, 0);
                result = 0;
                goto done;
            }
            last_note = note;
            last_velocity = velocity ? velocity : 100u;
        } else if (before && !after) {
            if (!queue_note(note, 0u, 0)) {
                result = 0;
                goto done;
            }
            if (last_note == note) last_note = -1;
        }
    }
    if (m55_952_config_pending && !any_note_owner()) {
        m55_952_config_drain_pending = 1u;
        m55_952_config_drain_complete = 0u;
    }
done:
    plat_unlock(irq);
    return result;
}

static int midi_output_any(uint8_t note)
{
    uint32_t i;
    for (i = 0; i < OWNER_BYTES; ++i)
        if (midi_output_owners[note][i]) return 1;
    return 0;
}

static void send_key_midi_raw(uint8_t note, uint8_t velocity, int on)
{
    const uint32_t packet = on
        ? (0x09u | (0x90u << 8) | ((uint32_t)note << 16) | ((uint32_t)velocity << 24))
        : (0x08u | (0x80u << 8) | ((uint32_t)note << 16));
    plat_midi_send(packet, TO_USB | TO_BLE);
}

/* M55 custom panel MIDI subset, modeled on the RemoteFM1 panel message shapes.
 * Exact RemoteFM1 interoperability is not yet hardware-verified.
 * Musical keys remain channel 1; panel messages use channel 15. */
static void send_panel_button(uint8_t id, int on)
{
    const uint32_t packet = (on ? 0x09u : 0x08u)
        | ((uint32_t)(on ? 0x9Eu : 0x8Eu) << 8)
        | ((uint32_t)id << 16)
        | ((uint32_t)(on ? 127u : 0u) << 24);
    plat_midi_send(packet, TO_USB | TO_BLE);
}

static void update_panel_buttons(uint32_t buttons, uint32_t previous)
{
    static const uint32_t panel_bits[14] = {
        1u << B_OCTDN, 1u << B_OCTUP, 1u << B_FX, 1u << B_SEL,
        1u << B_ENV, 1u << B_LFO, 1u << B_EDIT, 1u << B_GLO,
        1u << B_HOME, 1u << B_SAVE, 1u << B_ARP, 1u << B_SEQ,
        1u << B_PLAY, 1u << B_REC
    };
    uint8_t i;
    for (i = 0; i < 14u; ++i) {
        const uint32_t bit = panel_bits[i];
        if ((buttons & bit) && !(previous & bit))
            send_panel_button(i, 1);
        else if (!(buttons & bit) && (previous & bit))
            send_panel_button(i, 0);
    }
}

static int32_t read_panel_encoder(int role)
{
    int32_t turns = plat_enc(role);
    int32_t remaining = turns;
    /* M55 relative-64 panel values carry at most 63 detents per packet. Preserve
     * the complete UI delta by splitting larger accumulated turns into packets. */
    while (remaining > 63) {
        const uint32_t packet = 0x0Bu | (0xBEu << 8)
            | ((uint32_t)(16 + role) << 16) | (127u << 24);
        plat_midi_send(packet, TO_USB | TO_BLE);
        remaining -= 63;
    }
    while (remaining < -63) {
        const uint32_t packet = 0x0Bu | (0xBEu << 8)
            | ((uint32_t)(16 + role) << 16) | (1u << 24);
        plat_midi_send(packet, TO_USB | TO_BLE);
        remaining += 63;
    }
    if (remaining) {
        const uint32_t value = (uint32_t)(64 + remaining);
        const uint32_t packet = 0x0Bu | (0xBEu << 8)
            | ((uint32_t)(16 + role) << 16) | (value << 24);
        plat_midi_send(packet, TO_USB | TO_BLE);
    }
    return turns;
}

static void update_panel_master(void)
{
    static uint16_t previous = 0xFFFFu;
    static uint32_t previous_usb_link;
    static int previous_ble_connected = -1;
    uint32_t raw = plat_master();
    uint32_t usb_link = plat_midi_out_link();
    int ble_connected = plat_ble_connected();
    uint16_t value;
    uint32_t msb, lsb;
    int link_changed = usb_link != previous_usb_link || ble_connected != previous_ble_connected;
    previous_usb_link = usb_link;
    previous_ble_connected = ble_connected;
    if (raw > 4096u) raw = 4096u;
    value = (uint16_t)((raw * 16383u + 2048u) / 4096u);
    if (value == previous && !link_changed) return;
    previous = value;
    msb = (uint32_t)(value >> 7);
    lsb = (uint32_t)(value & 0x7Fu);
    plat_midi_send(0x0Bu | (0xBEu << 8) | (7u << 16) | (msb << 24), TO_USB | TO_BLE);
    plat_midi_send(0x0Bu | (0xBEu << 8) | (39u << 16) | (lsb << 24), TO_USB | TO_BLE);
}

/* Mirror note ownership to external MIDI too: one source releasing a shared
 * pitch must not send Note Off while another local source still owns it. */
static void send_owned_key_midi(uint8_t note, uint8_t source, uint8_t velocity, int on)
{
    const uint8_t byte = (uint8_t)(source >> 3);
    const uint8_t bit = (uint8_t)(1u << (source & 7u));
    const int before = midi_output_any(note);
    if (on && (panic_ownership_reset_pending || panic_audio_pending)) return;
    if (byte >= OWNER_BYTES) return;
    if (on) midi_output_owners[note][byte] |= bit;
    else midi_output_owners[note][byte] &= (uint8_t)~bit;
    {
        const int after = midi_output_any(note);
        if (!before && after) send_key_midi_raw(note, velocity ? velocity : 100u, 1);
        else if (before && !after) send_key_midi_raw(note, 0u, 0);
    }
}

/* Complete the main-loop half of the global panic barrier. MIDI Note Offs
 * are sent from main-loop context; the audio ISR never touches ownership or
 * platform MIDI state. The audio half remains pending until app_render has
 * discarded the stale SPSC queue and closed every voice gate. */
static void reset_note_ownership_after_panic(void)
{
    uint8_t release_notes[16] = {0};
    uint32_t irq;
    uint32_t note;

    irq = plat_lock();
    if (!panic_ownership_reset_pending) {
        plat_unlock(irq);
        return;
    }

    for (note = 0; note < 128u; ++note) {
        if (midi_output_any((uint8_t)note))
            release_notes[note >> 3] |= (uint8_t)(1u << (note & 7u));
    }

    memset(note_owners, 0, sizeof note_owners);
    memset(midi_output_owners, 0, sizeof midi_output_owners);
    m55_952_ctrl_reset(&m55_952_ctrl);
    m55_952_config_pending = 1u;
    memset(arp_midi_owners, 0, sizeof arp_midi_owners);
    memset(arp_note_refcount, 0, sizeof arp_note_refcount);
    arp_order_count = 0u;
    arp_latched_count = 0u;
    arp_gate_active = 0u;
    arp_enabled = 0u;
    arp_step_index = 0u;
    arp_next_tick = 0u;
    arp_gate_off_tick = 0u;
    seq_playing = 0u;
    seq_recording = 0u;
    seq_gate_active = 0u;
    seq_play_step = 0u;
    seq_next_tick = 0u;
    seq_gate_off_tick = 0u;
    s960_stop_after_gate = 0u;
    last_note = -1;
    keys_prev = touch_keys();
    panic_ownership_reset_pending = 0u;
    apply_952_patch_config();
    plat_unlock(irq);

    for (note = 0; note < 128u; ++note) {
        if (release_notes[note >> 3] & (uint8_t)(1u << (note & 7u)))
            send_key_midi_raw((uint8_t)note, 0u, 0);
    }
}

static void panic_audio_thread(void)
{
    uint32_t i;
    /* Discard stale queued Note Ons before releasing current voices. Otherwise
     * the render loop below could replay a Note On after this panic and leave
     * a gate active even though the ownership table has already been cleared. */
    (void)m55_engine_discard_pending_events(&engine);
    for (i = 0; i < M55_MAX_VOICES; ++i) {
        m55_voice_t *v = &engine.voices[i];
        v->gate = false;
        if (v->env_stage != M55_ENV_IDLE && v->env_stage != M55_ENV_RELEASE) {
            v->release_start_level = v->env_level;
            v->env_stage = M55_ENV_RELEASE;
        }
    }
}

enum {
    PAGE_VCO1, PAGE_VCO2, PAGE_VCO3, PAGE_MIX,
    PAGE_VCF, PAGE_EG, PAGE_EG_A, PAGE_EG_B, PAGE_LFO, PAGE_VCA,
    PAGE_FX, PAGE_REVERB, PAGE_952, PAGE_CABLES, PAGE_NOISE, PAGE_COUNT
};
enum {
    HOME_MOD_VCO1, HOME_MOD_VCO2, HOME_MOD_VCO3, HOME_MOD_VCF,
    HOME_MOD_VCA, HOME_MOD_LFO, HOME_MOD_EG_A, HOME_MOD_EG_B,
    HOME_MOD_NOISE, HOME_MOD_KBD, HOME_MOD_MIX, HOME_MOD_FX,
    HOME_MOD_COUNT
};
_Static_assert(HOME_MOD_COUNT == 12, "HOME module cursor contract changed");
static const uint8_t HOME_MODULE_PAGE[HOME_MOD_COUNT] = {
    PAGE_VCO1, PAGE_VCO2, PAGE_VCO3, PAGE_VCF, PAGE_VCA, PAGE_LFO,
    PAGE_EG_A, PAGE_EG_B, PAGE_NOISE, PAGE_952, PAGE_MIX, PAGE_FX
};
static const uint8_t HOME_MODULE_GROUP[HOME_MOD_COUNT] = {
    0u, 0u, 0u, 1u, 2u, 3u, 4u, 4u, 5u, 6u, 7u, 8u
};
static const uint8_t HOME_GROUP_FIRST[9] = {0u, 3u, 4u, 5u, 6u, 8u, 9u, 10u, 11u};

static const char *const PAGE_NAMES[PAGE_COUNT] = {
    "VCO 1", "VCO 2", "VCO 3", "MIX", "VCF", "ADSR LEGACY", "EG-A 911", "EG-B 911", "LFO", "VCA / OUT", "FX", "REVERB", "952 MODE", "PATCH MATRIX", "NOISE"
};

/* The two navigation encoders select a System 55 module family and then
 * an instance within that family. They never edit patch or DSP state. */
enum {
    GROUP_OSC, GROUP_MIX, GROUP_FILTER, GROUP_ENVELOPE,
    GROUP_MOD, GROUP_AMP, GROUP_FX, GROUP_VOICE, GROUP_PATCHING, GROUP_COUNT
};

static const char *const GROUP_NAMES[GROUP_COUNT] = {
    "OSC", "MIX", "FILTER", "ENVELOPE", "MODULATION", "AMPLIFIER", "FX", "VOICE", "PATCHING"
};

static uint8_t page_home_module(uint8_t page);

static void home_cursor_set(uint8_t module, uint8_t stop)
{
    if (module >= HOME_MOD_COUNT) module = 0u;
    if (stop > (module == HOME_MOD_FX ? 1u : 0u)) stop = 0u;
    home_cursor_module = module;
    home_cursor_stop = stop;
    home_selected_module = HOME_MODULE_PAGE[module];
    edit_page = (module == HOME_MOD_FX && stop == 1u) ? PAGE_REVERB : HOME_MODULE_PAGE[module];
    redraw = 1u;
}

static uint8_t home_module_stop_count(uint8_t module)
{
    /* Only FX has a second destination (REVERB); no box/bar mode. */
    return module == HOME_MOD_FX ? 2u : 1u;
}

static void home_cursor_advance(int32_t turns)
{
    if (turns > 32) turns = 32;
    if (turns < -32) turns = -32;
    while (turns > 0) {
        if ((uint8_t)(home_cursor_stop + 1u) < home_module_stop_count(home_cursor_module))
            ++home_cursor_stop;
        else
            home_cursor_set((uint8_t)((home_cursor_module + 1u) % HOME_MOD_COUNT), 0u);
        --turns;
    }
    while (turns < 0) {
        if (home_cursor_stop > 0u)
            --home_cursor_stop;
        else {
            const uint8_t previous = (uint8_t)((home_cursor_module + HOME_MOD_COUNT - 1u) % HOME_MOD_COUNT);
            home_cursor_set(previous, (uint8_t)(home_module_stop_count(previous) - 1u));
        }
        ++turns;
    }
    home_selected_module = HOME_MODULE_PAGE[home_cursor_module];
    edit_page = (home_cursor_module == HOME_MOD_FX && home_cursor_stop == 1u)
        ? PAGE_REVERB : HOME_MODULE_PAGE[home_cursor_module];
    redraw = 1u;
}

static void home_algorithm_advance(int32_t turns)
{
    int32_t group;
    if (turns > 32) turns = 32;
    if (turns < -32) turns = -32;
    if (!turns) return;
    group = HOME_MODULE_GROUP[home_cursor_module];
    group = (group + turns) % 9;
    if (group < 0) group += 9;
    home_cursor_set(HOME_GROUP_FIRST[group], 0u);
}

static void home_cursor_from_page(uint8_t page)
{
    uint8_t module;
    /* Cable View is not a HOME module. Preserve it as the active page and
     * retain the last HOME module as the return point. */
    if (page == PAGE_CABLES) return;
    /* The shared legacy ADSR page belongs to the EG-A module family, but
     * must remain PAGE_EG rather than being rewritten to PAGE_EG_A. */
    if (page == PAGE_EG) {
        home_cursor_set(HOME_MOD_EG_A, 0u);
        edit_page = PAGE_EG;
        return;
    }
    for (module = 0u; module < HOME_MOD_COUNT; ++module) {
        if (HOME_MODULE_PAGE[module] == page) {
            home_cursor_set(module, 0u);
            return;
        }
    }
    if (page == PAGE_REVERB) home_cursor_set(HOME_MOD_FX, 1u);
    else home_cursor_set(HOME_MOD_VCO1, 0u);
}

static uint8_t home_module_source(uint8_t module)
{
    if (module <= HOME_MOD_VCO3) return (uint8_t)(M55_SRC_VCO1_OUT + module);
    if (module == HOME_MOD_NOISE) return M55_SRC_NOISE;
    if (module == HOME_MOD_LFO) return M55_SRC_LFO_OUT;
    return M55_SRC_COUNT;
}

static int home_module_has_enabled_cable(uint8_t module)
{
    const uint8_t source = home_module_source(module);
    uint8_t i;
    if (source >= M55_SRC_COUNT) return 0;
    for (i = 0u; i < ui_patch.cable_count && i < M55_MAX_CABLES; ++i)
        if (ui_patch.cables[i].src == source && ui_patch.cables[i].enabled) return 1;
    return 0;
}

static int home_module_is_off(uint8_t module)
{
    switch (module) {
    case HOME_MOD_VCO1: case HOME_MOD_VCO2: case HOME_MOD_VCO3:
        return ui_patch.mix[module] <= 0.0f && !home_module_has_enabled_cable(module);
    case HOME_MOD_NOISE:
        return ui_patch.noise_mix <= 0.0f && !home_module_has_enabled_cable(module);
    case HOME_MOD_LFO:
        return ui_patch.lfo_pitch <= 0.0f && ui_patch.lfo_amp <= 0.0f && !home_module_has_enabled_cable(module);
    case HOME_MOD_FX:
        return ui_aux.fx.drive <= 0.0f && ui_aux.fx.delay_mix <= 0.0f && ui_aux.fx.reverb_mix <= 0.0f;
    default:
        return 0;
    }
}

static void home_snapshot_cables(uint8_t module, home_module_snapshot_t *snapshot)
{
    const uint8_t source = home_module_source(module);
    uint8_t i;
    memset(snapshot->cable_enabled, 0, sizeof snapshot->cable_enabled);
    if (source >= M55_SRC_COUNT) return;
    for (i = 0u; i < ui_patch.cable_count && i < M55_MAX_CABLES; ++i)
        if (ui_patch.cables[i].src == source)
            snapshot->cable_enabled[i] = ui_patch.cables[i].enabled ? 1u : 0u;
}

static void home_restore_cables(uint8_t module, const home_module_snapshot_t *snapshot,
                                const m55_patch_t *factory, int has_factory)
{
    const uint8_t source = home_module_source(module);
    uint8_t i;
    if (source >= M55_SRC_COUNT) return;
    for (i = 0u; i < ui_patch.cable_count && i < M55_MAX_CABLES; ++i) {
        if (ui_patch.cables[i].src != source) continue;
        if (snapshot && snapshot->valid) {
            ui_patch.cables[i].enabled = snapshot->cable_enabled[i] ? true : false;
        } else if (has_factory && i < factory->cable_count &&
                   factory->cables[i].src == ui_patch.cables[i].src &&
                   factory->cables[i].dst == ui_patch.cables[i].dst &&
                   factory->cables[i].sig_type == ui_patch.cables[i].sig_type) {
            ui_patch.cables[i].enabled = factory->cables[i].enabled;
        } else {
            ui_patch.cables[i].enabled = true;
        }
    }
}

static int set_home_module_enabled(uint8_t module, int enabled)
{
    home_module_snapshot_t *snapshot;
    m55_patch_t factory;
    m55_patch_aux_t factory_aux;
    int has_factory = 0;
    uint8_t i;
    if (module >= HOME_MOD_COUNT ||
        (module > HOME_MOD_VCO3 && module != HOME_MOD_LFO &&
         module != HOME_MOD_NOISE && module != HOME_MOD_FX)) return 0;
    snapshot = &home_module_snapshots[module];
    /* K1 is directional: right means ON, left means OFF. Repeated detents in
     * the requested state are idempotent and must not overwrite a saved level. */
    if (enabled) {
        if (!home_module_is_off(module)) return 0;
        if (preset_index < M55_FACTORY_PATCH_COUNT &&
            m55_factory_patch_get(preset_index, &factory) &&
            m55_factory_aux_get(preset_index, &factory_aux)) has_factory = 1;
        if (snapshot->valid) {
            if (module <= HOME_MOD_VCO3) ui_patch.mix[module] = snapshot->levels[0];
            else if (module == HOME_MOD_NOISE) ui_patch.noise_mix = snapshot->levels[0];
            else if (module == HOME_MOD_LFO) {
                ui_patch.lfo_pitch = snapshot->levels[0];
                ui_patch.lfo_amp = snapshot->levels[1];
            } else {
                ui_aux.fx.drive = snapshot->levels[0];
                ui_aux.fx.delay_mix = snapshot->levels[1];
                ui_aux.fx.reverb_mix = snapshot->levels[2];
            }
            home_restore_cables(module, snapshot, NULL, 0);
        } else if (module <= HOME_MOD_VCO3) {
            ui_patch.mix[module] = has_factory && factory.mix[module] > 0.0f ? factory.mix[module] : 1.0f;
            home_restore_cables(module, NULL, &factory, has_factory);
        } else if (module == HOME_MOD_NOISE) {
            ui_patch.noise_mix = has_factory && factory.noise_mix > 0.0f ? factory.noise_mix : 1.0f;
            home_restore_cables(module, NULL, &factory, has_factory);
        } else if (module == HOME_MOD_LFO) {
            ui_patch.lfo_pitch = has_factory && factory.lfo_pitch > 0.0f ? factory.lfo_pitch : 1.0f;
            ui_patch.lfo_amp = has_factory && factory.lfo_amp > 0.0f ? factory.lfo_amp : 1.0f;
            home_restore_cables(module, NULL, &factory, has_factory);
        } else {
            ui_aux.fx.drive = has_factory && factory_aux.fx.drive > 0.0f ? factory_aux.fx.drive : 1.0f;
            ui_aux.fx.delay_mix = has_factory && factory_aux.fx.delay_mix > 0.0f ? factory_aux.fx.delay_mix : 1.0f;
            ui_aux.fx.reverb_mix = has_factory && factory_aux.fx.reverb_mix > 0.0f ? factory_aux.fx.reverb_mix : 1.0f;
        }
        snapshot->valid = 0u;
    } else {
        if (home_module_is_off(module)) return 0;
        snapshot->valid = 1u;
        memset(snapshot->levels, 0, sizeof snapshot->levels);
        if (module <= HOME_MOD_VCO3) snapshot->levels[0] = ui_patch.mix[module];
        else if (module == HOME_MOD_NOISE) snapshot->levels[0] = ui_patch.noise_mix;
        else if (module == HOME_MOD_LFO) {
            snapshot->levels[0] = ui_patch.lfo_pitch;
            snapshot->levels[1] = ui_patch.lfo_amp;
        } else {
            snapshot->levels[0] = ui_aux.fx.drive;
            snapshot->levels[1] = ui_aux.fx.delay_mix;
            snapshot->levels[2] = ui_aux.fx.reverb_mix;
        }
        home_snapshot_cables(module, snapshot);
        if (module <= HOME_MOD_VCO3) ui_patch.mix[module] = 0.0f;
        else if (module == HOME_MOD_NOISE) ui_patch.noise_mix = 0.0f;
        else if (module == HOME_MOD_LFO) { ui_patch.lfo_pitch = 0.0f; ui_patch.lfo_amp = 0.0f; }
        else { ui_aux.fx.drive = 0.0f; ui_aux.fx.delay_mix = 0.0f; ui_aux.fx.reverb_mix = 0.0f; }
        {
            const uint8_t source = home_module_source(module);
            if (source < M55_SRC_COUNT)
                for (i = 0u; i < ui_patch.cable_count && i < M55_MAX_CABLES; ++i)
                    if (ui_patch.cables[i].src == source) ui_patch.cables[i].enabled = false;
        }
    }
    if (module == HOME_MOD_FX) commit_ui_fx();
    else commit_ui_patch(&ui_patch);
    redraw = 1u;
    return 1;
}

static uint8_t page_group(uint8_t page)
{
    if (page <= PAGE_VCO3) return GROUP_OSC;
    if (page == PAGE_MIX || page == PAGE_NOISE) return GROUP_MIX;
    if (page == PAGE_VCF) return GROUP_FILTER;
    if (page >= PAGE_EG && page <= PAGE_EG_B) return GROUP_ENVELOPE;
    if (page == PAGE_LFO) return GROUP_MOD;
    if (page == PAGE_VCA) return GROUP_AMP;
    if (page == PAGE_FX || page == PAGE_REVERB) return GROUP_FX;
    if (page == PAGE_CABLES) return GROUP_PATCHING;
    return GROUP_VOICE;
}

static uint8_t group_page_count(uint8_t group)
{
    switch (group) {
    case GROUP_OSC: return 3u;
    case GROUP_MIX: return 2u;
    case GROUP_ENVELOPE: return 3u;
    case GROUP_FX: return 2u;
    default: return 1u;
    }
}

static uint8_t group_page_at(uint8_t group, uint8_t index)
{
    switch (group) {
    case GROUP_OSC: return (uint8_t)(PAGE_VCO1 + (index % 3u));
    case GROUP_MIX: return index ? PAGE_NOISE : PAGE_MIX;
    case GROUP_FILTER: return PAGE_VCF;
    case GROUP_ENVELOPE: return (uint8_t)(PAGE_EG + (index % 3u));
    case GROUP_MOD: return PAGE_LFO;
    case GROUP_AMP: return PAGE_VCA;
    case GROUP_FX: return (uint8_t)(PAGE_FX + (index % 2u));
    case GROUP_PATCHING: return PAGE_CABLES;
    default: return PAGE_952;
    }
}

static uint8_t page_group_index(uint8_t page)
{
    const uint8_t group = page_group(page);
    if (group == GROUP_OSC) return (uint8_t)(page - PAGE_VCO1);
    if (group == GROUP_MIX && page == PAGE_NOISE) return 1u;
    if (group == GROUP_ENVELOPE) return (uint8_t)(page - PAGE_EG);
    if (group == GROUP_FX) return (uint8_t)(page - PAGE_FX);
    return 0u;
}

static void navigate_algorithm(int32_t turns)
{
    int32_t next;
    if (!turns) return;
    if (home_view) { home_algorithm_advance(turns); return; }
    if (edit_page == PAGE_CABLES) {
        int32_t op = ((int32_t)matrix_operation + turns) % 6;
        if (op < 0) op += 6;
        matrix_operation = (uint8_t)op;
        redraw = 1u;
        return;
    }
    next = ((int32_t)page_group(edit_page) + turns) % GROUP_COUNT;
    if (next < 0) next += GROUP_COUNT;
    edit_page = group_page_at((uint8_t)next, 0u);
    home_cursor_from_page(edit_page);
    redraw = 1u;
}

static void navigate_select(int32_t turns)
{
    const uint8_t group = page_group(edit_page);
    const int32_t count = group_page_count(group);
    int32_t next;
    if (!turns) return;
    if (home_view) { home_cursor_advance(turns); return; }
    if (edit_page == PAGE_CABLES) {
        int32_t next_cable = (int32_t)cable_cursor + turns;
        if (next_cable < 0) next_cable = 0;
        if (next_cable > (int32_t)ui_patch.cable_count)
            next_cable = (int32_t)ui_patch.cable_count;
        cable_cursor = (uint8_t)next_cable;
        redraw = 1u;
        return;
    }
    if (count < 2) return;
    next = ((int32_t)page_group_index(edit_page) + turns) % count;
    if (next < 0) next += count;
    edit_page = group_page_at(group, (uint8_t)next);
    home_cursor_from_page(edit_page);
    redraw = 1u;
}

static float fclamp(float value, float lo, float hi)
{
    return value < lo ? lo : value > hi ? hi : value;
}

static float adjust_web_linear(float value, int32_t turns, float minimum, float maximum)
{
    float norm;
    turns = clamp(turns, -32, 32);
    if (maximum <= minimum) return minimum;
    /* At a boundary, a detent pointing farther out is an exact no-op.
     * Return the exact endpoint rather than allowing float round-off to dirty the patch. */
    if (turns > 0 && value >= maximum) return maximum;
    if (turns < 0 && value <= minimum) return minimum;
    norm = (value - minimum) / (maximum - minimum);
    norm = fclamp(norm + (float)turns * (0.1f / 64.0f), 0.0f, 1.0f);
    return minimum + norm * (maximum - minimum);
}

/* Float-only log/exp approximations keep normalized log knobs usable on the
 * FM-1 target, whose runtime does not provide the compiler's double helpers. */
static float ln_approx(float value)
{
    int32_t exponent = 0;
    float z, z2, term, sum;
    if (value <= 0.0f) return 0.0f;
    while (value >= 2.0f) { value *= 0.5f; ++exponent; }
    while (value < 1.0f) { value *= 2.0f; --exponent; }
    z = (value - 1.0f) / (value + 1.0f);
    z2 = z * z;
    term = z;
    sum = term;
    term *= z2; sum += term / 3.0f;
    term *= z2; sum += term / 5.0f;
    term *= z2; sum += term / 7.0f;
    term *= z2; sum += term / 9.0f;
    term *= z2; sum += term / 11.0f;
    return 2.0f * sum + (float)exponent * 0.69314718f;
}

static float exp_approx(float value)
{
    float sum = 1.0f, term = 1.0f;
    uint8_t i;
    for (i = 1u; i <= 8u; ++i) {
        term *= value / (float)i;
        sum += term;
    }
    return sum;
}

static float adjust_web_log(float value, int32_t turns, float minimum, float maximum)
{
    float log_range, norm;
    turns = clamp(turns, -32, 32);
    if (maximum <= minimum || minimum <= 0.0f)
        return adjust_web_linear(value, turns, minimum, maximum);
    /* Preserve exact endpoints for outward turns; ln/exp approximations are
     * intentionally not required to round-trip the maximum/minimum exactly. */
    if (turns > 0 && value >= maximum) return maximum;
    if (turns < 0 && value <= minimum) return minimum;
    if (value < minimum) value = minimum;
    if (value > maximum) value = maximum;
    log_range = ln_approx(maximum / minimum);
    if (log_range <= 0.0f) return minimum;
    norm = ln_approx(value / minimum) / log_range;
    norm = fclamp(norm + (float)turns * (0.1f / 64.0f), 0.0f, 1.0f);
    return minimum * exp_approx(norm * log_range);
}

static float adjust_relative(float value, int32_t turns, float minimum, float maximum)
{
    /* A bounded, approximately logarithmic response without libm calls. */
    turns = clamp(turns, -32, 32);
    while (turns > 0) {
        float step = value * 0.025f;
        if (step < 0.01f) step = 0.01f;
        value += step;
        --turns;
    }
    while (turns < 0) {
        float step = value * 0.025f;
        if (step < 0.01f) step = 0.01f;
        value -= step;
        ++turns;
    }
    return fclamp(value, minimum, maximum);
}

static void flush_patch_update(void)
{
    m55_patch_t effective_patch;
    if (!patch_pending) return;
    effective_patch = ui_patch;
    if (m55_952_config_pending || m55_952_config_drain_pending) {
        effective_patch.m55_952_mode = m55_952_runtime_duo_active ? M55_952_DUO
            : m55_952_runtime_active ? M55_952_MONO_RETRIG : M55_952_OFF;
    }
    if (m55_engine_try_set_patch(&engine, &effective_patch))
        patch_pending = 0u;
}

static void flush_fx_update(void)
{
    m55_fx_params_t fx;
    if (!fx_pending) return;
    fx.drive = ui_aux.fx.drive;
    fx.delay_mix = ui_aux.fx.delay_mix;
    fx.delay_time_s = ui_aux.fx.delay_time;
    fx.delay_feedback = ui_aux.fx.delay_feedback;
    fx.reverb_mix = ui_aux.fx.reverb_mix;
    fx.reverb_decay_s = ui_aux.fx.reverb_decay;
    if (m55_engine_try_set_fx(&engine, &fx))
        fx_pending = 0u;
}

static void commit_ui_fx(void)
{
    patch_modified = 1u;
    if (preset_index == M55_INIT_PATCH_INDEX)
        base_aux = ui_aux;
    fx_pending = 1u;
    flush_fx_update();
}

static void commit_ui_patch(const m55_patch_t *candidate)
{
    patch_modified = 1u;
    if (candidate != &ui_patch) memcpy(&ui_patch, candidate, sizeof ui_patch);
    request_952_patch_config();
    if (preset_index == M55_INIT_PATCH_INDEX)
        base_patch = ui_patch;
    patch_pending = 1u;
    flush_patch_update();
}

static void cycle_wave(m55_wave_t *wave, int32_t turns)
{
    int32_t next = ((int32_t)*wave + turns) % (int32_t)M55_WAVE_COUNT;
    if (next < 0) next += M55_WAVE_COUNT;
    *wave = (m55_wave_t)next;
}

static void ensure_dual_eg(m55_patch_t *p);

static void edit_parameter(uint8_t knob, int32_t turns)
{
    m55_patch_t p;
    const uint8_t vco = edit_page <= PAGE_VCO3 ? edit_page : 0u;
    if (!turns) return;
    if (edit_page == PAGE_FX) {
        m55_fx_params_t before;
        memcpy(&before, &ui_aux.fx, sizeof before);
        switch (knob) {
        case 0: ui_aux.fx.drive = adjust_web_linear(ui_aux.fx.drive, turns, 0.0f, 1.0f); break;
        case 1: ui_aux.fx.delay_mix = adjust_web_linear(ui_aux.fx.delay_mix, turns, 0.0f, 1.0f); break;
        case 2: ui_aux.fx.delay_time = adjust_web_linear(ui_aux.fx.delay_time, turns, 0.05f, 1.0f); break;
        case 3: ui_aux.fx.delay_feedback = adjust_web_linear(ui_aux.fx.delay_feedback, turns, 0.0f, 0.9f); break;
        }
        if (memcmp(&before, &ui_aux.fx, sizeof before) != 0) commit_ui_fx();
        redraw = 1u;
        return;
    }
    if (edit_page == PAGE_REVERB) {
        m55_fx_params_t before;
        memcpy(&before, &ui_aux.fx, sizeof before);
        if (knob == 0u)
            ui_aux.fx.reverb_mix = adjust_web_linear(ui_aux.fx.reverb_mix, turns, 0.0f, 1.0f);
        else if (knob == 1u)
            ui_aux.fx.reverb_decay = adjust_web_log(ui_aux.fx.reverb_decay, turns, 0.3f, 6.0f);
        if (memcmp(&before, &ui_aux.fx, sizeof before) != 0) commit_ui_fx();
        redraw = 1u;
        return;
    }
    memcpy(&p, &ui_patch, sizeof p);

    if (edit_page <= PAGE_VCO3) {
        switch (knob) {
        case 0: cycle_wave(&p.vco_wave[vco], turns); break;
        case 1: p.vco_base_hz[vco] = adjust_web_log(p.vco_base_hz[vco], turns, 20.0f, 2000.0f); break;
        case 2: p.vco_pw[vco] = adjust_web_linear(p.vco_pw[vco], turns, 0.05f, 0.95f); break;
        case 3: p.vco_fm_index[vco] = adjust_web_linear(p.vco_fm_index[vco], turns, 0.0f, 8.0f); break;
        }
    } else if (edit_page == PAGE_NOISE) {
        if (knob == 0u) p.noise_mix = adjust_web_linear(p.noise_mix, turns, 0.0f, 2.0f);
        else if (knob == 1u) {
            int32_t next = ((int32_t)p.noise_mode + turns) % M55_NOISE_COUNT;
            if (next < 0) next += M55_NOISE_COUNT;
            p.noise_mode = (m55_noise_mode_t)next;
        }
    } else if (edit_page == PAGE_MIX) {
        switch (knob) {
        case 0: p.mix[0] = adjust_web_linear(p.mix[0], turns, 0.0f, 2.0f); break;
        case 1: p.mix[1] = adjust_web_linear(p.mix[1], turns, 0.0f, 2.0f); break;
        case 2: p.mix[2] = adjust_web_linear(p.mix[2], turns, 0.0f, 2.0f); break;
        case 3: p.noise_mix = adjust_web_linear(p.noise_mix, turns, 0.0f, 2.0f); break;
        }
    } else if (edit_page == PAGE_VCF) {
        if (knob > 1u) return;
        if (knob == 0) p.vcf_cutoff_hz = adjust_web_log(p.vcf_cutoff_hz, turns, 20.0f, 18000.0f);
        else if (knob == 1) p.vcf_resonance = adjust_web_linear(p.vcf_resonance, turns, 0.0f, 0.96f);
    } else if (edit_page == PAGE_EG) {
        p.env_model = M55_ENV_MODEL_LEGACY_ADSR;
        switch (knob) {
        case 0: p.env_attack_s = adjust_web_log(p.env_attack_s, turns, 0.0005f, 10.0f); break;
        case 1: p.env_decay_s = adjust_web_log(p.env_decay_s, turns, 0.001f, 10.0f); break;
        case 2: p.env_sustain = adjust_web_linear(p.env_sustain, turns, 0.0f, 1.0f); break;
        case 3: p.env_release_s = adjust_web_log(p.env_release_s, turns, 0.001f, 10.0f); break;
        }
    } else if (edit_page == PAGE_EG_A || edit_page == PAGE_EG_B) {
        m55_911_params_t *eg;
        ensure_dual_eg(&p);
        eg = edit_page == PAGE_EG_A ? &p.eg_a_params : &p.eg_b_params;
        switch (knob) {
        case 0: eg->attack_s = adjust_web_log(eg->attack_s, turns, 0.001f, 10.0f); break;
        case 1: eg->decay_s = adjust_web_log(eg->decay_s, turns, 0.001f, 10.0f); break;
        case 2: eg->sustain = adjust_web_linear(eg->sustain, turns, 0.0f, 1.0f); break;
        case 3: eg->release_s = adjust_web_log(eg->release_s, turns, 0.001f, 10.0f); break;
        }
    } else if (edit_page == PAGE_LFO) {
        switch (knob) {
        case 0: {
            int32_t next = ((int32_t)p.lfo_wave + turns) % 4;
            if (next < 0) next += 4;
            p.lfo_wave = (uint8_t)next;
            break;
        }
        case 1: p.lfo_rate_hz = adjust_web_log(p.lfo_rate_hz, turns, 0.01f, 30.0f); break;
        case 2: p.lfo_pitch = adjust_web_linear(p.lfo_pitch, turns, 0.0f, 2.0f); break;
        case 3: p.lfo_amp = adjust_web_linear(p.lfo_amp, turns, 0.0f, 2.0f); break;
        }
    } else if (edit_page == PAGE_VCA) {
        switch (knob) {
        case 0: p.vca_exponential = turns > 0; break; /* right EXP, left LINEAR */
        case 1: p.vca_base_gain = adjust_web_linear(p.vca_base_gain, turns, 0.0f, 2.0f); break;
        case 2: p.glide_s = adjust_web_linear(p.glide_s, turns, 0.0f, 5.0f); break;
        case 3: p.master_gain = adjust_web_linear(p.master_gain, turns, 0.0f, 1.5f); break;
        }
    } else if (edit_page == PAGE_952) {
        if (knob == 0u) {
            /* right = next mode, left = previous, one step per detent */
            static const m55_952_mode_t modes952[3] = { M55_952_OFF, M55_952_MONO_RETRIG, M55_952_DUO };
            int32_t at = p.m55_952_mode == M55_952_DUO ? 2 :
                         p.m55_952_mode == M55_952_MONO_RETRIG ? 1 : 0;
            const m55_952_mode_t before = p.m55_952_mode;
            at = (at + turns) % 3;
            if (at < 0) at += 3;
            p.m55_952_mode = modes952[at];
            if (before == M55_952_OFF && p.m55_952_mode == M55_952_MONO_RETRIG) {
                p.m55_952_priority = M55_952_PRIO_LOW;
                p.m55_952_retrig_rule = M55_952_RETRIG_ANY_NEW_KEY;
            }
        } else if (knob == 1u) {
            int32_t next = ((int32_t)p.m55_952_priority + turns) % 3;
            if (next < 0) next += 3;
            p.m55_952_priority = (m55_952_priority_t)next;
        } else if (knob == 2u) {
            int32_t next = ((int32_t)p.m55_952_retrig_rule + turns) % 3;
            if (next < 0) next += 3;
            p.m55_952_retrig_rule = (m55_952_retrig_rule_t)next;
        }
    }
    if (memcmp(&p, &ui_patch, sizeof p) != 0) commit_ui_patch(&p);
    /* Parameter edits must repaint the visible value strip as well as commit audio state. */
    redraw = 1u;
}

static void ensure_dual_eg(m55_patch_t *p)
{
    if (p->env_model == M55_ENV_MODEL_911_DUAL) return;
    p->env_model = M55_ENV_MODEL_911_DUAL;
    p->eg_a_params = (m55_911_params_t){
        .delay_s = 0.0f, .attack_s = p->env_attack_s, .decay_s = p->env_decay_s,
        .sustain = p->env_sustain, .release_s = p->env_release_s
    };
    p->eg_b_params = p->eg_a_params;
}

static void select_edit_page(uint8_t page)
{
    /* Page navigation is non-destructive, including while EDIT is locked.
     * The dual-911 model is materialized only when an EG-A/EG-B parameter is
     * actually edited in edit_parameter(). */
    edit_page = (uint8_t)(page % PAGE_COUNT);
    home_cursor_from_page(edit_page);
    redraw = 1u;
}


static uint32_t seq_clock_ticks(void)
{
#ifdef PLAT_HOST
    /* The host simulator advances plat_ms() virtually; CLOCK_MONOTONIC does
     * not advance with simulated waits. Keep scheduler tests deterministic. */
    return plat_ms() * 24000u;
#else
    return plat_ticks24();
#endif
}

static int tick_due(uint32_t now, uint32_t deadline)
{
    return (int32_t)(now - deadline) >= 0;
}

static uint32_t seq_base_ticks(const m55_seq_config_t *seq)
{
    static const uint8_t divisors[3] = { 2u, 4u, 8u };
    const uint32_t bpm = clamp((int32_t)seq->bpm, 30, 300);
    const uint32_t rate = seq->rate < 3u ? seq->rate : 1u;
    return 1440000000u / (bpm * divisors[rate]); /* 24 MHz ticks per beat fraction */
}

static uint32_t seq_interval_ticks(const m55_seq_config_t *seq, uint8_t step)
{
    const uint32_t base = seq_base_ticks(seq);
    const uint32_t pair = base * 2u;
    const uint32_t first = (pair * clamp((int32_t)seq->swing_percent, 50, 75)) / 100u;
    return (step & 1u) ? pair - first : first;
}

static void seq_release_note(void)
{
    if (!seq_gate_active) return;
    (void)owner_change(seq_gate_note, OWNER_SEQ_SOURCE, 0, 0u);
    send_owned_key_midi(seq_gate_note, OWNER_SEQ_SOURCE, 0u, 0);
    seq_gate_active = 0u;
}

static void arp_stop(void);

static void seq_stop(void)
{
    seq_release_note();
    if (seq_kind == M55_SEQ_960) {
        (void)queue_external_cv(0u, 0.0f);
        (void)queue_external_cv(1u, 0.0f);
    }
    s960_stop_after_gate = 0u;
    seq_playing = 0u;
    seq_recording = 0u;
    redraw = 1u;
}

static void seq_start(void)
{
    if (arp_enabled) arp_stop();
    playback_aux = ui_aux;
    playback_s960_config = ui_aux.s960;
    playback_linked = 1u;
    if (seq_kind != M55_SEQ_960 &&
        (playback_aux.seq.pattern >=
             (uint8_t)(sizeof playback_aux.seq.patterns / sizeof playback_aux.seq.patterns[0]) ||
         playback_aux.seq.patterns[playback_aux.seq.pattern].length == 0u)) {
        /* Empty-pattern PLAY is also a release boundary: do not discard an
         * active sequencer owner or its outbound MIDI Note Off. */
        seq_release_note();
        seq_playing = 0u;
        seq_play_step = 0u;
        seq_cursor = 0u;
        text_copy(status_line, sizeof status_line, "PATTERN EMPTY");
        redraw = 1u;
        return;
    }
    seq_playing = 1u;
    seq_play_step = 0u;
    seq_cursor = 0u;
    s960_index = 0u;
    s960_stop_after_gate = 0u;
    seq_next_tick = seq_clock_ticks() + 480000u; /* 20 ms count-in */
    if (seq_kind == M55_SEQ_960) {
        seq_next_tick = seq_clock_ticks() + 1440000u; /* match webplayer's 60 ms count-in */
        text_copy(status_line, sizeof status_line, "MOOG 960 PLAY");
        redraw = 1u;
        return;
    }
    seq_gate_active = 0u;
    text_copy(status_line, sizeof status_line, "PATTERN PLAY");
    redraw = 1u;
}


/* The webplayer's 960 contract is the reference:
 * chain 1/2/3 walks row 1, then row 2, then row 3 as pitch;
 * rows 2 and 3 also feed the engine's two internal CV buses.
 * SKIP consumes no clock time; STOP plays its gate then halts.
 */
static float s960_time_factor(float normalized)
{
    /* 2^(1-2*x), linearly interpolated from a bounded table. No libm in target. */
    static const float factor[17] = {
        2.000000f, 1.834008f, 1.681793f, 1.542211f, 1.414214f,
        1.296840f, 1.189207f, 1.090508f, 1.000000f, 0.917004f,
        0.840896f, 0.771105f, 0.707107f, 0.648420f, 0.594604f,
        0.545254f, 0.500000f
    };
    float x = normalized < 0.0f ? 0.0f : normalized > 1.0f ? 1.0f : normalized;
    float scaled = x * 16.0f;
    uint32_t i = (uint32_t)scaled;
    if (i >= 16u) return factor[16];
    return factor[i] + (factor[i + 1u] - factor[i]) * (scaled - (float)i);
}

static uint32_t s960_step_ticks(float seconds)
{
    float ticks = seconds * 24000000.0f;
    if (ticks < 120000u) ticks = 120000u;       /* 5 ms minimum */
    if (ticks > 480000000.0f) ticks = 480000000.0f; /* 20 s maximum */
    return (uint32_t)ticks;
}

static void s960_tick(uint32_t now)
{
    const m55_s960_config_t *s = &playback_s960_config;
    const uint32_t count = 8u * (uint32_t)clamp((int32_t)s->chain, 1, 3);
    uint32_t skipped = 0u, pos, col, row, duration, gate_ticks;
    uint32_t start_tick;
    float v1, v2, v3, range1, range2, range3, seconds;
    int32_t note;
    if (seq_gate_active && tick_due(now, seq_gate_off_tick)) {
        seq_release_note();
        if (s960_stop_after_gate) {
            s960_stop_after_gate = 0u;
            seq_playing = 0u;
            (void)queue_external_cv(0u, 0.0f);
            (void)queue_external_cv(1u, 0.0f);
            text_copy(status_line, sizeof status_line, "960 STOP STAGE");
            redraw = 1u;
            return;
        }
    }
    if (!tick_due(now, seq_next_tick)) return;

    while (skipped < count && s->stage[s960_index % 8u] == 1u) {
        s960_index = (s960_index + 1u) % count;
        ++skipped;
    }
    if (skipped >= count) {
        seq_stop();
        text_copy(status_line, sizeof status_line, "960 ALL SKIPPED");
        redraw = 1u;
        return;
    }

    pos = s960_index % count;
    col = pos % 8u;
    row = pos / 8u;
    v1 = s->rows[row][col];
    v2 = s->rows[1][col];
    v3 = s->rows[2][col];
    range1 = s->ranges[row];
    range2 = s->ranges[1];
    range3 = s->ranges[2];
    if (range1 < 0.1f) range1 = 2.0f;
    if (range2 < 0.1f) range2 = 2.0f;
    if (range3 < 0.1f) range3 = 2.0f;

    seconds = 1.0f / fclamp(s->clock, 0.1f, 20.0f);
    if (s->row3_time)
        seconds *= s960_time_factor(v3 / range3);
    duration = s960_step_ticks(seconds);
    gate_ticks = (uint32_t)((float)duration * fclamp(s->gate, 0.05f, 1.0f));
    if (gate_ticks < 120000u) gate_ticks = 120000u; /* webplayer's 5 ms minimum gate */
    /* Preserve phase for small jitter; re-anchor after half a stage. */
    start_tick = m55_s960_schedule_start(now, seq_next_tick, duration);

    /* Keep the same normalized CV semantics as web/m55-worklet.js and transport.js. */
    if (!queue_external_cv(0u, v2 / range2) || !queue_external_cv(1u, v3 / range3)) {
        text_copy(status_line, sizeof status_line, "960 CV QUEUE FULL");
        seq_stop();
        return;
    }

    note = (int32_t)s->root + (int32_t)(12.0f * v1 + 0.5f);
    note = clamp(note, 0, 127);
    seq_release_note();
    /* REST (stage 3) consumes this full clock interval and updates CV rows,
     * but deliberately emits no MIDI Note On. Unlike SKIP it never shortens
     * the sequence or advances early. */
    if (s->stage[col] != 3u) {
        if (owner_change((uint8_t)note, OWNER_SEQ_SOURCE, 1, 100u)) {
            seq_gate_note = (uint8_t)note;
            seq_gate_active = 1u;
            send_owned_key_midi(seq_gate_note, OWNER_SEQ_SOURCE, 100u, 1);
            /* The note is queued now, not at the ideal deadline. Gate length
             * must therefore be measured from this actual dispatch time. */
            seq_gate_off_tick = m55_s960_gate_deadline(now, gate_ticks);
        } else {
            text_copy(status_line, sizeof status_line, "960 NOTE QUEUE FULL");
        }
    }

    seq_cursor = (uint8_t)col;
    seq_play_step = (uint8_t)pos;
    s960_stop_after_gate = s->stage[col] == 2u ? 1u : 0u;
    s960_index = (pos + 1u) % count;
    seq_next_tick = start_tick + duration;
    redraw = 1u;
}

static uint8_t seq_step_velocity(uint8_t accent)
{
    return m55_seq_step_velocity(accent);
}

static void seq_tick(void)
{
    const uint32_t now = seq_clock_ticks();
    m55_seq_config_t *seq = &playback_aux.seq;
    m55_seq_pattern_t *pattern;
    uint32_t interval, start_tick, late;
    m55_seq_step_t *step;
    int32_t note;
    if (!seq_playing) return;
    if (seq_kind == M55_SEQ_960) { s960_tick(now); return; }

    if (seq_gate_active && tick_due(now, seq_gate_off_tick))
        seq_release_note();
    if (!tick_due(now, seq_next_tick)) return;

    interval = seq_interval_ticks(seq, seq_play_step);
    late = now - seq_next_tick;
    if (late > interval * 2u) {
        /* Main loop stalled: skip stale events instead of bursting catch-up notes. */
        seq_next_tick = now;
    }
    start_tick = seq_next_tick;
    seq_release_note(); /* also handles a 100% gate and repeated pitches */
    pattern = &seq->patterns[seq->pattern];
    if (seq_play_step >= pattern->length) seq_play_step = 0u;
    step = &pattern->steps[seq_play_step];
    if (step->gate) {
        note = (int32_t)step->note + (int32_t)octave_shift * 12;
        note = clamp(note, 0, 127);
        const uint8_t velocity = seq_step_velocity(step->accent);
        if (owner_change((uint8_t)note, OWNER_SEQ_SOURCE, 1, velocity)) {
            seq_gate_note = (uint8_t)note;
            seq_gate_active = 1u;
            send_owned_key_midi(seq_gate_note, OWNER_SEQ_SOURCE, velocity, 1);
            seq_gate_off_tick = start_tick + (interval * seq->gate_percent) / 100u;
        } else {
            text_copy(status_line, sizeof status_line, "SEQ EVENT QUEUE FULL");
        }
    }
    seq_cursor = seq_play_step;
    ++seq_play_step;
    if (seq_play_step >= pattern->length) seq_play_step = 0u;
    seq_next_tick = start_tick + interval;
    redraw = 1u;
}

/* Live edits must be heard at once. After a preset change the edits belong to
 * the newly shown patch and must not alter the running pattern. */
static void sync_playback(void)
{
    if (!playback_linked) return;
    if (seq_playing) {
        playback_aux.seq = ui_aux.seq;
        playback_s960_config = s960_config;
    }
    if (arp_enabled) playback_aux.arp = ui_aux.arp;
}

static void seq_record_note(uint8_t note, uint8_t velocity)
{
    m55_seq_pattern_t *pattern;
    m55_seq_step_t *step;
    if (!seq_ui_mode || !seq_recording || seq_kind != M55_SEQ_PATTERN) return;
    pattern = &ui_aux.seq.patterns[ui_aux.seq.pattern];
    if (seq_cursor >= 16u) seq_cursor = 0u;
    step = &pattern->steps[seq_cursor];
    step->note = (uint8_t)clamp((int32_t)note, 24, 96);
    step->gate = 1u;
    step->accent = velocity >= 112u ? 127u : 0u;
    if (pattern->length <= seq_cursor) pattern->length = (uint8_t)(seq_cursor + 1u);
    seq_cursor = (uint8_t)((seq_cursor + 1u) % pattern->length);
    sync_playback();
    if (preset_index == M55_INIT_PATCH_INDEX) base_aux = ui_aux;
    redraw = 1u;
}


static void s960_input(void)
{
    static const float ranges[3] = { 2.0f, 4.0f, 8.0f };
    m55_s960_config_t before = s960_config;
    m55_s960_config_t *s = &s960_config;
    int32_t turns = read_panel_encoder(EN_ALGO);
    if (turns) {
        s960_row = (uint8_t)clamp((int32_t)s960_row + turns, 0, 2);
        redraw = 1u;
    }
    turns = read_panel_encoder(EN_SELECT);
    if (turns) {
        int32_t next = ((int32_t)s960_cursor + turns) % 8;
        if (next < 0) next += 8;
        s960_cursor = (uint8_t)next;
        redraw = 1u;
    }
    if (seq_settings_page) {
        turns = read_panel_encoder(EN_K1);
        if (turns) s->clock = adjust_relative(s->clock, turns, 0.1f, 20.0f);
        turns = read_panel_encoder(EN_K2);
        if (turns) s->gate = fclamp(s->gate + (float)clamp(turns, -32, 32) * 0.01f, 0.05f, 1.0f);
        turns = read_panel_encoder(EN_K3);
        if (turns) s->root = (uint8_t)clamp((int32_t)s->root + turns, 24, 72);
        turns = read_panel_encoder(EN_K4);
        if (turns) s->row3_time = turns > 0 ? 1u : 0u;
    } else {
        turns = read_panel_encoder(EN_K1);
        if (turns) s->rows[s960_row][s960_cursor] =
            fclamp(s->rows[s960_row][s960_cursor] + (float)clamp(turns, -32, 32) / 12.0f,
                   0.0f, s->ranges[s960_row]);
        turns = read_panel_encoder(EN_K2);
        if (turns) {
            int32_t stage = ((int32_t)s->stage[s960_cursor] + turns) % 4;
            if (stage < 0) stage += 4;
            s->stage[s960_cursor] = (uint8_t)stage;
        }
        turns = read_panel_encoder(EN_K3);
        if (turns) {
            int32_t ri = 0;
            if (s->ranges[s960_row] >= 7.9f) ri = 2;
            else if (s->ranges[s960_row] >= 3.9f) ri = 1;
            ri = (ri + turns) % 3;
            if (ri < 0) ri += 3;
            s->ranges[s960_row] = ranges[ri];
            {
                uint8_t i;
                for (i = 0; i < 8u; ++i)
                    if (s->rows[s960_row][i] > s->ranges[s960_row])
                        s->rows[s960_row][i] = s->ranges[s960_row];
            }
        }
        turns = read_panel_encoder(EN_K4);
        if (turns) s->chain = (uint8_t)clamp((int32_t)s->chain + turns, 1, 3);
    }
    if (memcmp(&before, s, sizeof before) != 0) {
        patch_modified = 1u;
        /* The active patch owns its 960 rows and global controls. Keep the
         * patch mirror in sync so switching pages/types cannot lose edits. */
        ui_aux.s960 = *s;
        sync_playback();
        if (preset_index == M55_INIT_PATCH_INDEX)
            base_aux.s960 = *s;
        /* Keep the explicit 960 override in its independent flags bit. */
        settings.flags |= M55_SETTINGS_FLAG_960_OVERRIDE;
        (void)settings_store();
        redraw = 1u;
    }
}

static void seq_input(void)
{
    int32_t turns;
    uint8_t edited = 0u;
    m55_seq_config_t *seq = &ui_aux.seq;
    m55_seq_pattern_t *pattern;
    if (seq_kind == M55_SEQ_960) { s960_input(); return; }
    turns = read_panel_encoder(EN_ALGO);
    if (turns) { edited = 1u;
        int32_t next = ((int32_t)seq->pattern + turns) % (int32_t)M55_SEQ_PATTERN_COUNT;
        if (next < 0) next += M55_SEQ_PATTERN_COUNT;
        seq->pattern = (uint8_t)next;
        seq_cursor = 0u;
        redraw = 1u;
    }
    pattern = &seq->patterns[seq->pattern];
    turns = read_panel_encoder(EN_SELECT);
    if (turns) {
        int32_t next = clamp((int32_t)seq_cursor + turns, 0, 15);
        seq_cursor = (uint8_t)next;
        redraw = 1u;
    }
    if (seq_bpm_focus && !seq_settings_page && seq_kind == M55_SEQ_PATTERN) {
        turns = read_panel_encoder(EN_K1);
        if (turns) { edited = 1u; seq->bpm = (uint16_t)clamp((int32_t)seq->bpm + turns, 30, 300); redraw = 1u; }
        (void)read_panel_encoder(EN_K2);
        (void)read_panel_encoder(EN_K3);
        (void)read_panel_encoder(EN_K4);
    } else if (seq_settings_page) {
        turns = read_panel_encoder(EN_K1);
        if (turns) { edited = 1u; seq->bpm = (uint16_t)clamp((int32_t)seq->bpm + turns, 30, 300); redraw = 1u; }
        turns = read_panel_encoder(EN_K2);
        if (turns) { edited = 1u;
            int32_t rate = clamp((int32_t)seq->rate + turns, 0, 2);
            seq->rate = (uint8_t)rate;
            redraw = 1u;
        }
        turns = read_panel_encoder(EN_K3);
        if (turns) { edited = 1u; seq->gate_percent = (uint8_t)clamp((int32_t)seq->gate_percent + turns, 20, 100); redraw = 1u; }
        turns = read_panel_encoder(EN_K4);
        if (turns) { edited = 1u; seq->swing_percent = (uint8_t)clamp((int32_t)seq->swing_percent + turns, 50, 75); redraw = 1u; }
    } else {
        m55_seq_step_t *step = &pattern->steps[seq_cursor];
        turns = read_panel_encoder(EN_K1);
        if (turns) { edited = 1u;
            step->note = (uint8_t)clamp((int32_t)step->note + turns, 24, 96);
            if (pattern->length <= seq_cursor) pattern->length = (uint8_t)(seq_cursor + 1u);
            redraw = 1u;
        }
        turns = read_panel_encoder(EN_K2);
        if (turns) { edited = 1u;
            step->gate = turns > 0 ? 1u : 0u;
            if (step->gate && pattern->length <= seq_cursor) pattern->length = (uint8_t)(seq_cursor + 1u);
            redraw = 1u;
        }
        turns = read_panel_encoder(EN_K3);
        if (turns) { edited = 1u; step->accent = turns > 0 ? 127u : 0u; redraw = 1u; }
        turns = read_panel_encoder(EN_K4);
        if (turns) { edited = 1u; pattern->length = (uint8_t)clamp((int32_t)pattern->length + turns, 1, 16); redraw = 1u; }
    }
    if (seq->pattern >= M55_SEQ_PATTERN_COUNT) seq->pattern = 0u;
    if (pattern->length < 1u) pattern->length = 1u;
    if (pattern->length > 16u) pattern->length = 16u;
    if (preset_index == M55_INIT_PATCH_INDEX) base_aux = ui_aux;
    if (edited) { patch_modified = 1u; sync_playback(); }
}

static void seq_stop(void);


static void arp_release_note(void)
{
    if (!arp_gate_active) return;
    (void)owner_change(arp_gate_note, OWNER_ARP_SOURCE, 0, 0u);
    send_owned_key_midi(arp_gate_note, OWNER_ARP_SOURCE, 0u, 0);
    arp_gate_active = 0u;
}

static void arp_add_held(uint8_t note)
{
    uint8_t i;
    if (arp_note_refcount[note] < 255u) ++arp_note_refcount[note];
    for (i = 0; i < arp_order_count; ++i) if (arp_order[i] == note) return;
    if (arp_order_count < NKEYS) arp_order[arp_order_count++] = note;
    if (playback_aux.arp.latch) {
        for (i = 0; i < arp_latched_count; ++i) if (arp_latched[i] == note) return;
        if (arp_latched_count < NKEYS) arp_latched[arp_latched_count++] = note;
    }
}

static void arp_set_latch(uint8_t enabled)
{
    uint8_t i;
    enabled = enabled ? 1u : 0u;
    if (ui_aux.arp.latch != enabled) patch_modified = 1u;
    ui_aux.arp.latch = enabled;
    if (arp_enabled) playback_aux.arp.latch = ui_aux.arp.latch;
    if (ui_aux.arp.latch) {
        arp_latched_count = 0u;
        for (i = 0; i < arp_order_count && i < NKEYS; ++i)
            arp_latched[arp_latched_count++] = arp_order[i];
    } else {
        arp_latched_count = 0u;
    }
}

static void arp_remove_held(uint8_t note)
{
    uint8_t i;
    if (arp_note_refcount[note]) --arp_note_refcount[note];
    if (arp_note_refcount[note]) return;
    for (i = 0; i < arp_order_count; ++i) {
        if (arp_order[i] == note) {
            uint8_t j;
            for (j = i + 1u; j < arp_order_count; ++j) arp_order[j - 1u] = arp_order[j];
            --arp_order_count;
            break;
        }
    }
}

static int arp_midi_owner_any(uint8_t note)
{
    uint32_t i;
    for (i = 0; i < OWNER_BYTES; ++i)
        if (arp_midi_owners[note][i]) return 1;
    return 0;
}

static void arp_midi_owner_set(uint8_t note, uint8_t source, int on)
{
    const uint8_t byte = (uint8_t)(source >> 3);
    const uint8_t bit = (uint8_t)(1u << (source & 7u));
    const int before = arp_midi_owner_any(note);
    if (byte >= OWNER_BYTES) return;
    if (on) arp_midi_owners[note][byte] |= bit;
    else arp_midi_owners[note][byte] &= (uint8_t)~bit;
    if (!before && on) arp_add_held(note);
    else if (before && !arp_midi_owner_any(note)) arp_remove_held(note);
}

static void arp_capture_existing_midi(void)
{
    uint32_t note, source;
    memset(arp_midi_owners, 0, sizeof arp_midi_owners);
    for (note = 0; note < 128u; ++note) {
        for (source = 0; source < 64u; ++source) {
            const uint8_t byte = (uint8_t)(source >> 3);
            const uint8_t bit = (uint8_t)(1u << (source & 7u));
            if (note_owners[note][byte] & bit) {
                const int first_midi_owner = !arp_midi_owner_any((uint8_t)note);
                owner_change((uint8_t)note, (uint8_t)source, 0, 0u);
                arp_midi_owners[note][byte] |= bit;
                if (first_midi_owner) arp_add_held((uint8_t)note);
            }
        }
    }
}

static void arp_restore_midi_owners(void)
{
    uint32_t note, source;
    for (note = 0; note < 128u; ++note) {
        for (source = 0; source < 64u; ++source) {
            const uint8_t byte = (uint8_t)(source >> 3);
            const uint8_t bit = (uint8_t)(1u << (source & 7u));
            if (arp_midi_owners[note][byte] & bit)
                owner_change((uint8_t)note, (uint8_t)source, 1, 100u);
        }
    }
    memset(arp_midi_owners, 0, sizeof arp_midi_owners);
}

static void arp_start(void)
{
    uint32_t k;
    const uint32_t held_now = touch_keys();
    playback_aux = ui_aux;
    playback_linked = 1u;
    keys_prev = held_now;
    if (seq_playing) seq_stop();
    arp_enabled = 1u;
    arp_settings_page = 0u;
    arp_order_count = 0u;
    arp_latched_count = 0u;
    memset(arp_note_refcount, 0, sizeof arp_note_refcount);
    arp_step_index = 0u;
    arp_gate_active = 0u;
    /* Transfer already-held physical keys from direct-play ownership to the arp. */
    for (k = 0; k < NKEYS; ++k) {
        if (keys_prev & (1u << k)) {
            const uint8_t note = key_note[k];
            (void)owner_change(note, (uint8_t)(OWNER_LOCAL_BASE + k), 0, 0u);
            send_owned_key_midi(note, (uint8_t)(OWNER_LOCAL_BASE + k), 0u, 0);
            arp_add_held(note);
        }
    }
    arp_capture_existing_midi();
    arp_next_tick = seq_clock_ticks() + 480000u;
    text_copy(status_line, sizeof status_line, "ARP ON");
    redraw = 1u;
}

static void arp_stop(void)
{
    uint32_t k;
    const uint32_t held_now = touch_keys();
    keys_prev = held_now;
    arp_release_note();
    arp_enabled = 0u;
    arp_order_count = 0u;
    arp_latched_count = 0u;
    memset(arp_note_refcount, 0, sizeof arp_note_refcount);
    arp_restore_midi_owners();
    /* Return still-held keys to normal direct-play ownership. */
    for (k = 0; k < NKEYS; ++k) {
        if (keys_prev & (1u << k)) {
            const uint8_t note = key_note[k];
            (void)owner_change(note, (uint8_t)(OWNER_LOCAL_BASE + k), 1, key_velocity[k]);
            send_owned_key_midi(note, (uint8_t)(OWNER_LOCAL_BASE + k), key_velocity[k], 1);
        }
    }
    text_copy(status_line, sizeof status_line, "ARP OFF");
    redraw = 1u;
}

static uint32_t arp_interval_ticks(uint8_t step)
{
    const uint32_t bpm = (uint32_t)clamp((int32_t)playback_aux.arp.bpm, 30, 300);
    const uint32_t divs[3] = { 2u, 4u, 8u };
    const uint32_t rate = playback_aux.arp.rate < 3u ? playback_aux.arp.rate : 1u;
    const uint32_t base = 1440000000u / (bpm * divs[rate]);
    const uint32_t pair = base * 2u;
    const uint32_t first = pair * (uint32_t)clamp((int32_t)playback_aux.arp.swing_percent, 50, 75) / 100u;
    return (step & 1u) ? pair - first : first;
}

static void arp_tick(void)
{
    uint8_t notes[NKEYS], count, i, mode;
    uint32_t now = seq_clock_ticks(), interval, start_tick, late, index, total, pat_len;
    int32_t note;
    if (!arp_enabled) return;
    if (arp_gate_active && tick_due(now, arp_gate_off_tick)) arp_release_note();
    if (!tick_due(now, arp_next_tick)) return;
    interval = arp_interval_ticks(arp_step_index);
    late = now - arp_next_tick;
    if (late > interval * 2u) arp_next_tick = now; /* never burst stale arp steps */
    start_tick = arp_next_tick;
    arp_release_note();

    count = arp_order_count;
    if (!count && playback_aux.arp.latch) {
        count = arp_latched_count;
        for (i = 0; i < count; ++i) notes[i] = arp_latched[i];
    } else {
        for (i = 0; i < count; ++i) notes[i] = arp_order[i];
    }
    if (!count) {
        arp_next_tick = start_tick + interval;
        ++arp_step_index;
        return;
    }
    mode = playback_aux.arp.mode < M55_ARP_MODE_COUNT ? playback_aux.arp.mode : M55_ARP_UP;
    if (mode != M55_ARP_ORDER && mode != M55_ARP_REPEAT) {
        for (i = 1; i < count; ++i) {
            uint8_t v = notes[i], j = i;
            while (j && notes[j - 1u] > v) { notes[j] = notes[j - 1u]; --j; }
            notes[j] = v;
        }
    }
    total = (uint32_t)count * (uint32_t)clamp((int32_t)playback_aux.arp.octaves, 1, 4);
    pat_len = total;
    if (mode == M55_ARP_INCL) pat_len = total * 2u;
    else if (mode == M55_ARP_EXCL && total >= 3u) pat_len = total * 2u - 2u;
    else if (mode == M55_ARP_REPEAT) pat_len = total * 2u;
    index = arp_step_index % pat_len;
    if (mode == M55_ARP_DOWN) index = total - 1u - index;
    else if (mode == M55_ARP_INCL && index >= total) index = pat_len - 1u - index;
    else if (mode == M55_ARP_EXCL && total >= 3u && index >= total) index = total - 2u - (index - total);
    else if (mode == M55_ARP_REPEAT) index /= 2u;
    else if (mode == M55_ARP_RAND) {
        arp_rng = arp_rng * 1664525u + 1013904223u;
        index = arp_rng % total;
    }
    note = (int32_t)notes[index % count] + (int32_t)(index / count) * 12 + (int32_t)octave_shift * 12;
    note = clamp(note, 0, 127);
    if (owner_change((uint8_t)note, OWNER_ARP_SOURCE, 1, (arp_step_index & 3u) == 0u ? 112u : 96u)) {
        arp_gate_note = (uint8_t)note;
        arp_gate_active = 1u;
        send_owned_key_midi(arp_gate_note, OWNER_ARP_SOURCE, (arp_step_index & 3u) == 0u ? 112u : 96u, 1);
        arp_gate_off_tick = start_tick + interval * (uint32_t)clamp((int32_t)playback_aux.arp.gate_percent, 20, 100) / 100u;
    }
    ++arp_step_index;
    arp_next_tick = start_tick + interval;
    redraw = 1u;
}

static void arp_input(void)
{
    int32_t turns;
    uint8_t edited = 0u;
    static const char *const modes[M55_ARP_MODE_COUNT] = { "UP", "DOWN", "INCL", "EXCL", "RAND", "ORDER", "REPEAT" };
    turns = read_panel_encoder(EN_ALGO);
    if (turns) {
        int32_t next = ((int32_t)ui_aux.arp.mode + turns) % M55_ARP_MODE_COUNT;
        if (next < 0) next += M55_ARP_MODE_COUNT;
        if (ui_aux.arp.mode != (uint8_t)next) edited = 1u;
        ui_aux.arp.mode = (uint8_t)next;
        redraw = 1u;
    }
    turns = read_panel_encoder(EN_SELECT);
    if (turns) {
        {
            const uint8_t next = (uint8_t)clamp((int32_t)ui_aux.arp.octaves + turns, 1, 4);
            if (next != ui_aux.arp.octaves) edited = 1u;
            ui_aux.arp.octaves = next;
        }
        redraw = 1u;
    }
    if (arp_settings_page) {
        turns = read_panel_encoder(EN_K1);
        if (turns) { edited = 1u; ui_aux.arp.bpm = (uint16_t)clamp((int32_t)ui_aux.arp.bpm + turns, 30, 300); redraw = 1u; }
        turns = read_panel_encoder(EN_K2);
        if (turns) { edited = 1u; ui_aux.arp.rate = (uint8_t)clamp((int32_t)ui_aux.arp.rate + turns, 0, 2); redraw = 1u; }
        turns = read_panel_encoder(EN_K3);
        if (turns) { edited = 1u; ui_aux.arp.gate_percent = (uint8_t)clamp((int32_t)ui_aux.arp.gate_percent + turns, 20, 100); redraw = 1u; }
        turns = read_panel_encoder(EN_K4);
        if (turns) { edited = 1u; ui_aux.arp.swing_percent = (uint8_t)clamp((int32_t)ui_aux.arp.swing_percent + turns, 50, 75); redraw = 1u; }
    } else {
        /* K1 toggles latch; K2–K4 are reserved for later arp macros. */
        turns = read_panel_encoder(EN_K1);
        if (turns && (turns > 0) != (ui_aux.arp.latch != 0u)) { edited = 1u; arp_set_latch(turns > 0 ? 1u : 0u); redraw = 1u; }
        (void)read_panel_encoder(EN_K2); (void)read_panel_encoder(EN_K3); (void)read_panel_encoder(EN_K4);
    }
    (void)modes;
    if (preset_index == M55_INIT_PATCH_INDEX) base_aux = ui_aux;
    if (edited) { patch_modified = 1u; sync_playback(); }
}

static void select_preset(int index, int initial)
{
    int user_empty = 0;
    if (!initial) {
        /* Release the current gate at the patch boundary, but keep the
         * sequencer/arp clock and its private playback snapshot alive. */
        playback_linked = 0u;
        if (seq_playing) seq_release_note();
        if (arp_enabled) arp_release_note();
    }
    m55_patch_t p;
    m55_patch_aux_t aux;
    while (index < 0) index += (int)M55_PRESET_SLOT_COUNT;
    index %= (int)M55_PRESET_SLOT_COUNT;
    if ((unsigned)index == M55_INIT_PATCH_INDEX) {
        p = base_patch;
        aux = base_aux;
    } else if ((unsigned)index < M55_FACTORY_PATCH_COUNT) {
        if (!m55_factory_patch_get((unsigned)index, &p) ||
            !m55_factory_aux_get((unsigned)index, &aux)) return;
    } else {
        const uint8_t slot = (uint8_t)((unsigned)index - M55_USER_PRESET_FIRST);
        m55_saved_patch_t saved;
        user_load_ok = (uint8_t)m55_user_patch_load(slot, &saved);
        if (user_load_ok) {
            p = saved.dsp;
            aux = saved.aux;
        } else {
            p = base_patch;
            aux = base_aux;
            user_empty = 1;
        }
        text_copy(p.name, sizeof p.name, PRESET_NAMES[index]);
    }
    /* The first PI32v2 firmware build remains mono until worst-case target
     * render timing has been measured and the owner accepts a polyphony budget. */
    p.poly_mode = false;
    if (initial) {
        engine.current_patch = p;
    } else if (!m55_engine_try_set_patch(&engine, &p)) {
        text_copy(status_line, sizeof status_line, "PATCH QUEUE FULL");
        redraw = 1;
        return;
    }
    preset_index = (uint8_t)index;
    /* A patch boundary ends contextual BPM focus; K1 must return to the
     * selected sequencer's normal step-edit function. */
    seq_bpm_focus = 0u;
    patch_modified = 0u;
    edit_mode = 1u;
    ui_patch = p;
    ui_aux = aux;
    /* Factory/user patch data is the default 960 configuration. A deliberate
     * live 960 edit is stored as a settings override for the currently selected
     * preset; restore it only when booting that same preset. Selecting another
     * patch clears the override so one patch can never inherit another's rows. */
    if (initial && (settings.flags & M55_SETTINGS_FLAG_960_OVERRIDE) != 0u && settings.preset == (uint8_t)index) {
        s960_config = settings.s960;
        ui_aux.s960 = settings.s960;
    } else {
        s960_config = ui_aux.s960;
        if (!initial) settings.flags &= (uint8_t)~M55_SETTINGS_FLAG_960_OVERRIDE;
    }
    request_952_patch_config();
    edit_page = PAGE_VCO1;
    memset(home_module_snapshots, 0, sizeof home_module_snapshots);
    home_cursor_set(HOME_MOD_VCO1, 0u);
    patch_pending = 0u;
    fx_pending = 1u;
    flush_fx_update();
    if (preset_index == M55_INIT_PATCH_INDEX) {
        base_patch = p;
        base_aux = aux;
    }
    if (user_empty)
        text_copy(status_line, sizeof status_line, "USER EMPTY - EDIT/SAVE");
    else
        text_copy(status_line, sizeof status_line, PRESET_NAMES[preset_index]);
    redraw = 1;
}

static void settings_load(void)
{
    uint8_t raw[sizeof settings];
    uint8_t needs_store = 0u;
    const int loaded = plat_store_load(OBJ_SETTINGS, raw, sizeof raw);
    if (loaded > 0 && m55_settings_decode(raw, (uint32_t)loaded, &settings, &needs_store)) {
        octave_shift = settings.octave;
        preset_index = settings.preset;
        seq_kind = settings.seq_kind;
        s960_config = settings.s960;
        if (needs_store) (void)settings_store();
        return;
    }
    memset(&settings, 0, sizeof settings);
    settings.magic = M55_SETTINGS_MAGIC;
    settings.flags = M55_SETTINGS_FLAG_BANK_V3;
    octave_shift = 0;
    preset_index = 0;
    seq_kind = M55_SEQ_PATTERN;
}

static int settings_store(void)
{
    settings.magic = M55_SETTINGS_MAGIC;
    settings.flags |= M55_SETTINGS_FLAG_BANK_V3;
    settings.octave = octave_shift;
    settings.preset = preset_index;
    settings.seq_kind = seq_kind;
    settings.s960 = s960_config;
    return plat_store_save(OBJ_SETTINGS, &settings, sizeof settings);
}

static void settings_save(void)
{
    if (settings_store() == 0)
        text_copy(status_line, sizeof status_line, "SETTINGS SAVED");
    else
        text_copy(status_line, sizeof status_line, "SAVE FAILED");
    redraw = 1;
}

static void save_commit_target(void)
{
    m55_saved_patch_t saved;
    saved.dsp = ui_patch;
    saved.aux = ui_aux;
    text_copy(saved.dsp.name, sizeof saved.dsp.name, PRESET_NAMES[M55_USER_PRESET_FIRST + save_target_slot]);
    if (m55_user_patch_save(save_target_slot, &saved) == 0) {
        user_save_ok = 1u;
        preset_index = (uint8_t)(M55_USER_PRESET_FIRST + save_target_slot);
        ui_patch = saved.dsp;
        patch_modified = 0u;
        settings_save();
        text_copy(status_line, sizeof status_line, "USER PATCH SAVED");
    } else {
        user_save_ok = 0u;
        text_copy(status_line, sizeof status_line, "USER SAVE FAILED");
    }
    save_mode = 0u;
    save_mode_deadline_ms = 0u;
    redraw = 1u;
}

static void save_overwrite_prompt(uint8_t slot)
{
    text_copy(status_line, sizeof status_line, "OVERWRITE USER 1?");
    status_line[15] = (char)('1' + slot);
}

static void save_current(void)
{
    m55_user_slot_status_t status;
    uint8_t slot;
    if (save_mode == 0u) {
        if (preset_index >= M55_USER_PRESET_FIRST &&
            preset_index < M55_USER_PRESET_FIRST + M55_USER_PATCH_COUNT) {
            save_target_slot = (uint8_t)(preset_index - M55_USER_PRESET_FIRST);
        } else {
            for (slot = 0u; slot < M55_USER_PATCH_COUNT; ++slot)
                if (m55_user_patch_status(slot) == M55_USER_SLOT_EMPTY) break;
            if (slot >= M55_USER_PATCH_COUNT) {
                /* All user slots are occupied. Enter slot-selection mode at
                 * USER 1; the PRESET encoder can choose any slot to replace. */
                save_target_slot = 0u;
            } else {
                save_target_slot = slot;
            }
        }
        status = m55_user_patch_status(save_target_slot);
        save_mode = status == M55_USER_SLOT_VALID ? 2u : 1u;
        save_mode_deadline_ms = plat_ms() + M55_SAVE_MODE_TIMEOUT_MS;
        if (status == M55_USER_SLOT_CORRUPT) {
            save_mode = 0u;
            save_mode_deadline_ms = 0u;
            text_copy(status_line, sizeof status_line, "SLOT CORRUPT - REFUSED");
        } else if (status == M55_USER_SLOT_VALID) {
            /* The selected slot and its preset name are shown before the
             * second SAVE press confirms replacement. HOME cancels. */
            save_overwrite_prompt(save_target_slot);
        } else {
            text_copy(status_line, sizeof status_line, "SAVE TO USER SLOT?");
        }
        redraw = 1u;
        return;
    }
    status = m55_user_patch_status(save_target_slot);
    if (status == M55_USER_SLOT_CORRUPT) {
        save_mode = 0u;
        save_mode_deadline_ms = 0u;
        text_copy(status_line, sizeof status_line, "SLOT CORRUPT - REFUSED");
    } else {
        save_commit_target();
        return;
    }
    redraw = 1u;
}

static uint8_t midi_source_base(int port)
{
    if (port == PORT_USB) return 0u;
    if (port == PORT_BLE)
        return (plat_midi_in_from() & TO_BLE_DEV) ? 32u : 16u;
    if (port == PORT_TRS) return OWNER_TRS_BASE;
    return 0xFFu;
}

static void midi_release_source(uint8_t source)
{
    uint32_t note;
    for (note = 0; note < 128u; ++note) {
        if (arp_enabled) arp_midi_owner_set((uint8_t)note, source, 0);
        else (void)owner_change((uint8_t)note, source, 0, 0u);
    }
}

static void midi_release_source_range(uint8_t first_source, uint8_t count)
{
    uint8_t i;
    for (i = 0; i < count; ++i)
        midi_release_source((uint8_t)(first_source + i));
}

/* A new plat_midi_out_link generation marks a USB reconnect boundary.
 * It is deliberately not treated as an immediate physical-detach signal. */
static void midi_monitor_usb_epoch(uint32_t usb_link)
{
    if (usb_link != midi_usb_link_seen) {
        midi_release_source_range(0u, 16u);
        midi_usb_link_seen = usb_link;
    }
}

/* Called from the main loop, never from an ISR. USB's generation counter
 * identifies a new connection (not the instant of physical detach), so stale
 * USB ownership is cleared no later than reconnect. BLE has explicit link
 * state and is released on the observed falling edge. */
static void midi_monitor_links(void)
{
    const uint32_t now = plat_ms();
    const uint32_t usb_link = plat_midi_out_link();
    const uint8_t ble_host = (uint8_t)(plat_ble_linked() != 0);
    const uint8_t ble_device = (uint8_t)(plat_ble_device() == BLE_DEV_READY);

    midi_monitor_usb_epoch(usb_link);

    /* A brief BLE supervision/link-state flap must not terminate held notes.
     * Release only after the disconnect remains observable for the debounce
     * interval; a reconnect cancels the pending release. */
    if (ble_host) {
        midi_ble_host_linked = 1u;
        midi_ble_host_drop_pending = 0u;
    } else if (midi_ble_host_linked) {
        if (!midi_ble_host_drop_pending) {
            midi_ble_host_drop_pending = 1u;
            midi_ble_host_drop_ms = now;
        } else if ((uint32_t)(now - midi_ble_host_drop_ms) >= MIDI_BLE_RELEASE_DEBOUNCE_MS) {
            midi_release_source_range(16u, 16u);
            midi_ble_host_linked = 0u;
            midi_ble_host_drop_pending = 0u;
        }
    }

    if (ble_device) {
        midi_ble_device_ready = 1u;
        midi_ble_device_drop_pending = 0u;
    } else if (midi_ble_device_ready) {
        if (!midi_ble_device_drop_pending) {
            midi_ble_device_drop_pending = 1u;
            midi_ble_device_drop_ms = now;
        } else if ((uint32_t)(now - midi_ble_device_drop_ms) >= MIDI_BLE_RELEASE_DEBOUNCE_MS) {
            midi_release_source_range(32u, 16u);
            midi_ble_device_ready = 0u;
            midi_ble_device_drop_pending = 0u;
        }
    }
}

/* Absolute M55 parameter map on MIDI channel 16 (status nibble 0xF).
 * Values are normalized 0..127. All writes stay in the main loop and are
 * coalesced through the existing bounded SPSC patch queue before audio render. */
static void midi_apply_control_cc(uint8_t cc, uint8_t value)
{
    const float n = (float)value / 127.0f;
    const float n2 = n * n;
    int changed = 0;
    /* Mutate the main-loop edit mirror directly: avoid a second full patch
     * copy on the small target stack. The bounded patch queue takes the
     * single snapshot later in flush_patch_update(). */
    switch (cc) {
    case 40u: { const float v = 20.0f + 17980.0f * n2; if (ui_patch.vcf_cutoff_hz != v) { ui_patch.vcf_cutoff_hz = v; changed = 1; } break; }
    case 41u: { const float v = 0.96f * n; if (ui_patch.vcf_resonance != v) { ui_patch.vcf_resonance = v; changed = 1; } break; }
    case 42u: { const float v = 2.0f * n; if (ui_patch.vca_base_gain != v) { ui_patch.vca_base_gain = v; changed = 1; } break; }
    case 43u: { const float v = 0.01f + 29.99f * n2; if (ui_patch.lfo_rate_hz != v) { ui_patch.lfo_rate_hz = v; changed = 1; } break; }
    case 44u: { const float v = 20.0f + 1980.0f * n2; if (ui_patch.vco_base_hz[0] != v) { ui_patch.vco_base_hz[0] = v; changed = 1; } break; }
    case 45u: { const float v = 20.0f + 1980.0f * n2; if (ui_patch.vco_base_hz[1] != v) { ui_patch.vco_base_hz[1] = v; changed = 1; } break; }
    case 46u: { const float v = 20.0f + 1980.0f * n2; if (ui_patch.vco_base_hz[2] != v) { ui_patch.vco_base_hz[2] = v; changed = 1; } break; }
    case 47u: { const float v = 1.5f * n; if (ui_patch.master_gain != v) { ui_patch.master_gain = v; changed = 1; } break; }
    case 48u: { const float v = 0.05f + 0.90f * n; if (ui_patch.vco_pw[0] != v) { ui_patch.vco_pw[0] = v; changed = 1; } break; }
    case 49u: { const float v = 0.05f + 0.90f * n; if (ui_patch.vco_pw[1] != v) { ui_patch.vco_pw[1] = v; changed = 1; } break; }
    case 50u: { const float v = 0.05f + 0.90f * n; if (ui_patch.vco_pw[2] != v) { ui_patch.vco_pw[2] = v; changed = 1; } break; }
    case 51u: { const float v = 2.0f * n; if (ui_patch.noise_mix != v) { ui_patch.noise_mix = v; changed = 1; } break; }
    case 52u: { const float v = 2.0f * n; if (ui_patch.mix[0] != v) { ui_patch.mix[0] = v; changed = 1; } break; }
    case 53u: { const float v = 2.0f * n; if (ui_patch.mix[1] != v) { ui_patch.mix[1] = v; changed = 1; } break; }
    case 54u: { const float v = 2.0f * n; if (ui_patch.mix[2] != v) { ui_patch.mix[2] = v; changed = 1; } break; }
    default: return; /* Unknown or unsupported CCs are intentionally ignored. */
    }
    if (!changed) return;
    patch_modified = 1u;
    if (preset_index == M55_INIT_PATCH_INDEX) base_patch = ui_patch;
    patch_pending = 1u; /* one bounded patch snapshot per input frame */
    redraw = 1u;
}

static void midi_input(void)
{
    uint32_t packet;
    int port;
    while (plat_midi_in(&packet, &port)) {
        const uint8_t status = (uint8_t)((packet >> 8) & 0xFFu);
        const uint8_t data1 = (uint8_t)((packet >> 16) & 0x7Fu);
        const uint8_t data2 = (uint8_t)((packet >> 24) & 0x7Fu);
        const uint8_t command = status & 0xF0u;
        const uint8_t channel = status & 0x0Fu;
        const uint8_t base = midi_source_base(port);
        if (base == 0xFFu) continue;
        {
            const uint8_t source = (uint8_t)(base + channel);
            /* Channel 15 is reserved for our outgoing panel map. Channel 16
             * is the dedicated inbound M55 parameter-control channel. This
             * channel separation plus the absence of MIDI-thru prevents our
             * own panel/key output from being interpreted as a fresh input. */
            if (channel == 14u) continue;
            if (command == 0xB0u) {
                if (data1 == 123u) {
                    /* CC123 is source+channel scoped: do not release a pitch
                     * still owned by another USB/BLE/TRS input. */
                    midi_release_source(source);
                } else if (channel == 15u) {
                    midi_apply_control_cc(data1, data2);
                }
                continue;
            }
            if (channel == 15u) continue; /* control channel is CC-only */
            if (command == 0x90u && data2 > 0u) {
                if (arp_enabled) arp_midi_owner_set(data1, source, 1);
                else {
                    seq_record_note(data1, data2);
                    owner_change(data1, source, 1, data2);
                }
            } else if (command == 0x80u || (command == 0x90u && data2 == 0u)) {
                if (arp_enabled) arp_midi_owner_set(data1, source, 0);
                else owner_change(data1, source, 0, 0u);
            }
        }
    }
}

static void int_text(int32_t value, char *out);

static void change_octave(int delta)
{
    int next = (int)octave_shift + delta;
    uint32_t k;
    if (next < -2) next = -2;
    if (next > 2) next = 2;
    if (next == octave_shift) return;
    /* Move currently held physical keys to the new octave without leaving old notes gated. */
    for (k = 0; k < NKEYS; ++k) {
        if (keys_prev & (1u << k)) {
            const uint8_t old_note = key_note[k];
            const uint8_t new_note = (uint8_t)(53 + k + 12 * next);
            key_note[k] = new_note;
            if (arp_enabled) {
                /* Move only this physical key's ownership. An external MIDI
                 * source may still hold old_note and must remain in the arp. */
                arp_remove_held(old_note);
                arp_add_held(new_note);
            } else {
                owner_change(old_note, (uint8_t)(OWNER_LOCAL_BASE + k), 0, 0u);
                send_owned_key_midi(old_note, (uint8_t)(OWNER_LOCAL_BASE + k), 0u, 0);
                owner_change(new_note, (uint8_t)(OWNER_LOCAL_BASE + k), 1, key_velocity[k]);
                send_owned_key_midi(new_note, (uint8_t)(OWNER_LOCAL_BASE + k), key_velocity[k], 1);
            }
        }
    }
    octave_shift = (int8_t)next;
    {
        char octave_value[8];
        text_copy(status_line, sizeof status_line, "OCTAVE ");
        int_text((int32_t)octave_shift, octave_value);
        text_copy(status_line + 7u, (uint32_t)sizeof status_line - 7u, octave_value);
    }
    redraw = 1;
}

void app_init(void)
{
    memset(note_owners, 0, sizeof note_owners);
    m55_952_ctrl_init(&m55_952_ctrl);
    m55_952_runtime_active = 0u;
    m55_952_config_pending = 0u;
    m55_952_config_drain_pending = 0u;
    m55_952_config_drain_complete = 0u;
    m55_952_runtime_gate = 0u;
    m55_952_runtime_note = 0u;
    memset(arp_midi_owners, 0, sizeof arp_midi_owners);
    memset(arp_note_refcount, 0, sizeof arp_note_refcount);
    memset(key_note, 0, sizeof key_note);
    m55_engine_init(&engine, 44100.0f);
    base_patch = engine.current_patch;
    ui_patch = engine.current_patch;
    (void)m55_factory_aux_get(M55_INIT_PATCH_INDEX, &base_aux);
    ui_aux = base_aux;
    s960_config = base_aux.s960;
    settings_load();
    midi_usb_link_seen = plat_midi_out_link();
    midi_ble_host_linked = (uint8_t)(plat_ble_linked() != 0);
    midi_ble_device_ready = (uint8_t)(plat_ble_device() == BLE_DEV_READY);
    select_preset(preset_index, 1);
    /* Agreed design: the instrument starts on the HOME patch view. */
    home_view = 1u;
    home_selected_module = edit_page;
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    const float gain = usb_host_audio_active ? 0.0f : ((float)master_q12 / 4096.0f) * 8300000.0f;
    uint32_t offset = 0;
    if (take_audio_panic()) {
        const uint32_t irq = plat_lock();
        panic_audio_thread();
        panic_audio_pending = 0u;
        plat_unlock(irq);
    }

    /* The platform currently renders 256-frame blocks. Chunk defensively so a
     * future platform block-size change cannot overrun the fixed scratch buffer. */
    while (offset < n) {
        const uint32_t count = (n - offset > APP_BLOCK) ? APP_BLOCK : (n - offset);
        uint32_t i;
        m55_engine_render_stereo_f32(&engine, render_left_buffer, render_right_buffer, count);
        for (i = 0; i < count; ++i) {
            float scaled_left = render_left_buffer[i] * gain;
            float scaled_right = render_right_buffer[i] * gain;
            int32_t sample_left, sample_right;
            /* Clamp to the platform's signed 24-bit audio range before conversion. */
            if (!(scaled_left == scaled_left)) scaled_left = 0.0f;
            if (!(scaled_right == scaled_right)) scaled_right = 0.0f;
            if (scaled_left > 8388607.0f) sample_left = 8388607;
            else if (scaled_left < -8388608.0f) sample_left = -8388608;
            else sample_left = (int32_t)scaled_left;
            if (scaled_right > 8388607.0f) sample_right = 8388607;
            else if (scaled_right < -8388608.0f) sample_right = -8388608;
            else sample_right = (int32_t)scaled_right;
            lr[2u * (offset + i)] = sample_left;
            lr[2u * (offset + i) + 1u] = sample_right;
        }
        offset += count;
    }
    if (n != 0u && m55_952_config_drain_pending)
        m55_952_config_drain_complete = 1u;
}

void app_panic(void)
{
    seq_stop();
    if (arp_enabled) arp_stop();
    request_audio_panic();
}

void app_say(const char *a, const char *b)
{
    text_copy(status_line, sizeof status_line, a);
    if (b && b[0]) {
        uint32_t n = 0;
        while (status_line[n] && n + 2u < sizeof status_line) ++n;
        if (n + 1u < sizeof status_line) status_line[n++] = ' ';
        status_line[n] = 0;
        text_copy(status_line + n, (uint32_t)sizeof status_line - n, b);
    }
    redraw = 1;
}

void app_ui_init(void)
{
    touch_on(1);
    lcd_fill(0, 0, 240, 240, C_BLACK);
    redraw = 1;
}

static void home_short_action(void)
{
    if (save_mode) {
        save_mode = 0u;
        save_mode_deadline_ms = 0u;
        text_copy(status_line, sizeof status_line, "SAVE CANCELLED");
    } else {
        /* HOME always shows the modules; EDIT is the only way into details. */
        seq_ui_mode = 0u;
        seq_bpm_focus = 0u;
        seq_recording = 0u;
        home_view = 1u;
        home_cursor_from_page(edit_page);
        text_copy(status_line, sizeof status_line, "PATCH OVERVIEW");
    }
    ble_pairing_screen = 0u;
    redraw = 1u;
}

/* Called once per input frame. The long action is one-shot; release after it
 * cannot also trigger HOME's short action. Unsigned subtraction is wrap-safe. */
static void home_button_update(uint32_t buttons, uint32_t previous, uint32_t now_ms)
{
    const uint32_t bit = 1u << B_HOME;
    if ((buttons & bit) && !(previous & bit)) {
        home_press_active = 1u;
        home_long_fired = 0u;
        home_press_ms = now_ms;
    }
    if ((buttons & bit) && home_press_active && !home_long_fired &&
        (uint32_t)(now_ms - home_press_ms) >= HOME_LONG_PRESS_MS) {
        home_long_fired = 1u;
        ble_pairing_screen = 1u;
        plat_ble_enable(1);
        text_copy(status_line, sizeof status_line, "BT CONNECTION MODE");
        redraw = 1u;
    }
    if (!(buttons & bit) && (previous & bit)) {
        if (home_press_active && !home_long_fired)
            home_short_action();
        home_press_active = 0u;
        home_long_fired = 0u;
    }
}

void app_input_only(void)
{
    uint32_t keys, buttons, k;
    int32_t turns;

    touch_poll();
    reset_note_ownership_after_panic();
    apply_deferred_952_config_after_audio();
    midi_monitor_links();
    update_usb_host_audio_mode();
    midi_input();
    keys = touch_keys();
    buttons = plat_buttons();
    update_panel_buttons(buttons, buttons_prev);
    update_panel_master();
    home_button_update(buttons, buttons_prev, plat_ms());

    for (k = 0; k < NKEYS; ++k) {
        const uint32_t bit = 1u << k;
        if ((keys & bit) && !(keys_prev & bit)) {
            const uint8_t note = (uint8_t)(53u + k + 12 * octave_shift);
            const uint8_t velocity = (uint8_t)clamp((int32_t)touch_vel(k), 1, 127);
            key_note[k] = note;
            key_velocity[k] = velocity;
            if (arp_enabled) {
                arp_add_held(note);
            } else if (seq_ui_mode && seq_recording && seq_kind == M55_SEQ_PATTERN) {
                seq_record_note(note, velocity);
            }
            if (!arp_enabled) {
                owner_change(note, (uint8_t)(OWNER_LOCAL_BASE + k), 1, velocity);
                send_owned_key_midi(note, (uint8_t)(OWNER_LOCAL_BASE + k), velocity, 1);
            }
            last_note = note;
            last_velocity = velocity;
        } else if (!(keys & bit) && (keys_prev & bit)) {
            const uint8_t note = key_note[k];
            if (arp_enabled) arp_remove_held(note);
            else {
                owner_change(note, (uint8_t)(OWNER_LOCAL_BASE + k), 0, 0u);
                send_owned_key_midi(note, (uint8_t)(OWNER_LOCAL_BASE + k), 0u, 0);
            }
            if (last_note == note && !owner_any(note)) last_note = -1;
        }
    }
    keys_prev = keys;

    turns = read_panel_encoder(EN_PRESET);
    if (turns && save_mode) {
        int32_t next = ((int32_t)save_target_slot + turns) % (int32_t)M55_USER_PATCH_COUNT;
        if (next < 0) next += M55_USER_PATCH_COUNT;
        save_target_slot = (uint8_t)next;
        {
            const m55_user_slot_status_t selected_status =
                m55_user_patch_status(save_target_slot);
            save_mode = selected_status == M55_USER_SLOT_VALID ? 2u : 1u;
            save_mode_deadline_ms = plat_ms() + M55_SAVE_MODE_TIMEOUT_MS;
            if (selected_status == M55_USER_SLOT_CORRUPT)
                text_copy(status_line, sizeof status_line, "SLOT CORRUPT - REFUSED");
            else if (selected_status == M55_USER_SLOT_VALID)
                save_overwrite_prompt(save_target_slot);
            else
                text_copy(status_line, sizeof status_line, "SAVE TO USER SLOT?");
        }
        redraw = 1u;
    } else if (turns) select_preset((int)preset_index + turns, 0);

    if ((buttons & (1u << B_SEQ)) && !(buttons_prev & (1u << B_SEQ))) {
        if (!seq_ui_mode && arp_enabled) arp_stop();
        seq_ui_mode = (uint8_t)!seq_ui_mode;
        ++seq_toggle_count;
        if (seq_ui_mode) { seq_cursor = 0u; seq_settings_page = 2u; seq_bpm_focus = 0u; text_copy(status_line, sizeof status_line, "SELECT SEQUENCER"); }
        else seq_bpm_focus = 0u;
        redraw = 1u;
    }
    if ((buttons & (1u << B_ARP)) && !(buttons_prev & (1u << B_ARP))) {
        if (seq_ui_mode) {
            text_copy(status_line, sizeof status_line, "EXIT SEQ FIRST");
            redraw = 1u;
        } else {
            if (arp_enabled) arp_stop(); else arp_start();
            /* Keep HOME as the overview while ARP runs. */
            if (preset_index == M55_INIT_PATCH_INDEX) base_aux = ui_aux;
        }
    }
    if (seq_ui_mode && (buttons & (1u << B_SEL)) && !(buttons_prev & (1u << B_SEL))) {
        if (seq_bpm_focus) seq_bpm_focus = 0u;
        else seq_settings_page = seq_settings_page == 2u ? 0u : (uint8_t)!seq_settings_page;
        redraw = 1u;
    } else if (arp_enabled && edit_page != PAGE_CABLES && (buttons & (1u << B_SEL)) && !(buttons_prev & (1u << B_SEL))) {
        /* ARP retains its SEL settings-page action even while HOME is visible. */
        home_view = 0u;
        arp_settings_page = (uint8_t)!arp_settings_page;
        redraw = 1u;
    } else if (!seq_ui_mode && !arp_enabled && (buttons & (1u << B_SEL)) && !(buttons_prev & (1u << B_SEL))) {
        if (home_view) {
            if (set_home_module_enabled(home_cursor_module, home_module_is_off(home_cursor_module))) {
                text_copy(status_line, sizeof status_line,
                          home_module_is_off(home_cursor_module) ? "MODULE OFF" : "MODULE ON");
            } else {
                text_copy(status_line, sizeof status_line, "ALWAYS ON");
            }
            redraw = 1u;
        } else if (edit_page != PAGE_CABLES) {
            const uint8_t module = page_home_module(edit_page);
            if (set_home_module_enabled(module, home_module_is_off(module))) {
                text_copy(status_line, sizeof status_line,
                          home_module_is_off(module) ? "MODULE OFF" : "MODULE ON");
            } else {
                text_copy(status_line, sizeof status_line, "ALWAYS ON");
            }
            redraw = 1u;
        }
    }
    if (arp_enabled && !seq_ui_mode && (buttons & (1u << B_REC)) && !(buttons_prev & (1u << B_REC))) {
        arp_set_latch((uint8_t)!ui_aux.arp.latch);
        text_copy(status_line, sizeof status_line, ui_aux.arp.latch ? "ARP LATCH ON" : "ARP LATCH OFF");
        if (preset_index == M55_INIT_PATCH_INDEX) base_aux = ui_aux;
        redraw = 1u;
    }
    if (seq_ui_mode && seq_settings_page != 2u && (buttons & (1u << B_REC)) && !(buttons_prev & (1u << B_REC))) {
        seq_recording = (uint8_t)!seq_recording;
        text_copy(status_line, sizeof status_line, seq_recording ? "STEP REC ON" : "STEP REC OFF");
        redraw = 1u;
    }

    if ((buttons & (1u << B_EDIT)) && !(buttons_prev & (1u << B_EDIT))) {
        if (home_view) {
            /* EDIT from HOME always enters Matrix, even when a sequencer editor is open. */
            seq_ui_mode = 0u;
            seq_recording = 0u;
            matrix_return_page = (home_cursor_module == HOME_MOD_FX && home_cursor_stop == 1u)
                ? PAGE_REVERB : HOME_MODULE_PAGE[home_cursor_module];
            home_selected_module = matrix_return_page;
            home_view = 0u;
            edit_page = PAGE_CABLES;
            cable_cursor = 0u;
            matrix_operation = 0u;
            edit_mode = 1u;
            text_copy(status_line, sizeof status_line, "PATCH MATRIX");
        } else if (edit_page == PAGE_CABLES) {
            edit_page = matrix_return_page;
            home_cursor_from_page(edit_page);
            edit_mode = 1u;
            text_copy(status_line, sizeof status_line, "MODULE EDIT");
        } else {
            matrix_return_page = edit_page;
            edit_page = PAGE_CABLES;
            cable_cursor = 0u;
            matrix_operation = 0u;
            edit_mode = 1u;
            text_copy(status_line, sizeof status_line, "PATCH MATRIX");
        }
        redraw = 1u;
    }
    if (seq_ui_mode && seq_settings_page == 0u && seq_kind == M55_SEQ_PATTERN &&
        (buttons & (1u << B_ENV)) && !(buttons_prev & (1u << B_ENV))) {
        seq_bpm_focus = (uint8_t)!seq_bpm_focus;
        text_copy(status_line, sizeof status_line, seq_bpm_focus ? "BPM ADJUST - K1 TEMPO" : "STEP EDIT - K1 NOTE");
        redraw = 1u;
    } else if (!seq_ui_mode && (buttons & (1u << B_ENV)) && !(buttons_prev & (1u << B_ENV))) {
        const uint8_t target = (edit_page == PAGE_EG_A) ? PAGE_EG_B : PAGE_EG_A;
        if (home_view) home_cursor_from_page(target); else select_edit_page(target);
    }
    if (!seq_ui_mode && (buttons & (1u << B_LFO)) && !(buttons_prev & (1u << B_LFO))) {
        if (home_view) home_cursor_from_page(PAGE_LFO); else select_edit_page(PAGE_LFO);
    }
    if (!seq_ui_mode && (buttons & (1u << B_GLO)) && !(buttons_prev & (1u << B_GLO))) {
        if (home_view) home_cursor_from_page(PAGE_VCA); else select_edit_page(PAGE_VCA);
    }
    if (!seq_ui_mode && (buttons & (1u << B_FX)) && !(buttons_prev & (1u << B_FX))) {
        const uint8_t target = edit_page == PAGE_FX ? PAGE_REVERB : PAGE_FX;
        if (home_view) home_cursor_from_page(target); else select_edit_page(target);
    }

    if (seq_ui_mode && seq_settings_page == 2u) {
        int32_t mode_turns = read_panel_encoder(EN_ALGO);
        if (mode_turns) {
            seq_kind = (uint8_t)(seq_kind == M55_SEQ_PATTERN ? M55_SEQ_960 : M55_SEQ_PATTERN);
            seq_bpm_focus = 0u;
            if (seq_kind == M55_SEQ_960)
                s960_config = ui_aux.s960;
            (void)settings_store();
            text_copy(status_line, sizeof status_line, seq_kind == M55_SEQ_960 ? "MOOG 960 SELECTED" : "PATTERN SELECTED");
            redraw = 1u;
        }
    } else if (seq_ui_mode) {
        seq_input();
    } else if (arp_enabled && !home_view && edit_page != PAGE_CABLES) {
        arp_input();
    } else {
        /* ALGORITHM selects the module family; SELECT chooses an instance
         * inside that family. Module-page parameter editing remains enabled. */
        turns = read_panel_encoder(EN_ALGO);
        if (turns) navigate_algorithm(turns);
        turns = read_panel_encoder(EN_SELECT);
        if (turns) navigate_select(turns);

        if (home_view) {
            static const int home_roles[4] = { EN_K1, EN_K2, EN_K3, EN_K4 };
            uint8_t i;
            /* HOME always edits the four values that are currently displayed. */
            for (i = 0u; i < 4u; ++i) {
                turns = read_panel_encoder(home_roles[i]);
                if (turns) edit_parameter(i, turns);
            }
        } else if (edit_page == PAGE_CABLES) {
            /* Cable View is deliberately read-only in this first UI slice. */
            (void)read_panel_encoder(EN_K1); (void)read_panel_encoder(EN_K2);
            (void)read_panel_encoder(EN_K3); (void)read_panel_encoder(EN_K4);
        } else {
            /* Module pages are always live-editable; unused knobs are no-ops in edit_parameter. */
            static const int roles[4] = { EN_K1, EN_K2, EN_K3, EN_K4 };
            uint8_t i;
            for (i = 0; i < 4u; ++i) {
                turns = read_panel_encoder(roles[i]);
                if (turns) edit_parameter(i, turns);
            }
        }
    }
    flush_patch_update();
    flush_fx_update();
    seq_tick();
    arp_tick();

    if ((buttons & (1u << B_OCTDN)) && !(buttons_prev & (1u << B_OCTDN)))
        change_octave(-1);
    if ((buttons & (1u << B_OCTUP)) && !(buttons_prev & (1u << B_OCTUP)))
        change_octave(1);
    /* HOME is handled by the timed gesture state machine above. */
    if ((buttons & (1u << B_SAVE)) && !(buttons_prev & (1u << B_SAVE)))
        save_current();
    if (save_mode && (int32_t)(plat_ms() - save_mode_deadline_ms) >= 0) {
        save_mode = 0u;
        save_mode_deadline_ms = 0u;
        text_copy(status_line, sizeof status_line, "SAVE TIMEOUT");
        redraw = 1u;
    }
    if ((buttons & (1u << B_PLAY)) && !(buttons_prev & (1u << B_PLAY))) {
        if (seq_playing || arp_enabled) {
            seq_stop();
            if (arp_enabled) arp_stop();
            text_copy(status_line, sizeof status_line, "PLAYBACK STOP");
        } else if (seq_ui_mode) {
            seq_start();
        } else {
            seq_stop();
            if (arp_enabled) arp_stop();
            request_audio_panic();
            text_copy(status_line, sizeof status_line, "PANIC / RELEASE");
        }
        redraw = 1;
    }
    reset_note_ownership_after_panic();
    buttons_prev = buttons;
    plat_leds(buttons, keys);
}

static void int_text(int32_t value, char *out)
{
    char tmp[12];
    uint32_t n = 0;
    uint32_t v = (uint32_t)(value < 0 ? -value : value);
    if (value < 0) *out++ = '-';
    do {
        tmp[n++] = (char)('0' + v % 10u);
        v /= 10u;
    } while (v && n < sizeof tmp);
    while (n) *out++ = tmp[--n];
    *out = 0;
}

static void value_text(float value, uint32_t decimals, char *out)
{
    int32_t scaled = (int32_t)(value * (decimals == 0u ? 1.0f : decimals == 1u ? 10.0f : 100.0f));
    int32_t whole = scaled / (int32_t)(decimals == 0u ? 1u : decimals == 1u ? 10u : 100u);
    int32_t frac = scaled % (int32_t)(decimals == 0u ? 1u : decimals == 1u ? 10u : 100u);
    char a[16], b[8];
    uint32_t n = 0;
    int_text(whole, a);
    while (a[n]) { out[n] = a[n]; ++n; }
    if (decimals) {
        if (frac < 0) frac = -frac;
        out[n++] = '.';
        if (decimals == 2u && frac < 10) out[n++] = '0';
        int_text(frac, b);
        {
            uint32_t j = 0;
            while (b[j]) out[n++] = b[j++];
        }
    }
    out[n] = 0;
}

static void parameter_label_value(uint8_t page, uint8_t knob, char label[12], char *value)
{
    const m55_patch_t *p = &ui_patch;
    const uint8_t vco = page <= PAGE_VCO3 ? page : 0u;
    static const char *const wave_names[4] = { "SINE", "TRI", "SAW", "SQUARE" };
    switch (page) {
    case PAGE_VCO1: case PAGE_VCO2: case PAGE_VCO3:
        if (knob == 0u) { text_copy(label, 12, "WAVE"); text_copy(value, 16, wave_names[(unsigned)p->vco_wave[vco] < 4u ? p->vco_wave[vco] : 0u]); }
        else if (knob == 1u) { text_copy(label, 12, "FREQ"); value_text(p->vco_base_hz[vco], 0, value); }
        else if (knob == 2u) { text_copy(label, 12, "P WIDTH"); value_text(p->vco_pw[vco], 2, value); }
        else { text_copy(label, 12, "FM INDEX"); value_text(p->vco_fm_index[vco], 2, value); }
        break;
    case PAGE_NOISE:
        if (knob == 0u) { text_copy(label, 12, "LEVEL"); value_text(p->noise_mix, 2, value); }
        else if (knob == 1u) { text_copy(label, 12, "MODE"); text_copy(value, 16, p->noise_mode == M55_NOISE_PINK ? "PINK" : "WHITE"); }
        else { /* K3/K4 are unused on the noise page. */ }
        break;
    case PAGE_MIX:
        text_copy(label, 12, knob == 3u ? "NOISE" : knob == 0u ? "VCO 1" : knob == 1u ? "VCO 2" : "VCO 3");
        value_text(knob == 3u ? p->noise_mix : p->mix[knob], 2, value);
        break;
    case PAGE_VCF:
        if (knob == 0u) { text_copy(label, 12, "CUTOFF"); value_text(p->vcf_cutoff_hz, 0, value); }
        else if (knob == 1u) { text_copy(label, 12, "RESON"); value_text(p->vcf_resonance, 2, value); }
        else { /* K3/K4 are unused on the VCF page. */ }
        break;
    case PAGE_EG:
        if (knob == 0u) { text_copy(label, 12, "ATTACK"); value_text(p->env_attack_s * 1000.0f, 0, value); }
        else if (knob == 1u) { text_copy(label, 12, "DECAY"); value_text(p->env_decay_s * 1000.0f, 0, value); }
        else if (knob == 2u) { text_copy(label, 12, "SUSTAIN"); value_text(p->env_sustain, 2, value); }
        else { text_copy(label, 12, "RELEASE"); value_text(p->env_release_s * 1000.0f, 0, value); }
        break;
    case PAGE_EG_A:
    case PAGE_EG_B: {
        const m55_911_params_t *eg = page == PAGE_EG_A ? &p->eg_a_params : &p->eg_b_params;
        if (knob == 0u) { text_copy(label, 12, "ATTACK"); value_text(eg->attack_s * 1000.0f, 0, value); }
        else if (knob == 1u) { text_copy(label, 12, "DECAY"); value_text(eg->decay_s * 1000.0f, 0, value); }
        else if (knob == 2u) { text_copy(label, 12, "SUSTAIN"); value_text(eg->sustain, 2, value); }
        else { text_copy(label, 12, "RELEASE"); value_text(eg->release_s * 1000.0f, 0, value); }
        break;
    }
    case PAGE_FX:
        if (knob == 0u) { text_copy(label, 12, "DRIVE"); value_text(ui_aux.fx.drive, 2, value); }
        else if (knob == 1u) { text_copy(label, 12, "DLY MIX"); value_text(ui_aux.fx.delay_mix, 2, value); }
        else if (knob == 2u) { text_copy(label, 12, "DLY MS"); value_text(ui_aux.fx.delay_time * 1000.0f, 0, value); }
        else { text_copy(label, 12, "FEEDBACK"); value_text(ui_aux.fx.delay_feedback, 2, value); }
        break;
        case PAGE_REVERB:
        if (knob == 0u) { text_copy(label, 12, "REV MIX"); value_text(ui_aux.fx.reverb_mix, 2, value); }
        else if (knob == 1u) { text_copy(label, 12, "DECAY S"); value_text(ui_aux.fx.reverb_decay, 2, value); }
        else { /* K3/K4 are unused on the reverb page. */ }
        break;
case PAGE_LFO:
        if (knob == 0u) { text_copy(label, 12, "WAVE"); text_copy(value, 16, wave_names[p->lfo_wave & 3u]); }
        else if (knob == 1u) { text_copy(label, 12, "RATE"); value_text(p->lfo_rate_hz, 2, value); }
        else if (knob == 2u) { text_copy(label, 12, "PMD"); value_text(p->lfo_pitch, 2, value); }
        else { text_copy(label, 12, "AMD"); value_text(p->lfo_amp, 2, value); }
        break;
    case PAGE_952: {
        static const char *const modes[3] = { "OFF", "MONO", "DUO" };
        static const char *const prios[3] = { "LOW", "HIGH", "LAST" };
        static const char *const rules[3] = { "NONE", "ANY NEW", "EXTREME" };
        if (knob == 0u) { text_copy(label, 12, "MODE"); text_copy(value, 16, modes[(unsigned)p->m55_952_mode % 3u]); }
        else if (knob == 1u) { text_copy(label, 12, "PRIO"); text_copy(value, 16, prios[(unsigned)p->m55_952_priority % 3u]); }
        else if (knob == 2u) { text_copy(label, 12, "RETRIG"); text_copy(value, 16, rules[(unsigned)p->m55_952_retrig_rule % 3u]); }
        else { /* K4 is unused on the 952 page. */ }
        break;
    }
    default:
        if (knob == 0u) { text_copy(label, 12, "CURVE"); text_copy(value, 16, p->vca_exponential ? "EXP" : "LINEAR"); }
        else if (knob == 1u) { text_copy(label, 12, "VCA"); value_text(p->vca_base_gain, 2, value); }
        else if (knob == 2u) { text_copy(label, 12, "GLIDE MS"); value_text(p->glide_s * 1000.0f, 0, value); }
        else { text_copy(label, 12, "MASTER"); value_text(p->master_gain, 2, value); }
        break;
    }
}

/* One of the four knob boxes, laid out like the strip in web/lcd.js. */
static uint8_t page_home_module(uint8_t page)
{
    uint8_t module;
    if (page == PAGE_REVERB) return HOME_MOD_FX;
    if (page == PAGE_EG) return HOME_MOD_EG_A;
    for (module = 0u; module < HOME_MOD_COUNT; ++module)
        if (HOME_MODULE_PAGE[module] == page) return module;
    return HOME_MOD_COUNT;
}

static void draw_parameter(uint8_t knob)
{
    char label[12] = "", value[16] = "";
    const int32_t x = (int32_t)knob * 60 + 1;
    const uint16_t edge = edit_mode ? C_HI : C_DIM;
    parameter_label_value(edit_page, knob, label, value);
    cv_rect(x, 166, 58, 56, edge);
    cv_rect(x + 1, 167, 56, 54, C_BLACK);
    if (label[0]) cv_text(x + 4, 170, &FONT_XS, label, C_GRAY);
    if (value[0]) cv_text(x + 4, 194, value[5] ? &FONT_XS : &FONT_B, value, C_WHITE);
}

static void draw_seq(void)
{
    char line[24];
    const m55_seq_config_t *seq = &ui_aux.seq;
    const m55_seq_pattern_t *pat = &seq->patterns[seq->pattern];
    if (seq_settings_page == 2u) {
        cv_begin(240, 240, C_BLACK);
        cv_text(8, 8, &FONT_B, "SEQUENCER SELECT", C_WHITE);
        cv_text(8, 62, &FONT_B, seq_kind == M55_SEQ_960 ? "MOOG 960" : "PATTERN", C_HI);
        cv_text(8, 104, &FONT_XS, "ALGO: CHANGE TYPE", C_GRAY);
        cv_text(8, 130, &FONT_XS, "SEL: OPEN EDITOR", C_GRAY);
        cv_text(8, 218, &FONT_XS, "PLAY: START / STOP", C_GRAY);
        return;
    }
    if (seq_kind == M55_SEQ_960) {
        const m55_s960_config_t *s = &s960_config;
        static const char *const stage_names[4] = { "N", "S", "T", "R" };
        cv_begin(240, 240, C_BLACK);
        cv_text(8, 8, &FONT_B, "MOOG 960 / 962", C_WHITE);
        cv_text(8, 30, &FONT_XS, seq_playing ? "RUNNING" : "STOPPED", seq_playing ? C_HI : C_GRAY);
        cv_text(104, 30, &FONT_XS, "CHAIN", C_GRAY);
        int_text((int32_t)s->chain * 8, line);
        cv_text(152, 30, &FONT_B, line, C_WHITE);
        if (seq_settings_page) {
            cv_text(8, 66, &FONT_B, "960 CLOCK / GLOBAL", C_HI);
            cv_text(8, 94, &FONT_XS, "CLOCK HZ", C_GRAY);
            value_text(s->clock, 2, line); cv_text(104, 94, &FONT_B, line, C_WHITE);
            cv_text(8, 122, &FONT_XS, "GATE %", C_GRAY);
            value_text(s->gate * 100.0f, 0, line); cv_text(104, 122, &FONT_B, line, C_WHITE);
            cv_text(8, 150, &FONT_XS, "0V NOTE", C_GRAY);
            int_text(s->root, line); cv_text(104, 150, &FONT_B, line, C_WHITE);
            cv_text(8, 178, &FONT_XS, "ROW 3 TIME", C_GRAY);
            cv_text(104, 178, &FONT_B, s->row3_time ? "ON" : "OFF", C_WHITE);
            cv_text(8, 220, &FONT_XS, "K1 CLOCK K2 GATE K3 ROOT K4 R3 TIME", C_GRAY);
        } else {
            uint8_t r, i;
            if (seq_playing) {
                cv_text(8, 48, &FONT_XS, "PLAY STAGE", C_GRAY);
                int_text((int32_t)seq_play_step + 1, line);
                cv_text(104, 48, &FONT_B, line, C_HI);
            }
            for (r = 0; r < 3u; ++r) {
                const uint32_t y = 62u + (uint32_t)r * 48u;
                cv_text(8, y, &FONT_XS, r == 0u ? "ROW 1" : r == 1u ? "ROW 2" : "ROW 3",
                        r == s960_row ? C_HI : C_GRAY);
                value_text(s->ranges[r], 0, line);
                cv_text(52, y, &FONT_XS, line, C_GRAY);
                for (i = 0; i < 8u; ++i) {
                    const uint32_t x = 8u + (uint32_t)i * 28u;
                    value_text(s->rows[r][i], 1, line);
                    cv_text(x, y + 18u, &FONT_XS, line,
                            (i == s960_cursor && r == s960_row) ? C_HI : C_WHITE);
                }
            }
            cv_text(8, 208, &FONT_XS, "N NORMAL S SKIP T STOP R REST", C_GRAY);
            cv_text(8, 224, &FONT_XS, "ALGO ROW SELECT STAGE K1 CV K2 MODE K3 RANGE K4 CHAIN", C_GRAY);
            for (i = 0; i < 8u; ++i) {
                const uint32_t x = 8u + (uint32_t)i * 28u;
                cv_text(x, 198, &FONT_XS, stage_names[s->stage[i] < 4u ? s->stage[i] : 0u],
                        i == s960_cursor ? C_HI : C_GRAY);
            }
        }
        cv_blit(0, 0);
        return;
    }
    cv_begin(240, 240, C_BLACK);
    cv_text(8, 8, &FONT_B, "M55 PATTERN SEQ", C_WHITE);
    int_text((int32_t)seq->pattern + 1, line);
    cv_text(8, 38, &FONT_B, "PAT", C_GRAY);
    cv_text(44, 38, &FONT_B, line, C_HI);
    int_text(seq->bpm, line);
    cv_text(96, 38, &FONT_B, "BPM", C_GRAY);
    cv_text(136, 38, &FONT_B, line, C_WHITE);
    if (seq_settings_page) {
        static const char *const rates[3] = { "1/8", "1/16", "1/32" };
        cv_text(8, 78, &FONT_B, "PATTERN SETTINGS", C_HI);
        int_text(seq->gate_percent, line);
        cv_text(8, 112, &FONT_XS, "GATE %", C_GRAY);
        cv_text(80, 112, &FONT_B, line, C_WHITE);
        int_text(seq->swing_percent, line);
        cv_text(8, 146, &FONT_XS, "SWING %", C_GRAY);
        cv_text(80, 146, &FONT_B, line, C_WHITE);
        cv_text(8, 180, &FONT_XS, "RATE", C_GRAY);
        cv_text(80, 180, &FONT_B, rates[seq->rate < 3u ? seq->rate : 1u], C_WHITE);
        cv_text(8, 214, &FONT_XS, "K1 BPM  K2 RATE  K3 GATE  K4 SWING", C_GRAY);
    } else {
        int_text((int32_t)seq_cursor + 1, line);
        cv_text(8, 68, &FONT_XS, "STEP", C_GRAY);
        cv_text(48, 68, &FONT_B, line, C_HI);
        int_text(pat->steps[seq_cursor].note, line);
        cv_text(100, 68, &FONT_XS, "NOTE", C_GRAY);
        cv_text(144, 68, &FONT_B, line, C_WHITE);
        cv_text(8, 96, &FONT_XS, "16 STEPS", C_GRAY);
        {
            uint8_t i;
            for (i = 0; i < 16u; ++i) {
                char cell[8];
                const uint32_t x = 8u + (uint32_t)(i % 4u) * 56u;
                const uint32_t y = 122u + (uint32_t)(i / 4u) * 22u;
                int_text((int32_t)i + 1, cell);
                cv_text(x, y, &FONT_XS, cell, i == seq_cursor ? C_HI : C_GRAY);
                cv_text(x + 18u, y, &FONT_B, pat->steps[i].gate ? (pat->steps[i].accent >= 64u ? "A" : "O") : "-", i == seq_cursor ? C_HI : C_WHITE);
            }
        }
        cv_text(8, 191, &FONT_XS, seq_recording ? "REC ON" : "REC OFF", seq_recording ? C_HI : C_GRAY);
        cv_text(80, 191, &FONT_XS, seq_playing ? "PLAYING" : "STOPPED", seq_playing ? C_HI : C_GRAY);
        cv_text(8, 207, &FONT_XS, seq_bpm_focus ? "BPM ADJUST: K1 TEMPO" : "ENV BPM  K1 NOTE  K2 GATE", C_HI);
        cv_text(8, 224, &FONT_XS, seq_bpm_focus ? "SEL EXIT BPM  K1 +/- 1" : "ALGO PAT  SELECT STEP  SEL SETTINGS", C_GRAY);
    }
    cv_blit(0, 0);
}

static void draw_arp(void)
{
    char line[24];
    static const char *const modes[M55_ARP_MODE_COUNT] = { "UP", "DOWN", "INCL", "EXCL", "RAND", "ORDER", "REPEAT" };
    cv_begin(240, 240, C_BLACK);
    cv_text(8, 8, &FONT_B, "M55 ARPEGGIATOR", C_WHITE);
    cv_text(8, 52, &FONT_XS, "MODE", C_GRAY);
    cv_text(72, 52, &FONT_B, modes[ui_aux.arp.mode < M55_ARP_MODE_COUNT ? ui_aux.arp.mode : 0], C_HI);
    int_text(ui_aux.arp.octaves, line);
    cv_text(8, 86, &FONT_XS, "OCTAVES", C_GRAY);
    cv_text(96, 86, &FONT_B, line, C_WHITE);
    int_text(ui_aux.arp.bpm, line);
    cv_text(8, 120, &FONT_XS, "BPM", C_GRAY);
    cv_text(72, 120, &FONT_B, line, C_WHITE);
    if (arp_settings_page) {
        static const char *const rates[3] = { "1/8", "1/16", "1/32" };
        int_text(ui_aux.arp.gate_percent, line);
        cv_text(8, 154, &FONT_XS, "GATE %", C_GRAY);
        cv_text(88, 154, &FONT_B, line, C_WHITE);
        int_text(ui_aux.arp.swing_percent, line);
        cv_text(8, 180, &FONT_XS, "SWING %", C_GRAY);
        cv_text(88, 180, &FONT_B, line, C_WHITE);
        cv_text(8, 202, &FONT_XS, "RATE", C_GRAY);
        cv_text(88, 202, &FONT_B, rates[ui_aux.arp.rate < 3u ? ui_aux.arp.rate : 1u], C_WHITE);
        cv_text(8, 224, &FONT_XS, "K1 BPM K2 RATE K3 GATE K4 SWING", C_GRAY);
    } else {
        int_text(arp_order_count, line);
        cv_text(8, 154, &FONT_XS, "HELD KEYS", C_GRAY);
        cv_text(96, 154, &FONT_B, line, C_WHITE);
        cv_text(8, 198, &FONT_XS, ui_aux.arp.latch ? "LATCH ON" : "LATCH OFF", ui_aux.arp.latch ? C_HI : C_GRAY);
        cv_text(8, 224, &FONT_XS, "K1 LATCH K2 -- K3 -- K4 --", C_GRAY);
    }
    cv_blit(0, 0);
}

static const char *const CABLE_SOURCE_NAMES[M55_SRC_COUNT] = {
    "VCO1", "VCO2", "VCO3", "LFO", "EG1", "NOISE", "VCF", "TRIG1", "EXT1", "EXT2", "EG2"
};
static const char *const CABLE_DEST_NAMES[M55_DST_COUNT] = {
    "VCO1 OCT", "VCO1 FM", "VCO2 OCT", "VCO2 FM", "VCO3 OCT",
    "VCF CUTOFF", "VCA GAIN", "LFO RATE", "VCO1 PWM", "VCO2 PWM",
    "VCO3 PWM", "VCO3 FM", "VCO2 SYNC", "VCO3 SYNC"
};
static const char *const CABLE_SIGNAL_NAMES[M55_SIG_COUNT] = {
    "AUDIO", "CV", "GATE", "TRIG"
};

static void draw_cables(void)
{
    static const char *const operations[6] = {
        "ADD", "CHANGE SOURCE", "CHANGE DEST", "SET ON", "SET OFF", "REMOVE"
    };
    m55_patch_editor_cable_view_t view;
    char line[24];
    uint8_t first, i;
    cv_begin(240, 240, C_BLACK);
    cv_rect(0, 0, 240, 24, C_LINE);
    cv_text(6, 3, &FONT_B, "PATCH MATRIX", C_WHITE);
    int_text((int32_t)ui_patch.cable_count, line);
    cv_text(184, 3, &FONT_B, line, C_HI);
    cv_text(8, 30, &FONT_XS, "PHASE 1  READ ONLY", C_GRAY);
    if (m55_patch_editor_build_cable_view(&ui_patch, &view) != M55_PATCH_EDIT_OK) {
        cv_text(8, 74, &FONT_B, "INVALID CABLE DATA", C_HI);
        cv_blit(0, 0);
        return;
    }
    if (cable_cursor > view.row_count) cable_cursor = view.row_count;
    first = cable_cursor > 5u ? (uint8_t)(cable_cursor - 5u) : 0u;
    for (i = first; i <= view.row_count && i < (uint8_t)(first + 6u); ++i) {
        if (i == view.row_count) {
            const uint32_t y = 52u + (uint32_t)(i - first) * 27u;
            const uint16_t color = i == cable_cursor ? C_HI : C_GRAY;
            cv_text(6, y, &FONT_XS, "NEW", color);
            cv_text(26, y, &FONT_XS, "ADD CABLE", color);
            if (i == cable_cursor) cv_text(8, y + 12u, &FONT_XS, "NO PATCH CHANGE IN PHASE 1", C_GRAY);
        } else {
            const m55_cable_t *c = &view.rows[i].cable;
            const uint32_t y = 52u + (uint32_t)(i - first) * 27u;
            const uint16_t color = i == cable_cursor ? C_HI : C_WHITE;
            int_text((int32_t)i + 1, line);
            cv_text(6, y, &FONT_XS, line, color);
            if (c->src < M55_SRC_COUNT && c->dst < M55_DST_COUNT && c->sig_type < M55_SIG_COUNT) {
                cv_text(26, y, &FONT_XS, CABLE_SOURCE_NAMES[c->src], color);
                cv_text(76, y, &FONT_XS, ">", C_GRAY);
                cv_text(88, y, &FONT_XS, CABLE_DEST_NAMES[c->dst], color);
                cv_text(8, y + 12u, &FONT_XS, CABLE_SIGNAL_NAMES[c->sig_type], C_GRAY);
                value_text(c->amount, 2u, line);
                cv_text(78, y + 12u, &FONT_XS, line, C_WHITE);
                cv_text(184, y + 12u, &FONT_XS, c->enabled ? "ON" : "OFF", c->enabled ? C_HI : C_DIM);
            } else {
                cv_text(26, y, &FONT_XS, "INVALID TUPLE", C_HI);
            }
        }
    }
    cv_rect(0, 211, 240, 29, C_LINE);
    cv_text(4, 211, &FONT_XS, "ALGO OP", C_GRAY);
    cv_text(64, 211, &FONT_XS, operations[matrix_operation], C_HI);
    if (cable_cursor < view.row_count) {
        const m55_cable_t *selected = &view.rows[cable_cursor].cable;
        cv_text(4, 225, &FONT_XS, "SEL ROW  SOURCE > DEST  AMT / TYPE", C_GRAY);
        (void)selected;
    } else {
        cv_text(4, 225, &FONT_XS, "SEL NEW  PREVIEW ONLY  EDIT MODULE", C_GRAY);
    }
    cv_blit(0, 0);
}

/* HOME patch view. Fixed module positions; every cable is exactly three
 * rectangles (leave source, run in its own lane, enter destination), so there
 * is no path finding and no per-frame state. Drawing only uses cv_rect/cv_text. */
enum { N_VCO1, N_VCO2, N_VCO3, N_VCF, N_VCA, N_LFO, N_EGA, N_EGB, N_NOISE,
       N_KBD, N_MIX, N_FX, N_EXT, N_COUNT };
static const struct { uint8_t x, y; const char *name; } NODE[N_COUNT] = {
    /* 46x32 module tiles use a uniform 56px vertical pitch across all
     * three rows. The status/save box is kept below the controls. */
    {1,26,"VCO1"}, {49,26,"VCO2"}, {97,26,"VCO3"}, {145,26,"VCF"}, {193,26,"VCA"},
    {1,82,"LFO"}, {49,82,"EG-A"}, {97,82,"EG-B"}, {145,82,"NOISE"}, {193,82,"KBD"},
    {49,138,"MIX"}, {97,138,"FX"}, {145,138,"EXT"}
};
/* Editor page -> node (pages: VCO1..3, MIX, VCF, EG legacy, EG-A, EG-B, LFO,
 * VCA, FX, REVERB, 952). */
static const uint8_t PAGE_NODE[PAGE_COUNT] = {
    N_VCO1, N_VCO2, N_VCO3, N_MIX, N_VCF, N_EGA, N_EGA, N_EGB, N_LFO, N_VCA,
    N_FX, N_FX, N_KBD, N_COUNT /* CABLES list: no module */, N_NOISE
};
static const uint8_t SRC_NODE[M55_SRC_COUNT] = {
    N_VCO1, N_VCO2, N_VCO3, N_LFO, N_EGA, N_NOISE, N_VCF, N_KBD, N_EXT, N_EXT, N_EGB
};
/* Destination node and jack offset: pitch 4, FM 12, PWM 20, sync 28, level 20. */
static const struct { uint8_t node, dx; } DST_JACK[M55_DST_COUNT] = {
    {N_VCO1,4}, {N_VCO1,12}, {N_VCO2,4}, {N_VCO2,12}, {N_VCO3,4}, {N_VCF,20},
    {N_VCA,20}, {N_LFO,20}, {N_VCO1,20}, {N_VCO2,20}, {N_VCO3,20}, {N_VCO3,12},
    {N_VCO2,28}, {N_VCO3,28}
};
static const uint16_t SRC_COLOR[M55_SRC_COUNT] = {
    0x4D9F, 0x4D9F, 0x4D9F, 0xFD20, 0x07E0, 0xC618, 0xF81F, 0xFFE0, 0xF800, 0xF800, 0x07FF
};

/* One route: leave the source, run along lane ly, enter the destination. */
static void home_route(uint8_t a, uint8_t b, uint32_t dx, uint32_t ly, uint32_t w, uint16_t col)
{
    const uint32_t ax = NODE[a].x + 36u, bx = NODE[b].x + dx + 4u;
    /* Leave and enter on the tile edge that faces the lane. Lanes sit in the
     * gaps between rows and tiles are drawn afterwards, so a vertical run
     * passes behind any tile in between. */
    const uint32_t ay = ly < NODE[a].y ? NODE[a].y : NODE[a].y + 32u;
    const uint32_t by = ly < NODE[b].y ? NODE[b].y : NODE[b].y + 32u;
    cv_rect(ax, ay < ly ? ay : ly, w, ay < ly ? ly - ay : ay - ly, col);
    cv_rect(ax < bx ? ax : bx, ly, (ax < bx ? bx - ax : ax - bx) + w, w, col);
    cv_rect(bx, by < ly ? by : ly, w, by < ly ? ly - by : by - ly, col);
    cv_rect(bx - 2u, ly < NODE[b].y ? by - 5u : by, 5, 5, col); /* plug */
}

static void draw_home(void)
{
    const uint8_t sel = PAGE_NODE[home_selected_module];
    char octave_text[12] = "OCT ";
    uint8_t used[N_COUNT] = {0};
    uint8_t i, lane = 0u;
    cv_begin(240, 240, C_BLACK);
    cv_rect(0, 0, 240, 20, C_LINE);
    int_text((int32_t)octave_shift, octave_text + 4);
    {
        /* number + name <= 104 px, page 110..181, ARP/SEQ 183..202, OCT 206.. */
        char preset_text[24];
        uint32_t n;
        int_text((int32_t)preset_index + 1, preset_text);
        for (n = 0u; preset_text[n]; ++n) {}
        preset_text[n++] = ' ';
        text_copy(preset_text + n, (uint32_t)sizeof preset_text - n, PRESET_NAMES[preset_index]);
        n = 0u;
        while (preset_text[n]) ++n;
        if (patch_modified && n + 1u < sizeof preset_text) {
            preset_text[n++] = '*';
            preset_text[n] = '\0';
        }
        cv_text(4, 3, &FONT_XS, preset_text, C_HI);
    }
    if (edit_page < PAGE_COUNT) cv_text(110, 3, &FONT_XS, PAGE_NAMES[edit_page], C_WHITE);
    cv_text(206, 3, &FONT_XS, octave_text, C_WHITE);
    if (arp_enabled) cv_text(183, 3, &FONT_XS, "ARP", C_HI);
    else if (seq_playing) cv_text(183, 3, &FONT_XS, "SEQ", C_HI);
    /* fixed audio path: bus above the top row, VCF into VCA */
    cv_rect(24, 23, 145, 2, C_DIM);
    for (i = N_VCO1; i <= N_VCF; ++i) cv_rect(NODE[i].x + 22u, 23u, 2u, 5u, C_DIM);
    cv_rect(190, 40, 4, 2, C_DIM);

    for (i = 0u; i < ui_patch.cable_count && i < M55_MAX_CABLES; ++i) {
        const m55_cable_t *c = &ui_patch.cables[i];
        if (!c->enabled || c->src >= M55_SRC_COUNT || c->dst >= M55_DST_COUNT) continue;
        used[SRC_NODE[c->src]] = used[DST_JACK[c->dst].node] = 1u;
    }
    /* Modules and routes that work without a stored cable (mirrors the voice
     * path in m55_dsp.c): mixer inputs, keyboard, VCA envelope, LFO depths. */
    const uint8_t vca_env = ui_patch.env_model == M55_ENV_MODEL_911_DUAL ? N_EGB : N_EGA;
    for (i = 0u; i < 3u; ++i) if (ui_patch.mix[i] > 0.0f) used[N_VCO1 + i] = 1u;
    used[N_MIX] = used[N_VCF] = used[N_VCA] = used[N_KBD] = used[vca_env] = 1u;
    if (ui_patch.noise_mix > 0.0f) used[N_NOISE] = 1u;
    if (ui_aux.fx.drive > 0.0f || ui_aux.fx.delay_mix > 0.0f || ui_aux.fx.reverb_mix > 0.0f) used[N_FX] = 1u;
    if (ui_patch.lfo_amp > 0.0f || ui_patch.lfo_pitch > 0.0f) used[N_LFO] = 1u;
    home_route(vca_env, N_VCA, 20u, 131u, 1u, C_GRAY);
    if (ui_patch.noise_mix > 0.0f) home_route(N_NOISE, N_VCF, 4u, 127u, 1u, C_GRAY);
    if (ui_patch.lfo_amp > 0.0f) home_route(N_LFO, N_VCA, 12u, 123u, 1u, C_GRAY);
    if (ui_patch.lfo_pitch > 0.0f)
        for (i = 0u; i < 3u; ++i) home_route(N_LFO, (uint8_t)(N_VCO1 + i), 36u, 119u, 1u, C_GRAY);
    for (i = 0u; i < ui_patch.cable_count && i < M55_MAX_CABLES; ++i) {
        const m55_cable_t *c = &ui_patch.cables[i];
        uint32_t w;
        uint8_t a, b;
        uint16_t col;
        if (!c->enabled || c->src >= M55_SRC_COUNT || c->dst >= M55_DST_COUNT) continue;
        a = SRC_NODE[c->src];
        b = DST_JACK[c->dst].node;
        col = SRC_COLOR[c->src];
        w = (a == sel || b == sel) ? 3u : 1u;
        home_route(a, b, DST_JACK[c->dst].dx, 62u + (uint32_t)(lane++ % 5u) * 3u, w, col);
    }
    for (i = 0u; i < N_COUNT; ++i) {
        const uint16_t edge = (i == sel) ? C_HI : used[i] ? C_WHITE : C_LINE;
        cv_rect(NODE[i].x, NODE[i].y, 46, 32, edge);
        cv_rect(NODE[i].x + 2u, NODE[i].y + 2u, 42, 28, C_BLACK);
        cv_text(NODE[i].x + 5u, NODE[i].y + 9u, &FONT_XS, NODE[i].name,
                (i == sel) ? C_HI : used[i] ? C_WHITE : C_DIM);
    }
    /* K1-K4 of the highlighted module, live from the working patch. */
    cv_rect(0, 182, 240, 42, C_LINE);
    if (sel == N_COUNT) {
        cv_text(6, 198, &FONT_XS, "CABLE LIST: PRESS HOME", C_GRAY);
    } else {
        for (i = 0u; i < 4u; ++i) {
            char label[12] = "", value[16] = "";
            const int32_t x = (int32_t)i * 60 + 1;
            parameter_label_value(edit_page, i, label, value);
            cv_rect(x, 184, 58, 38, C_LINE);
            cv_text(x + 3, 187, &FONT_XS, label, C_GRAY);
            cv_text(x + 3, 207, &FONT_XS, value, C_HI);
        }
    }
    /* Status and SAVE feedback are anchored at the very bottom. */
    cv_rect(0, 226, 240, 14, C_LINE);
    cv_text(4, 225, &FONT_XS, status_line, C_WHITE);
    if (save_mode) {
        char slot_text[12];
        int_text((int32_t)save_target_slot + 1, slot_text);
        cv_text(174, 225, &FONT_XS, "SLOT", C_GRAY);
        cv_text(204, 225, &FONT_XS, slot_text, C_HI);
    } else {
        /* Firmware identity is always discoverable from the HOME screen. */
        cv_text(204, 225, &FONT_XS, APP_VERSION_LABEL, C_GRAY);
    }
    cv_blit(0, 0);
}

static void draw_bluetooth(void)
{
    const int state = plat_ble_state();
    cv_begin(240, 240, C_BLACK);
    cv_rect(0, 0, 240, 24, C_LINE);
    cv_text(8, 5, &FONT_B, "BLUETOOTH MIDI", C_HI);
    cv_text(8, 48, &FONT_B, "FM-1 CONNECTION", C_WHITE);
    if (!FM1B_BLE || state == BLE_OFF)
        cv_text(8, 82, &FONT_B, "BT OFF", C_DIM);
    else if (state == BLE_STARTING)
        cv_text(8, 82, &FONT_B, "BT STARTING", C_HI);
    else if (state == BLE_FAILED)
        cv_text(8, 82, &FONT_B, "BT FAILED", C_DIM);
    else if (plat_ble_connected())
        cv_text(8, 82, &FONT_B, "CONNECTED", C_HI);
    else if (plat_ble_linked())
        cv_text(8, 82, &FONT_B, "BT CONNECTING", C_HI);
    else
        cv_text(8, 82, &FONT_B, "BT PAIRING", C_HI);
    cv_text(8, 122, &FONT_XS, "FIND M55 POCKET IN", C_GRAY);
    cv_text(8, 140, &FONT_XS, "YOUR PHONE / COMPUTER", C_GRAY);
    cv_text(8, 190, &FONT_XS, "HOME: RETURN TO PATCH", C_WHITE);
    cv_blit(0, 0);
}

static void draw(void)
{
    char line[24];
    char octave_text[12] = "OCT ";
    if (ble_pairing_screen) { draw_bluetooth(); return; }
    if (seq_ui_mode) { draw_seq(); return; }
    if (home_view) { draw_home(); return; }
    if (edit_page == PAGE_CABLES) { draw_cables(); return; }
    if (arp_enabled) { draw_arp(); return; }
    cv_begin(240, 240, C_BLACK);
    /* top bar: preset number and name */
    cv_rect(0, 0, 240, 24, C_LINE);
    int_text((int32_t)preset_index + 1, line);
    int_text((int32_t)octave_shift, octave_text + 4);
    cv_text(4, 3, &FONT_B, line, C_WHITE);
    cv_text(32, 3, &FONT_B, PRESET_NAMES[preset_index], C_HI);
    cv_text(190, 3, &FONT_XS, octave_text, C_WHITE);
    cv_text(8, 34, &FONT_XS, status_line, C_GRAY);
    cv_text(8, 54, &FONT_XS, GROUP_NAMES[page_group(edit_page)], C_GRAY);
    cv_text(8, 72, &FONT_B, PAGE_NAMES[edit_page], C_HI);
    cv_text(164, 58, &FONT_XS, "EDIT", C_HI);
    {
        const uint8_t module = page_home_module(edit_page);
        if (module <= HOME_MOD_VCO3 || module == HOME_MOD_LFO ||
            module == HOME_MOD_NOISE || module == HOME_MOD_FX) {
            const int off = home_module_is_off(module);
            cv_text(204, 58, &FONT_XS, off ? "OFF" : "ON", off ? C_DIM : C_HI);
        }
    }
    /* Direct physical-control hints: navigation remains available while EDIT is locked. */
    cv_text(8, 94, &FONT_XS, "ALGO GROUP   SELECT MODULE", C_GRAY);
    cv_text(8, 110, &FONT_XS, "ENV EG-A/B  LFO LFO  GLO VCA  FX FX/REV", C_GRAY);
    cv_text(8, 124, &FONT_XS, "USB MIDI / AUDIO", C_GRAY);
    cv_text(148, 124, &FONT_XS, FM1B_BLE ? "BLE MIDI" : "BLE OFF", FM1B_BLE ? C_HI : C_DIM);
    int_text((int32_t)plat_cpu_pct(), line);
    cv_text(8, 144, &FONT_XS, "CPU %", C_GRAY);
    cv_text(56, 144, &FONT_XS, line, C_WHITE);
    cv_text(96, 144, &FONT_XS, "XRUN", C_GRAY);
    int_text((int32_t)plat_xruns(), line);
    cv_text(140, 144, &FONT_XS, line, C_WHITE);
    for (uint8_t knob = 0u; knob < 4u; ++knob) draw_parameter(knob);
    /* bottom bar */
    cv_rect(0, 224, 240, 16, C_LINE);
    cv_text(4, 224, &FONT_XS, "SEL ON/OFF  HOME MENU", C_GRAY);
    cv_text(196, 224, &FONT_XS, ui_patch.poly_mode ? "POLY" : "MONO", C_WHITE);
    cv_blit(0, 0);
}

void app_frame(void)
{
    static uint32_t last_cpu = 0xFFFFFFFFu, last_xruns = 0xFFFFFFFFu;
    /* fm1-base calls app_frame OR app_input_only on a pass, never both: a frame
     * must read the controls itself (as template/app.c does). Without this, a
     * screen that keeps changing starves keys, knobs and MIDI completely. */
    app_input_only();
    const uint32_t cpu = plat_cpu_pct(), xruns = plat_xruns();
    /* No repaint from the audio clock: a full frame takes longer than the
     * 16 ms frame period on this panel. HOME traces update on user actions. */
    /* HOME shows no CPU figures: do not repaint it for load changes. */
    if (!home_view && (cpu != last_cpu || xruns != last_xruns)) {
        last_cpu = cpu;
        last_xruns = xruns;
        redraw = 1;
    }
    if (redraw) {
        redraw = 0;
        draw();
    }
}

#ifdef PLAT_HOST
/* Test-only snapshots let preset-boundary regressions prove that the running
 * playback data is byte-identical before and after edits to another preset. */
static m55_patch_aux_t test_playback_aux_snapshot;
static m55_s960_config_t test_s960_playback_snapshot;
static uint8_t test_seq_snapshot_valid;
static uint8_t test_s960_snapshot_valid;
static uint8_t test_arp_snapshot_valid;

int app_expect(const char *what, int *got)
{
    /* Host-only injection exercises the real app epoch handler without
     * compiling fm1-base's USB-host mode or changing the device configuration.
     * The platform snapshot is restored so the synthetic epoch cannot leak
     * into subsequent simulator frames. */
    if (!strcmp(what, "firmware_version"))
        *got = (int)APP_VERSION_CODE;
    else if (!strcmp(what, "home_ble_long")) {
        home_button_update(1u << B_HOME, 0u, 1000u);
        home_button_update(1u << B_HOME, 1u << B_HOME, 1800u);
        home_button_update(0u, 1u << B_HOME, 1810u);
        *got = ble_pairing_screen && home_long_fired == 0u;
    } else if (!strcmp(what, "home_ble_short")) {
        ble_pairing_screen = 0u;
        home_press_active = home_long_fired = 0u;
        home_button_update(1u << B_HOME, 0u, 2000u);
        home_button_update(0u, 1u << B_HOME, 2799u);
        *got = !ble_pairing_screen && home_view;
    } else if (!strcmp(what, "seq_bpm_focus"))
        *got = seq_bpm_focus;
    else if (!strcmp(what, "usb_epoch_injected_note")) {
        const uint32_t platform_epoch = plat_midi_out_link();
        midi_monitor_usb_epoch(platform_epoch + 1u);
        midi_usb_link_seen = platform_epoch;
        *got = last_note >= 0 && owner_any((uint8_t)last_note) ? last_note : -1;
    } else if (!strcmp(what, "cv_cuts"))
        *got = (int)cv_cuts; /* canvases cut short by fm1-base: must stay 0 */
    else if (!strcmp(what, "note"))
        *got = last_note >= 0 && owner_any((uint8_t)last_note) ? last_note : -1;
    else if (!strcmp(what, "preset"))
        *got = preset_index;
    else if (!strcmp(what, "octave"))
        *got = octave_shift;
    else if (!strcmp(what, "owners"))
        *got = last_note >= 0 ? owner_any((uint8_t)last_note) : 0;
    else if (!strcmp(what, "edit_page"))
        *got = edit_page;
    else if (!strcmp(what, "home_view"))
        *got = home_view;
    else if (!strcmp(what, "home_module"))
        *got = home_selected_module;
    else if (!strcmp(what, "home_module_off"))
        *got = home_module_is_off(home_cursor_module);
    else if (!strcmp(what, "save_mode"))
        *got = save_mode;
    else if (!strcmp(what, "edit_mode"))
        *got = edit_mode;
    else if (!strcmp(what, "matrix_cursor"))
        *got = cable_cursor;
    else if (!strcmp(what, "matrix_row_count"))
        *got = ui_patch.cable_count;
    else if (!strcmp(what, "matrix_at_new"))
        *got = cable_cursor == ui_patch.cable_count;
    else if (!strcmp(what, "patch_modified"))
        *got = patch_modified;
    else if (!strcmp(what, "matrix_operation"))
        *got = matrix_operation;
    else if (!strcmp(what, "matrix_return_page"))
        *got = matrix_return_page;
    else if (!strcmp(what, "wave1"))
        *got = (int)ui_patch.vco_wave[0];
    else if (!strcmp(what, "vcf_cutoff"))
        *got = (int)(ui_patch.vcf_cutoff_hz + 0.5f);
    else if (!strcmp(what, "engine_vcf_cutoff"))
        *got = (int)(engine.current_patch.vcf_cutoff_hz + 0.5f);
    else if (!strcmp(what, "vcf_resonance_pct"))
        *got = (int)(ui_patch.vcf_resonance * 100.0f + 0.5f);
    else if (!strcmp(what, "vca_gain_pct"))
        *got = (int)(ui_patch.vca_base_gain * 100.0f + 0.5f);
    else if (!strcmp(what, "lfo_rate_centi_hz"))
        *got = (int)(ui_patch.lfo_rate_hz * 100.0f + 0.5f);
    else if (!strcmp(what, "vco1_hz"))
        *got = (int)(ui_patch.vco_base_hz[0] + 0.5f);
    else if (!strcmp(what, "vco2_hz"))
        *got = (int)(ui_patch.vco_base_hz[1] + 0.5f);
    else if (!strcmp(what, "vco3_hz"))
        *got = (int)(ui_patch.vco_base_hz[2] + 0.5f);
    else if (!strcmp(what, "master_gain_pct"))
        *got = (int)(ui_patch.master_gain * 100.0f + 0.5f);
    else if (!strcmp(what, "vco1_pw_pct"))
        *got = (int)(ui_patch.vco_pw[0] * 100.0f + 0.5f);
    else if (!strcmp(what, "vco2_pw_pct"))
        *got = (int)(ui_patch.vco_pw[1] * 100.0f + 0.5f);
    else if (!strcmp(what, "vco3_pw_pct"))
        *got = (int)(ui_patch.vco_pw[2] * 100.0f + 0.5f);
    else if (!strcmp(what, "noise_mix_pct"))
        *got = (int)(ui_patch.noise_mix * 100.0f + 0.5f);
    else if (!strcmp(what, "mix1_pct"))
        *got = (int)(ui_patch.mix[0] * 100.0f + 0.5f);
    else if (!strcmp(what, "mix2_pct"))
        *got = (int)(ui_patch.mix[1] * 100.0f + 0.5f);
    else if (!strcmp(what, "mix3_pct"))
        *got = (int)(ui_patch.mix[2] * 100.0f + 0.5f);
    else if (!strcmp(what, "drive"))
        *got = (int)(ui_aux.fx.drive * 100.0f + 0.5f);
    else if (!strcmp(what, "fx_drive"))
        *got = (int)(engine.fx_current.drive * 100.0f + 0.5f);
    else if (!strcmp(what, "delay_mix"))
        *got = (int)(ui_aux.fx.delay_mix * 100.0f + 0.5f);
    else if (!strcmp(what, "delay_feedback"))
        *got = (int)(ui_aux.fx.delay_feedback * 100.0f + 0.5f);
    else if (!strcmp(what, "delay_time_ms"))
        *got = (int)(ui_aux.fx.delay_time * 1000.0f + 0.5f);
    else if (!strcmp(what, "fx_delay_mix"))
        *got = (int)(engine.fx_current.delay_mix * 100.0f + 0.5f);
    else if (!strcmp(what, "fx_delay_time_ms"))
        *got = (int)(engine.fx_current.delay_time_s * 1000.0f + 0.5f);
    else if (!strcmp(what, "fx_delay_feedback"))
        *got = (int)(engine.fx_current.delay_feedback * 100.0f + 0.5f);
    else if (!strcmp(what, "reverb_mix"))
        *got = (int)(ui_aux.fx.reverb_mix * 100.0f + 0.5f);
    else if (!strcmp(what, "reverb_decay_ms"))
        *got = (int)(ui_aux.fx.reverb_decay * 1000.0f + 0.5f);
    else if (!strcmp(what, "fx_reverb_mix"))
        *got = (int)(engine.fx_current.reverb_mix * 100.0f + 0.5f);
    else if (!strcmp(what, "fx_reverb_decay_ms"))
        *got = (int)(engine.fx_current.reverb_decay_s * 1000.0f + 0.5f);
    else if (!strcmp(what, "user_saved"))
        *got = user_save_ok;
    else if (!strcmp(what, "user_loaded"))
        *got = user_load_ok;
    else if (!strcmp(what, "seq_ui_mode"))
        *got = seq_ui_mode;
    else if (!strcmp(what, "seq_toggles"))
        *got = seq_toggle_count;
    else if (!strcmp(what, "seq_running"))
        *got = seq_playing;
    else if (!strcmp(what, "seq_step"))
        *got = seq_play_step;
    else if (!strcmp(what, "seq_pattern"))
        *got = ui_aux.seq.pattern;
    else if (!strcmp(what, "seq_kind"))
        *got = seq_kind;
    else if (!strcmp(what, "s960_running"))
        *got = seq_playing && seq_kind == M55_SEQ_960;
    else if (!strcmp(what, "s960_note"))
        *got = seq_gate_active ? (int)seq_gate_note : -1;
    else if (!strcmp(what, "s960_index"))
        *got = (int)s960_index;
    else if (!strcmp(what, "s960_play_step"))
        *got = seq_play_step;
    else if (!strcmp(what, "s960_row"))
        *got = s960_row;
    else if (!strcmp(what, "s960_cursor"))
        *got = s960_cursor;
    else if (!strcmp(what, "s960_stage"))
        *got = s960_config.stage[s960_cursor];
    else if (!strcmp(what, "s960_chain"))
        *got = s960_config.chain;
    else if (!strcmp(what, "seq_play_synced"))
        *got = seq_playing && memcmp(&playback_aux.seq, &ui_aux.seq, sizeof ui_aux.seq) == 0;
    else if (!strcmp(what, "s960_play_synced"))
        *got = seq_playing && memcmp(&playback_s960_config, &s960_config, sizeof s960_config) == 0;
    else if (!strcmp(what, "arp_play_synced"))
        *got = arp_enabled && memcmp(&playback_aux.arp, &ui_aux.arp, sizeof ui_aux.arp) == 0;
    else if (!strcmp(what, "seq_play_snapshot_capture")) {
        test_playback_aux_snapshot.seq = playback_aux.seq;
        test_seq_snapshot_valid = 1u;
        *got = seq_playing;
    }
    else if (!strcmp(what, "seq_play_snapshot_unchanged"))
        *got = seq_playing && test_seq_snapshot_valid &&
               memcmp(&test_playback_aux_snapshot.seq, &playback_aux.seq, sizeof playback_aux.seq) == 0;
    else if (!strcmp(what, "s960_play_snapshot_capture")) {
        test_s960_playback_snapshot = playback_s960_config;
        test_s960_snapshot_valid = 1u;
        *got = seq_playing && seq_kind == M55_SEQ_960;
    }
    else if (!strcmp(what, "s960_play_snapshot_unchanged"))
        *got = seq_playing && seq_kind == M55_SEQ_960 && test_s960_snapshot_valid &&
               memcmp(&test_s960_playback_snapshot, &playback_s960_config, sizeof playback_s960_config) == 0;
    else if (!strcmp(what, "arp_play_snapshot_capture")) {
        test_playback_aux_snapshot.arp = playback_aux.arp;
        test_arp_snapshot_valid = 1u;
        *got = arp_enabled;
    }
    else if (!strcmp(what, "arp_play_snapshot_unchanged"))
        *got = arp_enabled && test_arp_snapshot_valid &&
               memcmp(&test_playback_aux_snapshot.arp, &playback_aux.arp, sizeof playback_aux.arp) == 0;
    else if (!strcmp(what, "seq_play_isolated"))
        *got = seq_playing && !playback_linked &&
               memcmp(&playback_aux.seq, &ui_aux.seq, sizeof ui_aux.seq) != 0;
    else if (!strcmp(what, "s960_play_isolated"))
        *got = seq_playing && !playback_linked &&
               memcmp(&playback_s960_config, &s960_config, sizeof s960_config) != 0;
    else if (!strcmp(what, "arp_play_isolated"))
        *got = arp_enabled && !playback_linked &&
               memcmp(&playback_aux.arp, &ui_aux.arp, sizeof ui_aux.arp) != 0;
    else if (!strcmp(what, "s960_root"))
        *got = s960_config.root;
    else if (!strcmp(what, "s960_clock_x100"))
        *got = (int)(s960_config.clock * 100.0f + 0.5f);
    else if (!strcmp(what, "s960_row3_time"))
        *got = s960_config.row3_time;
    else if (!strcmp(what, "s960_cv1"))
        *got = (int)(engine.ext[0] * 1000.0f + 0.5f);
    else if (!strcmp(what, "s960_cv2"))
        *got = (int)(engine.ext[1] * 1000.0f + 0.5f);
    else if (!strcmp(what, "seq_bpm"))
        *got = ui_aux.seq.bpm;
    else if (!strcmp(what, "seq_cursor"))
        *got = seq_cursor;
    else if (!strcmp(what, "seq_step_note"))
        *got = ui_aux.seq.patterns[ui_aux.seq.pattern].steps[0].note;
    else if (!strcmp(what, "seq_step_gate"))
        *got = ui_aux.seq.patterns[ui_aux.seq.pattern].steps[0].gate;
    else if (!strcmp(what, "seq_step_accent"))
        *got = ui_aux.seq.patterns[ui_aux.seq.pattern].steps[0].accent;
    else if (!strcmp(what, "seq_step_velocity"))
        *got = seq_step_velocity(ui_aux.seq.patterns[ui_aux.seq.pattern].steps[0].accent);
    else if (!strcmp(what, "seq_gate"))
        *got = seq_gate_active;
    else if (!strcmp(what, "arp_running"))
        *got = arp_enabled;
    else if (!strcmp(what, "arp_gate"))
        *got = arp_gate_active;
    else if (!strcmp(what, "arp_note"))
        *got = arp_gate_note;
    else if (!strcmp(what, "arp_mode"))
        *got = ui_aux.arp.mode;
    else if (!strcmp(what, "arp_octaves"))
        *got = ui_aux.arp.octaves;
    else if (!strcmp(what, "arp_bpm"))
        *got = ui_aux.arp.bpm;
    else if (!strcmp(what, "arp_rate"))
        *got = ui_aux.arp.rate;
    else if (!strcmp(what, "arp_gate_percent"))
        *got = ui_aux.arp.gate_percent;
    else if (!strcmp(what, "arp_swing"))
        *got = ui_aux.arp.swing_percent;
    else if (!strcmp(what, "arp_latch"))
        *got = ui_aux.arp.latch;
    else if (!strcmp(what, "arp_held"))
        *got = arp_order_count;
    else if (!strcmp(what, "arp_latched"))
        *got = arp_latched_count;
    else if (!strcmp(what, "arp_step"))
        *got = arp_step_index;
    else
        return 0;
    return 1;
}
#endif
