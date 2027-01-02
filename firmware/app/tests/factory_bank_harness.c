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
    "CLARINET", "ORGAN", "DISCO CIRCUIT", "CHARIOTS FIRE", "SHINE ON", "AUTOBAHN", "CARS"
};

static double dbfs(double value)
{
    return 20.0 * log10(value > 1.0e-12 ? value : 1.0e-12);
}

static void report_eight_patch_loudness(void)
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
    report_eight_patch_loudness();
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
