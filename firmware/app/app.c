/* M55 Pocket's first fm1-base application slice.
 * The M55 renderer remains canonical in ../../engine-c and is synchronized at build time. */
#include "app.h"
#include "m55_dsp.h"
#include "m55_patch_editor.h"
#include "modules/m55_952_ctrl.h"
#include "factory_patches.h"
#include "factory_aux.h"
#include "user_patches.h"
#include "touch.h"
#include "s960_scheduler.h"
#include <string.h>

#define M55_PRESET_SLOT_COUNT (M55_TOTAL_BUILTIN_PATCHES + M55_USER_PATCH_COUNT)
#define M55_USER_PRESET_FIRST M55_TOTAL_BUILTIN_PATCHES
#define M55_SAVE_MODE_TIMEOUT_MS 10000u
#define OWNER_BYTES 12u
#define OWNER_TRS_BASE 48u
#define OWNER_LOCAL_BASE 64u
#define SETTINGS_MAGIC 0x4D353531u

typedef struct {
    uint32_t magic;
    int8_t octave;
    uint8_t preset;
    uint8_t reserved[2];
} settings_t;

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
static uint8_t cable_view;
static uint8_t monitor_view;
static uint8_t monitor_channel;
static uint8_t monitor_spectrum;
static uint8_t cable_selected;
static uint8_t cable_draft_src;
static uint8_t cable_draft_dst;
static uint8_t cable_draft_sig;
static uint8_t cable_replace_mode;
static float cable_draft_amount;
static uint8_t user_save_ok;
static uint8_t save_mode;
static uint8_t save_target_slot;
static uint32_t save_mode_deadline_ms;
static uint8_t user_load_ok;
static uint8_t seq_ui_mode;
static uint8_t seq_toggle_count;
static uint8_t seq_settings_page;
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
static settings_t settings;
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
static int8_t octave_shift;
static uint8_t redraw = 1;
static char status_line[24] = "READY";

static const char *const PRESET_NAMES[M55_PRESET_SLOT_COUNT] = {
    "LUCKY MAN", "TOMITA CHOIR", "FRANKEN SWOOSH", "POP CORN",
    "ALIEN DRONE", "MONO GLIDE", "MODULAR FX", "ENGINE IN G",
    "LEAD SEQ", "EPIC BRASS", "KARN EVIL 9 SEQ", "TD SCHULZE SEQ",
    "PULSE VAR", "SOLAR BRASS VAR",
    "M55 INIT", "USER 1", "USER 2", "USER 3", "USER 4"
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
        text_copy(status_line, sizeof status_line, active ? "USB HOST AUDIO" : "M55 AUDIO");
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
    PAGE_VCF, PAGE_EG, PAGE_EG_A, PAGE_EG_B, PAGE_LFO, PAGE_VCA, PAGE_FX, PAGE_REVERB, PAGE_952, PAGE_COUNT
};

static const char *const PAGE_NAMES[PAGE_COUNT] = {
    "VCO 1", "VCO 2", "VCO 3", "MIX", "VCF", "ADSR LEGACY", "EG-A 911", "EG-B 911", "LFO", "VCA / OUT", "FX", "REVERB", "952 MODE"
};

static float fclamp(float value, float lo, float hi)
{
    return value < lo ? lo : value > hi ? hi : value;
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
    if (preset_index == M55_INIT_PATCH_INDEX)
        base_aux = ui_aux;
    fx_pending = 1u;
    flush_fx_update();
}

static void commit_ui_patch(const m55_patch_t *candidate)
{
    ui_patch = *candidate;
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
        switch (knob) {
        case 0: ui_aux.fx.drive = fclamp(ui_aux.fx.drive + (float)clamp(turns, -32, 32) * 0.01f, 0.0f, 1.0f); break;
        case 1: ui_aux.fx.delay_mix = fclamp(ui_aux.fx.delay_mix + (float)clamp(turns, -32, 32) * 0.01f, 0.0f, 1.0f); break;
        case 2: ui_aux.fx.delay_time = adjust_relative(ui_aux.fx.delay_time, turns, 0.01f, 1.2f); break;
        case 3: ui_aux.fx.delay_feedback = fclamp(ui_aux.fx.delay_feedback + (float)clamp(turns, -32, 32) * 0.01f, 0.0f, 0.9f); break;
        }
        commit_ui_fx();
        redraw = 1u;
        return;
    }
        if (edit_page == PAGE_REVERB) {
        if (knob == 0u)
            ui_aux.fx.reverb_mix = fclamp(ui_aux.fx.reverb_mix + (float)clamp(turns, -32, 32) * 0.01f, 0.0f, 1.0f);
        else if (knob == 1u)
            ui_aux.fx.reverb_decay = adjust_relative(ui_aux.fx.reverb_decay, turns, 0.1f, 6.0f);
        commit_ui_fx();
        redraw = 1u;
        return;
    }
