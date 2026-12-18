#include "../engine-c/m55_dsp.h"
#include <stdio.h>
#include <assert.h>

static void emit(m55_engine_t *e) {
    float out = 0.0f;
    m55_engine_render_f32(e, &out, 1u);
    const m55_voice_t *v = &e->voices[0];
    printf("%.9f %.9f %d %d %d\n", v->eg_a_level, v->eg_b_level,
           (int)v->eg_a_state.stage, (int)v->eg_b_state.stage, v->gate ? 1 : 0);
}
int main(void) {
    m55_engine_t e; m55_engine_init(&e, 48000.0f);
    m55_patch_t p = e.current_patch;
    p.poly_mode = false; p.env_model = M55_ENV_MODEL_DUAL_911; p.cable_count = 0;
    p.eg_a = (m55_911_params_t){ .delay_s=0.003f, .attack_s=0.05f, .decay_s=0.10f, .sustain=0.70f, .release_s=0.08f };
    p.eg_b = (m55_911_params_t){ .delay_s=0.0f, .attack_s=0.20f, .decay_s=0.10f, .sustain=0.35f, .release_s=0.15f };
    assert(m55_engine_try_set_patch(&e, &p));
    emit(&e); /* apply schema-2 patch */
    assert(m55_engine_push_event(&e, (m55_event_t){ .type=M55_EVT_NOTE_ON, .note=60, .velocity=100, .owner_id=17u }));
    for (int i=0;i<16000;i++) emit(&e);
    assert(m55_engine_push_event(&e, (m55_event_t){ .type=M55_EVT_NOTE_OFF, .note=60, .owner_id=17u }));
    for (int i=0;i<7200;i++) emit(&e);
    return 0;
}
