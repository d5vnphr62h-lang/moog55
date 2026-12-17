#include "m55_911.h"
#include <math.h>
#include <string.h>

static float finite_clamp(float x, float lo, float hi, float fallback) {
    if (!isfinite(x)) return fallback;
    return x < lo ? lo : (x > hi ? hi : x);
}

static m55_911_params_t sanitize(const m55_911_params_t *p) {
    m55_911_params_t q;
    q.initial_delay_s = finite_clamp(p->initial_delay_s, 0.0f, 10.0f, 0.0f);
    q.rise_s = finite_clamp(p->rise_s, 0.0f, 10.0f, 0.01f);
    q.decay_s = finite_clamp(p->decay_s, 0.0f, 10.0f, 0.1f);
    q.sustain_level = finite_clamp(p->sustain_level, 0.0f, 1.0f, 0.7f);
    q.final_decay_s = finite_clamp(p->final_decay_s, 0.0f, 10.0f, 0.2f);
    return q;
}

static void enter_stage(m55_911_t *eg, m55_911_stage_t stage) {
    eg->stage = stage;
    eg->segment_start = eg->level;
    eg->segment_elapsed = 0.0f;
}

void m55_911_init(m55_911_t *eg, float sample_rate) {
    if (!eg) return;
    memset(eg, 0, sizeof(*eg));
    eg->sample_rate = (isfinite(sample_rate) && sample_rate >= 1000.0f &&
                       sample_rate <= 192000.0f) ? sample_rate : 48000.0f;
    eg->stage = M55_911_IDLE;
}

void m55_911_reset(m55_911_t *eg) {
    if (!eg) return;
    eg->level = 0.0f;
    eg->segment_start = 0.0f;
    eg->segment_elapsed = 0.0f;
    eg->previous_trigger = false;
    eg->gate = false;
    eg->stage = M55_911_IDLE;
}

static float ramp(m55_911_t *eg, float target, float duration, float dt) {
    if (duration <= 0.0f) {
        eg->level = target;
        return target;
    }
    eg->segment_elapsed += dt;
    const float t = finite_clamp(eg->segment_elapsed / duration, 0.0f, 1.0f, 1.0f);
    eg->level = eg->segment_start + (target - eg->segment_start) * t;
    return eg->level;
}

float m55_911_process(m55_911_t *eg, const m55_911_params_t *params,
                      bool gate, bool trigger) {
    if (!eg || !params) return 0.0f;
    const m55_911_params_t p = sanitize(params);
    const float dt = 1.0f / eg->sample_rate;
    const bool trigger_rise = trigger && !eg->previous_trigger;
    const bool gate_fall = eg->gate && !gate;
    eg->previous_trigger = trigger;
    eg->gate = gate;

    if (trigger_rise) {
        eg->level = 0.0f;
        enter_stage(eg, p.initial_delay_s > 0.0f ?
                    M55_911_INITIAL_DELAY : M55_911_RISE);
    } else if (gate_fall && eg->stage != M55_911_IDLE &&
               eg->stage != M55_911_FINAL_DECAY) {
        enter_stage(eg, M55_911_FINAL_DECAY);
    }

    switch (eg->stage) {
        case M55_911_INITIAL_DELAY:
            eg->level = 0.0f;
            eg->segment_elapsed += dt;
            if (eg->segment_elapsed >= p.initial_delay_s)
                enter_stage(eg, M55_911_RISE);
            break;
        case M55_911_RISE:
            (void)ramp(eg, 1.0f, p.rise_s, dt);
            if (p.rise_s <= 0.0f || eg->segment_elapsed >= p.rise_s)
                enter_stage(eg, M55_911_DECAY);
            break;
        case M55_911_DECAY:
            (void)ramp(eg, p.sustain_level, p.decay_s, dt);
            if (p.decay_s <= 0.0f || eg->segment_elapsed >= p.decay_s) {
                eg->level = p.sustain_level;
                eg->stage = M55_911_SUSTAIN;
            }
            break;
        case M55_911_SUSTAIN:
            eg->level = p.sustain_level;
            break;
        case M55_911_FINAL_DECAY:
            (void)ramp(eg, 0.0f, p.final_decay_s, dt);
            if (p.final_decay_s <= 0.0f || eg->segment_elapsed >= p.final_decay_s) {
                eg->level = 0.0f;
                enter_stage(eg, M55_911_IDLE);
            }
            break;
        case M55_911_IDLE:
        default:
            eg->level = 0.0f;
            break;
    }
    eg->level = finite_clamp(eg->level, 0.0f, 1.0f, 0.0f);
    return eg->level;
}

m55_911_stage_t m55_911_stage(const m55_911_t *eg) {
    return eg ? eg->stage : M55_911_IDLE;
}
