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
static uint8_t edit_page;
static uint8_t edit_mode;
static uint8_t user_save_ok;
static uint8_t user_load_ok;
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

static void send_key_midi(uint8_t note, uint8_t velocity, int on)
{
    const uint32_t packet = on
        ? (0x09u | (0x90u << 8) | ((uint32_t)note << 16) | ((uint32_t)velocity << 24))
        : (0x08u | (0x80u << 8) | ((uint32_t)note << 16));
    plat_midi_send(packet, TO_USB | TO_BLE);
}

/* Panic must release notes already sent from the physical keyboard to GarageBand
 * as well as release the internal M55 voices. Duplicate Note Offs are harmless. */
static void release_local_key_outputs(uint32_t held_keys)
{
    uint32_t k;
    for (k = 0; k < NKEYS; ++k)
        if (held_keys & (1u << k))
            send_key_midi(key_note[k], 0u, 0);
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
    PAGE_VCF, PAGE_EG, PAGE_LFO, PAGE_VCA, PAGE_COUNT
};

static const char *const PAGE_NAMES[PAGE_COUNT] = {
    "VCO 1", "VCO 2", "VCO 3", "MIX", "VCF", "ENVELOPE", "LFO", "VCA / OUT"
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

static void select_preset(int index, int initial)
{
    int user_empty = 0;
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
    patch_pending = 0u;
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
        if (command == 0x90u && data2 > 0u)
            owner_change(data1, (uint8_t)(base + channel), 1, data2);
        else if (command == 0x80u || (command == 0x90u && data2 == 0u))
            owner_change(data1, (uint8_t)(base + channel), 0, 0u);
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
            owner_change(old_note, (uint8_t)(OWNER_LOCAL_BASE + k), 0, 0u);
            send_key_midi(old_note, 0u, 0);
            key_note[k] = new_note;
            owner_change(new_note, (uint8_t)(OWNER_LOCAL_BASE + k), 1, key_velocity[k]);
            send_key_midi(new_note, key_velocity[k], 1);
        }
    }
    octave_shift = (int8_t)next;
    redraw = 1;
}

void app_init(void)
{
    memset(note_owners, 0, sizeof note_owners);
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
    release_local_key_outputs(keys_prev);
    memset(note_owners, 0, sizeof note_owners);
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
            owner_change(note, (uint8_t)(OWNER_LOCAL_BASE + k), 1, velocity);
            send_key_midi(note, velocity, 1);
            last_note = note;
            last_velocity = velocity;
        } else if (!(keys & bit) && (keys_prev & bit)) {
            const uint8_t note = key_note[k];
            owner_change(note, (uint8_t)(OWNER_LOCAL_BASE + k), 0, 0u);
            send_key_midi(note, 0u, 0);
            if (last_note == note && !owner_any(note)) last_note = -1;
        }
    }
    keys_prev = keys;

    turns = plat_enc(EN_PRESET);
    if (turns) select_preset((int)preset_index + turns, 0);

    if ((buttons & (1u << B_EDIT)) && !(buttons_prev & (1u << B_EDIT))) {
        edit_mode = (uint8_t)!edit_mode;
        text_copy(status_line, sizeof status_line, edit_mode ? "EDIT ENABLED" : "EDIT LOCKED");
        redraw = 1;
    }
    if ((buttons & (1u << B_SEL)) && !(buttons_prev & (1u << B_SEL)))
        select_edit_page((uint8_t)(edit_page + 1u));
    if ((buttons & (1u << B_ENV)) && !(buttons_prev & (1u << B_ENV)))
        select_edit_page(PAGE_EG);
    if ((buttons & (1u << B_LFO)) && !(buttons_prev & (1u << B_LFO)))
        select_edit_page(PAGE_LFO);
    if ((buttons & (1u << B_GLO)) && !(buttons_prev & (1u << B_GLO)))
        select_edit_page(PAGE_VCA);
    if ((buttons & (1u << B_FX)) && !(buttons_prev & (1u << B_FX))) {
        text_copy(status_line, sizeof status_line, "FX NOT PORTED");
        redraw = 1;
    }

    if (edit_mode) {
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

    if ((buttons & (1u << B_OCTDN)) && !(buttons_prev & (1u << B_OCTDN)))
        change_octave(-1);
    if ((buttons & (1u << B_OCTUP)) && !(buttons_prev & (1u << B_OCTUP)))
        change_octave(1);
    if ((buttons & (1u << B_HOME)) && !(buttons_prev & (1u << B_HOME)))
        select_preset((int)M55_INIT_PATCH_INDEX, 0);
    if ((buttons & (1u << B_SAVE)) && !(buttons_prev & (1u << B_SAVE)))
        save_current();
    if ((buttons & (1u << B_PLAY)) && !(buttons_prev & (1u << B_PLAY))) {
        release_local_key_outputs(keys_prev);
        memset(note_owners, 0, sizeof note_owners);
        keys_prev = keys;
        last_note = -1;
        request_audio_panic();
        text_copy(status_line, sizeof status_line, "PANIC / RELEASE");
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

static void draw(void)
{
    char line[24];
    cv_begin(240, 240, C_BLACK);
    cv_text(8, 8, &FONT_B, "M55 POCKET", C_WHITE);
    cv_text(8, 40, &FONT_B, PRESET_NAMES[preset_index], C_HI);
    cv_text(8, 68, &FONT_XS, status_line, C_GRAY);
    cv_text(8, 92, &FONT_B, PAGE_NAMES[edit_page], C_HI);
    cv_text(164, 94, &FONT_XS, edit_mode ? "EDIT ON" : "EDIT OFF", edit_mode ? C_HI : C_DIM);
    draw_parameter(8, 122, 0);
    draw_parameter(128, 122, 1);
    draw_parameter(8, 166, 2);
    draw_parameter(128, 166, 3);

    if (last_note >= 0 && owner_any((uint8_t)last_note)) {
        int_text(last_note, line);
        cv_text(8, 120, &FONT_B, "NOTE", C_DIM);
        cv_text(72, 120, &FONT_B, line, C_WHITE);
    } else {
        cv_text(8, 120, &FONT_B, "READY", C_DIM);
    }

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
    else if (!strcmp(what, "user_saved"))
        *got = user_save_ok;
    else if (!strcmp(what, "user_loaded"))
        *got = user_load_ok;
    else
        return 0;
    return 1;
}
#endif
