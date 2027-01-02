#include "m55_dsp.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void render(m55_engine_t *e, size_t frames) {
    float block[256];
    while (frames) {
        size_t n = frames > 256 ? 256 : frames;
        m55_engine_render_f32(e, block, n);
        for (size_t i = 0; i < n; ++i) assert(isfinite(block[i]) && block[i] >= -1.0f && block[i] <= 1.0f);
        frames -= n;
    }
}
static void setup_patch(m55_engine_t *e, m55_patch_t *p) {
    m55_engine_init(e, 48000.0f);
    *p = e->current_patch;
    p->poly_mode = false;
    p->cable_count = 0;
    p->env_attack_s = 0.01f;
    p->env_decay_s = 0.10f;
    p->env_sustain = 0.5f;
    p->env_release_s = 0.05f;
    assert(m55_engine_try_set_patch(e, p));
    render(e, 1); /* consume patch before events */
}
static void note_on(m55_engine_t *e, uint8_t note) {
    assert(m55_engine_push_event(e, (m55_event_t){ .type=M55_EVT_NOTE_ON, .note=note, .velocity=100 }));
    render(e, 1);
}
static void note_off(m55_engine_t *e, uint8_t note) {
    assert(m55_engine_push_event(e, (m55_event_t){ .type=M55_EVT_NOTE_OFF, .note=note }));
    render(e, 1);
}
static void setup_vertical_slice(m55_engine_t *e, m55_patch_t *p) {
    m55_engine_init(e, 48000.0f);
    *p = e->current_patch;
    p->poly_mode = false;
    p->mix[0] = 1.0f; p->mix[1] = 0.0f; p->mix[2] = 0.0f;
    p->noise_mix = 0.0f;
    p->vco_wave[0] = M55_WAVE_SAW;
    p->env_attack_s = 0.005f; p->env_decay_s = 0.01f; p->env_sustain = 1.0f; p->env_release_s = 0.05f;
    p->vcf_cutoff_hz = 300.0f; p->vcf_resonance = 0.2f;
    p->vca_base_gain = 1.0f; p->vca_exponential = false; p->master_gain = 1.0f;
    p->lfo_pitch = 0.0f; p->lfo_amp = 0.0f;
    p->cable_count = 0;
    assert(m55_engine_try_set_patch(e, p));
    render(e, 1);
}


static void test_native_dual_911_engine(void)
{
    m55_engine_t e;
    m55_engine_init(&e, 48000.0f);
    m55_patch_t p = e.current_patch;
    p.poly_mode = false;
    p.env_model = M55_ENV_MODEL_911_DUAL;
    p.eg_a_params = (m55_911_params_t){ .delay_s=0.030f, .attack_s=0.120f, .decay_s=0.250f, .sustain=0.25f, .release_s=0.40f };
    p.eg_b_params = (m55_911_params_t){ .delay_s=0.0f, .attack_s=0.005f, .decay_s=0.020f, .sustain=0.80f, .release_s=0.050f };
    p.cable_count = 2;
    p.cables[0] = (m55_cable_t){ M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.75f, true };
    p.cables[1] = (m55_cable_t){ M55_SRC_EG2_OUT, M55_DST_VCA_GAIN, M55_SIG_CV, 0.65f, true };
    assert(m55_cable_compatible(M55_SRC_EG2_OUT, M55_DST_VCA_GAIN, M55_SIG_CV));
    assert(!m55_cable_compatible(M55_SRC_EG2_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV));
    assert(m55_engine_try_set_patch(&e, &p));
    render(&e, 1);
    note_on(&e, 60);
    render(&e, 480); /* ~10 ms: EG-A is still delayed; EG-B has completed attack. */
    assert(e.current_patch.env_model == M55_ENV_MODEL_911_DUAL);
    assert(e.voices[0].eg_a_state.stage == M55_911_DELAY);
    assert(e.voices[0].eg_a_level == 0.0f);
    assert(e.voices[0].eg_b_level > 0.80f);
    assert(e.voices[0].eg_a_level != e.voices[0].eg_b_level);

    note_off(&e, 60);
    render(&e, 3000);
    assert(e.voices[0].eg_a_state.stage == M55_911_IDLE);
    assert(e.voices[0].eg_b_state.stage == M55_911_IDLE);
    assert(e.voices[0].eg_a_level == 0.0f && e.voices[0].eg_b_level == 0.0f);
}

static void test_dual_911_retrigger_inside_trigger_pulse(void)
{
    m55_engine_t e;
    m55_engine_init(&e, 48000.0f);
    m55_patch_t p = e.current_patch;
    p.poly_mode = false;
    p.env_model = M55_ENV_MODEL_911_DUAL;
    p.eg_a_params = (m55_911_params_t){ .delay_s=0.05f, .attack_s=0.1f, .decay_s=0.1f, .sustain=0.5f, .release_s=0.05f };
    p.eg_b_params = p.eg_a_params;
    p.cable_count = 0;
    assert(m55_engine_try_set_patch(&e, &p));
    render(&e, 1);
    note_on(&e, 60);
    render(&e, 12);
    assert(e.voices[0].trig_samples_rem > 0u);
    const float before = e.voices[0].eg_a_state.elapsed_s;
    assert(before > 10.0f / 48000.0f);
    note_on(&e, 62);
    assert(e.voices[0].trig_samples_rem > 0u);
    assert(e.voices[0].eg_a_state.elapsed_s <= 1.01f / 48000.0f);
    assert(e.voices[0].eg_b_state.elapsed_s <= 1.01f / 48000.0f);
    assert(e.voices[0].eg_a_state.elapsed_s < before / 4.0f);
}

