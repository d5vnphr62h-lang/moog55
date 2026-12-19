#include "m55_dsp.h"
#include <stdio.h>
#include <time.h>

static double run_case(const char *label, float drive)
{
    m55_engine_t engine;
    m55_engine_init(&engine, 48000.0f);
    m55_patch_t patch = engine.current_patch;
    patch.poly_mode = true;
    if (!m55_engine_try_set_patch(&engine, &patch)) return -1.0;

    const m55_fx_params_t fx = {
        .drive = drive,
        .delay_mix = 0.45f,
        .delay_time_s = 0.72f,
        .delay_feedback = 0.55f,
        .reverb_mix = 0.45f,
        .reverb_decay_s = 3.5f,
    };
    if (!m55_engine_try_set_fx(&engine, &fx)) return -1.0;
    for (unsigned n = 0; n < 8; ++n) {
        if (!m55_engine_push_event(&engine, (m55_event_t){
            .type = M55_EVT_NOTE_ON, .note = (uint8_t)(48u + n * 3u), .velocity = 100u
        })) return -1.0;
    }

    static float block[4800];
    struct timespec start, end;
    if (clock_gettime(CLOCK_MONOTONIC, &start) != 0) return -1.0;
    for (unsigned i = 0; i < 100; ++i) m55_engine_render_f32(&engine, block, 4800u);
    if (clock_gettime(CLOCK_MONOTONIC, &end) != 0) return -1.0;

    const double seconds = (double)(end.tv_sec - start.tv_sec) +
        (double)(end.tv_nsec - start.tv_nsec) * 1.0e-9;
    printf("%s: 10 s audio in %.3f s -> %.1fx realtime, %.2f%% of one host core; sizeof(engine)=%zu B\\n",
        label, seconds, 10.0 / seconds, seconds * 10.0, sizeof(engine));
    return seconds;
}

int main(void)
{
    const double without_drive = run_case("8 voices + delay/reverb, drive off", 0.0f);
    const double with_drive = run_case("8 voices + drive + delay/reverb", 1.0f);
    if (without_drive < 0.0 || with_drive < 0.0) {
        fputs("FX performance benchmark setup failed\\n", stderr);
        return 1;
    }
    printf("Drive-on / drive-off host-time ratio: %.3fx\\n", with_drive / without_drive);
    return 0;
}
