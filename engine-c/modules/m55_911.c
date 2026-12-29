#include "m55_911.h"
#include <math.h>
#include <string.h>

static float finite_clamp(float x, float lo, float hi, float fallback)
{
    if (!isfinite(x)) return fallback;
    return x < lo ? lo : (x > hi ? hi : x);
}

static void begin_cycle(m55_911_state_t *s, float delay_s)
{
    s->elapsed_s = 0.0f;
    s->segment_start = s->level;
    s->stage = delay_s > 0.0f ? M55_911_DELAY : M55_911_ATTACK;
}

void m55_911_init(m55_911_state_t *s)
{
    if (s) memset(s, 0, sizeof(*s));
}

float m55_911_process(m55_911_state_t *s, const m55_911_params_t *p,
                      bool gate, bool trigger, float dt_s)
{
    if (!s || !p) return 0.0f;
    const float dt = finite_clamp(dt_s, 0.0f, 0.01f, 0.0f);
    const float delay = finite_clamp(p->delay_s, 0.0f, 10.0f, 0.0f);
    const float attack = finite_clamp(p->attack_s, 0.0f, 10.0f, 0.0f);
    const float decay = finite_clamp(p->decay_s, 0.0f, 10.0f, 0.0f);
    const float sustain = finite_clamp(p->sustain, 0.0f, 1.0f, 0.0f);
    const float release = finite_clamp(p->release_s, 0.0f, 10.0f, 0.0f);
    const bool gate_rise = gate && !s->gate_prev;
    const bool trigger_rise = trigger && !s->trigger_prev;
    const bool gate_fall = !gate && s->gate_prev;
    s->gate_prev = gate;
    s->trigger_prev = trigger;

    if (gate_rise || (trigger_rise && gate)) begin_cycle(s, delay);
    if (gate_fall && s->stage == M55_911_DELAY && s->level <= 0.000001f) {
        s->level = 0.0f;
        s->elapsed_s = 0.0f;
        s->stage = M55_911_IDLE;
    } else if (gate_fall && s->stage != M55_911_IDLE && s->stage != M55_911_RELEASE) {
        s->release_start = finite_clamp(s->level, 0.0f, 1.0f, 0.0f);
        s->elapsed_s = 0.0f;
        s->stage = M55_911_RELEASE;
    }

    switch (s->stage) {
        case M55_911_DELAY:
            s->elapsed_s += dt;
            if (s->elapsed_s >= delay) {
                s->elapsed_s = 0.0f;
                s->segment_start = s->level;
                s->stage = M55_911_ATTACK;
            }
            break;
        case M55_911_ATTACK:
            if (attack <= 0.0f) {
                s->level = 1.0f;
                s->elapsed_s = 0.0f;
                s->stage = M55_911_DECAY;
            } else {
                const float attack_duration = attack * (1.0f - s->segment_start);
                if (attack_duration <= 0.0f) {
                    s->level = 1.0f;
                    s->elapsed_s = 0.0f;
                    s->stage = M55_911_DECAY;
                } else {
                    s->elapsed_s += dt;
                    const float ratio = s->elapsed_s / attack_duration;
                    const float t = ratio > 1.0f ? 1.0f : ratio;
                    s->level = s->segment_start + (1.0f - s->segment_start) * t;
                    if (t >= 1.0f) {
                        s->level = 1.0f;
                        s->elapsed_s = 0.0f;
                        s->stage = M55_911_DECAY;
                    }
                }
            }
            break;
        case M55_911_DECAY:
            if (decay <= 0.0f) {
                s->level = sustain;
                s->stage = gate ? M55_911_SUSTAIN : M55_911_RELEASE;
                s->elapsed_s = 0.0f;
                if (!gate) s->release_start = s->level;
            } else {
                s->elapsed_s += dt;
                const float ratio = s->elapsed_s / decay;
                const float t = ratio > 1.0f ? 1.0f : ratio;
                s->level = 1.0f + (sustain - 1.0f) * t;
                if (t >= 1.0f) {
                    s->level = sustain;
                    s->elapsed_s = 0.0f;
                    s->stage = gate ? M55_911_SUSTAIN : M55_911_RELEASE;
                    if (!gate)
                        s->release_start = s->level;
                }
            }
            break;
        case M55_911_SUSTAIN:
            if (gate) s->level = sustain;
            else {
                s->release_start = s->level;
                s->elapsed_s = 0.0f;
                s->stage = M55_911_RELEASE;
            }
            break;
        case M55_911_RELEASE:
            if (release <= 0.0f) {
                s->level = 0.0f;
                s->stage = M55_911_IDLE;
                s->elapsed_s = 0.0f;
            } else {
                s->elapsed_s += dt;
                const float ratio = s->elapsed_s / release;
                const float t = ratio > 1.0f ? 1.0f : ratio;
                s->level = s->release_start * (1.0f - t);
                if (t >= 1.0f || s->level <= 0.000001f) {
                    s->level = 0.0f;
                    s->stage = M55_911_IDLE;
                    s->elapsed_s = 0.0f;
                }
            }
            break;
        default:
            s->level = 0.0f;
            s->stage = M55_911_IDLE;
            s->elapsed_s = 0.0f;
            break;
    }
    s->level = finite_clamp(s->level, 0.0f, 1.0f, 0.0f);
    return s->level;
}