static void test_pitch_and_validation(void) {
    assert(fabsf(m55_note_to_freq_1v_oct(69, 0, 0, 0, 440) - 440.0f) < 0.001f);
    assert(fabsf(m55_note_to_freq_1v_oct(69, 0, 0, 1, 440) - 880.0f) < 0.001f);
    assert(fabsf(m55_note_to_freq_1v_oct(69, 0, 0, 1, 220) - 440.0f) < 0.001f);
    assert(fabsf(m55_note_to_freq_1v_oct(69, 0, 0, 0, 220) - 220.0f) < 0.001f);
    assert(m55_cable_compatible(M55_SRC_LFO_OUT, M55_DST_VCO1_1V_OCT, M55_SIG_CV));
    assert(m55_cable_compatible(M55_SRC_LFO_OUT, M55_DST_VCO1_PWM, M55_SIG_CV));
    assert(m55_cable_compatible(M55_SRC_EG1_OUT, M55_DST_VCO2_PWM, M55_SIG_CV));
    assert(!m55_cable_compatible(M55_SRC_NOISE, M55_DST_VCO1_PWM, M55_SIG_AUDIO));
    assert(m55_cable_compatible(M55_SRC_VCO1_OUT, M55_DST_LFO_RATE, M55_SIG_CV));
    assert(m55_cable_compatible(M55_SRC_VCO2_OUT, M55_DST_LFO_RATE, M55_SIG_CV));
    assert(m55_cable_compatible(M55_SRC_VCO3_OUT, M55_DST_LFO_RATE, M55_SIG_CV));
    assert(!m55_cable_compatible(M55_SRC_NOISE, M55_DST_VCO1_1V_OCT, M55_SIG_AUDIO));
    assert(m55_cable_compatible(M55_SRC_VCO1_OUT, M55_DST_VCO2_SYNC, M55_SIG_TRIGGER));
    assert(m55_cable_compatible(M55_SRC_VCO1_OUT, M55_DST_VCO3_SYNC, M55_SIG_TRIGGER));
    assert(m55_cable_compatible(M55_SRC_VCO2_OUT, M55_DST_VCO3_SYNC, M55_SIG_TRIGGER));
    assert(!m55_cable_compatible(M55_SRC_VCO2_OUT, M55_DST_VCO2_SYNC, M55_SIG_TRIGGER));
    assert(!m55_cable_compatible(M55_SRC_VCO3_OUT, M55_DST_VCO3_SYNC, M55_SIG_TRIGGER));
    assert(!m55_cable_compatible(M55_SRC_VCO1_OUT, M55_DST_VCO2_SYNC, M55_SIG_CV));
    m55_engine_t e;
    const float bad_rates[] = { NAN, INFINITY, -INFINITY, 0.0f, 1000.0f, 192001.0f, 500000.0f };
    for (size_t i = 0; i < sizeof(bad_rates)/sizeof(bad_rates[0]); ++i) {
        m55_engine_init(&e, bad_rates[i]); assert(e.sample_rate == 48000.0f);
    }
    const float good_rates[] = { 22050.0f, 44100.0f, 48000.0f, 96000.0f };
    for (size_t i = 0; i < sizeof(good_rates)/sizeof(good_rates[0]); ++i) {
        m55_engine_init(&e, good_rates[i]); assert(e.sample_rate == good_rates[i]);
    }
    m55_engine_init(&e, NAN); assert(e.sample_rate == 48000.0f);
    m55_patch_t p=e.current_patch; p.env_sustain=NAN; p.vco_wave[0]=(m55_wave_t)99;
    p.noise_mode=(m55_noise_mode_t)-5;
    p.cable_count=1; p.cables[0]=(m55_cable_t){ .src=M55_SRC_NOISE, .dst=M55_DST_VCO1_1V_OCT, .sig_type=M55_SIG_AUDIO, .amount=1, .enabled=true };
    assert(m55_engine_try_set_patch(&e,&p)); render(&e,8);
    assert(e.current_patch.env_sustain == 0.0f);
    assert(e.current_patch.vco_wave[0] == M55_WAVE_SAW);
    assert(e.current_patch.noise_mode == M55_NOISE_WHITE);
    assert(e.current_patch.cable_count == 0);
}
static void test_note_off_during_attack(void) {
    m55_engine_t e; m55_patch_t p; setup_patch(&e,&p);
    p.env_attack_s=0.25f; p.env_release_s=0.05f; assert(m55_engine_try_set_patch(&e,&p)); render(&e,1);
    note_on(&e,60); render(&e,480); assert(e.voices[0].env_stage==M55_ENV_ATTACK);
    float before=e.voices[0].env_level; note_off(&e,60);
    assert(e.voices[0].env_stage==M55_ENV_RELEASE);
    assert(e.voices[0].release_start_level <= before + 1e-6f);
    render(&e,2400); assert(e.voices[0].env_stage==M55_ENV_IDLE);
}
static void test_note_off_during_decay(void) {
    m55_engine_t e; m55_patch_t p; setup_patch(&e,&p);
    p.env_attack_s=0.005f; p.env_decay_s=1.0f; assert(m55_engine_try_set_patch(&e,&p)); render(&e,1);
    note_on(&e,61); render(&e,480); assert(e.voices[0].env_stage==M55_ENV_DECAY);
    float before=e.voices[0].env_level; note_off(&e,61);
    assert(e.voices[0].env_stage==M55_ENV_RELEASE);
    assert(fabsf(e.voices[0].release_start_level-before)<0.002f);
}
static void test_note_off_during_sustain_and_release_curve(void) {
    m55_engine_t e; m55_patch_t p; setup_patch(&e,&p);
    p.env_attack_s=0.005f; p.env_decay_s=0.005f; p.env_sustain=0.4f; p.env_release_s=0.04f;
    assert(m55_engine_try_set_patch(&e,&p)); render(&e,1); note_on(&e,62); render(&e,1000);
    assert(e.voices[0].env_stage==M55_ENV_SUSTAIN);
    assert(fabsf(e.voices[0].env_level-0.4f)<0.002f);
    note_off(&e,62); assert(e.voices[0].env_stage==M55_ENV_RELEASE);
    float last=e.voices[0].env_level;
    for(int i=0;i<8;i++){render(&e,240);float now=e.voices[0].env_level;assert(now<=last+1e-6f);assert(now>=0.0f);last=now;}
    render(&e,2400); assert(e.voices[0].env_stage==M55_ENV_IDLE); assert(e.voices[0].env_level==0.0f);
}
static void test_wrong_mono_note_off_and_velocity_zero(void) {
    m55_engine_t e; m55_patch_t p; setup_patch(&e,&p);
    note_on(&e,64); note_off(&e,60); assert(e.voices[0].gate); assert(e.voices[0].active_note==64);
    assert(m55_engine_push_event(&e,(m55_event_t){.type=M55_EVT_NOTE_ON,.note=64,.velocity=0})); render(&e,1);
    assert(!e.voices[0].gate); assert(e.voices[0].env_stage==M55_ENV_RELEASE);
    assert(!m55_engine_push_event(&e,(m55_event_t){.type=M55_EVT_NOTE_ON,.note=64,.velocity=128}));
    assert(!m55_engine_push_event(&e,(m55_event_t){.type=M55_EVT_PARAM,.param_id=1,.value=0.5f}));
}
static void test_polyphony_and_voice_stealing(void) {
    m55_engine_t e; m55_engine_init(&e,48000); m55_patch_t p=e.current_patch; p.poly_mode=true; p.cable_count=0; p.env_attack_s=.1f;
    assert(m55_engine_try_set_patch(&e,&p)); render(&e,1);
    for(uint8_t n=50;n<58;n++) assert(m55_engine_push_event(&e,(m55_event_t){.type=M55_EVT_NOTE_ON,.note=n,.velocity=100}));
    render(&e,1);
    for(int i=0;i<8;i++) assert(e.voices[i].gate);
    assert(m55_engine_push_event(&e,(m55_event_t){.type=M55_EVT_NOTE_ON,.note=80,.velocity=100})); render(&e,1);
    bool found=false; for(int i=0;i<8;i++) if(e.voices[i].active_note==80) found=true; assert(found);
    e.voice_clock=UINT32_MAX-2u;
    for(int i=0;i<8;i++) e.voices[i].age=(uint32_t)(UINT32_MAX-10u+i);
    assert(m55_engine_push_event(&e,(m55_event_t){.type=M55_EVT_NOTE_ON,.note=81,.velocity=100})); render(&e,1);
    found=false; for(int i=0;i<8;i++) if(e.voices[i].active_note==81) found=true; assert(found);
    assert(e.voices[0].active_note==81); /* voice 0 had the oldest age across uint32 wrap */
}
static void test_lfo_feedback_and_patch_queues(void) {
    m55_engine_t baseline, modulated;
    m55_engine_init(&baseline,48000); m55_engine_init(&modulated,48000);
    m55_patch_t p=modulated.current_patch;
    p.cable_count=1; p.cables[0]=(m55_cable_t){.src=M55_SRC_EG1_OUT,.dst=M55_DST_LFO_RATE,.sig_type=M55_SIG_CV,.amount=1.0f,.enabled=true};
    assert(m55_engine_try_set_patch(&modulated,&p));
    assert(m55_engine_push_event(&modulated,(m55_event_t){.type=M55_EVT_NOTE_ON,.note=69,.velocity=100}));
    render(&baseline,480); render(&modulated,480);
    assert(isfinite(modulated.lfo_prev_sample));
    assert(modulated.lfo_phase > baseline.lfo_phase); /* EG1 CV must raise the global LFO rate. */
    /* LFO self-feedback must publish a finite, changing previous sample. */
    p=modulated.current_patch;
    p.cables[0]=(m55_cable_t){.src=M55_SRC_LFO_OUT,.dst=M55_DST_LFO_RATE,.sig_type=M55_SIG_CV,.amount=0.5f,.enabled=true};
    assert(m55_engine_try_set_patch(&modulated,&p)); render(&modulated,1024);
    assert(isfinite(modulated.lfo_prev_sample)); assert(fabsf(modulated.lfo_prev_sample)>0.001f);
    /* SPSC patch queue: exact capacity, overflow, consumer drain, then recovery. */
    m55_engine_t queue_engine; m55_engine_init(&queue_engine,48000); p=queue_engine.current_patch;
    for(unsigned i=0;i<M55_PATCH_QUEUE_CAP-1u;i++) assert(m55_engine_try_set_patch(&queue_engine,&p));
    assert(!m55_engine_try_set_patch(&queue_engine,&p)); assert(m55_engine_get_dropped_patches(&queue_engine)==1);
    render(&queue_engine, M55_PATCH_QUEUE_CAP-1u);
    assert(m55_engine_try_set_patch(&queue_engine,&p));
    assert(m55_engine_get_dropped_patches(&queue_engine)==1);
}
static void test_lfo_vco_sources_and_voice_cable_effect(void) {
    const uint8_t srcs[3] = { M55_SRC_VCO1_OUT, M55_SRC_VCO2_OUT, M55_SRC_VCO3_OUT };
    for (int k=0;k<3;k++) {
        m55_engine_t base, mod; m55_engine_init(&base,48000); m55_engine_init(&mod,48000);
        m55_patch_t p=mod.current_patch; p.poly_mode=false; p.cable_count=1;
        p.cables[0]=(m55_cable_t){.src=srcs[k],.dst=M55_DST_LFO_RATE,.sig_type=M55_SIG_CV,.amount=1.0f,.enabled=true};
        assert(m55_engine_try_set_patch(&mod,&p));
        assert(m55_engine_push_event(&base,(m55_event_t){.type=M55_EVT_NOTE_ON,.note=69,.velocity=100}));
        assert(m55_engine_push_event(&mod,(m55_event_t){.type=M55_EVT_NOTE_ON,.note=69,.velocity=100}));
        render(&base,2048); render(&mod,2048);
        assert(fabsf(mod.lfo_phase-base.lfo_phase)>1.0e-7f);
    }
    /* A stem-level LFO -> VCA cable must change output from an identical initial state. */
    m55_engine_t base, mod; m55_engine_init(&base,48000); m55_engine_init(&mod,48000);
    m55_patch_t p=mod.current_patch; p.poly_mode=false; p.cable_count=1;
    p.cables[0]=(m55_cable_t){.src=M55_SRC_LFO_OUT,.dst=M55_DST_VCA_GAIN,.sig_type=M55_SIG_CV,.amount=0.5f,.enabled=true};
    assert(m55_engine_try_set_patch(&mod,&p));
    assert(m55_engine_push_event(&base,(m55_event_t){.type=M55_EVT_NOTE_ON,.note=69,.velocity=100}));
    assert(m55_engine_push_event(&mod,(m55_event_t){.type=M55_EVT_NOTE_ON,.note=69,.velocity=100}));
    float a[512],b[512]; m55_engine_render_f32(&base,a,512); m55_engine_render_f32(&mod,b,512);
    double ra=0.0,rb=0.0; for(int i=0;i<512;i++){ra+=(double)a[i]*a[i];rb+=(double)b[i]*b[i];}
    assert(fabs(sqrt(ra/512.0)-sqrt(rb/512.0))>1.0e-6);
}
static void test_pwm_and_per_voice_filter_state(void) {
    m55_engine_t narrow, wide; m55_engine_init(&narrow,48000); m55_engine_init(&wide,48000);
    m55_patch_t pn=narrow.current_patch, pw=wide.current_patch;
    pn.poly_mode=false; pw.poly_mode=false;
    pn.vco_wave[0]=M55_WAVE_RECT; pw.vco_wave[0]=M55_WAVE_RECT;
    pn.vco_pw[0]=0.20f; pw.vco_pw[0]=0.80f;
    assert(m55_engine_try_set_patch(&narrow,&pn)); assert(m55_engine_try_set_patch(&wide,&pw));
    assert(m55_engine_push_event(&narrow,(m55_event_t){.type=M55_EVT_NOTE_ON,.note=60,.velocity=110}));
    assert(m55_engine_push_event(&wide,(m55_event_t){.type=M55_EVT_NOTE_ON,.note=60,.velocity=110}));
    float a[1024],b[1024]; m55_engine_render_f32(&narrow,a,1024); m55_engine_render_f32(&wide,b,1024);
    double diff=0.0; for(int i=0;i<1024;i++){double d=(double)a[i]-(double)b[i];diff+=d*d;}
    assert(sqrt(diff/1024.0)>1.0e-5); /* static PWM must alter the rendered signal. */

    m55_engine_t pwm_base, pwm_mod; m55_engine_init(&pwm_base,48000); m55_engine_init(&pwm_mod,48000);
    m55_patch_t pb=pwm_base.current_patch, pm=pwm_mod.current_patch;
    pb.poly_mode=false; pm.poly_mode=false;
    pb.vco_wave[0]=M55_WAVE_RECT; pm.vco_wave[0]=M55_WAVE_RECT;
    pb.vco_pw[0]=pm.vco_pw[0]=0.5f; pb.env_attack_s=pm.env_attack_s=0.001f;
    pb.env_sustain=pm.env_sustain=1.0f; pb.cable_count=0; pm.cable_count=1;
    pm.cables[0]=(m55_cable_t){M55_SRC_LFO_OUT,M55_DST_VCO1_PWM,M55_SIG_CV,0.8f,true};
    assert(m55_engine_try_set_patch(&pwm_base,&pb)); assert(m55_engine_try_set_patch(&pwm_mod,&pm));
    assert(m55_engine_push_event(&pwm_base,(m55_event_t){.type=M55_EVT_NOTE_ON,.note=60,.velocity=110}));
    assert(m55_engine_push_event(&pwm_mod,(m55_event_t){.type=M55_EVT_NOTE_ON,.note=60,.velocity=110}));
    float pba[1024], pma[1024]; m55_engine_render_f32(&pwm_base,pba,1024); m55_engine_render_f32(&pwm_mod,pma,1024);
    double pwm_diff=0.0; for(int i=0;i<1024;i++){double d=(double)pba[i]-(double)pma[i];pwm_diff+=d*d;}
    assert(sqrt(pwm_diff/1024.0)>1.0e-6); /* CV -> pulse-width must be audible. */

    m55_engine_t poly; m55_engine_init(&poly,48000); m55_patch_t pp=poly.current_patch; pp.poly_mode=true;
    assert(m55_engine_try_set_patch(&poly,&pp));
    assert(m55_engine_push_event(&poly,(m55_event_t){.type=M55_EVT_NOTE_ON,.note=48,.velocity=100}));
    assert(m55_engine_push_event(&poly,(m55_event_t){.type=M55_EVT_NOTE_ON,.note=72,.velocity=100}));
    render(&poly,512);
    bool different=false;
    for(int i=0;i<4;i++) if(fabsf(poly.voices[0].vcf.stage[i]-poly.voices[1].vcf.stage[i])>1.0e-7f) different=true;
    assert(different); /* each voice must retain an independent filter state */
}

