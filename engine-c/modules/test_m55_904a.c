#include "m55_904a.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static double run_sine(float cutoff, float resonance, float sample_rate) {
    m55_904a_state_t s; m55_904a_init(&s);
    const int n = (int)(sample_rate * 0.25f);
    double sum = 0.0;
    for (int i = 0; i < n; ++i) {
        const float x = 0.25f * sinf(2.0f * (float)M_PI * 1000.0f * (float)i / sample_rate);
        const float y = m55_904a_process(&s, x, cutoff, resonance, sample_rate, true);
        assert(isfinite(y));
        if (i > n / 2) sum += (double)y * (double)y;
    }
    return sqrt(sum / (double)(n - n / 2));
}

int main(void) {
    const double low = run_sine(200.0f, 0.1f, 48000.0f);
    const double high = run_sine(8000.0f, 0.1f, 48000.0f);
    assert(high > low * 4.0);
    const double resonant = run_sine(1000.0f, 0.9f, 48000.0f);
    assert(isfinite(resonant) && resonant > 0.0 && resonant < 2.0);
    (void)run_sine(8000.0f, 0.8f, 22050.0f);
    puts("904A module tests passed");
    return 0;
}
