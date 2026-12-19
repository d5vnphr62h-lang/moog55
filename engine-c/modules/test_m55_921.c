#include "m55_921.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

static void test_reference_points(void)
{
    assert(fabsf(m55_921_process(0.25f, 0.01f, M55_921_SINE, 0.5f, false) - 1.0f) < 1e-6f);
    assert(fabsf(m55_921_process(0.75f, 0.01f, M55_921_SINE, 0.5f, false) + 1.0f) < 1e-6f);
    assert(fabsf(m55_921_process(0.5f, 0.01f, M55_921_TRIANGLE, 0.5f, false) - 1.0f) < 1e-6f);
    assert(fabsf(m55_921_process(0.0f, 0.01f, M55_921_TRIANGLE, 0.5f, false) + 1.0f) < 1e-6f);
    assert(fabsf(m55_921_process(0.25f, 0.0f, M55_921_SAW, 0.5f, false) + 0.5f) < 1e-6f);
    assert(m55_921_process(0.25f, 0.0f, M55_921_PULSE, 0.5f, false) == 1.0f);
    assert(m55_921_process(0.75f, 0.0f, M55_921_PULSE, 0.5f, false) == -1.0f);
}

static void test_phase_wrap_and_pwm(void)
{
    const float a = m55_921_process(0.125f, 0.02f, M55_921_SINE, 0.5f, true);
    const float b = m55_921_process(1.125f, 0.02f, M55_921_SINE, 0.5f, true);
    const float c = m55_921_process(-0.875f, 0.02f, M55_921_SINE, 0.5f, true);
    assert(fabsf(a - b) < 1e-6f && fabsf(a - c) < 1e-6f);

    const float narrow = m55_921_process(0.60f, 0.01f, M55_921_PULSE, 0.20f, false);
    const float wide = m55_921_process(0.60f, 0.01f, M55_921_PULSE, 0.80f, false);
    assert(narrow != wide);
}

static void test_all_waveforms_bounded(void)
{
    const float steps[] = { 1.0f / 22050.0f, 0.01f, 0.08f, 0.20f, 0.30f, 0.45f };
    for (unsigned w = 0; w < M55_921_WAVE_COUNT; ++w) {
        for (unsigned q = 0; q < 2; ++q) {
            for (unsigned d = 0; d < sizeof(steps) / sizeof(steps[0]); ++d) {
                for (unsigned i = 0; i < 2048; ++i) {
                    const float phase = (float)i / 2048.0f;
                    const float y = m55_921_process(phase, steps[d], (uint8_t)w,
                                                    0.17f, q != 0);
                    assert(isfinite(y));
                    assert(fabsf(y) <= 1.25f);
                }
            }
        }
    }
}

static void test_quality_correction_and_invalid_inputs(void)
{
    bool saw_difference = false;
    for (unsigned i = 0; i < 128; ++i) {
        const float phase = (float)i / 128.0f;
        const float legacy = m55_921_process(phase, 0.08f, M55_921_SAW, 0.5f, false);
        const float hq = m55_921_process(phase, 0.08f, M55_921_SAW, 0.5f, true);
        if (fabsf(legacy - hq) > 1e-6f) saw_difference = true;
    }
    assert(saw_difference);

    assert(m55_921_process(NAN, 0.01f, M55_921_SINE, 0.5f, true) == 0.0f);
    assert(isfinite(m55_921_process(0.25f, NAN, M55_921_SAW, NAN, true)));
    assert(m55_921_process(0.25f, 0.01f, 255u, 0.5f, true) == 0.0f);
}

int main(void)
{
    test_reference_points();
    test_phase_wrap_and_pwm();
    test_all_waveforms_bounded();
    test_quality_correction_and_invalid_inputs();
    puts("921 oscillator tests passed");
    return 0;
}