static void test_vcf_and_lin_fm_cable_effects(void) {
    m55_engine_t base_vcf, mod_vcf;
    m55_engine_init(&base_vcf, 48000.0f);
    m55_engine_init(&mod_vcf, 48000.0f);
    m55_patch_t p = mod_vcf.current_patch;
    p.poly_mode = false;
    p.vcf_cutoff_hz = 300.0f;
    p.cable_count = 1;
    p.cables[0] = (m55_cable_t){
        .src = M55_SRC_EG1_OUT, .dst = M55_DST_VCF_CUTOFF,
        .sig_type = M55_SIG_CV, .amount = 0.75f, .enabled = true
    };
    assert(m55_engine_try_set_patch(&mod_vcf, &p));
    note_on(&base_vcf, 60);
    note_on(&mod_vcf, 60);
    float a[256], b[256];
    m55_engine_render_f32(&base_vcf, a, 256);
    m55_engine_render_f32(&mod_vcf, b, 256);
    double dsum = 0.0;
    for (int i = 0; i < 256; i++) {
        double d = (double)a[i] - (double)b[i];
        dsum += d * d;
    }
    assert(sqrt(dsum / 256.0) > 1.0e-6);

    assert(m55_cable_compatible(M55_SRC_VCO2_OUT, M55_DST_VCO1_LIN_FM, M55_SIG_AUDIO));
    assert(m55_cable_compatible(M55_SRC_VCO1_OUT, M55_DST_VCO3_LIN_FM, M55_SIG_AUDIO));
    assert(!m55_cable_compatible(M55_SRC_EG1_OUT, M55_DST_VCO1_LIN_FM, M55_SIG_AUDIO));
}

