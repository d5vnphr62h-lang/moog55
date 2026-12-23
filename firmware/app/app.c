/* M55 Pocket's first fm1-base application slice.
 * The M55 renderer remains canonical in ../../engine-c and is synchronized at build time. */
#include "app.h"
#include "m55_dsp.h"
#include "factory_patches.h"
#include "factory_aux.h"
#include "user_patches.h"
#include "touch.h"
#include <string.h>

#define M55_PRESET_SLOT_COUNT (M55_TOTAL_BUILTIN_PATCHES + M55_USER_PATCH_COUNT)
#define M55_USER_PRESET_FIRST M55_TOTAL_BUILTIN_PATCHES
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
static float render_buffer[APP_BLOCK] PLAT_POOL;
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
static uint8_t user_save_ok;
static uint8_t user_load_ok;
static uint8_t candidate_default_active;
static uint8_t seq_ui_mode;
static uint8_t seq_toggle_count;
static uint8_t seq_settings_page;
static uint8_t seq_recording;
static uint8_t seq_playing;
static uint8_t seq_cursor;
static uint8_t seq_play_step;
static uint8_t seq_gate_active;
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

static int owner_any(uint8_t note)
{
    uint32_t i;
    for (i = 0; i < OWNER_BYTES; ++i)
        if (note_owners[note][i]) return 1;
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

static int queue_note(uint8_t note, uint8_t velocity, int on)
{
    m55_event_t event;
    memset(&event, 0, sizeof event);
    event.type = on ? M55_EVT_NOTE_ON : M55_EVT_NOTE_OFF;
    event.note = note;
    event.velocity = on ? velocity : 0u;
    if (m55_engine_push_event(&engine, event))
        return 1;
    /* A full queue must not silently lose a release and leave a gated voice. */
    request_audio_panic();
    return 0;
}

/* Idempotent ownership: one engine gate per pitch, regardless of overlapping sources. */
static int owner_change(uint8_t note, uint8_t source, int on, uint8_t velocity)
{
    const int before = owner_any(note);
    const uint8_t byte = (uint8_t)(source >> 3);
    const uint8_t bit = (uint8_t)(1u << (source & 7u));
    if (byte >= OWNER_BYTES) return 0;
    if (on) {
        if (note_owners[note][byte] & bit) return 1; /* duplicate Note On from same source */
        owner_set(note, source, 1);
    } else {
        if (!(note_owners[note][byte] & bit)) return 1;
        owner_set(note, source, 0);
    }
    const int after = owner_any(note);
    if (!before && after) {
        if (!queue_note(note, velocity ? velocity : 100u, 1)) {
            owner_set(note, source, 0);
            return 0;
        }
        last_note = note;
        last_velocity = velocity ? velocity : 100u;
    } else if (before && !after) {
        if (!queue_note(note, 0u, 0)) return 0;
        if (last_note == note) last_note = -1;
    }
    return 1;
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

/* Mirror note ownership to external MIDI too: one source releasing a shared
 * pitch must not send Note Off while another local source still owns it. */
static void send_owned_key_midi(uint8_t note, uint8_t source, uint8_t velocity, int on)
{
    const uint8_t byte = (uint8_t)(source >> 3);
    const uint8_t bit = (uint8_t)(1u << (source & 7u));
    const int before = midi_output_any(note);
    if (byte >= OWNER_BYTES) return;
    if (on) midi_output_owners[note][byte] |= bit;
    else midi_output_owners[note][byte] &= (uint8_t)~bit;
    {
        const int after = midi_output_any(note);
        if (!before && after) send_key_midi_raw(note, velocity ? velocity : 100u, 1);
        else if (before && !after) send_key_midi_raw(note, 0u, 0);
    }
}

/* Panic must release notes already sent from the physical keyboard to GarageBand
 * as well as release the internal M55 voices. Duplicate Note Offs are harmless. */
static void release_local_key_outputs(uint32_t held_keys)
{
    uint32_t k;
    for (k = 0; k < NKEYS; ++k)
        if (held_keys & (1u << k))
            send_owned_key_midi(key_note[k], (uint8_t)(OWNER_LOCAL_BASE + k), 0u, 0);
}

static void panic_audio_thread(void)
{
    uint32_t i;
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
    PAGE_VCF, PAGE_EG, PAGE_LFO, PAGE_VCA, PAGE_FX, PAGE_REVERB, PAGE_COUNT
};

static const char *const PAGE_NAMES[PAGE_COUNT] = {
    "VCO 1", "VCO 2", "VCO 3", "MIX", "VCF", "ENVELOPE", "LFO", "VCA / OUT", "FX", "REVERB"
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
    if (patch_pending && m55_engine_try_set_patch(&engine, &ui_patch))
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
        switch (knob) {
        case 0: p.env_attack_s = adjust_relative(p.env_attack_s, turns, 0.001f, 10.0f); break;
        case 1: p.env_decay_s = adjust_relative(p.env_decay_s, turns, 0.001f, 10.0f); break;
        case 2: p.env_sustain = fclamp(p.env_sustain + (float)clamp(turns, -32, 32) * 0.02f, 0.0f, 1.0f); break;
        case 3: p.env_release_s = adjust_relative(p.env_release_s, turns, 0.001f, 10.0f); break;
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
    }
    commit_ui_patch(&p);
}

static void select_edit_page(uint8_t page)
{
    edit_page = (uint8_t)(page % PAGE_COUNT);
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
    seq_playing = 0u;
    seq_recording = 0u;
    redraw = 1u;
}

static void seq_start(void)
{
    if (arp_enabled) arp_stop();
    if (ui_aux.seq.kind == M55_SEQ_960) {
        text_copy(status_line, sizeof status_line, "960 NOT PORTED");
        redraw = 1u;
        return;
    }
    seq_playing = 1u;
    seq_play_step = 0u;
    seq_cursor = 0u;
    seq_next_tick = seq_clock_ticks() + 480000u; /* 20 ms count-in */
    seq_gate_active = 0u;
    text_copy(status_line, sizeof status_line, "PATTERN PLAY");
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

static void seq_input(void)
{
    int32_t turns;
    m55_seq_config_t *seq = &ui_aux.seq;
    m55_seq_pattern_t *pattern;
    turns = plat_enc(EN_ALGO);
    if (turns) {
        int32_t next = ((int32_t)seq->pattern + turns) % (int32_t)M55_SEQ_PATTERN_COUNT;
        if (next < 0) next += M55_SEQ_PATTERN_COUNT;
        seq->pattern = (uint8_t)next;
        seq_cursor = 0u;
        redraw = 1u;
    }
    pattern = &seq->patterns[seq->pattern];
    turns = plat_enc(EN_SELECT);
    if (turns) {
        int32_t next = clamp((int32_t)seq_cursor + turns, 0, 15);
        seq_cursor = (uint8_t)next;
        redraw = 1u;
    }
    if (seq_settings_page) {
        turns = plat_enc(EN_K1);
        if (turns) seq->bpm = (uint16_t)clamp((int32_t)seq->bpm + turns, 30, 300);
        turns = plat_enc(EN_K2);
        if (turns) {
            int32_t rate = clamp((int32_t)seq->rate + turns, 0, 2);
            seq->rate = (uint8_t)rate;
        }
        turns = plat_enc(EN_K3);
        if (turns) seq->gate_percent = (uint8_t)clamp((int32_t)seq->gate_percent + turns, 20, 100);
        turns = plat_enc(EN_K4);
        if (turns) seq->swing_percent = (uint8_t)clamp((int32_t)seq->swing_percent + turns, 50, 75);
    } else {
        m55_seq_step_t *step = &pattern->steps[seq_cursor];
        turns = plat_enc(EN_K1);
        if (turns) {
            step->note = (uint8_t)clamp((int32_t)step->note + turns, 24, 96);
            if (pattern->length <= seq_cursor) pattern->length = (uint8_t)(seq_cursor + 1u);
        }
        turns = plat_enc(EN_K2);
        if (turns) {
            step->gate = (uint8_t)!step->gate;
            if (step->gate && pattern->length <= seq_cursor) pattern->length = (uint8_t)(seq_cursor + 1u);
        }
        turns = plat_enc(EN_K3);
        if (turns) step->accent = (uint8_t)!step->accent;
        turns = plat_enc(EN_K4);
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
    turns = plat_enc(EN_ALGO);
    if (turns) {
        int32_t next = ((int32_t)ui_aux.arp.mode + turns) % M55_ARP_MODE_COUNT;
        if (next < 0) next += M55_ARP_MODE_COUNT;
        ui_aux.arp.mode = (uint8_t)next;
    }
    turns = plat_enc(EN_SELECT);
    if (turns) ui_aux.arp.octaves = (uint8_t)clamp((int32_t)ui_aux.arp.octaves + turns, 1, 4);
    if (arp_settings_page) {
        turns = plat_enc(EN_K1);
        if (turns) ui_aux.arp.bpm = (uint16_t)clamp((int32_t)ui_aux.arp.bpm + turns, 30, 300);
        turns = plat_enc(EN_K2);
        if (turns) ui_aux.arp.rate = (uint8_t)clamp((int32_t)ui_aux.arp.rate + turns, 0, 2);
        turns = plat_enc(EN_K3);
        if (turns) ui_aux.arp.gate_percent = (uint8_t)clamp((int32_t)ui_aux.arp.gate_percent + turns, 20, 100);
        turns = plat_enc(EN_K4);
        if (turns) ui_aux.arp.swing_percent = (uint8_t)clamp((int32_t)ui_aux.arp.swing_percent + turns, 50, 75);
    } else {
        /* K1 toggles latch; K2–K4 are reserved for later arp macros. */
        turns = plat_enc(EN_K1);
        if (turns) arp_set_latch((uint8_t)!ui_aux.arp.latch);
        (void)plat_enc(EN_K2); (void)plat_enc(EN_K3); (void)plat_enc(EN_K4);
    }
    (void)modes;
    if (preset_index == M55_INIT_PATCH_INDEX) base_aux = ui_aux;
    redraw = 1u;
}

/* Candidate presets 14/15 are native fallback defaults for empty USER 1/2.
 * A valid persisted user record always takes precedence. These defaults are not
 * written to flash until the owner explicitly presses SAVE. */
static int candidate_user_seed(uint8_t slot, m55_patch_t *p, m55_patch_aux_t *aux)
{
    if (!p || !aux || slot > 1u) return 0;
    *p = base_patch;
    *aux = base_aux;
    p->poly_mode = false; /* target remains mono pending PI32v2 timing evidence */
    p->master_gain = 0.75f;
    p->vca_exponential = false;
    p->vca_base_gain = 0.8f;
    p->glide_s = 0.0f;
    p->lfo_rate_hz = 4.0f;
    p->lfo_wave = 0u;
    p->lfo_pitch = 0.0f;
    p->lfo_amp = 0.0f;
    p->vco_fm_index[0] = p->vco_fm_index[1] = p->vco_fm_index[2] = 0.0f;
    p->mix[0] = p->mix[1] = p->mix[2] = 1.0f;
    p->noise_mix = slot == 1u ? 0.02f : 0.0f;
    p->noise_mode = slot == 1u ? M55_NOISE_PINK : M55_NOISE_WHITE;
    p->vcf_cutoff_hz = slot == 1u ? 420.0f : 280.0f;
    p->vcf_resonance = slot == 1u ? 0.25f : 0.42f;
    p->env_attack_s = slot == 1u ? 0.14f : 0.004f;
    p->env_decay_s = slot == 1u ? 0.45f : 0.14f;
    p->env_sustain = slot == 1u ? 0.85f : 0.0f;
    p->env_release_s = slot == 1u ? 0.75f : 0.08f;
    if (slot == 0u) {
        text_copy(p->name, sizeof p->name, "I FEEL LOVE");
        p->vco_wave[0] = M55_WAVE_SAW; p->vco_wave[1] = M55_WAVE_RECT; p->vco_wave[2] = M55_WAVE_SAW;
        p->vco_base_hz[0] = 220.0f; p->vco_base_hz[1] = 440.0f; p->vco_base_hz[2] = 440.0f;
        p->vco_fine_cents[0] = 0.0f; p->vco_fine_cents[1] = 6.0f; p->vco_fine_cents[2] = -5.0f;
        p->vco_pw[0] = 0.5f; p->vco_pw[1] = 0.35f; p->vco_pw[2] = 0.5f;
        aux->seq.kind = M55_SEQ_PATTERN;
        aux->seq.bpm = 126u; aux->seq.rate = M55_RATE_1_16;
        aux->seq.gate_percent = 60u; aux->seq.swing_percent = 50u;
        aux->s960.clock = 8.4f; /* metadata only; native 960 remains unported */
        aux->fx.reverb_mix = 0.12f;
        /* Reverb feedback, HPF and independent EG2 are not represented natively. */
    } else {
        text_copy(p->name, sizeof p->name, "CHARIOTS FIRE");
        p->vco_wave[0] = M55_WAVE_SAW; p->vco_wave[1] = M55_WAVE_SAW; p->vco_wave[2] = M55_WAVE_RECT;
        p->vco_base_hz[0] = 440.0f; p->vco_base_hz[1] = 440.0f; p->vco_base_hz[2] = 220.0f;
        p->vco_fine_cents[0] = 0.0f; p->vco_fine_cents[1] = 11.0f; p->vco_fine_cents[2] = -7.0f;
        p->vco_pw[0] = 0.5f; p->vco_pw[1] = 0.5f; p->vco_pw[2] = 0.5f;
        aux->seq.kind = M55_SEQ_PATTERN;
        aux->seq.bpm = 126u; aux->seq.rate = M55_RATE_1_16;
        aux->seq.gate_percent = 60u; aux->seq.swing_percent = 50u;
        aux->fx.reverb_mix = 0.42f;
        /* Reverb feedback, HPF and independent EG2 are not represented natively. */
    }
    /* Both candidates intentionally carry rest-only pattern templates. Keep
     * the 8-step first pattern and 16-step remaining patterns from their JSON
     * definitions; INIT's own step gates must not leak into either candidate. */
    {
        uint32_t pat, step;
        for (pat = 0; pat < M55_SEQ_PATTERN_COUNT; ++pat) {
            aux->seq.patterns[pat].length = (uint8_t)(pat == 0u ? 8u : 16u);
            for (step = 0; step < M55_SEQ_STEP_COUNT; ++step) {
                aux->seq.patterns[pat].steps[step].note = 60u;
                aux->seq.patterns[pat].steps[step].gate = 0u;
                aux->seq.patterns[pat].steps[step].accent = 0u;
            }
        }
    }
    return 1;
}

static void select_preset(int index, int initial)
{
    int user_empty = 0;
    candidate_default_active = 0u;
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
        } else if (candidate_user_seed(slot, &p, &aux)) {
            user_empty = 2;
            candidate_default_active = 1u;
        } else {
            p = base_patch;
            aux = base_aux;
            user_empty = 1;
        }
        if (!candidate_default_active) text_copy(p.name, sizeof p.name, PRESET_NAMES[index]);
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
    edit_page = PAGE_VCO1;
    patch_pending = 0u;
    fx_pending = 1u;
    flush_fx_update();
    if (preset_index == M55_INIT_PATCH_INDEX) {
        base_patch = p;
        base_aux = aux;
    }
    if (user_empty == 2)
        text_copy(status_line, sizeof status_line, "CANDIDATE DEFAULT");
    else if (user_empty)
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

static void save_current(void)
{
    if (preset_index >= M55_USER_PRESET_FIRST + M55_USER_PATCH_COUNT) {
        text_copy(status_line, sizeof status_line, "INVALID USER SLOT");
        redraw = 1;
        return;
    }
    if (preset_index >= M55_USER_PRESET_FIRST) {
        const uint8_t slot = (uint8_t)(preset_index - M55_USER_PRESET_FIRST);
        m55_saved_patch_t saved;
        saved.dsp = ui_patch;
        saved.aux = ui_aux;
        if (m55_user_patch_save(slot, &saved) == 0) {
            user_save_ok = 1u;
            settings_save();
            text_copy(status_line, sizeof status_line, "USER PATCH SAVED");
        } else {
            user_save_ok = 0u;
            text_copy(status_line, sizeof status_line, "USER SAVE FAILED");
        }
        redraw = 1;
        return;
    }
    settings_save();
}

static uint8_t midi_source_base(int port)
{
    if (port == PORT_USB) return 0u;
    if (port == PORT_BLE)
        return (plat_midi_in_from() & TO_BLE_DEV) ? 32u : 16u;
    if (port == PORT_TRS) return OWNER_TRS_BASE;
    return 0xFFu;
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
        if (command == 0x90u && data2 > 0u) {
            if (arp_enabled) arp_midi_owner_set(data1, (uint8_t)(base + channel), 1);
            else {
                seq_record_note(data1, data2);
                owner_change(data1, (uint8_t)(base + channel), 1, data2);
            }
        } else if (command == 0x80u || (command == 0x90u && data2 == 0u)) {
            if (arp_enabled) arp_midi_owner_set(data1, (uint8_t)(base + channel), 0);
            else owner_change(data1, (uint8_t)(base + channel), 0, 0u);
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
    memset(arp_midi_owners, 0, sizeof arp_midi_owners);
    memset(arp_note_refcount, 0, sizeof arp_note_refcount);
    memset(key_note, 0, sizeof key_note);
    m55_engine_init(&engine, 44100.0f);
    base_patch = engine.current_patch;
    ui_patch = engine.current_patch;
    (void)m55_factory_aux_get(M55_INIT_PATCH_INDEX, &base_aux);
    ui_aux = base_aux;
    settings_load();
    select_preset(preset_index, 1);
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    const float gain = ((float)master_q12 / 4096.0f) * 8300000.0f;
    uint32_t offset = 0;
    if (take_audio_panic())
        panic_audio_thread();

    /* The platform currently renders 256-frame blocks. Chunk defensively so a
     * future platform block-size change cannot overrun the fixed scratch buffer. */
    while (offset < n) {
        const uint32_t count = (n - offset > APP_BLOCK) ? APP_BLOCK : (n - offset);
        uint32_t i;
        m55_engine_render_f32(&engine, render_buffer, count);
        for (i = 0; i < count; ++i) {
            float scaled = render_buffer[i] * gain;
            int32_t sample;
            /* Clamp to the platform's signed 24-bit audio range before conversion. */
            if (!(scaled == scaled))
                scaled = 0.0f; /* NaN */
            if (scaled > 8388607.0f)
                sample = 8388607;
            else if (scaled < -8388608.0f)
                sample = -8388608;
            else
                sample = (int32_t)scaled;
            lr[2u * (offset + i)] = sample;
            lr[2u * (offset + i) + 1u] = sample;
        }
        offset += count;
    }
}

void app_panic(void)
{
    seq_stop();
    if (arp_enabled) arp_stop();
    release_local_key_outputs(keys_prev);
    memset(note_owners, 0, sizeof note_owners);
    memset(midi_output_owners, 0, sizeof midi_output_owners);
    keys_prev = touch_keys();
    last_note = -1;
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
    midi_input();
    keys = touch_keys();
    buttons = plat_buttons();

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

    turns = plat_enc(EN_PRESET);
    if (turns) select_preset((int)preset_index + turns, 0);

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
        select_edit_page((uint8_t)(edit_page + 1u));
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

    if ((buttons & (1u << B_EDIT)) && !(buttons_prev & (1u << B_EDIT))) {
        edit_mode = (uint8_t)!edit_mode;
        text_copy(status_line, sizeof status_line, edit_mode ? "EDIT ENABLED" : "EDIT LOCKED");
        redraw = 1;
    }
    if (!seq_ui_mode && !arp_enabled && (buttons & (1u << B_ENV)) && !(buttons_prev & (1u << B_ENV)))
        select_edit_page(PAGE_EG);
    if (!seq_ui_mode && !arp_enabled && (buttons & (1u << B_LFO)) && !(buttons_prev & (1u << B_LFO)))
        select_edit_page(PAGE_LFO);
    if (!seq_ui_mode && !arp_enabled && (buttons & (1u << B_GLO)) && !(buttons_prev & (1u << B_GLO)))
        select_edit_page(PAGE_VCA);
    if (!seq_ui_mode && !arp_enabled && (buttons & (1u << B_FX)) && !(buttons_prev & (1u << B_FX))) {
        if (edit_page == PAGE_FX) select_edit_page(PAGE_REVERB);
        else select_edit_page(PAGE_FX);
    }

    if (seq_ui_mode) {
        seq_input();
    } else if (arp_enabled) {
        arp_input();
    } else if (edit_mode) {
        static const int roles[4] = { EN_K1, EN_K2, EN_K3, EN_K4 };
        uint8_t i;
        for (i = 0; i < 4u; ++i) {
            turns = plat_enc(roles[i]);
            if (turns) edit_parameter(i, turns);
        }
    } else {
        /* Drain edit encoders while locked so stale detents cannot apply later. */
        (void)plat_enc(EN_K1); (void)plat_enc(EN_K2);
        (void)plat_enc(EN_K3); (void)plat_enc(EN_K4);
    }
    flush_patch_update();
    flush_fx_update();
    seq_tick();
    arp_tick();

    if ((buttons & (1u << B_OCTDN)) && !(buttons_prev & (1u << B_OCTDN)))
        change_octave(-1);
    if ((buttons & (1u << B_OCTUP)) && !(buttons_prev & (1u << B_OCTUP)))
        change_octave(1);
    if ((buttons & (1u << B_HOME)) && !(buttons_prev & (1u << B_HOME)))
        select_preset((int)M55_INIT_PATCH_INDEX, 0);
    if ((buttons & (1u << B_SAVE)) && !(buttons_prev & (1u << B_SAVE)))
        save_current();
    if ((buttons & (1u << B_PLAY)) && !(buttons_prev & (1u << B_PLAY))) {
        if (seq_playing) {
            seq_stop();
            text_copy(status_line, sizeof status_line, "SEQ STOP");
        } else if (seq_ui_mode) {
            seq_start();
        } else {
            seq_stop();
            if (arp_enabled) arp_stop();
            release_local_key_outputs(keys_prev);
            memset(note_owners, 0, sizeof note_owners);
            memset(midi_output_owners, 0, sizeof midi_output_owners);
            keys_prev = keys;
            last_note = -1;
            request_audio_panic();
            text_copy(status_line, sizeof status_line, "PANIC / RELEASE");
        }
        redraw = 1;
    }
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
    default:
        if (knob == 0u) { text_copy(label, 8, "CURVE"); text_copy(value, 16, p->vca_exponential ? "EXP" : "LINEAR"); }
        else if (knob == 1u) { text_copy(label, 8, "VCA"); value_text(p->vca_base_gain, 2, value); }
        else if (knob == 2u) { text_copy(label, 8, "GLIDE MS"); value_text(p->glide_s * 1000.0f, 0, value); }
        else { text_copy(label, 8, "MASTER"); value_text(p->master_gain, 2, value); }
        break;
    }
}

static void draw_parameter(uint32_t x, uint32_t y, uint8_t knob)
{
    char label[8] = "", value[16] = "";
    parameter_label_value(edit_page, knob, label, value);
    cv_text(x, y, &FONT_XS, label, C_GRAY);
    cv_text(x, y + 16u, &FONT_B, value, C_WHITE);
}

static void draw_seq(void)
{
    char line[24];
    const m55_seq_config_t *seq = &ui_aux.seq;
    const m55_seq_pattern_t *pat = &seq->patterns[seq->pattern];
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
        cv_text(8, 216, &FONT_XS, seq_recording ? "REC ON" : "REC OFF", seq_recording ? C_HI : C_GRAY);
        cv_text(80, 216, &FONT_XS, seq_playing ? "PLAYING" : "STOPPED", seq_playing ? C_HI : C_GRAY);
        cv_text(8, 232, &FONT_XS, "ALGO PAT  SELECT STEP  SEL SETTINGS", C_GRAY);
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
        cv_text(8, 222, &FONT_XS, "K1 BPM K2 RATE K3 GATE K4 SWING", C_GRAY);
    } else {
        int_text(arp_order_count, line);
        cv_text(8, 154, &FONT_XS, "HELD KEYS", C_GRAY);
        cv_text(96, 154, &FONT_B, line, C_WHITE);
        cv_text(8, 198, &FONT_XS, ui_aux.arp.latch ? "LATCH ON" : "LATCH OFF", ui_aux.arp.latch ? C_HI : C_GRAY);
        cv_text(8, 222, &FONT_XS, "ALGO MODE SELECT OCT K1 LATCH SEL SET", C_GRAY);
    }
    cv_blit(0, 0);
}

static void draw(void)
{
    char line[24];
    if (seq_ui_mode) { draw_seq(); return; }
    if (arp_enabled) { draw_arp(); return; }
    cv_begin(240, 240, C_BLACK);
    cv_text(8, 8, &FONT_B, "M55 POCKET", C_WHITE);
    cv_text(8, 40, &FONT_B, candidate_default_active ? ui_patch.name : PRESET_NAMES[preset_index], C_HI);
    cv_text(8, 68, &FONT_XS, status_line, C_GRAY);
    cv_text(8, 92, &FONT_B, PAGE_NAMES[edit_page], C_HI);
    cv_text(164, 94, &FONT_XS, edit_mode ? "EDIT ON" : "EDIT OFF", edit_mode ? C_HI : C_DIM);
    draw_parameter(8, 122, 0);
    draw_parameter(128, 122, 1);
    draw_parameter(8, 166, 2);
    draw_parameter(128, 166, 3);

    cv_text(8, 212, &FONT_XS, "USB MIDI / AUDIO", C_GRAY);
    cv_text(124, 212, &FONT_XS, FM1B_BLE ? "BLE MIDI" : "BLE OFF", FM1B_BLE ? C_HI : C_DIM);
    int_text((int32_t)plat_cpu_pct(), line);
    cv_text(8, 228, &FONT_XS, "CPU", C_GRAY);
    cv_text(40, 228, &FONT_XS, line, C_WHITE);
    cv_text(64, 228, &FONT_XS, "% XRUN", C_GRAY);
    int_text((int32_t)plat_xruns(), line);
    cv_text(116, 228, &FONT_XS, line, C_WHITE);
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
    if (!strcmp(what, "note"))
        *got = last_note >= 0 && owner_any((uint8_t)last_note) ? last_note : -1;
    else if (!strcmp(what, "preset"))
        *got = preset_index;
    else if (!strcmp(what, "octave"))
        *got = octave_shift;
    else if (!strcmp(what, "owners"))
        *got = last_note >= 0 ? owner_any((uint8_t)last_note) : 0;
    else if (!strcmp(what, "edit_page"))
        *got = edit_page;
    else if (!strcmp(what, "edit_mode"))
        *got = edit_mode;
    else if (!strcmp(what, "wave1"))
        *got = (int)ui_patch.vco_wave[0];
    else if (!strcmp(what, "base_hz1"))
        *got = (int)(ui_patch.vco_base_hz[0] + 0.5f);
    else if (!strcmp(what, "fine2"))
        *got = (int)(ui_patch.vco_fine_cents[1] + (ui_patch.vco_fine_cents[1] >= 0.0f ? 0.5f : -0.5f));
    else if (!strcmp(what, "noise_mix"))
        *got = (int)(ui_patch.noise_mix * 100.0f + 0.5f);
    else if (!strcmp(what, "attack_ms"))
        *got = (int)(ui_patch.env_attack_s * 1000.0f + 0.5f);
    else if (!strcmp(what, "cutoff"))
        *got = (int)(ui_patch.vcf_cutoff_hz + 0.5f);
    else if (!strcmp(what, "res"))
        *got = (int)(ui_patch.vcf_resonance * 100.0f + 0.5f);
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
