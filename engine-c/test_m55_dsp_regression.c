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

static void test_pitch_and_validation(void) {
    assert(fabsf(m55_note_to_freq_1v_oct(69, 0, 0, 0, 440) - 440.0f) < 0.001f);
    assert(fabsf(m55_note_to_freq_1v_oct(69, 0, 0, 1, 440) - 880.0f) < 0.001f);
    assert(fabsf(m55_note_to_freq_1v_oct(69, 0, 0, 1, 220) - 440.0f) < 0.001f);
    assert(fabsf(m55_note_to_freq_1v_oct(69, 0, 0, 0, 220) - 220.0f) < 0.001f);
    assert(m55_cable_compatible(M55_SRC_LFO_OUT, M55_DST_VCO1_1V_OCT, M55_SIG_CV));
    assert(m55_cable_compatible(M55_SRC_VCO1_OUT, M55_DST_LFO_RATE, M55_SIG_CV));
    assert(m55_cable_compatible(M55_SRC_VCO2_OUT, M55_DST_LFO_RATE, M55_SIG_CV));
    assert(m55_cable_compatible(M55_SRC_VCO3_OUT, M55_DST_LFO_RATE, M55_SIG_CV));
    assert(!m55_cable_compatible(M55_SRC_NOISE, M55_DST_VCO1_1V_OCT, M55_SIG_AUDIO));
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
    assert(sqrt(diff/1024.0)>1.0e-5); /* PWM must alter the rendered signal. */

    m55_engine_t poly; m55_engine_init(&poly,48000); m55_patch_t pp=poly.current_patch; pp.poly_mode=true;
    assert(m55_engine_try_set_patch(&poly,&pp));
    assert(m55_engine_push_event(&poly,(m55_event_t){.type=M55_EVT_NOTE_ON,.note=48,.velocity=100}));
    assert(m55_engine_push_event(&poly,(m55_event_t){.type=M55_EVT_NOTE_ON,.note=72,.velocity=100}));
    render(&poly,512);
    bool different=false;
    for(int i=0;i<4;i++) if(fabsf(poly.voices[0].vcf_s[i]-poly.voices[1].vcf_s[i])>1.0e-7f) different=true;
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
    assert(!m55_cable_compatible(M55_SRC_EG1_OUT, M55_DST_VCO1_LIN_FM, M55_SIG_AUDIO));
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


static void test_dual_911_production_voice_path(void) {
    m55_engine_t dual; m55_engine_init(&dual, 48000.0f);
    m55_patch_t p = dual.current_patch;
    p.poly_mode = false;
    p.env_model = M55_ENV_MODEL_DUAL_911;
    p.eg_a = (m55_911_params_t){ .delay_s=0.0f, .attack_s=0.05f, .decay_s=0.0f, .sustain=1.0f, .release_s=0.10f };
    p.eg_b = (m55_911_params_t){ .delay_s=0.0f, .attack_s=0.20f, .decay_s=0.0f, .sustain=0.5f, .release_s=0.20f };
    p.vca_base_gain = 1.0f; p.vca_exponential = false;
    p.cable_count = 2;
    p.cables[0] = (m55_cable_t){ M55_SRC_EG1_OUT, M55_DST_VCF_CUTOFF, M55_SIG_CV, 0.75f, true };
    p.cables[1] = (m55_cable_t){ M55_SRC_EG2_OUT, M55_DST_VCA_GAIN, M55_SIG_CV, 0.25f, true };
    assert(m55_cable_compatible(M55_SRC_EG2_OUT, M55_DST_VCA_GAIN, M55_SIG_CV));
    assert(m55_engine_try_set_patch(&dual, &p)); render(&dual, 1);
    note_on(&dual, 60);
    render(&dual, 4800); /* 100 ms: EG-A is complete; EG-B is halfway through its 200 ms attack. */
    assert(dual.voices[0].eg_a_level > 0.999f);
    assert(dual.voices[0].eg_b_level > 0.49f && dual.voices[0].eg_b_level < 0.51f);
    assert(dual.voices[0].eg_a_state.stage == M55_911_SUSTAIN);
    assert(dual.voices[0].eg_b_state.stage == M55_911_ATTACK);
    note_off(&dual, 60); render(&dual, 2400);
    assert(dual.voices[0].eg_a_level > dual.voices[0].eg_b_level);
    assert(!dual.voices[0].gate);

    /* Switching models while a note is held closes the gate and preserves a release tail. */
    m55_engine_t switched; m55_engine_init(&switched, 48000.0f);
    p = switched.current_patch; p.poly_mode = false; p.env_model = M55_ENV_MODEL_DUAL_911;
    p.eg_a = (m55_911_params_t){ .attack_s=0.02f, .decay_s=0.0f, .sustain=1.0f, .release_s=0.2f };
    p.eg_b = (m55_911_params_t){ .attack_s=0.02f, .decay_s=0.0f, .sustain=0.5f, .release_s=0.2f };
    assert(m55_engine_try_set_patch(&switched, &p)); render(&switched, 1); note_on(&switched, 60); render(&switched, 2400);
    p.env_model = M55_ENV_MODEL_LEGACY_ADSR;
    assert(m55_engine_try_set_patch(&switched, &p)); render(&switched, 1);
    assert(!switched.voices[0].gate && switched.voices[0].env_stage == M55_ENV_RELEASE);
    assert(switched.voices[0].env_level > 0.1f);

    /* The selected contour actually controls VCA amplitude; NONE bypasses it. */
    m55_engine_t va, vb; m55_engine_init(&va, 48000.0f); m55_engine_init(&vb, 48000.0f);
    m55_patch_t pa = va.current_patch; pa.poly_mode = false; pa.env_model = M55_ENV_MODEL_DUAL_911;
    pa.eg_a = (m55_911_params_t){ .attack_s=0.05f, .decay_s=0.0f, .sustain=1.0f, .release_s=0.1f };
    pa.eg_b = (m55_911_params_t){ .attack_s=0.20f, .decay_s=0.0f, .sustain=0.5f, .release_s=0.2f };
    pa.vca_base_gain = 1.0f; pa.vca_exponential = false; pa.cable_count = 0;
    pa.vca_env_source = M55_VCA_ENV_EG_A;
    m55_patch_t pb = pa; pb.vca_env_source = M55_VCA_ENV_EG_B;
    assert(m55_engine_try_set_patch(&va, &pa)); assert(m55_engine_try_set_patch(&vb, &pb));
    render(&va, 1); render(&vb, 1); note_on(&va, 60); note_on(&vb, 60);
    double sum_a = 0.0, sum_b = 0.0;
    for (int i=0;i<4800;i++) {
        float xa=0.0f, xb=0.0f; m55_engine_render_f32(&va, &xa, 1u); m55_engine_render_f32(&vb, &xb, 1u);
        sum_a += (double)xa * xa; sum_b += (double)xb * xb;
    }
    const double rms_a = sqrt(sum_a / 4800.0), rms_b = sqrt(sum_b / 4800.0);
    assert(rms_a > rms_b * 1.8);

    /* Schema-1/default patches remain on the original ADSR code path. */
    m55_engine_t legacy; m55_engine_init(&legacy, 48000.0f);
    assert(legacy.current_patch.env_model == M55_ENV_MODEL_LEGACY_ADSR);
    note_on(&legacy, 60); render(&legacy, 4800);
    assert(legacy.voices[0].env_level > 0.80f);
    assert(legacy.voices[0].eg_a_state.stage == M55_911_IDLE);
}


static void test_same_pitch_note_source_ownership(void) {
    m55_engine_t e; m55_engine_init(&e, 48000.0f);
    m55_patch_t p = e.current_patch; p.poly_mode = true; p.env_attack_s = 0.1f;
    assert(m55_engine_try_set_patch(&e, &p)); render(&e, 1);
    assert(m55_engine_push_event(&e, (m55_event_t){ .type=M55_EVT_NOTE_ON, .note=60, .velocity=100, .owner_id=101u }));
    assert(m55_engine_push_event(&e, (m55_event_t){ .type=M55_EVT_NOTE_ON, .note=60, .velocity=90, .owner_id=202u }));
    render(&e, 1);
    unsigned owners = 0; for (int i=0;i<M55_MAX_VOICES;i++) if (e.voices[i].gate && e.voices[i].active_note==60) owners++;
    assert(owners == 2u);
    assert(m55_engine_push_event(&e, (m55_event_t){ .type=M55_EVT_NOTE_OFF, .note=60, .owner_id=101u }));
    render(&e, 1);
    bool owner101 = false, owner202 = false;
    for (int i=0;i<M55_MAX_VOICES;i++) {
        if (e.voices[i].gate && e.voices[i].owner_id==101u) owner101 = true;
        if (e.voices[i].gate && e.voices[i].owner_id==202u) owner202 = true;
    }
    assert(!owner101 && owner202); /* one source's Note Off must not silence another source's same pitch */
    /* Owner 0 preserves the legacy wildcard release semantics. */
    assert(m55_engine_push_event(&e, (m55_event_t){ .type=M55_EVT_NOTE_OFF, .note=60 }));
    render(&e, 1);
    for (int i=0;i<M55_MAX_VOICES;i++) assert(!e.voices[i].gate || e.voices[i].active_note != 60);
}

static void test_event_queue_overflow(void) {
    m55_engine_t e; m55_engine_init(&e,48000);
    for(unsigned i=0;i<M55_EVENT_QUEUE_CAP-1u;i++) assert(m55_engine_push_event(&e,(m55_event_t){.type=M55_EVT_NOTE_OFF,.note=60}));
    assert(!m55_engine_push_event(&e,(m55_event_t){.type=M55_EVT_NOTE_OFF,.note=60}));
    assert(m55_engine_get_dropped_events(&e)==1);
    render(&e,1); /* audio consumer drains all queued events */
    assert(m55_engine_push_event(&e,(m55_event_t){.type=M55_EVT_NOTE_OFF,.note=60}));
    render(&e,1);
    assert(m55_engine_get_dropped_events(&e)==1);
}
int main(void) {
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
    test_vertical_slice_note_range_and_cable_removal();
    test_dual_911_production_voice_path();
    test_same_pitch_note_source_ownership();
    test_event_queue_overflow();
    puts("PASS: M55 DSP regression tests");
    return 0;
}