static void test_vco3_lin_fm_cable_effect(void) {
    m55_engine_t base, mod;
    m55_engine_init(&base, 48000.0f); m55_engine_init(&mod, 48000.0f);
    m55_patch_t p = mod.current_patch;
    p.poly_mode = false; p.mix[0] = 0.0f; p.mix[1] = 0.0f; p.mix[2] = 1.0f;
    p.vco_wave[0] = M55_WAVE_SINE; p.vco_wave[2] = M55_WAVE_SAW; p.vco_fm_index[2] = 1.0f;
    p.cable_count = 1;
    p.cables[0] = (m55_cable_t){ M55_SRC_VCO1_OUT, M55_DST_VCO3_LIN_FM, M55_SIG_AUDIO, 1.0f, true };
    m55_patch_t baseline_patch = base.current_patch;
    baseline_patch.poly_mode = false; baseline_patch.mix[0] = 0.0f; baseline_patch.mix[1] = 0.0f; baseline_patch.mix[2] = 1.0f;
    baseline_patch.vco_wave[0] = M55_WAVE_SINE; baseline_patch.vco_wave[2] = M55_WAVE_SAW;
    baseline_patch.vco_fm_index[2] = 1.0f; baseline_patch.cable_count = 0;
    assert(m55_engine_try_set_patch(&base, &baseline_patch));
    assert(m55_engine_try_set_patch(&mod, &p));
    note_on(&base, 60); note_on(&mod, 60);
    float a[4096], b[4096];
    m55_engine_render_f32(&base, a, 4096); m55_engine_render_f32(&mod, b, 4096);
    double sum = 0.0;
    for (int i = 0; i < 4096; ++i) { const double d = (double)a[i] - (double)b[i]; sum += d * d; }
    assert(sqrt(sum / 4096.0) > 1.0e-6);
}

static void test_vco1_hard_sync_resets_vco2_phase(void)
{
    m55_engine_t base, synced;
    m55_engine_init(&base, 48000.0f);
    m55_engine_init(&synced, 48000.0f);
    m55_patch_t p = base.current_patch;
    p.poly_mode = false;
    p.vco_wave[0] = M55_WAVE_SINE;
    p.vco_wave[1] = M55_WAVE_SINE;
    p.vco_base_hz[0] = 110.0f;
    p.vco_base_hz[1] = 165.0f; /* 3:2 ratio: natural slave phase differs at each master wrap. */
    p.mix[0] = 0.0f; p.mix[1] = 1.0f; p.mix[2] = 0.0f;
    p.noise_mix = 0.0f;
    p.env_attack_s = 0.001f; p.env_sustain = 1.0f; p.env_release_s = 0.05f;
    p.vca_base_gain = 1.0f; p.vca_exponential = false; p.master_gain = 1.0f;
    p.vcf_cutoff_hz = 18000.0f; p.vcf_resonance = 0.0f;
    p.cable_count = 0;
    assert(m55_engine_try_set_patch(&base, &p));
    m55_patch_t sync_patch = p;
    sync_patch.cable_count = 1;
    sync_patch.cables[0] = (m55_cable_t){
        .src = M55_SRC_VCO1_OUT, .dst = M55_DST_VCO2_SYNC,
        .sig_type = M55_SIG_TRIGGER, .amount = 1.0f, .enabled = true
    };
    assert(m55_engine_try_set_patch(&synced, &sync_patch));
    render(&base, 1); render(&synced, 1);
    note_on(&base, 60); note_on(&synced, 60);
    float a[4096], b[4096];
    m55_engine_render_f32(&base, a, 4096);
    m55_engine_render_f32(&synced, b, 4096);
    double diff = 0.0;
    for (int i = 0; i < 4096; ++i) {
        const double d = (double)a[i] - (double)b[i];
        diff += d * d;
    }
    assert(sqrt(diff / 4096.0) > 1.0e-5); /* VCO1 sync must audibly reset VCO2's phase. */
}

/* Exercise each dedicated VCO hard-sync tuple against an identical no-cable
 * baseline. The destination oscillator is the only audible VCO; a 2:3
 * frequency ratio makes natural slave phase differ at master wrap points. */
