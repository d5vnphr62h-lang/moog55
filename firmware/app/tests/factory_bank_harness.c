#include "factory_patches.h"
#include "factory_aux.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static const char *const expected_names[M55_FACTORY_PATCH_COUNT] = {
    "LUCKY MAN", "TOMITA CHOIR", "FRANKEN SWOOSH", "POP CORN",
    "ALIEN DRONE", "MONO GLIDE", "MODULAR FX", "ENGINE IN G",
    "LEAD SEQ", "EPIC BRASS", "KARN EVIL 9 SEQ", "TD SCHULZE SEQ",
    "PULSE VAR", "SOLAR BRASS VAR",
    "REACTOR PULSE", "REACTOR BASS", "CHROME PLUCK", "AFTERGLOW PAD",
    "LONG ARC BASS", "RAINGLASS GTR", "M55 PIANO", "SYNTH LEAD",
    "VIOLIN", "CELLO", "E GUITAR", "TRUMPET", "SAXOPHONE", "FLUTE",
    "CLARINET", "ORGAN", "DISCO CIRCUIT", "CHARIOTS FIRE",
    "SHINE ON", "AUTOBAHN", "CARS"
};

static double dbfs(double value)
{
    return 20.0 * log10(value > 1.0e-12 ? value : 1.0e-12);
}

static void report_eleven_patch_loudness(void)
{
    static const unsigned indices[11] = { 14u, 15u, 16u, 17u, 18u, 19u, 30u, 31u, 32u, 33u, 34u };
    unsigned row;
    puts("DRY native C fixed-note loudness: MIDI 60, velocity 100, 48 kHz, 1 s hold + 0.5 s tail");
    puts("name | peak dBFS | first 150 ms RMS dBFS | held 250-1000 ms RMS dBFS | full hold RMS dBFS | release tail RMS dBFS");
    for (row = 0u; row < 11u; ++row) {
        const unsigned index = indices[row];
        m55_patch_t patch;
        m55_engine_t engine;
        m55_event_t event = { M55_EVT_NOTE_ON, 60u, 100u, 0u, 0.0f };
        double sums[4] = { 0.0, 0.0, 0.0, 0.0 };
        const size_t counts[4] = { 7200u, 36000u, 48000u, 24000u };
        const size_t total = 72000u;
        size_t frame = 0u;
        float peak = 0.0f;
        float block[128];
        assert(m55_factory_patch_get(index, &patch));
        m55_engine_init(&engine, 48000.0f);
        m55_engine_set_patch(&engine, &patch);
        assert(m55_engine_push_event(&engine, event));
        while (frame < total) {
            size_t n = total - frame;
            size_t k;
            if (frame == 48000u) {
                event.type = M55_EVT_NOTE_OFF;
                event.velocity = 0u;
                assert(m55_engine_push_event(&engine, event));
            }
            if (n > sizeof(block) / sizeof(block[0])) n = sizeof(block) / sizeof(block[0]);
            m55_engine_render_f32(&engine, block, n);
            for (k = 0u; k < n; ++k) {
                const size_t at = frame + k;
                const double sample = block[k];
                const double square = sample * sample;
                assert(isfinite(block[k]));
                if (fabsf(block[k]) > peak) peak = fabsf(block[k]);
                if (at < 7200u) sums[0] += square;
                if (at >= 12000u && at < 48000u) sums[1] += square;
                if (at < 48000u) sums[2] += square;
                if (at >= 48000u) sums[3] += square;
            }
            frame += n;
        }
        assert(peak > 0.0f);
        printf("%s | %.2f | %.2f | %.2f | %.2f | %.2f\n",
               expected_names[index], dbfs(peak),
               dbfs(sqrt(sums[0] / (double)counts[0])),
               dbfs(sqrt(sums[1] / (double)counts[1])),
               dbfs(sqrt(sums[2] / (double)counts[2])),
               dbfs(sqrt(sums[3] / (double)counts[3])));
    }
}


