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
    "CLARINET", "ORGAN", "DISCO CIRCUIT", "CHARIOTS FIRE"
};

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
    {
        m55_patch_t patch;
        m55_patch_aux_t aux;
        assert(!m55_factory_patch_get(M55_INIT_PATCH_INDEX, &patch));
        assert(m55_factory_aux_get(M55_INIT_PATCH_INDEX, &aux));
        assert(!m55_factory_aux_get(M55_TOTAL_BUILTIN_PATCHES, &aux));
    }
    puts("PASS all 32 factory patches are named, retrievable and render non-zero audio; INIT aux remains separate.");
    return 0;
}