static void assert_vco_sync_route_changes_render(uint8_t source, uint8_t destination,
                                                  unsigned master_index, unsigned slave_index)
{
    m55_engine_t base, synced;
    m55_engine_init(&base, 48000.0f);
    m55_engine_init(&synced, 48000.0f);
    m55_patch_t p = base.current_patch;
    p.poly_mode = false;
    p.vco_wave[master_index] = M55_WAVE_SINE;
    p.vco_wave[slave_index] = M55_WAVE_SINE;
    p.vco_base_hz[master_index] = 110.0f;
    p.vco_base_hz[slave_index] = 165.0f;
    p.mix[0] = p.mix[1] = p.mix[2] = 0.0f;
    p.mix[slave_index] = 1.0f;
    p.noise_mix = 0.0f;
    p.env_attack_s = 0.001f;
    p.env_sustain = 1.0f;
    p.env_release_s = 0.05f;
    p.vca_base_gain = 1.0f;
    p.vca_exponential = false;
    p.master_gain = 1.0f;
    p.vcf_cutoff_hz = 18000.0f;
    p.vcf_resonance = 0.0f;
    p.cable_count = 0;
    assert(m55_cable_compatible(source, destination, M55_SIG_TRIGGER));
    assert(m55_engine_try_set_patch(&base, &p));
    p.cable_count = 1;
    p.cables[0] = (m55_cable_t){
        .src = source, .dst = destination, .sig_type = M55_SIG_TRIGGER,
        .amount = 1.0f, .enabled = true
    };
    assert(m55_engine_try_set_patch(&synced, &p));
    render(&base, 1);
    render(&synced, 1);
    note_on(&base, 60);
    note_on(&synced, 60);
    float a[4096], b[4096];
    m55_engine_render_f32(&base, a, 4096);
    m55_engine_render_f32(&synced, b, 4096);
    double diff = 0.0;
    for (size_t i = 0; i < 4096; ++i) {
        const double d = (double)a[i] - (double)b[i];
        diff += d * d;
    }
    assert(sqrt(diff / 4096.0) > 1.0e-5);
}

static void test_all_three_vco_hard_sync_routes(void)
{
    assert_vco_sync_route_changes_render(M55_SRC_VCO1_OUT, M55_DST_VCO2_SYNC, 0u, 1u);
    assert_vco_sync_route_changes_render(M55_SRC_VCO1_OUT, M55_DST_VCO3_SYNC, 0u, 2u);
    assert_vco_sync_route_changes_render(M55_SRC_VCO2_OUT, M55_DST_VCO3_SYNC, 1u, 2u);
}

static void test_vertical_slice_note_range_and_cable_removal(void) {
    m55_engine_t keys; m55_patch_t p;
    setup_vertical_slice(&keys, &p);
    for (uint8_t note = 53; note <= 79; ++note) {
        note_on(&keys, note);
        assert(keys.voices[0].gate);
        assert(keys.voices[0].active_note == note);
        note_off(&keys, note);
        assert(!keys.voices[0].gate);
    }

    m55_engine_t baseline, connected, restored;
    m55_patch_t base_patch, connected_patch;
    setup_vertical_slice(&baseline, &base_patch);
    setup_vertical_slice(&connected, &connected_patch);
    setup_vertical_slice(&restored, &base_patch);
    connected_patch.cable_count = 1;
    connected_patch.cables[0] = (m55_cable_t){
        .src = M55_SRC_EG1_OUT, .dst = M55_DST_VCF_CUTOFF,
        .sig_type = M55_SIG_CV, .amount = 0.75f, .enabled = true
    };
    assert(m55_engine_try_set_patch(&connected, &connected_patch));
    render(&connected, 1);

    assert(m55_engine_try_set_patch(&restored, &connected_patch));
    render(&restored, 1);
    assert(m55_engine_try_set_patch(&restored, &base_patch));
    render(&restored, 1);

    note_on(&baseline, 55); note_on(&connected, 55); note_on(&restored, 55);
    float a[1024], b[1024], c[1024];
    m55_engine_render_f32(&baseline, a, 1024);
    m55_engine_render_f32(&connected, b, 1024);
    m55_engine_render_f32(&restored, c, 1024);
    double changed = 0.0, restored_diff = 0.0;
    for (int i = 0; i < 1024; ++i) {
        const double d = (double)a[i] - (double)b[i];
        const double r = (double)a[i] - (double)c[i];
        changed += d * d;
        restored_diff += r * r;
    }
    assert(sqrt(changed / 1024.0) > 1.0e-6); /* EG -> VCF CV affects audio. */
    assert(sqrt(restored_diff / 1024.0) < 1.0e-8); /* Removing the cable restores the no-cable route. */
}

static void test_fx_drive_queue_and_waveshaper(void)
{
    m55_engine_t dry, driven, queued;
    m55_patch_t p;
    setup_vertical_slice(&dry, &p);
    setup_vertical_slice(&driven, &p);
    note_on(&dry, 60);
    note_on(&driven, 60);

    const m55_fx_params_t drive = {
        .drive = 1.0f, .delay_mix = 0.0f, .delay_time_s = 0.35f,
        .delay_feedback = 0.35f, .reverb_mix = 0.0f, .reverb_decay_s = 2.0f
    };
    assert(m55_engine_try_set_fx(&driven, &drive));
    float a[1024], b[1024];
    m55_engine_render_f32(&dry, a, 1024);
    m55_engine_render_f32(&driven, b, 1024);
    assert(driven.fx_current.drive == 1.0f);
    assert(fabsf(driven.drive_k - 15.0f) < 0.0001f);
    double diff = 0.0, rms = 0.0;
    for (int i = 0; i < 1024; ++i) {
        assert(isfinite(b[i]) && b[i] >= -1.0f && b[i] <= 1.0f);
        const double d = (double)a[i] - (double)b[i];
        diff += d * d;
        rms += (double)b[i] * (double)b[i];
    }
    assert(sqrt(diff / 1024.0) > 1.0e-5); /* drive measurably changes the signal */
    assert(rms > 1.0e-5);

    m55_engine_init(&queued, 48000.0f);
    m55_fx_params_t invalid = {
        .drive = NAN, .delay_mix = 2.0f, .delay_time_s = -1.0f,
        .delay_feedback = INFINITY, .reverb_mix = -1.0f, .reverb_decay_s = 100.0f
    };
    assert(m55_engine_try_set_fx(&queued, &invalid));
    render(&queued, 1);
    assert(queued.fx_current.drive == 0.0f);
    assert(queued.fx_current.delay_mix == 1.0f);
    assert(queued.fx_current.delay_time_s == 0.01f);
    assert(queued.fx_current.delay_feedback == 0.0f);
    assert(queued.fx_current.reverb_mix == 0.0f);
    assert(queued.fx_current.reverb_decay_s == 6.0f);

    m55_engine_init(&queued, 48000.0f);
    for (unsigned i = 0; i < M55_FX_QUEUE_CAP - 1u; ++i)
        assert(m55_engine_try_set_fx(&queued, &drive));
    assert(!m55_engine_try_set_fx(&queued, &drive));
    assert(queued.dropped_fx == 1u);
    render(&queued, 1);
    assert(m55_engine_try_set_fx(&queued, &drive));
}

