#include "m55_952_ctrl.h"
#include "m55_911.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static m55_952_output_t take(m55_952_ctrl_t *c)
{
    m55_952_output_t out;
    memset(&out, 0, sizeof out);
    m55_952_ctrl_take_output(c, &out);
    return out;
}

static void test_952_off_noop(void)
{
    m55_952_ctrl_t c;
    m55_952_ctrl_init(&c);
    assert(sizeof c <= 768u);
    assert(m55_952_ctrl_note_on(&c, 60u));
    assert(m55_952_ctrl_note_off(&c, 60u));
    m55_952_output_t out = take(&c);
    assert(out.held_owner_count == 0u && out.gate == 0u && out.trigger_rise == 0u);
}

static void test_952_priority_low_high_last(void)
{
    const uint8_t notes[] = {60u, 67u, 64u};
    const uint8_t low_after[] = {60u, 60u, 60u, 60u, 60u, 60u};
    const uint8_t high_after[] = {60u, 67u, 67u, 64u, 60u, 60u};
    const uint8_t last_after[] = {60u, 67u, 64u, 64u, 60u, 60u};
    const m55_952_priority_t priorities[] = {
        M55_952_PRIO_LOW, M55_952_PRIO_HIGH, M55_952_PRIO_LAST
    };
    const uint8_t *expected[] = {low_after, high_after, last_after};
    for (size_t p = 0; p < 3u; ++p) {
        m55_952_ctrl_t c;
        m55_952_ctrl_init(&c);
        assert(m55_952_ctrl_configure(&c, M55_952_MONO_RETRIG, priorities[p],
                                      M55_952_RETRIG_NONE));
        for (size_t i = 0; i < 3u; ++i) {
            assert(m55_952_ctrl_note_on(&c, notes[i]));
            assert(take(&c).active_note == expected[p][i]);
        }
        assert(m55_952_ctrl_note_off(&c, 67u));
        assert(take(&c).active_note == expected[p][3]);
        assert(m55_952_ctrl_note_off(&c, 64u));
        assert(take(&c).active_note == expected[p][4]);
        assert(m55_952_ctrl_note_off(&c, 60u));
        m55_952_output_t out = take(&c);
        assert(out.gate == 0u && out.held_owner_count == 0u);
        assert(out.active_note == expected[p][5]);
    }
}

static void test_952_retrig_any_vs_extreme(void)
{
    m55_952_ctrl_t c;
    m55_952_output_t out;
    m55_952_ctrl_init(&c);
    assert(m55_952_ctrl_configure(&c, M55_952_MONO_RETRIG, M55_952_PRIO_LOW,
                                  M55_952_RETRIG_ANY_NEW_KEY));
    assert(m55_952_ctrl_note_on(&c, 60u));
    assert(take(&c).trigger_rise == 0u);
    assert(m55_952_ctrl_note_on(&c, 64u));
    out = take(&c);
    assert(out.gate == 1u && out.active_note == 60u && out.trigger_rise == 1u);

    assert(m55_952_ctrl_configure(&c, M55_952_MONO_RETRIG, M55_952_PRIO_LOW,
                                  M55_952_RETRIG_NEW_EXTREME));
    assert(m55_952_ctrl_note_on(&c, 62u));
    assert(take(&c).trigger_rise == 0u);
    assert(m55_952_ctrl_note_on(&c, 65u));
    assert(take(&c).trigger_rise == 1u);

    assert(m55_952_ctrl_configure(&c, M55_952_MONO_RETRIG, M55_952_PRIO_LOW,
                                  M55_952_RETRIG_NONE));
    assert(m55_952_ctrl_note_on(&c, 66u));
    assert(take(&c).trigger_rise == 0u);
}

static void run_911(m55_911_state_t *s, const m55_911_params_t *p,
                    bool gate, bool trigger, unsigned count, float dt)
{
    for (unsigned i = 0; i < count; ++i) {
        const float y = m55_911_process(s, p, gate, trigger, dt);
        assert(isfinite(y) && y >= 0.0f && y <= 1.0f);
    }
}