static void assert_song_pattern(unsigned index, uint16_t bpm, uint8_t rate,
                                uint8_t gate_percent, uint8_t swing_percent,
                                const uint8_t notes[M55_SEQ_STEP_COUNT],
                                const uint8_t gates[M55_SEQ_STEP_COUNT],
                                const uint8_t accents[M55_SEQ_STEP_COUNT])
{
    m55_patch_aux_t aux;
    unsigned step;
    assert(m55_factory_aux_get(index, &aux));
    assert(aux.seq.kind == M55_SEQ_PATTERN);
    assert(aux.seq.bpm == bpm);
    assert(aux.seq.rate == rate);
    assert(aux.seq.gate_percent == gate_percent);
    assert(aux.seq.swing_percent == swing_percent);
    assert(aux.seq.patterns[0].length == M55_SEQ_STEP_COUNT);
    for (step = 0u; step < M55_SEQ_STEP_COUNT; ++step) {
        const m55_seq_step_t *actual = &aux.seq.patterns[0].steps[step];
        assert(actual->note == notes[step]);
        assert(actual->gate == gates[step]);
        assert(actual->accent == accents[step]);
    }
}

static void test_song_patterns(void)
{
    static const uint8_t alien_n[16] = {52,52,55,55,59,59,57,57,52,52,55,55,59,59,62,62};
    static const uint8_t alien_g[16] = {1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0};
    static const uint8_t alien_a[16] = {102,0,83,0,95,0,83,0,102,0,83,0,95,0,89,0};
    static const uint8_t oxy_n[16] = {67,67,69,69,71,71,74,74,72,72,71,71,69,69,67,67};
    static const uint8_t oxy_g[16] = {1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0};
    static const uint8_t oxy_a[16] = {114,0,95,0,108,0,102,0,114,0,89,0,102,0,95,0};
    static const uint8_t daft_n[16] = {43,43,43,46,46,48,43,43,43,43,41,41,43,46,46,43};
    static const uint8_t daft_g[16] = {1,0,1,1,0,1,1,0,1,0,1,0,1,1,0,1};
    static const uint8_t daft_a[16] = {121,0,89,108,0,102,95,0,114,0,102,0,108,95,0,89};
    static const uint8_t blue_n[16] = {41,41,41,53,41,41,41,53,36,36,48,36,38,38,50,38};
    static const uint8_t blue_g[16] = {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1};
    static const uint8_t blue_a[16] = {114,76,95,89,108,76,95,89,114,76,95,83,108,76,102,83};
    static const uint8_t rain_n[16] = {54,61,58,54,52,59,63,59,54,61,58,54,52,59,63,59};
    static const uint8_t rain_g[16] = {1,0,1,1,0,0,1,0,1,0,1,1,0,0,1,0};
    static const uint8_t rain_a[16] = {114,0,0,0,0,0,0,0,114,0,0,0,0,0,0,0};
    static const uint8_t disco_n[16] = {41,41,44,41,48,44,41,39,41,41,44,41,48,44,41,39};
    static const uint8_t disco_g[16] = {1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0};
    static const uint8_t disco_a[16] = {114,0,0,0,114,0,0,0,114,0,0,0,114,0,0,0};
    static const uint8_t chariot_n[16] = {64,59,64,68,66,64,59,64,69,68,66,64,59,61,64,66};
    static const uint8_t chariot_g[16] = {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1};
    static const uint8_t chariot_a[16] = {114,0,0,0,0,0,0,0,114,0,0,0,0,0,0,0};
    static const uint8_t shine_n[16] = {55,55,55,55,55,55,55,55,62,55,55,55,55,55,55,55};
    static const uint8_t shine_g[16] = {1,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0};
    static const uint8_t shine_a[16] = {108,0,0,0,0,0,0,0,102,0,0,0,0,0,0,0};
    static const uint8_t auto_n[16] = {48,48,48,48,55,55,52,52,48,48,48,48,50,50,43,43};
    static const uint8_t auto_g[16] = {1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0};
    static const uint8_t auto_a[16] = {108,0,89,0,102,0,95,0,108,0,89,0,102,0,95,0};
    static const uint8_t cars_n[16] = {62,62,62,62,64,64,67,67,69,69,67,67,64,64,62,62};
    static const uint8_t cars_g[16] = {1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0};
    static const uint8_t cars_a[16] = {114,0,95,0,108,0,114,0,121,0,102,0,108,0,102,0};

    assert_song_pattern(4u, 104u, M55_RATE_1_16, 60u, 50u, alien_n, alien_g, alien_a);
    assert_song_pattern(5u, 118u, M55_RATE_1_16, 60u, 50u, oxy_n, oxy_g, oxy_a);
    assert_song_pattern(7u, 111u, M55_RATE_1_8, 90u, 50u, daft_n, daft_g, daft_a);
    assert_song_pattern(12u, 130u, M55_RATE_1_16, 55u, 50u, blue_n, blue_g, blue_a);
    assert_song_pattern(19u, 91u, M55_RATE_1_8, 68u, 54u, rain_n, rain_g, rain_a);
    assert_song_pattern(30u, 126u, M55_RATE_1_16, 72u, 50u, disco_n, disco_g, disco_a);
    assert_song_pattern(31u, 120u, M55_RATE_1_8, 86u, 50u, chariot_n, chariot_g, chariot_a);
    assert_song_pattern(32u, 68u, M55_RATE_1_16, 60u, 50u, shine_n, shine_g, shine_a);
    assert_song_pattern(33u, 160u, M55_RATE_1_16, 60u, 50u, auto_n, auto_g, auto_a);
    assert_song_pattern(34u, 129u, M55_RATE_1_16, 60u, 50u, cars_n, cars_g, cars_a);
    puts("PASS all 10 song sequencer patterns, BPMs, gates and MIDI accent velocities");
}