static void test_fixed_delay_line(void)
{
    m55_engine_t dry, delayed, max_delay;
    m55_patch_t p;
    setup_vertical_slice(&dry, &p);
    setup_vertical_slice(&delayed, &p);
    note_on(&dry, 60);
    note_on(&delayed, 60);

    const m55_fx_params_t fx = {
        .drive = 0.0f, .delay_mix = 1.0f, .delay_time_s = 0.01f,
        .delay_feedback = 0.65f, .reverb_mix = 0.0f, .reverb_decay_s = 2.0f
    };
    assert(m55_engine_try_set_fx(&delayed, &fx));
    float a[2048], b[2048];
    m55_engine_render_f32(&dry, a, 2048);
    m55_engine_render_f32(&delayed, b, 2048);
    assert(delayed.fx_current.delay_mix == 1.0f);
    assert(delayed.delay_samples == 480u);
    assert(delayed.delay_write == 2050u); /* setup_vertical_slice and note_on each render one sample */
    double tail_diff = 0.0, tail_energy = 0.0;
    for (int i = 480; i < 2048; ++i) {
        assert(isfinite(b[i]) && b[i] >= -1.0f && b[i] <= 1.0f);
        const double d = (double)a[i] - (double)b[i];
        tail_diff += d * d;
        tail_energy += (double)b[i] * (double)b[i];
    }
    assert(sqrt(tail_diff / (2048.0 - 480.0)) > 1.0e-5); /* delayed signal is audible */
    assert(tail_energy > 1.0e-5);

    m55_engine_init(&max_delay, 48000.0f);
    m55_fx_params_t max_fx = { .drive=0.0f, .delay_mix=1.0f, .delay_time_s=100.0f,
                               .delay_feedback=0.9f, .reverb_mix=0.0f, .reverb_decay_s=2.0f };
    assert(m55_engine_try_set_fx(&max_delay, &max_fx));
    render(&max_delay, 1);
    assert(max_delay.fx_current.delay_time_s == 1.2f);
    assert(max_delay.delay_samples == M55_DELAY_MAX_SAMPLES - 1u);
}

static void test_schroeder_reverb(void)
{
    m55_engine_t dry, wet;
    m55_patch_t p;
    setup_vertical_slice(&dry, &p);
    setup_vertical_slice(&wet, &p);
    note_on(&dry, 60);
    note_on(&wet, 60);

    const m55_fx_params_t fx = {
        .drive = 0.0f, .delay_mix = 0.0f, .delay_time_s = 0.35f,
        .delay_feedback = 0.0f, .reverb_mix = 1.0f, .reverb_decay_s = 2.0f
    };
    assert(m55_engine_try_set_fx(&wet, &fx));
    float a[8192], b[8192];
    m55_engine_render_f32(&dry, a, 8192);
    m55_engine_render_f32(&wet, b, 8192);
    assert(wet.fx_current.reverb_mix == 1.0f);
    assert(wet.fx_current.reverb_decay_s == 2.0f);
    double tail_diff = 0.0, tail_energy = 0.0;
    for (int i = 1800; i < 8192; ++i) {
        assert(isfinite(b[i]) && b[i] >= -1.0f && b[i] <= 1.0f);
        const double d = (double)a[i] - (double)b[i];
        tail_diff += d * d;
        tail_energy += (double)b[i] * (double)b[i];
    }
    assert(sqrt(tail_diff / (8192.0 - 1800.0)) > 1.0e-5);
    assert(tail_energy > 1.0e-5);
    assert(wet.reverb_comb_idx[0] == (8194u % M55_REVERB_COMB1_SAMPLES));
}

static void test_panic_discards_pending_note_ons(void) {
    m55_engine_t e; m55_engine_init(&e,48000);
    assert(m55_engine_push_event(&e,(m55_event_t){.type=M55_EVT_NOTE_ON,.note=60,.velocity=100}));
    assert(m55_engine_push_event(&e,(m55_event_t){.type=M55_EVT_NOTE_ON,.note=64,.velocity=100}));
    assert(m55_engine_discard_pending_events(&e)==2u);
    render(&e,1);
    for (unsigned i=0;i<M55_MAX_VOICES;i++) assert(!e.voices[i].gate);
    /* A new event after the panic boundary must still be accepted and rendered. */
    assert(m55_engine_push_event(&e,(m55_event_t){.type=M55_EVT_NOTE_ON,.note=67,.velocity=100}));
    render(&e,1);
    int found=0;
    for (unsigned i=0;i<M55_MAX_VOICES;i++)
        if (e.voices[i].gate && e.voices[i].active_note==67u) found=1;
    assert(found);
}

static void test_patch_sanitization_preserves_ui_ranges(void) {
    m55_engine_t e; m55_engine_init(&e,48000);
    m55_patch_t p=e.current_patch;
    p.master_gain=2.0f;
    p.vca_base_gain=2.0f;
    p.lfo_rate_hz=0.01f;
    p.lfo_pitch=2.0f;
    p.lfo_amp=2.0f;
    p.glide_s=5.0f;
    p.mix[0]=p.mix[1]=p.mix[2]=2.0f;
    p.vco_fm_index[0]=p.vco_fm_index[1]=p.vco_fm_index[2]=16.0f;
    assert(m55_engine_try_set_patch(&e,&p));
    render(&e,1);
    assert(fabsf(e.current_patch.master_gain-2.0f)<0.0001f);
    assert(fabsf(e.current_patch.vca_base_gain-2.0f)<0.0001f);
    assert(fabsf(e.current_patch.lfo_rate_hz-0.01f)<0.0001f);
    /* Verify the effective oscillator rate, not only patch readback. */
    assert(fabsf(e.lfo_phase-(0.01f/48000.0f))<1.0e-8f);
    /* Also verify the upper end after a second queued patch snapshot. */
    p=e.current_patch;
    p.lfo_rate_hz=30.0f;
    assert(m55_engine_try_set_patch(&e,&p));
    {
        const float phase_before=e.lfo_phase;
        render(&e,1);
        assert(fabsf((e.lfo_phase-phase_before)-(30.0f/48000.0f))<1.0e-7f);
    }
    assert(fabsf(e.current_patch.lfo_rate_hz-30.0f)<0.0001f);
    assert(fabsf(e.current_patch.lfo_pitch-2.0f)<0.0001f);
    assert(fabsf(e.current_patch.lfo_amp-2.0f)<0.0001f);
    assert(fabsf(e.current_patch.glide_s-5.0f)<0.0001f);
    for (unsigned i=0;i<3;i++) {
        assert(fabsf(e.current_patch.mix[i]-2.0f)<0.0001f);
        assert(fabsf(e.current_patch.vco_fm_index[i]-16.0f)<0.0001f);
    }
}

