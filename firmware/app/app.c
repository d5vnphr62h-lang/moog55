/* M55 Pocket's first fm1-base application slice.
 * The M55 renderer remains canonical in ../../engine-c and is synchronized at build time. */
#include "app.h"
#include "m55_dsp.h"
#include "touch.h"
#include <string.h>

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
/* PI32v2 provides lock-free 32-bit atomics; 8-bit atomic exchange pulls in an unavailable runtime helper. */
/* A short platform interrupt lock hands the panic request to app_render.
 * PI32v2's compiler runtime does not provide __sync_lock_test_and_set_*
 * for C11 atomic_exchange; plat_lock is documented safe inside app_render. */
static volatile uint8_t panic_pending;
static m55_patch_t base_patch;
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

static const char *const PRESET_NAMES[4] = {
    "M55 INIT", "LEAD", "BASS", "SOFT PAD"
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

static m55_patch_t make_preset(uint8_t index)
{
    m55_patch_t p = base_patch;
    p.poly_mode = false; /* conservative first target budget; raise after physical CPU measurements */
    p.master_gain = 0.75f;
    if (index == 1u) {
        text_copy(p.name, sizeof p.name, "M55_LEAD");
        p.vco_wave[0] = M55_WAVE_SAW;
        p.vco_wave[1] = M55_WAVE_SAW;
        p.vco_wave[2] = M55_WAVE_SINE;
        p.mix[0] = 1.0f; p.mix[1] = 0.45f; p.mix[2] = 0.12f;
        p.vcf_cutoff_hz = 3100.0f; p.vcf_resonance = 0.18f;
        p.env_attack_s = 0.006f; p.env_decay_s = 0.22f; p.env_sustain = 0.58f; p.env_release_s = 0.22f;
    } else if (index == 2u) {
        text_copy(p.name, sizeof p.name, "M55_BASS");
        p.vco_wave[0] = M55_WAVE_RECT;
        p.vco_wave[1] = M55_WAVE_SAW;
        p.vco_wave[2] = M55_WAVE_SINE;
        p.mix[0] = 1.0f; p.mix[1] = 0.22f; p.mix[2] = 0.0f;
        p.octave_shift = -1;
        p.vcf_cutoff_hz = 760.0f; p.vcf_resonance = 0.32f;
        p.env_attack_s = 0.004f; p.env_decay_s = 0.18f; p.env_sustain = 0.48f; p.env_release_s = 0.14f;
    } else if (index == 3u) {
        text_copy(p.name, sizeof p.name, "M55_PAD");
        p.vco_wave[0] = M55_WAVE_TRIANGLE;
        p.vco_wave[1] = M55_WAVE_SINE;
        p.vco_wave[2] = M55_WAVE_SINE;
        p.mix[0] = 0.72f; p.mix[1] = 0.52f; p.mix[2] = 0.22f;
        p.vcf_cutoff_hz = 1450.0f; p.vcf_resonance = 0.10f;
        p.env_attack_s = 0.42f; p.env_decay_s = 0.55f; p.env_sustain = 0.82f; p.env_release_s = 1.2f;
    } else {
        text_copy(p.name, sizeof p.name, "M55_INIT");
        p.vco_wave[0] = M55_WAVE_SAW;
        p.vco_wave[1] = M55_WAVE_TRIANGLE;
        p.vco_wave[2] = M55_WAVE_SINE;
        p.mix[0] = p.mix[1] = p.mix[2] = 1.0f;
        p.octave_shift = 0;
        p.vcf_cutoff_hz = 1800.0f; p.vcf_resonance = 0.25f;
        p.env_attack_s = 0.01f; p.env_decay_s = 0.20f; p.env_sustain = 0.70f; p.env_release_s = 0.25f;
    }
    return p;
}

static void select_preset(int index, int initial)
{
    while (index < 0) index += 4;
    index %= 4;
    m55_patch_t p = make_preset((uint8_t)index);
    if (initial) {
        engine.current_patch = p;
    } else if (m55_engine_try_set_patch(&engine, &p)) {
    } else {
        text_copy(status_line, sizeof status_line, "PATCH QUEUE FULL");
        redraw = 1;
        return;
    }
    preset_index = (uint8_t)index;
    text_copy(status_line, sizeof status_line, PRESET_NAMES[preset_index]);
    redraw = 1;
}

static void settings_load(void)
{
    if (plat_store_load(OBJ_SETTINGS, &settings, sizeof settings) != (int)sizeof settings ||
        settings.magic != SETTINGS_MAGIC || settings.octave < -2 || settings.octave > 2 || settings.preset > 3u) {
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

    if ((buttons & (1u << B_OCTDN)) && !(buttons_prev & (1u << B_OCTDN)))
        change_octave(-1);
    if ((buttons & (1u << B_OCTUP)) && !(buttons_prev & (1u << B_OCTUP)))
        change_octave(1);
    if ((buttons & (1u << B_HOME)) && !(buttons_prev & (1u << B_HOME)))
        select_preset(0, 0);
    if ((buttons & (1u << B_SAVE)) && !(buttons_prev & (1u << B_SAVE)))
        settings_save();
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

static void draw(void)
{
    char line[24];
    cv_begin(240, 240, C_BLACK);
    cv_text(8, 8, &FONT_B, "M55 POCKET", C_WHITE);
    cv_text(8, 48, &FONT_B, PRESET_NAMES[preset_index], C_HI);
    cv_text(8, 86, &FONT_XS, status_line, C_GRAY);

    if (last_note >= 0 && owner_any((uint8_t)last_note)) {
        int_text(last_note, line);
        cv_text(8, 120, &FONT_B, "NOTE", C_DIM);
        cv_text(72, 120, &FONT_B, line, C_WHITE);
    } else {
        cv_text(8, 120, &FONT_B, "READY", C_DIM);
    }

    cv_text(8, 160, &FONT_XS, "USB MIDI + USB AUDIO", C_GRAY);
    cv_text(8, 178, &FONT_XS, FM1B_BLE ? "BLE MIDI ENABLED" : "BLE MIDI OFF", FM1B_BLE ? C_HI : C_DIM);
    int_text((int32_t)plat_cpu_pct(), line);
    cv_text(8, 208, &FONT_XS, "CPU", C_GRAY);
    cv_text(44, 208, &FONT_XS, line, C_WHITE);
    cv_text(68, 208, &FONT_XS, "%  XRUN", C_GRAY);
    int_text((int32_t)plat_xruns(), line);
    cv_text(124, 208, &FONT_XS, line, C_WHITE);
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
    else
        return 0;
    return 1;
}
#endif