int main(void)
{
    unsigned i;
    for (i = 0u; i < M55_FACTORY_PATCH_COUNT; ++i) {
        m55_patch_t patch;
        m55_patch_aux_t aux;
        m55_engine_t engine;
        m55_event_t note_on = { M55_EVT_NOTE_ON, 60u, 100u, 0u, 0.0f };
        float samples[2048];
        float peak = 0.0f;
        size_t frame;

        assert(m55_factory_patch_name(i) != NULL);
        assert(strcmp(m55_factory_patch_name(i), expected_names[i]) == 0);
        assert(m55_factory_patch_get(i, &patch));
        assert(m55_factory_aux_get(i, &aux));
        m55_engine_init(&engine, 48000.0f);
        m55_engine_set_patch(&engine, &patch);
        assert(m55_engine_push_event(&engine, note_on));
        m55_engine_render_f32(&engine, samples, sizeof(samples) / sizeof(samples[0]));
        for (frame = 0u; frame < sizeof(samples) / sizeof(samples[0]); ++frame) {
            assert(isfinite(samples[frame]));
            if (fabsf(samples[frame]) > peak) peak = fabsf(samples[frame]);
        }
        assert(peak > 0.00001f);
        printf("PASS factory %02u %-15s peak=%0.6f\n", i + 1u, expected_names[i], peak);
    }
    test_song_patterns();
    report_eleven_patch_loudness();
    {
        m55_patch_t patch;
        m55_patch_aux_t aux;
        assert(!m55_factory_patch_get(M55_INIT_PATCH_INDEX, &patch));
        assert(m55_factory_aux_get(M55_INIT_PATCH_INDEX, &aux));
        assert(!m55_factory_aux_get(M55_TOTAL_BUILTIN_PATCHES, &aux));
    }
    puts("PASS all 35 factory patches are named, retrievable and render non-zero audio; INIT aux remains separate.");
    return 0;
}