static void test_event_queue_overflow(void) {
    m55_engine_t e; m55_engine_init(&e,48000);
    for(unsigned i=0;i<M55_EVENT_QUEUE_CAP-1u;i++) assert(m55_engine_push_event(&e,(m55_event_t){.type=M55_EVT_NOTE_OFF,.note=60}));
    assert(!m55_engine_push_event(&e,(m55_event_t){.type=M55_EVT_NOTE_OFF,.note=60}));
    assert(m55_engine_get_dropped_events(&e)==1);
    render(&e,1); /* audio consumer drains queued events */
    assert(m55_engine_push_event(&e,(m55_event_t){.type=M55_EVT_NOTE_OFF,.note=60}));
    render(&e,1);
    assert(m55_engine_get_dropped_events(&e)==1);

    /* Non-critical Note On cannot consume the final 16 slots reserved for
     * Note Off/CC123 release bursts; the critical path can use that reserve. */
    m55_engine_t priority; m55_engine_init(&priority,48000);
    for (unsigned i=0;i<M55_EVENT_QUEUE_CAP-1u-M55_EVENT_QUEUE_CRITICAL_RESERVE;i++)
        assert(m55_engine_push_event(&priority,(m55_event_t){.type=M55_EVT_NOTE_ON,.note=(uint8_t)(i%128u),.velocity=100}));
    assert(!m55_engine_push_event(&priority,(m55_event_t){.type=M55_EVT_NOTE_ON,.note=60,.velocity=100}));
    for (unsigned i=0;i<M55_EVENT_QUEUE_CRITICAL_RESERVE;i++)
        assert(m55_engine_push_event(&priority,(m55_event_t){.type=M55_EVT_NOTE_OFF,.note=(uint8_t)(i%128u)}));
    assert(!m55_engine_push_event(&priority,(m55_event_t){.type=M55_EVT_NOTE_OFF,.note=60}));
    assert(m55_engine_get_dropped_events(&priority)==2u);
}
static void test_stereo_render_pitch_spread_and_mono_fold_down(void)
{
    m55_engine_t stereo, mono;
    m55_patch_t p;
    float left[512], right[512], folded[512], reference[512];
    setup_vertical_slice(&mono, &p);
    p.poly_mode = true;
    p.master_gain = 0.2f;
    p.env_attack_s = 0.001f;
    p.env_decay_s = 0.001f;
    p.env_sustain = 1.0f;
    assert(m55_engine_try_set_patch(&mono, &p));
    m55_engine_init(&stereo, 48000.0f);
    assert(m55_engine_try_set_patch(&stereo, &p));
    {
        const m55_fx_params_t fx = { .drive = 0.25f, .delay_mix = 0.3f,
            .delay_time_s = 0.05f, .delay_feedback = 0.2f,
            .reverb_mix = 0.2f, .reverb_decay_s = 1.5f };
        assert(m55_engine_try_set_fx(&mono, &fx));
        assert(m55_engine_try_set_fx(&stereo, &fx));
    }
    render(&mono, 1);
    m55_engine_render_f32(&stereo, reference, 1);
    assert(m55_engine_push_event(&mono, (m55_event_t){ .type=M55_EVT_NOTE_ON, .note=48, .velocity=100 }));
    assert(m55_engine_push_event(&mono, (m55_event_t){ .type=M55_EVT_NOTE_ON, .note=84, .velocity=100 }));
    assert(m55_engine_push_event(&stereo, (m55_event_t){ .type=M55_EVT_NOTE_ON, .note=48, .velocity=100 }));
    assert(m55_engine_push_event(&stereo, (m55_event_t){ .type=M55_EVT_NOTE_ON, .note=84, .velocity=100 }));
    m55_engine_render_f32(&mono, reference, 1);
    m55_engine_render_stereo_f32(&stereo, left, right, 1);
    m55_engine_render_f32(&mono, reference, 512);
    m55_engine_render_stereo_f32(&stereo, left, right, 512);
    double side_difference = 0.0;
    for (size_t i = 0; i < 512; ++i) {
        assert(isfinite(left[i]) && isfinite(right[i]));
        assert(fabsf(left[i]) <= 1.0f && fabsf(right[i]) <= 1.0f);
        folded[i] = 0.5f * (left[i] + right[i]);
        side_difference += fabs((double)left[i] - (double)right[i]);
        assert(fabsf(folded[i] - reference[i]) < 2.0e-5f);
    }
    assert(side_difference > 0.01);
}
/* High-polyphony clipping regression for the production stereo renderer.
 * The centre may saturate, but the stereo fold-down must remain identical to
 * the mono API because only the side component is limited. */
static void test_stereo_render_high_poly_clipping_preserves_mono_fold_down(void)
{
    m55_engine_t mono, stereo;
    m55_patch_t p;
    float reference[2048], left[2048], right[2048];
    setup_vertical_slice(&mono, &p);
    p.poly_mode = true;
    p.master_gain = 2.0f;
    p.vca_base_gain = 2.0f;
    p.vca_exponential = false;
    p.vcf_cutoff_hz = 18000.0f;
    p.vcf_resonance = 0.0f;
    p.env_attack_s = 0.001f;
    p.env_decay_s = 0.001f;
    p.env_sustain = 1.0f;
    p.mix[0] = 2.0f;
    p.mix[1] = 2.0f;
    p.mix[2] = 2.0f;
    assert(m55_engine_try_set_patch(&mono, &p));
    m55_engine_init(&stereo, 48000.0f);
    assert(m55_engine_try_set_patch(&stereo, &p));
    render(&mono, 1);
    render(&stereo, 1);

    const uint8_t notes[] = { 36, 43, 48, 55, 60, 67, 72, 84 };
    for (size_t i = 0; i < sizeof notes / sizeof notes[0]; ++i) {
        const m55_event_t event = { .type=M55_EVT_NOTE_ON, .note=notes[i], .velocity=127 };
        assert(m55_engine_push_event(&mono, event));
        assert(m55_engine_push_event(&stereo, event));
    }
    m55_engine_render_f32(&mono, reference, 2048);
    m55_engine_render_stereo_f32(&stereo, left, right, 2048);

    size_t clipped_centres = 0;
    size_t near_clipped_centres_with_side = 0;
    for (size_t i = 0; i < 2048; ++i) {
        assert(isfinite(reference[i]) && isfinite(left[i]) && isfinite(right[i]));
        assert(fabsf(reference[i]) <= 1.0f);
        assert(fabsf(left[i]) <= 1.0f && fabsf(right[i]) <= 1.0f);
        if (fabsf(reference[i]) >= 0.9999f) ++clipped_centres;
        if (fabsf(reference[i]) >= 0.95f && fabsf(left[i] - right[i]) > 1.0e-5f)
            ++near_clipped_centres_with_side;
        const float folded = 0.5f * (left[i] + right[i]);
        assert(fabsf(folded - reference[i]) < 2.0e-5f);
    }
    assert(clipped_centres > 0u);
    assert(near_clipped_centres_with_side > 0u);
}

static void test_stereo_render_mono_mode_is_centered(void)
{
    m55_engine_t e;
    float left[256], right[256];
    m55_patch_t p;
    setup_vertical_slice(&e, &p);
    p.poly_mode = false;
    assert(m55_engine_try_set_patch(&e, &p));
    render(&e, 1);
    assert(m55_engine_push_event(&e, (m55_event_t){ .type=M55_EVT_NOTE_ON, .note=60, .velocity=100 }));
    m55_engine_render_stereo_f32(&e, left, right, 256);
    for (size_t i = 0; i < 256; ++i)
        assert(fabsf(left[i] - right[i]) < 1.0e-7f);
}