p = ui_patch;

    if (edit_page <= PAGE_VCO3) {
        switch (knob) {
        case 0: cycle_wave(&p.vco_wave[vco], turns); break;
        case 1: p.vco_base_hz[vco] = adjust_relative(p.vco_base_hz[vco], turns, 20.0f, 2000.0f); break;
        case 2: p.vco_pw[vco] = fclamp(p.vco_pw[vco] + (float)clamp(turns, -32, 32) * 0.01f, 0.05f, 0.95f); break;
        case 3: p.vco_fm_index[vco] = fclamp(p.vco_fm_index[vco] + (float)clamp(turns, -32, 32) * 0.05f, 0.0f, 8.0f); break;
        }
    } else if (edit_page == PAGE_MIX) {
        switch (knob) {
        case 0: p.mix[0] = fclamp(p.mix[0] + (float)clamp(turns, -32, 32) * 0.02f, 0.0f, 2.0f); break;
        case 1: p.mix[1] = fclamp(p.mix[1] + (float)clamp(turns, -32, 32) * 0.02f, 0.0f, 2.0f); break;
        case 2: p.mix[2] = fclamp(p.mix[2] + (float)clamp(turns, -32, 32) * 0.02f, 0.0f, 2.0f); break;
        case 3: p.noise_mix = fclamp(p.noise_mix + (float)clamp(turns, -32, 32) * 0.02f, 0.0f, 2.0f); break;
        }
    } else if (edit_page == PAGE_VCF) {
        if (knob > 1u) return;
        if (knob == 0) p.vcf_cutoff_hz = adjust_relative(p.vcf_cutoff_hz, turns, 20.0f, 18000.0f);
        else if (knob == 1) p.vcf_resonance = fclamp(p.vcf_resonance + (float)clamp(turns, -32, 32) * 0.01f, 0.0f, 0.98f);
    } else if (edit_page == PAGE_EG) {
        p.env_model = M55_ENV_MODEL_LEGACY_ADSR;
        switch (knob) {
        case 0: p.env_attack_s = adjust_relative(p.env_attack_s, turns, 0.001f, 10.0f); break;
        case 1: p.env_decay_s = adjust_relative(p.env_decay_s, turns, 0.001f, 10.0f); break;
        case 2: p.env_sustain = fclamp(p.env_sustain + (float)clamp(turns, -32, 32) * 0.02f, 0.0f, 1.0f); break;
        case 3: p.env_release_s = adjust_relative(p.env_release_s, turns, 0.001f, 10.0f); break;
        }
    } else if (edit_page == PAGE_EG_A || edit_page == PAGE_EG_B) {
        m55_911_params_t *eg;
        ensure_dual_eg(&p);
        eg = edit_page == PAGE_EG_A ? &p.eg_a_params : &p.eg_b_params;
        switch (knob) {
        case 0: eg->attack_s = adjust_relative(eg->attack_s, turns, 0.0f, 10.0f); break;
        case 1: eg->decay_s = adjust_relative(eg->decay_s, turns, 0.0f, 10.0f); break;
        case 2: eg->sustain = fclamp(eg->sustain + (float)clamp(turns, -32, 32) * 0.02f, 0.0f, 1.0f); break;
        case 3: eg->release_s = adjust_relative(eg->release_s, turns, 0.0f, 10.0f); break;
        }
    } else if (edit_page == PAGE_LFO) {
        switch (knob) {
        case 0: {
            int32_t next = ((int32_t)p.lfo_wave + turns) % 4;
            if (next < 0) next += 4;
            p.lfo_wave = (uint8_t)next;
            break;
        }
        case 1: p.lfo_rate_hz = adjust_relative(p.lfo_rate_hz, turns, 0.01f, 30.0f); break;
        case 2: p.lfo_pitch = fclamp(p.lfo_pitch + (float)clamp(turns, -32, 32) * 0.02f, 0.0f, 2.0f); break;
        case 3: p.lfo_amp = fclamp(p.lfo_amp + (float)clamp(turns, -32, 32) * 0.02f, 0.0f, 2.0f); break;
        }
    } else if (edit_page == PAGE_VCA) {
        switch (knob) {
        case 0: if (turns & 1) p.vca_exponential = !p.vca_exponential; break;
        case 1: p.vca_base_gain = fclamp(p.vca_base_gain + (float)clamp(turns, -32, 32) * 0.02f, 0.0f, 2.0f); break;
        case 2: p.glide_s = adjust_relative(p.glide_s, turns, 0.0f, 5.0f); break;
        case 3: p.master_gain = fclamp(p.master_gain + (float)clamp(turns, -32, 32) * 0.02f, 0.0f, 1.5f); break;
        }
    } else if (edit_page == PAGE_952) {
        if (knob == 0u && (turns & 1)) {
            if (p.m55_952_mode == M55_952_OFF) {
                p.m55_952_mode = M55_952_MONO_RETRIG;
                p.m55_952_priority = M55_952_PRIO_LOW;
                p.m55_952_retrig_rule = M55_952_RETRIG_ANY_NEW_KEY;
            } else if (p.m55_952_mode == M55_952_MONO_RETRIG) {
                p.m55_952_mode = M55_952_DUO;
            } else {
                p.m55_952_mode = M55_952_OFF;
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
    commit_ui_patch(&p);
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
    edit_page = (uint8_t)(page % PAGE_COUNT);
    if (edit_page == PAGE_EG_A || edit_page == PAGE_EG_B) {
        m55_patch_t p = ui_patch;
        ensure_dual_eg(&p);
        if (p.env_model != ui_patch.env_model) commit_ui_patch(&p);
    }
    redraw = 1;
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
    if (ui_aux.seq.kind == M55_SEQ_960) {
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
    seq_playing = 1u;
    seq_play_step = 0u;
    seq_cursor = 0u;
    s960_index = 0u;
    s960_stop_after_gate = 0u;
    seq_next_tick = seq_clock_ticks() + 480000u; /* 20 ms count-in */
    if (ui_aux.seq.kind == M55_SEQ_960) {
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
    const m55_s960_config_t *s = &ui_aux.s960;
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

    seq_cursor = (uint8_t)col;
    seq_play_step = (uint8_t)pos;
    s960_stop_after_gate = s->stage[col] == 2u ? 1u : 0u;
    s960_index = (pos + 1u) % count;
    seq_next_tick = start_tick + duration;
    redraw = 1u;
}

static void seq_tick(void)
{
    const uint32_t now = seq_clock_ticks();
    m55_seq_config_t *seq = &ui_aux.seq;
    m55_seq_pattern_t *pattern;
    uint32_t interval, start_tick, late;
    m55_seq_step_t *step;
    int32_t note;
    if (!seq_playing) return;
    if (ui_aux.seq.kind == M55_SEQ_960) { s960_tick(now); return; }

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
        if (owner_change((uint8_t)note, OWNER_SEQ_SOURCE, 1, step->accent ? 127u : 90u)) {
            seq_gate_note = (uint8_t)note;
            seq_gate_active = 1u;
            send_owned_key_midi(seq_gate_note, OWNER_SEQ_SOURCE, step->accent ? 127u : 90u, 1);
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

static void seq_record_note(uint8_t note, uint8_t velocity)
{
    m55_seq_pattern_t *pattern;
    m55_seq_step_t *step;
    if (!seq_ui_mode || !seq_recording || ui_aux.seq.kind != M55_SEQ_PATTERN) return;
    pattern = &ui_aux.seq.patterns[ui_aux.seq.pattern];
    if (seq_cursor >= 16u) seq_cursor = 0u;
    step = &pattern->steps[seq_cursor];
    step->note = (uint8_t)clamp((int32_t)note, 24, 96);
    step->gate = 1u;
    step->accent = velocity >= 112u;
    if (pattern->length <= seq_cursor) pattern->length = (uint8_t)(seq_cursor + 1u);
    seq_cursor = (uint8_t)((seq_cursor + 1u) % pattern->length);
    if (preset_index == M55_INIT_PATCH_INDEX) base_aux = ui_aux;
    redraw = 1u;
}


static void s960_input(void)
{
    static const float ranges[3] = { 2.0f, 4.0f, 8.0f };
    m55_s960_config_t *s = &ui_aux.s960;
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
        if (turns & 1) s->row3_time = (uint8_t)!s->row3_time;
    } else {
        turns = read_panel_encoder(EN_K1);
        if (turns) s->rows[s960_row][s960_cursor] =
            fclamp(s->rows[s960_row][s960_cursor] + (float)clamp(turns, -32, 32) / 12.0f,
                   0.0f, s->ranges[s960_row]);
        turns = read_panel_encoder(EN_K2);
        if (turns) {
            int32_t stage = ((int32_t)s->stage[s960_cursor] + turns) % 3;
            if (stage < 0) stage += 3;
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
    if (preset_index == M55_INIT_PATCH_INDEX) base_aux = ui_aux;
    redraw = 1u;
}

static void seq_input(void)
{
    int32_t turns;
    m55_seq_config_t *seq = &ui_aux.seq;
    m55_seq_pattern_t *pattern;
    if (seq->kind == M55_SEQ_960) { s960_input(); return; }
    turns = read_panel_encoder(EN_ALGO);
    if (turns) {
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
    if (seq_settings_page) {
        turns = read_panel_encoder(EN_K1);
        if (turns) seq->bpm = (uint16_t)clamp((int32_t)seq->bpm + turns, 30, 300);
        turns = read_panel_encoder(EN_K2);
        if (turns) {
            int32_t rate = clamp((int32_t)seq->rate + turns, 0, 2);
            seq->rate = (uint8_t)rate;
        }
        turns = read_panel_encoder(EN_K3);
        if (turns) seq->gate_percent = (uint8_t)clamp((int32_t)seq->gate_percent + turns, 20, 100);
        turns = read_panel_encoder(EN_K4);
        if (turns) seq->swing_percent = (uint8_t)clamp((int32_t)seq->swing_percent + turns, 50, 75);
    } else {
        m55_seq_step_t *step = &pattern->steps[seq_cursor];
        turns = read_panel_encoder(EN_K1);
        if (turns) {
            step->note = (uint8_t)clamp((int32_t)step->note + turns, 24, 96);
            if (pattern->length <= seq_cursor) pattern->length = (uint8_t)(seq_cursor + 1u);
        }
        turns = read_panel_encoder(EN_K2);
        if (turns) {
            step->gate = (uint8_t)!step->gate;
            if (step->gate && pattern->length <= seq_cursor) pattern->length = (uint8_t)(seq_cursor + 1u);
        }
        turns = read_panel_encoder(EN_K3);
        if (turns) step->accent = (uint8_t)!step->accent;
        turns = read_panel_encoder(EN_K4);
        if (turns) pattern->length = (uint8_t)clamp((int32_t)pattern->length + turns, 1, 16);
    }
    if (seq->pattern >= M55_SEQ_PATTERN_COUNT) seq->pattern = 0u;
    if (pattern->length < 1u) pattern->length = 1u;
    if (pattern->length > 16u) pattern->length = 16u;
    if (preset_index == M55_INIT_PATCH_INDEX) base_aux = ui_aux;
    redraw = 1u;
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
    if (ui_aux.arp.latch) {
        for (i = 0; i < arp_latched_count; ++i) if (arp_latched[i] == note) return;
        if (arp_latched_count < NKEYS) arp_latched[arp_latched_count++] = note;
    }
}

static void arp_set_latch(uint8_t enabled)
{
    uint8_t i;
    ui_aux.arp.latch = enabled ? 1u : 0u;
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
    const uint32_t bpm = (uint32_t)clamp((int32_t)ui_aux.arp.bpm, 30, 300);
    const uint32_t divs[3] = { 2u, 4u, 8u };
    const uint32_t rate = ui_aux.arp.rate < 3u ? ui_aux.arp.rate : 1u;
    const uint32_t base = 1440000000u / (bpm * divs[rate]);
    const uint32_t pair = base * 2u;
    const uint32_t first = pair * (uint32_t)clamp((int32_t)ui_aux.arp.swing_percent, 50, 75) / 100u;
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
    if (!count && ui_aux.arp.latch) {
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
    mode = ui_aux.arp.mode < M55_ARP_MODE_COUNT ? ui_aux.arp.mode : M55_ARP_UP;
    if (mode != M55_ARP_ORDER && mode != M55_ARP_REPEAT) {
        for (i = 1; i < count; ++i) {
            uint8_t v = notes[i], j = i;
            while (j && notes[j - 1u] > v) { notes[j] = notes[j - 1u]; --j; }
            notes[j] = v;
        }
    }
    total = (uint32_t)count * (uint32_t)clamp((int32_t)ui_aux.arp.octaves, 1, 4);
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
        arp_gate_off_tick = start_tick + interval * (uint32_t)clamp((int32_t)ui_aux.arp.gate_percent, 20, 100) / 100u;
    }
    ++arp_step_index;
    arp_next_tick = start_tick + interval;
    redraw = 1u;
}

static void arp_input(void)
{
    int32_t turns;
    static const char *const modes[M55_ARP_MODE_COUNT] = { "UP", "DOWN", "INCL", "EXCL", "RAND", "ORDER", "REPEAT" };
    turns = read_panel_encoder(EN_ALGO);
    if (turns) {
        int32_t next = ((int32_t)ui_aux.arp.mode + turns) % M55_ARP_MODE_COUNT;
        if (next < 0) next += M55_ARP_MODE_COUNT;
        ui_aux.arp.mode = (uint8_t)next;
    }
    turns = read_panel_encoder(EN_SELECT);
    if (turns) ui_aux.arp.octaves = (uint8_t)clamp((int32_t)ui_aux.arp.octaves + turns, 1, 4);
    if (arp_settings_page) {
        turns = read_panel_encoder(EN_K1);
        if (turns) ui_aux.arp.bpm = (uint16_t)clamp((int32_t)ui_aux.arp.bpm + turns, 30, 300);
        turns = read_panel_encoder(EN_K2);
        if (turns) ui_aux.arp.rate = (uint8_t)clamp((int32_t)ui_aux.arp.rate + turns, 0, 2);
        turns = read_panel_encoder(EN_K3);
        if (turns) ui_aux.arp.gate_percent = (uint8_t)clamp((int32_t)ui_aux.arp.gate_percent + turns, 20, 100);
        turns = read_panel_encoder(EN_K4);
        if (turns) ui_aux.arp.swing_percent = (uint8_t)clamp((int32_t)ui_aux.arp.swing_percent + turns, 50, 75);
    } else {
        /* K1 toggles latch; K2–K4 are reserved for later arp macros. */
        turns = read_panel_encoder(EN_K1);
        if (turns) arp_set_latch((uint8_t)!ui_aux.arp.latch);
        (void)read_panel_encoder(EN_K2); (void)read_panel_encoder(EN_K3); (void)read_panel_encoder(EN_K4);
    }
    (void)modes;
    if (preset_index == M55_INIT_PATCH_INDEX) base_aux = ui_aux;
    redraw = 1u;
}

static void select_preset(int index, int initial)
{
    int user_empty = 0;
    if (!initial) { seq_stop(); if (arp_enabled) arp_stop(); }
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
    ui_patch = p;
    ui_aux = aux;
    request_952_patch_config();
    edit_page = PAGE_VCO1;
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
    if (plat_store_load(OBJ_SETTINGS, &settings, sizeof settings) != (int)sizeof settings ||
        settings.magic != SETTINGS_MAGIC || settings.octave < -2 || settings.octave > 2 || settings.preset >= M55_PRESET_SLOT_COUNT) {
        memset(&settings, 0, sizeof settings);
        settings.magic = SETTINGS_MAGIC;
    }
    octave_shift = settings.octave;
    preset_index = settings.preset;
}

static void settings_save(void)
{
    settings.magic = SETTINGS_MAGIC;
    settings.octave = octave_shift;
    settings.preset = preset_index;
    if (plat_store_save(OBJ_SETTINGS, &settings, sizeof settings) == 0)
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
                text_copy(status_line, sizeof status_line, "NO EMPTY USER SLOT");
                redraw = 1u;
                return;
            }
            save_target_slot = slot;
        }
        save_mode = 1u;
        save_mode_deadline_ms = plat_ms() + M55_SAVE_MODE_TIMEOUT_MS;
        status = m55_user_patch_status(save_target_slot);
        if (status == M55_USER_SLOT_CORRUPT) {
            save_mode = 0u;
            save_mode_deadline_ms = 0u;
            text_copy(status_line, sizeof status_line, "SLOT CORRUPT - REFUSED");
        } else {
            text_copy(status_line, sizeof status_line,
                status == M55_USER_SLOT_VALID ? "SAVE AGAIN TO OVERWRITE" : "SAVE TO USER SLOT?");
        }
        redraw = 1u;
        return;
    }
    status = m55_user_patch_status(save_target_slot);
    if (status == M55_USER_SLOT_CORRUPT) {
        save_mode = 0u;
        save_mode_deadline_ms = 0u;
        text_copy(status_line, sizeof status_line, "SLOT CORRUPT - REFUSED");
    } else if (save_mode == 1u && status == M55_USER_SLOT_VALID) {
        save_mode = 2u;
        save_mode_deadline_ms = plat_ms() + M55_SAVE_MODE_TIMEOUT_MS;
        text_copy(status_line, sizeof status_line, "SAVE AGAIN TO CONFIRM");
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
    settings_load();
    midi_usb_link_seen = plat_midi_out_link();
    midi_ble_host_linked = (uint8_t)(plat_ble_linked() != 0);
    midi_ble_device_ready = (uint8_t)(plat_ble_device() == BLE_DEV_READY);
    select_preset(preset_index, 1);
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

    for (k = 0; k < NKEYS; ++k) {
        const uint32_t bit = 1u << k;
        if ((keys & bit) && !(keys_prev & bit)) {
            const uint8_t note = (uint8_t)(53u + k + 12 * octave_shift);
            const uint8_t velocity = (uint8_t)clamp((int32_t)touch_vel(k), 1, 127);
            key_note[k] = note;
            key_velocity[k] = velocity;
            if (arp_enabled) {
                arp_add_held(note);
            } else if (seq_ui_mode && seq_recording && ui_aux.seq.kind == M55_SEQ_PATTERN) {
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
        save_mode = 1u;
        save_mode_deadline_ms = plat_ms() + M55_SAVE_MODE_TIMEOUT_MS;
        if (m55_user_patch_status(save_target_slot) == M55_USER_SLOT_CORRUPT)
            text_copy(status_line, sizeof status_line, "SLOT CORRUPT - REFUSED");
        else if (m55_user_patch_status(save_target_slot) == M55_USER_SLOT_VALID)
            text_copy(status_line, sizeof status_line, "SAVE AGAIN TO OVERWRITE");
        else
            text_copy(status_line, sizeof status_line, "SAVE TO USER SLOT?");
        redraw = 1u;
    } else if (turns) select_preset((int)preset_index + turns, 0);

    if ((buttons & (1u << B_SEQ)) && !(buttons_prev & (1u << B_SEQ))) {
        if (!seq_ui_mode && arp_enabled) arp_stop();
        seq_ui_mode = (uint8_t)!seq_ui_mode;
        ++seq_toggle_count;
        if (seq_ui_mode) { seq_cursor = 0u; seq_settings_page = 0u; text_copy(status_line, sizeof status_line, "SEQ EDIT"); }
        redraw = 1u;
    }
    if ((buttons & (1u << B_ARP)) && !(buttons_prev & (1u << B_ARP))) {
        if (seq_ui_mode) {
            text_copy(status_line, sizeof status_line, "EXIT SEQ FIRST");
            redraw = 1u;
        } else {
            if (arp_enabled) arp_stop(); else arp_start();
            if (preset_index == M55_INIT_PATCH_INDEX) base_aux = ui_aux;
        }
    }
    if (seq_ui_mode && (buttons & (1u << B_SEL)) && !(buttons_prev & (1u << B_SEL))) {
        seq_settings_page = (uint8_t)!seq_settings_page;
        redraw = 1u;
    } else if (arp_enabled && (buttons & (1u << B_SEL)) && !(buttons_prev & (1u << B_SEL))) {
        arp_settings_page = (uint8_t)!arp_settings_page;
        redraw = 1u;
    } else if (!seq_ui_mode && !arp_enabled && (buttons & (1u << B_SEL)) && !(buttons_prev & (1u << B_SEL))) {
        if (cable_view) {
            m55_patch_t candidate = ui_patch;
            m55_cable_t cable;
            m55_patch_edit_result_t result;
            cable.src = cable_draft_src;
            cable.dst = cable_draft_dst;
            cable.sig_type = (m55_sig_type_t)cable_draft_sig;
            cable.amount = cable_draft_amount;
            cable.enabled = true;
            if (cable_replace_mode && cable_selected < candidate.cable_count)
                (void)m55_patch_editor_remove_cable(&candidate, cable_selected);
            result = m55_patch_editor_add_cable(&candidate, &cable);
            if (result == M55_PATCH_EDIT_OK) {
                commit_ui_patch(&candidate);
                cable_selected = (uint8_t)(candidate.cable_count - 1u);
                cable_replace_mode = 0u;
                text_copy(status_line, sizeof status_line, "CABLE ROUTED");
            } else {
                text_copy(status_line, sizeof status_line, "INVALID / DUP / FULL");
            }
            redraw = 1u;
        } else if (home_view) {
            home_selected_module = (uint8_t)((home_selected_module + 1u) % PAGE_COUNT);
            edit_page = home_selected_module;
            redraw = 1u;
        } else {
            /* Preserve the established SEL page-navigation contract in EDIT. */
            select_edit_page((uint8_t)(edit_page + 1u));
            home_selected_module = edit_page;
        }
    }
    if (!seq_ui_mode && !arp_enabled && !cable_view && edit_mode && !home_view &&
        (buttons & (1u << B_REC)) && !(buttons_prev & (1u << B_REC))) {
        /* REC is otherwise unused in the normal editor; use it to enter the
         * patch-cable editor without stealing SEL from module navigation. */
        cable_view = 1u;
        cable_selected = 0u;
        cable_replace_mode = 0u;
        cable_draft_src = M55_SRC_VCO1_OUT;
        cable_draft_dst = M55_DST_VCF_CUTOFF;
        cable_draft_sig = M55_SIG_CV;
        cable_draft_amount = 0.50f;
        redraw = 1u;
    }
    if (arp_enabled && !seq_ui_mode && (buttons & (1u << B_REC)) && !(buttons_prev & (1u << B_REC))) {
        arp_set_latch((uint8_t)!ui_aux.arp.latch);
        text_copy(status_line, sizeof status_line, ui_aux.arp.latch ? "ARP LATCH ON" : "ARP LATCH OFF");
        if (preset_index == M55_INIT_PATCH_INDEX) base_aux = ui_aux;
        redraw = 1u;
    }
    if (seq_ui_mode && (buttons & (1u << B_REC)) && !(buttons_prev & (1u << B_REC))) {
        seq_recording = (uint8_t)!seq_recording;
        text_copy(status_line, sizeof status_line, seq_recording ? "STEP REC ON" : "STEP REC OFF");
        redraw = 1u;
    }
    if (cable_view && (buttons & (1u << B_GLO)) && !(buttons_prev & (1u << B_GLO))) {
        if (cable_selected < ui_patch.cable_count) {
            const m55_cable_t *selected = &ui_patch.cables[cable_selected];
            cable_draft_src = selected->src;
            cable_draft_dst = selected->dst;
            cable_draft_sig = (uint8_t)selected->sig_type;
            cable_draft_amount = selected->amount;
            cable_replace_mode = 1u;
            text_copy(status_line, sizeof status_line, "ROUTE SELECTED CABLE");
        } else {
            text_copy(status_line, sizeof status_line, "SELECT CABLE FIRST");
        }
        redraw = 1u;
    }

    if ((buttons & (1u << B_EDIT)) && !(buttons_prev & (1u << B_EDIT))) {
        monitor_view = 0u;
        cable_view = 0u;
        if (home_view) {
            home_view = 0u;
            edit_page = home_selected_module;
            edit_mode = 1u;
            text_copy(status_line, sizeof status_line, "MODULE EDIT");
        } else {
            edit_mode = (uint8_t)!edit_mode;
            text_copy(status_line, sizeof status_line, edit_mode ? "EDIT ENABLED" : "EDIT LOCKED");
        }
        redraw = 1u;
    }
    if (!seq_ui_mode && !arp_enabled && !cable_view && (buttons & (1u << B_LFO)) && !(buttons_prev & (1u << B_LFO))) {
        if (home_view) { monitor_view = (uint8_t)!monitor_view; redraw = 1u; }
        else select_edit_page(PAGE_LFO);
    }
    if (!seq_ui_mode && !arp_enabled && !cable_view && !home_view && (buttons & (1u << B_ENV)) && !(buttons_prev & (1u << B_ENV)))
        select_edit_page(edit_page == PAGE_EG_A ? PAGE_EG_B : PAGE_EG_A);
    if (!seq_ui_mode && !arp_enabled && !cable_view && (buttons & (1u << B_GLO)) && !(buttons_prev & (1u << B_GLO)))
        select_edit_page(PAGE_VCA);
    if (!seq_ui_mode && !arp_enabled && !cable_view && (buttons & (1u << B_FX)) && !(buttons_prev & (1u << B_FX))) {
        if (edit_page == PAGE_FX) select_edit_page(PAGE_REVERB);
        else select_edit_page(PAGE_FX);
    }

    if (seq_ui_mode) {
        seq_input();
    } else if (arp_enabled) {
        arp_input();
    } else if (cable_view) {
        turns = read_panel_encoder(EN_SELECT);
        if (turns && ui_patch.cable_count) {
            int32_t next = ((int32_t)cable_selected + turns) % (int32_t)ui_patch.cable_count;
            if (next < 0) next += ui_patch.cable_count;
            cable_selected = (uint8_t)next;
            redraw = 1u;
        }
        turns = read_panel_encoder(EN_K1);
        if (turns) {
            int32_t next = ((int32_t)cable_draft_src + turns) % M55_SRC_COUNT;
            if (next < 0) next += M55_SRC_COUNT;
            cable_draft_src = (uint8_t)next; redraw = 1u;
        }
        turns = read_panel_encoder(EN_K2);
        if (turns) {
            int32_t next = ((int32_t)cable_draft_dst + turns) % M55_DST_COUNT;
            if (next < 0) next += M55_DST_COUNT;
            cable_draft_dst = (uint8_t)next; redraw = 1u;
        }
        turns = read_panel_encoder(EN_K3);
        if (turns) {
            int32_t next = ((int32_t)cable_draft_sig + turns) % M55_SIG_COUNT;
            if (next < 0) next += M55_SIG_COUNT;
            cable_draft_sig = (uint8_t)next; redraw = 1u;
        }
        turns = read_panel_encoder(EN_K4);
        if (turns) {
            cable_draft_amount = fclamp(cable_draft_amount + (float)clamp(turns, -32, 32) * 0.02f, -1.0f, 1.0f);
            redraw = 1u;
        }
        if ((buttons & (1u << B_REC)) && !(buttons_prev & (1u << B_REC))) {
            if (ui_patch.cable_count && cable_selected < ui_patch.cable_count) {
                m55_patch_t candidate = ui_patch;
                if (m55_patch_editor_remove_cable(&candidate, cable_selected) == M55_PATCH_EDIT_OK) {
                    commit_ui_patch(&candidate);
                    if (cable_selected >= candidate.cable_count && cable_selected) --cable_selected;
                    text_copy(status_line, sizeof status_line, "CABLE REMOVED");
                }
            } else text_copy(status_line, sizeof status_line, "NO CABLE SELECTED");
            redraw = 1u;
        }
    } else if (monitor_view) {
        turns = read_panel_encoder(EN_K1);
        if (turns) { int32_t next = ((int32_t)monitor_channel + turns) % (int32_t)M55_MONITOR_CHANNELS; if (next < 0) next += M55_MONITOR_CHANNELS; monitor_channel = (uint8_t)next; redraw = 1u; }
        turns = read_panel_encoder(EN_K2);
        if (turns) { monitor_spectrum = (uint8_t)!monitor_spectrum; redraw = 1u; }
        (void)read_panel_encoder(EN_K3); (void)read_panel_encoder(EN_K4);
    } else if (edit_mode && !home_view) {
        /* HOME is navigation only: K1-K4 must not edit behind the overview. */
        static const int roles[4] = { EN_K1, EN_K2, EN_K3, EN_K4 };
        uint8_t i;
        for (i = 0; i < 4u; ++i) {
            turns = read_panel_encoder(roles[i]);
            if (turns) edit_parameter(i, turns);
        }
    } else {
        /* Drain edit encoders while locked so stale detents cannot apply later. */
        (void)read_panel_encoder(EN_K1); (void)read_panel_encoder(EN_K2);
        (void)read_panel_encoder(EN_K3); (void)read_panel_encoder(EN_K4);
    }
    flush_patch_update();
    flush_fx_update();
    seq_tick();
    arp_tick();

    if ((buttons & (1u << B_OCTDN)) && !(buttons_prev & (1u << B_OCTDN)))
        change_octave(-1);
    if ((buttons & (1u << B_OCTUP)) && !(buttons_prev & (1u << B_OCTUP)))
        change_octave(1);
    if ((buttons & (1u << B_HOME)) && !(buttons_prev & (1u << B_HOME))) {
        if (save_mode) { save_mode = 0u; save_mode_deadline_ms = 0u; text_copy(status_line, sizeof status_line, "SAVE CANCELLED"); redraw = 1u; }
        else {
        cable_view = 0u;
        monitor_view = 0u;
        home_view = (uint8_t)!home_view;
        if (home_view) {
            home_selected_module = edit_page < PAGE_COUNT ? edit_page : 0u;
            text_copy(status_line, sizeof status_line, "PATCH OVERVIEW");
        } else {
            text_copy(status_line, sizeof status_line, "MODULE VIEW");
        }
        redraw = 1u;
        }
    }
    if ((buttons & (1u << B_SAVE)) && !(buttons_prev & (1u << B_SAVE)))
        save_current();
    if (save_mode && (int32_t)(plat_ms() - save_mode_deadline_ms) >= 0) {
        save_mode = 0u;
        save_mode_deadline_ms = 0u;
        text_copy(status_line, sizeof status_line, "SAVE TIMEOUT");
        redraw = 1u;
    }
    if ((buttons & (1u << B_PLAY)) && !(buttons_prev & (1u << B_PLAY))) {
        if (seq_playing) {
            seq_stop();
            text_copy(status_line, sizeof status_line, "SEQ STOP");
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

static void parameter_label_value(uint8_t page, uint8_t knob, char *label, char *value)
{
    const m55_patch_t *p = &ui_patch;
    const uint8_t vco = page <= PAGE_VCO3 ? page : 0u;
    static const char *const wave_names[4] = { "SINE", "TRI", "SAW", "SQUARE" };
    switch (page) {
    case PAGE_VCO1: case PAGE_VCO2: case PAGE_VCO3:
        if (knob == 0u) { text_copy(label, 8, "WAVE"); text_copy(value, 16, wave_names[(unsigned)p->vco_wave[vco] < 4u ? p->vco_wave[vco] : 0u]); }
        else if (knob == 1u) { text_copy(label, 8, "FREQ"); value_text(p->vco_base_hz[vco], 0, value); }
        else if (knob == 2u) { text_copy(label, 8, "P WIDTH"); value_text(p->vco_pw[vco], 2, value); }
        else { text_copy(label, 8, "FM INDEX"); value_text(p->vco_fm_index[vco], 2, value); }
        break;
    case PAGE_MIX:
        text_copy(label, 8, knob == 3u ? "NOISE" : knob == 0u ? "VCO 1" : knob == 1u ? "VCO 2" : "VCO 3");
        value_text(knob == 3u ? p->noise_mix : p->mix[knob], 2, value);
        break;
    case PAGE_VCF:
        if (knob == 0u) { text_copy(label, 8, "CUTOFF"); value_text(p->vcf_cutoff_hz, 0, value); }
        else if (knob == 1u) { text_copy(label, 8, "RESON"); value_text(p->vcf_resonance, 2, value); }
        else { text_copy(label, 8, "RESERVED"); text_copy(value, 16, "--"); }
        break;
    case PAGE_EG:
        if (knob == 0u) { text_copy(label, 8, "ATTACK"); value_text(p->env_attack_s * 1000.0f, 0, value); }
        else if (knob == 1u) { text_copy(label, 8, "DECAY"); value_text(p->env_decay_s * 1000.0f, 0, value); }
        else if (knob == 2u) { text_copy(label, 8, "SUSTAIN"); value_text(p->env_sustain, 2, value); }
        else { text_copy(label, 8, "RELEASE"); value_text(p->env_release_s * 1000.0f, 0, value); }
        break;
    case PAGE_EG_A:
    case PAGE_EG_B: {
        const m55_911_params_t *eg = page == PAGE_EG_A ? &p->eg_a_params : &p->eg_b_params;
        if (knob == 0u) { text_copy(label, 8, "ATTACK"); value_text(eg->attack_s * 1000.0f, 0, value); }
        else if (knob == 1u) { text_copy(label, 8, "DECAY"); value_text(eg->decay_s * 1000.0f, 0, value); }
        else if (knob == 2u) { text_copy(label, 8, "SUSTAIN"); value_text(eg->sustain, 2, value); }
        else { text_copy(label, 8, "RELEASE"); value_text(eg->release_s * 1000.0f, 0, value); }
        break;
    }
    case PAGE_FX:
        if (knob == 0u) { text_copy(label, 8, "DRIVE"); value_text(ui_aux.fx.drive, 2, value); }
        else if (knob == 1u) { text_copy(label, 8, "DLY MIX"); value_text(ui_aux.fx.delay_mix, 2, value); }
        else if (knob == 2u) { text_copy(label, 8, "DLY MS"); value_text(ui_aux.fx.delay_time * 1000.0f, 0, value); }
        else { text_copy(label, 8, "FEEDBACK"); value_text(ui_aux.fx.delay_feedback, 2, value); }
        break;
        case PAGE_REVERB:
        if (knob == 0u) { text_copy(label, 8, "REV MIX"); value_text(ui_aux.fx.reverb_mix, 2, value); }
        else if (knob == 1u) { text_copy(label, 8, "DECAY S"); value_text(ui_aux.fx.reverb_decay, 2, value); }
        else { text_copy(label, 8, "--"); text_copy(value, 16, "N/A"); }
        break;
case PAGE_LFO:
        if (knob == 0u) { text_copy(label, 8, "WAVE"); text_copy(value, 16, wave_names[p->lfo_wave & 3u]); }
        else if (knob == 1u) { text_copy(label, 8, "RATE"); value_text(p->lfo_rate_hz, 2, value); }
        else if (knob == 2u) { text_copy(label, 8, "PMD"); value_text(p->lfo_pitch, 2, value); }
        else { text_copy(label, 8, "AMD"); value_text(p->lfo_amp, 2, value); }
        break;
    case PAGE_952: {
        static const char *const modes[3] = { "OFF", "MONO", "DUO" };
        static const char *const prios[3] = { "LOW", "HIGH", "LAST" };
        static const char *const rules[3] = { "NONE", "ANY NEW", "EXTREME" };
        if (knob == 0u) { text_copy(label, 8, "MODE"); text_copy(value, 16, modes[(unsigned)p->m55_952_mode % 3u]); }
        else if (knob == 1u) { text_copy(label, 8, "PRIO"); text_copy(value, 16, prios[(unsigned)p->m55_952_priority % 3u]); }
        else if (knob == 2u) { text_copy(label, 8, "RETRIG"); text_copy(value, 16, rules[(unsigned)p->m55_952_retrig_rule % 3u]); }
        else { text_copy(label, 8, "--"); text_copy(value, 16, "--"); }
        break;
    }
    default:
        if (knob == 0u) { text_copy(label, 8, "CURVE"); text_copy(value, 16, p->vca_exponential ? "EXP" : "LINEAR"); }
        else if (knob == 1u) { text_copy(label, 8, "VCA"); value_text(p->vca_base_gain, 2, value); }
        else if (knob == 2u) { text_copy(label, 8, "GLIDE MS"); value_text(p->glide_s * 1000.0f, 0, value); }
        else { text_copy(label, 8, "MASTER"); value_text(p->master_gain, 2, value); }
        break;
    }
}

/* One of the four knob boxes, laid out like the strip in web/lcd.js. */
static void draw_parameter(uint8_t knob)
{
    char label[8] = "", value[16] = "";
    const int32_t x = (int32_t)knob * 60 + 1;
    const uint16_t edge = edit_mode ? C_HI : C_DIM;
    parameter_label_value(edit_page, knob, label, value);
    cv_rect(x, 166, 58, 56, edge);
    cv_rect(x + 1, 167, 56, 54, C_BLACK);
    cv_text(x + 4, 170, &FONT_XS, label[0] ? label : "-", C_GRAY);
    cv_text(x + 4, 194, value[5] ? &FONT_XS : &FONT_B, value, C_WHITE);
}

static void draw_seq(void)
{
    char line[24];
    const m55_seq_config_t *seq = &ui_aux.seq;
    const m55_seq_pattern_t *pat = &seq->patterns[seq->pattern];
    if (seq->kind == M55_SEQ_960) {
        const m55_s960_config_t *s = &ui_aux.s960;
        static const char *const stage_names[3] = { "N", "S", "T" };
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
            cv_text(8, 208, &FONT_XS, "N NORMAL  S SKIP  T STOP", C_GRAY);
            cv_text(8, 224, &FONT_XS, "ALGO ROW SELECT STAGE K1 CV K2 MODE K3 RANGE K4 CHAIN", C_GRAY);
            for (i = 0; i < 8u; ++i) {
                const uint32_t x = 8u + (uint32_t)i * 28u;
                cv_text(x, 198, &FONT_XS, stage_names[s->stage[i] < 3u ? s->stage[i] : 0u],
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
                cv_text(x + 18u, y, &FONT_B, pat->steps[i].gate ? (pat->steps[i].accent ? "A" : "O") : "-", i == seq_cursor ? C_HI : C_WHITE);
            }
        }
        cv_text(8, 207, &FONT_XS, seq_recording ? "REC ON" : "REC OFF", seq_recording ? C_HI : C_GRAY);
        cv_text(80, 207, &FONT_XS, seq_playing ? "PLAYING" : "STOPPED", seq_playing ? C_HI : C_GRAY);
        cv_text(8, 224, &FONT_XS, "ALGO PAT  SELECT STEP  SEL SETTINGS", C_GRAY);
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
        cv_text(8, 224, &FONT_XS, "ALGO MODE SELECT OCT K1 LATCH SEL SET", C_GRAY);
    }
    cv_blit(0, 0);
}

static uint8_t home_cable_touches_module(const m55_cable_t *c, uint8_t module)
{
    uint8_t source_match = 0u, destination_match = 0u;
    switch (c->src) {
    case M55_SRC_VCO1_OUT: source_match = (uint8_t)(module == PAGE_VCO1); break;
    case M55_SRC_VCO2_OUT: source_match = (uint8_t)(module == PAGE_VCO2); break;
    case M55_SRC_VCO3_OUT: source_match = (uint8_t)(module == PAGE_VCO3); break;
    case M55_SRC_LFO_OUT: source_match = (uint8_t)(module == PAGE_LFO); break;
    case M55_SRC_EG1_OUT: source_match = (uint8_t)(module == PAGE_EG_A || module == PAGE_EG); break;
    case M55_SRC_EG2_OUT: source_match = (uint8_t)(module == PAGE_EG_B); break;
    case M55_SRC_NOISE: source_match = (uint8_t)(module == PAGE_MIX); break;
    case M55_SRC_VCF_OUT: source_match = (uint8_t)(module == PAGE_VCF); break;
    default: break;
    }
    switch (c->dst) {
    case M55_DST_VCO1_1V_OCT: case M55_DST_VCO1_LIN_FM: case M55_DST_VCO1_PWM:
        destination_match = (uint8_t)(module == PAGE_VCO1); break;
    case M55_DST_VCO2_1V_OCT: case M55_DST_VCO2_LIN_FM: case M55_DST_VCO2_PWM: case M55_DST_VCO2_SYNC:
        destination_match = (uint8_t)(module == PAGE_VCO2); break;
    case M55_DST_VCO3_1V_OCT: case M55_DST_VCO3_LIN_FM: case M55_DST_VCO3_PWM: case M55_DST_VCO3_SYNC:
        destination_match = (uint8_t)(module == PAGE_VCO3); break;
    case M55_DST_VCF_CUTOFF: destination_match = (uint8_t)(module == PAGE_VCF); break;
    case M55_DST_VCA_GAIN: destination_match = (uint8_t)(module == PAGE_VCA); break;
    case M55_DST_LFO_RATE: destination_match = (uint8_t)(module == PAGE_LFO); break;
    default: break;
    }
    return (uint8_t)(source_match || destination_match);
}

static uint8_t home_module_active(uint8_t module)
{
    uint8_t i;
    uint8_t cable_active = 0u;
    for (i = 0u; i < ui_patch.cable_count && i < M55_MAX_CABLES; ++i) {
        const m55_cable_t *c = &ui_patch.cables[i];
        if (c->enabled && c->amount != 0.0f && home_cable_touches_module(c, module))
            cable_active = 1u;
    }
    switch (module) {
    case PAGE_VCO1: return (uint8_t)(ui_patch.mix[0] > 0.001f || cable_active);
    case PAGE_VCO2: return (uint8_t)(ui_patch.mix[1] > 0.001f || cable_active);
    case PAGE_VCO3: return (uint8_t)(ui_patch.mix[2] > 0.001f || cable_active);
    case PAGE_MIX: return (uint8_t)(ui_patch.mix[0] > 0.001f || ui_patch.mix[1] > 0.001f ||
                                    ui_patch.mix[2] > 0.001f || ui_patch.noise_mix > 0.001f || cable_active);
    case PAGE_VCF: return 1u;
    case PAGE_EG: return (uint8_t)(ui_patch.env_model == M55_ENV_MODEL_LEGACY_ADSR || cable_active);
    case PAGE_EG_A: return (uint8_t)(ui_patch.env_model == M55_ENV_MODEL_911_DUAL || cable_active);
    case PAGE_EG_B: return (uint8_t)(ui_patch.env_model == M55_ENV_MODEL_911_DUAL || cable_active);
    case PAGE_LFO: return (uint8_t)(ui_patch.lfo_pitch > 0.001f || ui_patch.lfo_amp > 0.001f || cable_active);
    case PAGE_VCA: return 1u;
    case PAGE_FX: return (uint8_t)(ui_aux.fx.drive > 0.001f || ui_aux.fx.delay_mix > 0.001f);
    case PAGE_REVERB: return (uint8_t)(ui_aux.fx.reverb_mix > 0.001f);
    case PAGE_952: return (uint8_t)(ui_patch.m55_952_mode != M55_952_OFF);
    default: return 0u;
    }
}

static void draw_home(void)
{
    static const char *const modules[PAGE_COUNT] = {
        "VCO 1", "VCO 2", "VCO 3", "MIX", "VCF", "EG LEG",
        "EG-A", "EG-B", "LFO", "VCA", "FX", "REVERB", "952"
    };
    char line[24];
    uint8_t i;
    cv_begin(240, 240, C_BLACK);
    cv_rect(0, 0, 240, 24, C_LINE);
    int_text((int32_t)preset_index + 1, line);
    cv_text(5, 3, &FONT_B, line, C_WHITE);
    cv_text(27, 3, &FONT_B, PRESET_NAMES[preset_index], C_HI);
    cv_text(190, 3, &FONT_XS, "HOME", C_WHITE);
    cv_text(8, 29, &FONT_XS, "MODEL 55  /  PATCH MODULES", C_GRAY);

    /* Compact module overview: active state is derived from the current patch,
     * while selection is shown independently with a bright outer frame. */
    for (i = 0u; i < PAGE_COUNT; ++i) {
        const uint32_t col = (uint32_t)(i % 3u);
        const uint32_t row = (uint32_t)(i / 3u);
        const uint32_t x = 6u + col * 78u;
        const uint32_t y = 48u + row * 32u;
        const uint8_t active = home_module_active(i);
        const uint16_t edge = i == home_selected_module ? C_HI : (active ? C_HI : C_LINE);
        const uint16_t ink = active ? C_WHITE : C_DIM;
        cv_rect(x, y, 72u, 26u, edge);
        cv_rect(x + 1u, y + 1u, 70u, 24u, active ? C_LINE : C_BLACK);
        cv_text(x + 5u, y + 3u, &FONT_XS, modules[i], ink);
        cv_text(x + 5u, y + 15u, &FONT_XS, active ? "ACTIVE" : "IDLE", active ? C_HI : C_DIM);
    }
    cv_rect(6, 190, 228, 1, C_LINE);
    cv_text(8, 197, &FONT_XS, "CPU", C_GRAY);
    int_text((int32_t)plat_cpu_pct(), line);
    cv_text(34, 195, &FONT_B, line, C_WHITE);
    cv_text(58, 197, &FONT_XS, "%", C_GRAY);
    cv_text(92, 197, &FONT_XS, ui_patch.poly_mode ? "POLY" : "MONO", C_WHITE);
    if (ui_patch.m55_952_mode == M55_952_DUO)
        cv_text(146, 197, &FONT_XS, "DUO", C_HI);
    else if (ui_patch.m55_952_mode == M55_952_MONO_RETRIG)
        cv_text(146, 197, &FONT_XS, "RETRIG", C_HI);
    cv_text(8, 220, &FONT_XS, "SEL MODULE  LFO MONITOR  EDIT", C_GRAY);
    cv_blit(0, 0);
}

static void draw_cable_editor(void)
{
    static const char *const source_names[M55_SRC_COUNT] = {
        "VCO1", "VCO2", "VCO3", "LFO", "EG-A", "NOISE",
        "VCF", "TRIG1", "EXT1", "EXT2", "EG-B"
    };
    static const char *const destination_names[M55_DST_COUNT] = {
        "VCO1 PITCH", "VCO1 FM", "VCO2 PITCH", "VCO2 FM",
        "VCO3 PITCH", "VCF CUTOFF", "VCA GAIN", "LFO RATE",
        "VCO1 PWM", "VCO2 PWM", "VCO3 PWM", "VCO3 FM",
        "VCO2 SYNC", "VCO3 SYNC"
    };
    static const char *const signal_names[M55_SIG_COUNT] = { "AUDIO", "CV", "GATE", "TRIG" };
    char line[24];
    uint8_t i;
    const uint8_t first = (uint8_t)((cable_selected / 4u) * 4u);
    cv_begin(240, 240, C_BLACK);
    cv_rect(0, 0, 240, 24, C_LINE);
    cv_text(6, 3, &FONT_B, "EDIT / PATCH CABLES", C_WHITE);
    cv_text(8, 29, &FONT_XS, "STORED CABLES", C_GRAY);
    for (i = first; i < ui_patch.cable_count && i < M55_MAX_CABLES && i < (uint8_t)(first + 4u); ++i) {
        const m55_cable_t *c = &ui_patch.cables[i];
        const uint32_t y = 48u + (uint32_t)(i - first) * 24u;
        const uint16_t color = i == cable_selected ? C_HI : (c->enabled ? C_WHITE : C_DIM);
        int_text((int32_t)i + 1, line);
        cv_text(8, y, &FONT_XS, line, color);
        cv_text(25, y, &FONT_XS,
                c->src < M55_SRC_COUNT ? source_names[c->src] : "INVALID", color);
        cv_text(78, y, &FONT_XS, ">", C_GRAY);
        cv_text(91, y, &FONT_XS,
                c->dst < M55_DST_COUNT ? destination_names[c->dst] : "INVALID", color);
        cv_text(185, y, &FONT_XS, c->enabled ? "ON" : "OFF", color);
    }
    if (ui_patch.cable_count == 0u)
        cv_text(8, 51, &FONT_XS, "NO STORED CABLES", C_DIM);
    cv_rect(6, 145, 228, 1, C_LINE);
    cv_text(8, 151, &FONT_XS, cable_replace_mode ? "REROUTE SELECTED" : "NEW / ROUTE", C_HI);
    cv_text(8, 169, &FONT_XS, "K1 SOURCE", C_GRAY);
    cv_text(82, 169, &FONT_XS, source_names[cable_draft_src % M55_SRC_COUNT], C_WHITE);
    cv_text(8, 185, &FONT_XS, "K2 DEST", C_GRAY);
    cv_text(82, 185, &FONT_XS, destination_names[cable_draft_dst % M55_DST_COUNT], C_WHITE);
    cv_text(8, 201, &FONT_XS, "K3 TYPE", C_GRAY);
    cv_text(82, 201, &FONT_XS, signal_names[cable_draft_sig % M55_SIG_COUNT], C_WHITE);
    value_text(cable_draft_amount, 2u, line);
    cv_text(150, 201, &FONT_XS, "K4", C_GRAY);
    cv_text(174, 201, &FONT_XS, line, C_WHITE);
    cv_text(8, 222, &FONT_XS, "SEL ADD  REC DEL  GLO ROUTE  HOME EXIT", C_GRAY);
    cv_blit(0, 0);
}

static float monitor_sqrt(float value)
{
    if (!(value > 0.0f)) return 0.0f;
    float estimate = value > 1.0f ? value : 1.0f;
    for (uint8_t iteration = 0u; iteration < 6u; ++iteration)
        estimate = 0.5f * (estimate + value / estimate);
    return estimate;
}

static void draw_monitor(void)
{
    static const char *const names[M55_MONITOR_CHANNELS] = {"VCO 1", "VCO 2", "VCO 3", "MIX", "VCF", "VCA", "OUTPUT"};
    float samples[M55_MONITOR_SAMPLES];
    float rms, peak;
    uint8_t count, write, i;
    char line[24];
    const uint32_t irq = plat_lock();
    count = engine.monitor_count; write = engine.monitor_write;
    memcpy(samples, engine.monitor_samples[monitor_channel], sizeof samples);
    rms = monitor_sqrt(engine.monitor_rms[monitor_channel]); peak = engine.monitor_peak[monitor_channel];
    plat_unlock(irq);
    cv_begin(240, 240, C_BLACK);
    cv_rect(0, 0, 240, 24, C_LINE);
    cv_text(6, 3, &FONT_B, "EDIT / MONITOR", C_WHITE);
    cv_text(8, 31, &FONT_B, names[monitor_channel], C_HI);
    cv_text(8, 49, &FONT_XS, monitor_spectrum ? "SPECTRUM - APPROX. BANDS" : "LIVE DSP WAVEFORM", C_GRAY);
    cv_rect(8, 69, 224, 112, C_LINE);
    cv_line(8, 125, 232, 125, C_DIM);
    if (!monitor_spectrum) {
        for (i = 1u; i < M55_MONITOR_SAMPLES; ++i) {
            const uint8_t a = (uint8_t)((write + i - 1u) % M55_MONITOR_SAMPLES);
            const uint8_t b = (uint8_t)((write + i) % M55_MONITOR_SAMPLES);
            const int32_t x1 = 10 + (int32_t)(i - 1u) * 220 / 63;
            const int32_t x2 = 10 + (int32_t)i * 220 / 63;
            const int32_t y1 = 125 - (int32_t)(fclamp(samples[a], -1.0f, 1.0f) * 48.0f);
            const int32_t y2 = 125 - (int32_t)(fclamp(samples[b], -1.0f, 1.0f) * 48.0f);
            cv_line(x1, y1, x2, y2, C_HI);
        }
    } else {
        /* Eight Goertzel bins, calculated on the UI thread. Coefficients
         * are constants so the FM-1 target needs no trig/double math helpers. */
        static const float coeff[8] = {
            1.99036945f, 1.96157056f, 1.91388067f, 1.84775907f,
            1.76384253f, 1.66293922f, 1.54602091f, 1.41421356f
        };
        for (i = 0u; i < 8u; ++i) {
            float s1 = 0.0f, s2 = 0.0f;
            for (uint8_t n = 0u; n < M55_MONITOR_SAMPLES; ++n) {
                const float sample = samples[(write + n) % M55_MONITOR_SAMPLES];
                const float s0 = sample + coeff[i] * s1 - s2;
                s2 = s1;
                s1 = s0;
            }
            {
                const float power = fclamp(s1 * s1 + s2 * s2 - coeff[i] * s1 * s2, 0.0f, 4096.0f);
                const float magnitude = monitor_sqrt(power) / 32.0f;
                const int32_t height = (int32_t)(fclamp(magnitude, 0.0f, 1.0f) * 82.0f);
                const int32_t x = 17 + (int32_t)i * 27;
                cv_rect((uint32_t)x, (uint32_t)(167 - height), 17u, (uint32_t)height, C_HI);
            }
        }
    }
    cv_text(8, 190, &FONT_XS, "RMS", C_GRAY); value_text(rms, 2u, line); cv_text(43, 190, &FONT_XS, line, C_WHITE);
    cv_text(112, 190, &FONT_XS, "PEAK", C_GRAY); value_text(peak, 2u, line); cv_text(151, 190, &FONT_XS, line, C_WHITE);
    cv_text(8, 207, &FONT_XS, "K1 SIGNAL  K2 WAVE/SPEC", C_GRAY);
    cv_text(8, 222, &FONT_XS, "LFO BACK TO HOME", C_DIM);
    if (count < M55_MONITOR_SAMPLES) cv_text(177, 31, &FONT_XS, "FILLING", C_DIM);
    cv_blit(0, 0);
}

static void draw(void)
{
    char line[24];
    if (monitor_view) { draw_monitor(); return; }
    if (seq_ui_mode) { draw_seq(); return; }
    if (arp_enabled) { draw_arp(); return; }
    if (cable_view) { draw_cable_editor(); return; }
    if (home_view) { draw_home(); return; }
    cv_begin(240, 240, C_BLACK);
    /* top bar: preset number and name */
    cv_rect(0, 0, 240, 24, C_LINE);
    int_text((int32_t)preset_index + 1, line);
    cv_text(4, 3, &FONT_B, line, C_WHITE);
    cv_text(32, 3, &FONT_B, PRESET_NAMES[preset_index], C_HI);
    cv_text(8, 34, &FONT_XS, status_line, C_GRAY);
    cv_text(8, 56, &FONT_B, PAGE_NAMES[edit_page], C_HI);
    cv_text(164, 58, &FONT_XS, edit_mode ? "EDIT ON" : "EDIT OFF", edit_mode ? C_HI : C_DIM);
    /* rows 80..118 stay free for the module diagram */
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
    cv_text(4, 224, &FONT_XS, "M55 POCKET", C_GRAY);
    cv_text(196, 224, &FONT_XS, ui_patch.poly_mode ? "POLY" : "MONO", C_WHITE);
    cv_blit(0, 0);
}

void app_frame(void)
{
    static uint32_t last_cpu = 0xFFFFFFFFu, last_xruns = 0xFFFFFFFFu;
    const uint32_t cpu = plat_cpu_pct(), xruns = plat_xruns();
    if (cpu != last_cpu || xruns != last_xruns) {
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
int app_expect(const char *what, int *got)
{
    /* Host-only injection exercises the real app epoch handler without
     * compiling fm1-base's USB-host mode or changing the device configuration.
     * The platform snapshot is restored so the synthetic epoch cannot leak
     * into subsequent simulator frames. */
    if (!strcmp(what, "usb_epoch_injected_note")) {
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
    else if (!strcmp(what, "save_mode"))
        *got = save_mode;
    else if (!strcmp(what, "edit_mode"))
        *got = edit_mode;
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
        *got = ui_aux.seq.kind;
    else if (!strcmp(what, "s960_running"))
        *got = seq_playing && ui_aux.seq.kind == M55_SEQ_960;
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
        *got = ui_aux.s960.stage[s960_cursor];
    else if (!strcmp(what, "s960_chain"))
        *got = ui_aux.s960.chain;
    else if (!strcmp(what, "s960_root"))
        *got = ui_aux.s960.root;
    else if (!strcmp(what, "s960_clock_x100"))
        *got = (int)(ui_aux.s960.clock * 100.0f + 0.5f);
    else if (!strcmp(what, "s960_row3_time"))
        *got = ui_aux.s960.row3_time;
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
