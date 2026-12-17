#include "m55_911.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

static int near(float a, float b, float eps) { return fabsf(a - b) <= eps; }

int main(void) {
    const m55_911_params_t p = {0.010f, 0.020f, 0.020f, 0.5f, 0.030f};
    m55_911_t filter_eg, vca_eg;
    m55_911_init(&filter_eg, 1000.0f);
    m55_911_init(&vca_eg, 1000.0f);

    /* A high gate alone does not start the envelope: trigger is distinct. */
    for (int i = 0; i < 5; ++i)
        assert(near(m55_911_process(&filter_eg, &p, true, false), 0.0f, 1e-7f));
    assert(m55_911_stage(&filter_eg) == M55_911_IDLE);

    /* Rising trigger starts initial delay, then rise and decay. */
    (void)m55_911_process(&filter_eg, &p, true, true);
    assert(m55_911_stage(&filter_eg) == M55_911_INITIAL_DELAY);
    (void)m55_911_process(&filter_eg, &p, true, true); /* held trigger is not retrigger */
    assert(m55_911_stage(&filter_eg) == M55_911_INITIAL_DELAY);
    for (int i = 0; i < 12; ++i) (void)m55_911_process(&filter_eg, &p, true, false);
    assert(m55_911_stage(&filter_eg) == M55_911_RISE ||
           m55_911_stage(&filter_eg) == M55_911_DECAY);
    for (int i = 0; i < 30; ++i) (void)m55_911_process(&filter_eg, &p, true, false);
    assert(m55_911_stage(&filter_eg) == M55_911_SUSTAIN);
    assert(near(filter_eg.level, 0.5f, 1e-4f));

    /* Gate fall starts final decay; it reaches idle at zero. */
    (void)m55_911_process(&filter_eg, &p, false, false);
    assert(m55_911_stage(&filter_eg) == M55_911_FINAL_DECAY);
    for (int i = 0; i < 35; ++i) (void)m55_911_process(&filter_eg, &p, false, false);
    assert(m55_911_stage(&filter_eg) == M55_911_IDLE);
    assert(near(filter_eg.level, 0.0f, 1e-7f));

    /* Two independent EG lanes retain independent contours. */
    (void)m55_911_process(&filter_eg, &p, true, true);
    (void)m55_911_process(&vca_eg, &p, true, true);
    for (int i = 0; i < 15; ++i) (void)m55_911_process(&filter_eg, &p, true, false);
    assert(filter_eg.level > vca_eg.level);
    assert(isfinite(filter_eg.level) && isfinite(vca_eg.level));

    /* Immediate-stage edge cases and invalid numeric inputs remain bounded. */
    m55_911_params_t instant = {0.0f, 0.0f, 0.0f, 0.25f, 0.0f};
    m55_911_reset(&filter_eg);
    (void)m55_911_process(&filter_eg, &instant, true, true);
    (void)m55_911_process(&filter_eg, &instant, true, false);
    assert(m55_911_stage(&filter_eg) == M55_911_SUSTAIN);
    assert(near(filter_eg.level, 0.25f, 1e-6f));

    puts("m55_911: PASS");
    return 0;
}