static void test_952_active_911_retrigger(void)
{
    const float dt = 0.001f;
    const m55_911_params_t p = {0.0f, 0.010f, 0.040f, 0.25f, 0.050f};
    m55_952_ctrl_t c;
    m55_952_output_t out;
    m55_911_state_t eg;

    m55_952_ctrl_init(&c);
    assert(m55_952_ctrl_configure(&c, M55_952_MONO_RETRIG, M55_952_PRIO_LOW,
                                  M55_952_RETRIG_ANY_NEW_KEY));
    assert(m55_952_ctrl_note_on(&c, 60u));
    out = take(&c);
    m55_911_init(&eg);
    run_911(&eg, &p, out.gate != 0u, false, 1u, dt);
    run_911(&eg, &p, true, false, 22u, dt);
    assert(eg.stage == M55_911_DECAY);
    assert(m55_952_ctrl_note_on(&c, 64u));
    out = take(&c);
    assert(out.trigger_rise == 1u);
    run_911(&eg, &p, true, out.trigger_rise != 0u, 1u, dt);
    assert(eg.stage == M55_911_ATTACK);

    m55_911_init(&eg);
    run_911(&eg, &p, true, false, 1u, dt);
    run_911(&eg, &p, true, false, 50u, dt);
    assert(eg.stage == M55_911_SUSTAIN);
    assert(m55_952_ctrl_note_on(&c, 65u));
    out = take(&c);
    assert(out.trigger_rise == 1u);
    run_911(&eg, &p, true, out.trigger_rise != 0u, 1u, dt);
    assert(eg.stage == M55_911_ATTACK);
}

static void test_952_owner_refcounts_for_cc123(void)
{
    m55_952_ctrl_t c;
    m55_952_output_t out;
    m55_952_ctrl_init(&c);
    assert(m55_952_ctrl_configure(&c, M55_952_MONO_RETRIG, M55_952_PRIO_LOW,
                                  M55_952_RETRIG_NONE));
    /* App ownership admits two different source tokens for the same pitch. */
    assert(m55_952_ctrl_note_on(&c, 60u));
    assert(m55_952_ctrl_note_on(&c, 60u));
    out = take(&c);
    assert(out.held_owner_count == 2u && out.gate == 1u);
    assert(m55_952_ctrl_note_off(&c, 60u));
    out = take(&c);
    assert(out.held_owner_count == 1u && out.gate == 1u && out.active_note == 60u);
    assert(m55_952_ctrl_note_off(&c, 60u));
    out = take(&c);
    assert(out.held_owner_count == 0u && out.gate == 0u);
}

static void test_952_disconnect_recovery(void)
{
    m55_952_ctrl_t c;
    m55_952_output_t out;
    m55_952_ctrl_init(&c);
    assert(m55_952_ctrl_configure(&c, M55_952_MONO_RETRIG, M55_952_PRIO_LOW,
                                  M55_952_RETRIG_NONE));
    assert(m55_952_ctrl_note_on(&c, 60u));
    assert(m55_952_ctrl_note_on(&c, 64u));
    assert(m55_952_ctrl_note_on(&c, 67u));
    assert(m55_952_ctrl_note_off(&c, 60u));
    out = take(&c);
    assert(out.held_owner_count == 2u && out.gate == 1u && out.active_note == 64u);
    assert(m55_952_ctrl_note_off(&c, 64u));
    out = take(&c);
    assert(out.held_owner_count == 1u && out.gate == 1u && out.active_note == 67u);
    assert(m55_952_ctrl_note_off(&c, 67u));
    out = take(&c);
    assert(out.held_owner_count == 0u && out.gate == 0u && out.active_note == 67u);
}

static void test_952_capacity(void)
{
    m55_952_ctrl_t c;
    m55_952_output_t out;
    m55_952_ctrl_init(&c);
    assert(m55_952_ctrl_configure(&c, M55_952_MONO_RETRIG, M55_952_PRIO_LOW,
                                  M55_952_RETRIG_NONE));
    for (uint16_t i = 0u; i < 96u; ++i) {
        assert(m55_952_ctrl_note_on(&c, 40u));
    }
    out = take(&c);
    assert(out.held_owner_count == 96u && out.gate == 1u);
    assert(!m55_952_ctrl_note_on(&c, 40u));
    assert(out.held_owner_count == 96u);
    for (uint16_t i = 0u; i < 96u; ++i) assert(m55_952_ctrl_note_off(&c, 40u));
    out = take(&c);
    assert(out.held_owner_count == 0u && out.gate == 0u);
}

int main(void)
{
    test_952_off_noop();
    test_952_priority_low_high_last();
    test_952_retrig_any_vs_extreme();
    test_952_active_911_retrigger();
    test_952_owner_refcounts_for_cc123();
    test_952_disconnect_recovery();
    test_952_capacity();
    puts("952 mono retrigger controller tests passed");
    return 0;
}
