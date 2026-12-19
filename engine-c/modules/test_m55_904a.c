#include "m55_904a.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

static void run_stress(float sample_rate, bool calibrated)
{
    m55_904a_state_t s;
    m55_904a_reset(&s);
    for (int i = 0; i < 12000; ++i) {
        const float input = (i == 0) ? 1.0f : 0.0f;
        const float y = m55_904a_process(&s, input, 18000.0f, 1.0f, sample_rate, calibrated);
        assert(isfinite(y));
        assert(fabsf(y) <= 2.0f);
        for (int k = 0; k < 4; ++k) {
            assert(isfinite(s.stage[k]));
            assert(fabsf(s.stage[k]) <= 2.0f);
        }
    }
    m55_904a_reset(&s);
    assert(s.output_prev == 0.0f && s.input_prev == 0.0f && s.feedback_prev == 0.0f);
    for (int k = 0; k < 4; ++k) assert(s.stage[k] == 0.0f);
}

int main(void)
{
    const float rates[] = {22050.0f, 44100.0f, 48000.0f, 96000.0f};
    for (unsigned i = 0; i < sizeof(rates) / sizeof(rates[0]); ++i) {
        run_stress(rates[i], true);
        run_stress(rates[i], false);
    }

    m55_904a_state_t s;
    m55_904a_reset(&s);
    assert(m55_904a_process(&s, NAN, NAN, NAN, NAN, true) == 0.0f);
    assert(isfinite(m55_904a_process(&s, 0.25f, INFINITY, INFINITY, 0.0f, true)));
    assert(m55_904a_process(NULL, 1.0f, 1000.0f, 0.5f, 48000.0f, true) == 0.0f);

    puts("904A ladder tests passed");
    return 0;
}
