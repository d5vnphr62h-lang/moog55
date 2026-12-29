#include "m55_911.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

static float run(m55_911_state_t *s, const m55_911_params_t *p, bool gate, bool trig, int n, float dt) {
    float y = 0.0f;
    for (int i = 0; i < n; ++i) { y = m55_911_process(s, p, gate, trig, dt); assert(isfinite(y) && y >= 0.0f && y <= 1.0f); }
    return y;
}

static void test_911_mid_decay_note_off(void)
{
    const float dt = 0.001f;
    const m55_911_params_t p = {0.0f, 0.010f, 0.040f, 0.25f, 0.050f};
    m55_911_state_t s;
    m55_911_init(&s);
    (void)run(&s, &p, true, false, 10, dt);
    assert(s.stage == M55_911_DECAY);
    (void)run(&s, &p, true, false, 12, dt);
    assert(s.stage == M55_911_DECAY);
    const float before = s.level;
    (void)m55_911_process(&s, &p, false, false, dt);
    assert(s.stage == M55_911_RELEASE);
    assert(fabsf(s.release_start - before) < 1e-6f);
    assert(s.level > 0.0f && s.level <= before);
}

static void test_911_decay_end_without_gate_state_injection(void)
{
    const float dt = 0.001f;
    const m55_911_params_t p = {0.0f, 0.010f, 0.040f, 0.25f, 0.050f};
    m55_911_state_t s;
    m55_911_init(&s);
    (void)run(&s, &p, true, false, 10, dt);
    assert(s.stage == M55_911_DECAY);
    (void)run(&s, &p, true, false, 41, dt);
    assert(s.stage == M55_911_SUSTAIN);
    assert(fabsf(s.level - p.sustain) < 1e-6f);
    const float before = s.level;
    (void)m55_911_process(&s, &p, false, false, dt);
    assert(s.stage == M55_911_RELEASE);
    assert(fabsf(s.release_start - before) < 1e-6f);
    assert(s.level > 0.0f && s.level <= before);
}

int main(void) {
    const float dt = 0.001f;
    const m55_911_params_t p = { .delay_s=0.010f, .attack_s=0.020f, .decay_s=0.030f, .sustain=0.4f, .release_s=0.050f };
    m55_911_state_t a, b;
    m55_911_init(&a); m55_911_init(&b);

    assert(run(&a, &p, true, false, 5, dt) == 0.0f);
    assert(a.stage == M55_911_DELAY);
    (void)run(&a, &p, true, false, 5, dt);
    assert(a.stage == M55_911_ATTACK);
    assert(run(&a, &p, true, false, 10, dt) > 0.0f);
    assert(a.level < 1.0f);
    (void)run(&a, &p, true, false, 10, dt);
    assert(a.stage == M55_911_DECAY && fabsf(a.level - 1.0f) < 1e-6f);
    (void)run(&a, &p, true, false, 30, dt);
    assert(a.stage == M55_911_SUSTAIN && fabsf(a.level - 0.4f) < 1e-6f);

    (void)run(&a, &p, false, false, 1, dt);
    assert(a.stage == M55_911_RELEASE);
    (void)run(&a, &p, false, false, 25, dt);
    assert(a.level > 0.0f && a.level < 0.4f);
    (void)run(&a, &p, false, false, 30, dt);
    assert(a.stage == M55_911_IDLE && a.level == 0.0f);

    /* A trigger edge retriggers only its own generator while gate remains high. */
    (void)run(&a, &p, true, false, 70, dt);
    assert(a.stage == M55_911_SUSTAIN);
    (void)run(&a, &p, true, true, 1, dt);
    assert(a.stage == M55_911_DELAY && a.elapsed_s == dt);
    (void)run(&a, &p, true, true, 5, dt); /* held trigger is not a repeated edge */
    assert(a.stage == M55_911_DELAY);

    /* Two instances have independent timing and levels (EG-A / EG-B). */
    m55_911_init(&a); m55_911_init(&b);
    const m55_911_params_t fast = { .delay_s=0, .attack_s=0.005f, .decay_s=0.005f, .sustain=0.8f, .release_s=0.01f };
    (void)run(&a, &fast, true, false, 8, dt);
    (void)run(&b, &p, true, false, 8, dt);
    assert(a.level > b.level);
    assert(a.stage != b.stage || fabsf(a.level - b.level) > 0.01f);

    /* Zero-time segments and invalid dt/parameters stay finite and bounded. */
    m55_911_init(&a);
    const m55_911_params_t instant = {0,0,0,1,0};
    (void)run(&a, &instant, true, false, 4, dt);
    assert(a.level == 1.0f && a.stage == M55_911_SUSTAIN);
    (void)m55_911_process(&a, &instant, false, false, NAN);
    /* Releasing during an initial delay must not hold an empty release stage. */
    m55_911_init(&a);
    (void)run(&a, &p, true, false, 3, dt);
    (void)m55_911_process(&a, &p, false, false, dt);
    assert(a.stage == M55_911_IDLE && a.level == 0.0f);

    /* A retrigger from a partial level preserves the legacy remaining-distance attack time. */
    m55_911_init(&a);
    const m55_911_params_t retrig = {0, 0.020f, 0.010f, 0.5f, 0.010f};
    (void)run(&a, &retrig, true, false, 5, dt);
    assert(fabsf(a.level - 0.25f) < 1e-5f);
    (void)m55_911_process(&a, &retrig, true, true, dt);
    (void)run(&a, &retrig, true, true, 13, dt);
    assert(a.stage == M55_911_ATTACK);
    (void)m55_911_process(&a, &retrig, true, false, dt);
    assert(a.stage == M55_911_DECAY && fabsf(a.level - 1.0f) < 1e-6f);

    test_911_mid_decay_note_off();
    test_911_decay_end_without_gate_state_injection();
    /* Defensive state-recovery path: a restored DECAY state with gate low
     * must capture the sustain level before entering RELEASE. */
    m55_911_init(&a);
    a.level = 1.0f;
    a.stage = M55_911_DECAY;
    a.elapsed_s = 0.029f;
    a.gate_prev = false;
    const m55_911_params_t decay_release = {
        .delay_s = 0.0f, .attack_s = 0.01f, .decay_s = 0.03f,
        .sustain = 0.4f, .release_s = 0.05f
    };
    (void)m55_911_process(&a, &decay_release, false, false, dt);
    assert(a.stage == M55_911_RELEASE);
    assert(fabsf(a.release_start - 0.4f) < 1e-6f);
    const float release_sample = m55_911_process(&a, &decay_release, false, false, dt);
    assert(release_sample > 0.38f && release_sample < 0.40f);

    puts("911 contour tests passed");
    return 0;
}