static void test_mono_pitch_only_event_preserves_gate_and_envelope(void)
{
    m55_engine_t e;
    m55_patch_t p;
    setup_vertical_slice(&e, &p);
    p.poly_mode = false;
    p.glide_s = 0.0f;
    p.env_model = M55_ENV_MODEL_911_DUAL;
    p.eg_a_params = (m55_911_params_t){0.0f, 0.001f, 0.001f, 0.5f, 0.05f};
    p.eg_b_params = p.eg_a_params;
    assert(m55_engine_try_set_patch(&e, &p));
    render(&e, 1);
    note_on(&e, 60u);
    render(&e, 128u);
    assert(e.voices[0].gate);
    assert(e.voices[0].active_note == 60u);
    assert(e.voices[0].eg_a_state.stage == M55_911_SUSTAIN);
    assert(e.voices[0].trig_samples_rem == 0u);

    assert(m55_engine_push_event(&e, (m55_event_t){
        .type = M55_EVT_NOTE_PITCH, .note = 64u
    }));
    render(&e, 1u);
    assert(e.voices[0].gate);
    assert(e.voices[0].active_note == 64u);
    assert(fabsf(e.voices[0].pitch - 64.0f) < 1e-6f);
    assert(e.voices[0].eg_a_state.stage == M55_911_SUSTAIN);
    assert(e.voices[0].trig_samples_rem == 0u);
}


/* Exact-tuple Patch Matrix coverage for both external CV inputs to every VCO.
 * Each comparison uses an identical no-cable baseline and observes only the
 * destination oscillator. Non-destination oscillator phase must remain equal.
 */
static void assert_external_cv_vco_route(uint8_t source, uint8_t destination,
                                         unsigned oscillator, bool pwm_route)
{
    m55_engine_t baseline, routed;
    m55_engine_init(&baseline, 48000.0f);
    m55_engine_init(&routed, 48000.0f);
    m55_patch_t a = baseline.current_patch;
    m55_patch_t b = routed.current_patch;
    a.poly_mode = false;
    b.poly_mode = false;
    a.cable_count = 0u;
    b.cable_count = 1u;
    for (unsigned i = 0; i < 3u; ++i) {
        a.mix[i] = b.mix[i] = (i == oscillator) ? 1.0f : 0.0f;
        a.vco_wave[i] = b.vco_wave[i] = pwm_route ? M55_WAVE_RECT : M55_WAVE_SINE;
        a.vco_base_hz[i] = b.vco_base_hz[i] = 110.0f;
        a.vco_pw[i] = b.vco_pw[i] = 0.5f;
    }
    a.noise_mix = b.noise_mix = 0.0f;
    a.vcf_cutoff_hz = b.vcf_cutoff_hz = 18000.0f;
    a.vcf_resonance = b.vcf_resonance = 0.0f;
    a.vca_base_gain = b.vca_base_gain = 1.0f;
    a.vca_exponential = b.vca_exponential = false;
    a.env_attack_s = b.env_attack_s = 0.0005f;
    a.env_decay_s = b.env_decay_s = 0.001f;
    a.env_sustain = b.env_sustain = 1.0f;
    a.cables[0] = (m55_cable_t){ source, destination, M55_SIG_CV, 1.0f, true };
    assert(m55_cable_compatible(source, destination, M55_SIG_CV));
    assert(m55_engine_try_set_patch(&baseline, &a));
    assert(m55_engine_try_set_patch(&routed, &b));
    assert(m55_engine_push_event(&baseline, (m55_event_t){
        .type=M55_EVT_EXT, .param_id=(uint16_t)(source == M55_SRC_EXT1 ? 0u : 1u), .value=0.8f }));
    assert(m55_engine_push_event(&routed, (m55_event_t){
        .type=M55_EVT_EXT, .param_id=(uint16_t)(source == M55_SRC_EXT1 ? 0u : 1u), .value=0.8f }));
    note_on(&baseline, 69u);
    note_on(&routed, 69u);

    float out_a[1024], out_b[1024];
    m55_engine_render_f32(&baseline, out_a, 1024u);
    m55_engine_render_f32(&routed, out_b, 1024u);

    for (unsigned i = 0; i < 3u; ++i) {
        if (i != oscillator)
            assert(fabsf(baseline.voices[0].phase[i] - routed.voices[0].phase[i]) < 1.0e-8f);
    }
    if (pwm_route) {
        double diff = 0.0;
        for (unsigned i = 0; i < 1024u; ++i) {
            const double d = (double)out_a[i] - (double)out_b[i];
            diff += d * d;
        }
        assert(sqrt(diff / 1024.0) > 1.0e-6);
    } else {
        const float phase_difference = fabsf(baseline.voices[0].phase[oscillator] -
                                             routed.voices[0].phase[oscillator]);
        if (phase_difference <= 1.0e-4f) {
            fprintf(stderr, "EXT CV pitch route failed: src=%u dst=%u ext0=%.3f ext1=%.3f base_phase=%.9f routed_phase=%.9f\\n",
                    (unsigned)source, (unsigned)destination, baseline.ext[0], baseline.ext[1],
                    baseline.voices[0].phase[oscillator], routed.voices[0].phase[oscillator]);
        }
        assert(phase_difference > 1.0e-4f);
    }
}

static void test_external_cv_routes_to_all_vco_pitch_and_pwm_destinations(void)
{
    const uint8_t sources[2] = { M55_SRC_EXT1, M55_SRC_EXT2 };
    const uint8_t pitch_destinations[3] = {
        M55_DST_VCO1_1V_OCT, M55_DST_VCO2_1V_OCT, M55_DST_VCO3_1V_OCT
    };
    const uint8_t pwm_destinations[3] = {
        M55_DST_VCO1_PWM, M55_DST_VCO2_PWM, M55_DST_VCO3_PWM
    };
    for (unsigned s = 0; s < 2u; ++s) {
        for (unsigned osc = 0; osc < 3u; ++osc) {
            assert_external_cv_vco_route(sources[s], pitch_destinations[osc], osc, false);
            assert_external_cv_vco_route(sources[s], pwm_destinations[osc], osc, true);
        }
    }
}

int main(void) {
    test_panic_discards_pending_note_ons();
    test_patch_sanitization_preserves_ui_ranges();
    test_native_dual_911_engine();
    test_dual_911_retrigger_inside_trigger_pulse();
    test_pitch_and_validation();
    test_note_off_during_attack();
    test_note_off_during_decay();
    test_note_off_during_sustain_and_release_curve();
    test_wrong_mono_note_off_and_velocity_zero();
    test_polyphony_and_voice_stealing();
    test_lfo_feedback_and_patch_queues();
    test_lfo_vco_sources_and_voice_cable_effect();
    test_pwm_and_per_voice_filter_state();
    test_vcf_and_lin_fm_cable_effects();
    test_vco3_lin_fm_cable_effect();
    test_vco1_hard_sync_resets_vco2_phase();
    test_all_three_vco_hard_sync_routes();
    test_vertical_slice_note_range_and_cable_removal();
    test_fx_drive_queue_and_waveshaper();
    test_fixed_delay_line();
    test_schroeder_reverb();
    test_stereo_render_pitch_spread_and_mono_fold_down();
    test_stereo_render_high_poly_clipping_preserves_mono_fold_down();
    test_stereo_render_mono_mode_is_centered();
    test_event_queue_overflow();
    test_mono_pitch_only_event_preserves_gate_and_envelope();
    test_external_cv_routes_to_all_vco_pitch_and_pwm_destinations();
    puts("PASS: M55 DSP regression tests");
    return 0;
}
