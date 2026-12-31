/* Host-only persistence tests. Compile the production user_patches.c directly
 * against a deterministic fake fm1-base store; no production code is copied. */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>

#include "../user_patches.c"

static uint8_t store_bytes[OBJ_NOBJ][PLAT_STORE_MAX];
static uint32_t store_lengths[OBJ_NOBJ];
static int fail_next_save;
static int factory_aux_calls;
static int factory_aux_fail;

int plat_store_size(uint32_t obj)
{
    if (obj >= OBJ_NOBJ || store_lengths[obj] == 0u) return -1;
    return (int)store_lengths[obj];
}

int plat_store_load(uint32_t obj, void *dst, uint32_t max)
{
    if (obj >= OBJ_NOBJ || store_lengths[obj] == 0u || max < store_lengths[obj]) return -1;
    memcpy(dst, store_bytes[obj], store_lengths[obj]);
    return (int)store_lengths[obj];
}

int plat_store_save(uint32_t obj, const void *src, uint32_t len)
{
    if (fail_next_save) { fail_next_save = 0; return -7; }
    if (obj >= OBJ_NOBJ || len == 0u || len > PLAT_STORE_MAX) return -1;
    memcpy(store_bytes[obj], src, len);
    store_lengths[obj] = len;
    return 0;
}

bool m55_factory_aux_get(unsigned index, m55_patch_aux_t *out)
{
    factory_aux_calls++;
    if (factory_aux_fail || index != M55_INIT_PATCH_INDEX || !out) return false;
    memset(out, 0, sizeof *out);
    out->seq.bpm = 120; out->seq.rate = M55_RATE_1_16;
    out->seq.gate_percent = 80; out->seq.swing_percent = 50;
    out->seq.pattern = 0; out->seq.kind = M55_SEQ_PATTERN;
    for (unsigned p = 0; p < M55_SEQ_PATTERN_COUNT; ++p) {
        out->seq.patterns[p].length = M55_SEQ_STEP_COUNT;
        for (unsigned s = 0; s < M55_SEQ_STEP_COUNT; ++s) {
            out->seq.patterns[p].steps[s].note = (uint8_t)(48u + (s % 24u));
            out->seq.patterns[p].steps[s].gate = 1;
            out->seq.patterns[p].steps[s].accent = (uint8_t)(s & 1u);
        }
    }
    out->arp.mode = M55_ARP_UP; out->arp.octaves = 1;
    out->arp.rate = M55_RATE_1_16; out->arp.gate_percent = 80;
    out->arp.swing_percent = 50; out->arp.bpm = 120; out->arp.latch = 0;
    for (unsigned r = 0; r < 3; ++r) {
        out->s960.ranges[r] = 1.0f;
        for (unsigned s = 0; s < 8; ++s) out->s960.rows[r][s] = 0.0f;
    }
    out->s960.chain = 1; out->s960.clock = 1.0f; out->s960.gate = 0.5f;
    out->s960.root = 60; out->s960.row3_time = 0;
    out->fx.drive = 0.2f; out->fx.delay_mix = 0.2f; out->fx.delay_time = 0.3f;
    out->fx.delay_feedback = 0.2f; out->fx.reverb_mix = 0.2f; out->fx.reverb_decay = 2.0f;
    return true;
}

bool m55_cable_compatible(uint8_t src, uint8_t dst, m55_sig_type_t sig_type)
{
    return src < M55_SRC_COUNT && dst < M55_DST_COUNT && (unsigned)sig_type < M55_SIG_COUNT;
}

static void reset_store(void)
{
    memset(store_bytes, 0, sizeof store_bytes);
    memset(store_lengths, 0, sizeof store_lengths);
    fail_next_save = 0; factory_aux_calls = 0; factory_aux_fail = 0;
}

static void init_valid_aux(m55_patch_aux_t *a)
{
    assert(m55_factory_aux_get(M55_INIT_PATCH_INDEX, a));
}

static void init_valid_patch(m55_patch_t *p, const char *name)
{
    memset(p, 0, sizeof *p);
    snprintf(p->name, sizeof p->name, "%s", name);
    p->poly_mode = true; p->octave_shift = 0; p->master_gain = 0.75f;
    for (unsigned i = 0; i < 3; ++i) {
        p->vco_wave[i] = M55_WAVE_SAW; p->vco_base_hz[i] = 110.0f * (float)(i + 1);
        p->vco_fine_cents[i] = 0.0f; p->vco_pw[i] = 0.5f;
        p->vco_fm_index[i] = 0.0f; p->mix[i] = 1.0f;
    }
    p->lfo_rate_hz = 2.0f; p->noise_mode = M55_NOISE_WHITE;
    p->env_attack_s = 0.01f; p->env_decay_s = 0.2f;
    p->env_sustain = 0.7f; p->env_release_s = 0.3f;
    p->vcf_cutoff_hz = 1200.0f; p->vcf_resonance = 0.2f;
    p->vca_exponential = true; p->vca_base_gain = 1.0f;
    p->lfo_wave = 0; p->lfo_pitch = 0.0f; p->lfo_amp = 0.0f;
    p->glide_s = 0.0f; p->noise_mix = 0.0f;
    p->env_model = M55_ENV_MODEL_LEGACY_ADSR;
    p->eg_a_params = (m55_911_params_t){0.0f, 0.01f, 0.2f, 0.7f, 0.3f};
    p->eg_b_params = p->eg_a_params;
    p->m55_952_mode = M55_952_OFF;
    p->m55_952_priority = M55_952_PRIO_LOW;
    p->m55_952_retrig_rule = M55_952_RETRIG_ANY_NEW_KEY;
}

static void init_saved(m55_saved_patch_t *s, const char *name)
{
    memset(s, 0, sizeof *s);
    init_valid_patch(&s->dsp, name);
    init_valid_aux(&s->aux);
}

static uint32_t object_for_slot(unsigned slot) { return (uint32_t)OBJ_USER_PATCH0 + slot; }

static void raw_write(unsigned slot, const void *p, uint32_t n)
{
    assert(slot < M55_USER_PATCH_COUNT && n <= PLAT_STORE_MAX);
    memcpy(store_bytes[object_for_slot(slot)], p, n);
    store_lengths[object_for_slot(slot)] = n;
}

static void patch_to_v2(m55_patch_v2_t *d, const m55_patch_t *s)
{
    memset(d, 0, sizeof *d);
    memcpy(d->name, s->name, sizeof d->name);
    d->poly_mode=s->poly_mode; d->octave_shift=s->octave_shift; d->master_gain=s->master_gain;
    for (unsigned i=0;i<3;i++) {
        d->vco_wave[i]=s->vco_wave[i]; d->vco_base_hz[i]=s->vco_base_hz[i];
        d->vco_fine_cents[i]=s->vco_fine_cents[i]; d->vco_pw[i]=s->vco_pw[i];
        d->vco_fm_index[i]=s->vco_fm_index[i]; d->mix[i]=s->mix[i];
    }
    d->lfo_rate_hz=s->lfo_rate_hz; d->noise_mode=s->noise_mode;
    d->env_attack_s=s->env_attack_s; d->env_decay_s=s->env_decay_s;
    d->env_sustain=s->env_sustain; d->env_release_s=s->env_release_s;
    d->vcf_cutoff_hz=s->vcf_cutoff_hz; d->vcf_resonance=s->vcf_resonance;
    d->vca_exponential=s->vca_exponential; d->vca_base_gain=s->vca_base_gain;
    d->cable_count=s->cable_count;
    for (unsigned i=0;i<M55_MAX_CABLES;i++) d->cables[i]=s->cables[i];
    d->lfo_wave=s->lfo_wave; d->lfo_pitch=s->lfo_pitch; d->lfo_amp=s->lfo_amp;
    d->glide_s=s->glide_s; d->noise_mix=s->noise_mix;
}

static void test_slot_status_distinguishes_empty_valid_corrupt(void)
{
    reset_store();
    assert(m55_user_patch_status(0) == M55_USER_SLOT_EMPTY);
    m55_saved_patch_t saved; init_saved(&saved, "STATUS");
    assert(m55_user_patch_save(0, &saved) == 0);
    assert(m55_user_patch_status(0) == M55_USER_SLOT_VALID);
    uint8_t broken[3] = {1,2,3}; raw_write(1, broken, sizeof broken);
    assert(m55_user_patch_status(1) == M55_USER_SLOT_CORRUPT);
    assert(m55_user_patch_status(M55_USER_PATCH_COUNT) == M55_USER_SLOT_CORRUPT);
}

static void test_store_map_has_eight_user_slots(void)
{
    static const uint32_t map[] = APP_STORE_MAP;
    static const uint32_t expected[8] = {
        0x97000u, 0x99000u, 0x9B000u, 0x9D000u,
        0x9F000u, 0xA1000u, 0xA3000u, 0xA5000u
    };
    assert(sizeof map / sizeof map[0] == OBJ_NOBJ);
    assert(OBJ_USER_PATCH7 == OBJ_USER_PATCH0 + 7);
    for (unsigned i = 0u; i < 8u; ++i)
        assert(map[OBJ_USER_PATCH0 + i] == expected[i]);
}

static void test_all_eight_slots_roundtrip(void)
{
    reset_store();
    for (unsigned i=0;i<M55_USER_PATCH_COUNT;i++) {
        m55_saved_patch_t in;
        char name[16]; snprintf(name,sizeof name,"SLOT-%u",i+1u);
        init_saved(&in,name); in.dsp.master_gain=0.25f+(float)i*0.25f;
        if (i == 2u) { in.dsp.m55_952_mode=M55_952_MONO_RETRIG; in.dsp.m55_952_priority=M55_952_PRIO_HIGH; in.dsp.m55_952_retrig_rule=M55_952_RETRIG_NEW_EXTREME; }
        in.aux.seq.bpm=(uint16_t)(100u+i*10u);
        assert(m55_user_patch_save((uint8_t)i,&in)==0);
    }
    /* Treat the next phase as a fresh process: only the persistent fake flash remains. */
    for (unsigned i=0;i<M55_USER_PATCH_COUNT;i++) {
        m55_saved_patch_t out; memset(&out,0xA5,sizeof out);
        assert(m55_user_patch_load((uint8_t)i,&out)==1);
        assert(strcmp(out.dsp.name, (const char[16]){ 'S','L','O','T','-',(char)('1'+i),0 })==0);
        assert(fabsf(out.dsp.master_gain-(0.25f+(float)i*0.25f))<1e-6f);
        assert(out.aux.seq.bpm==100u+i*10u);
        if (i == 2u) { assert(out.dsp.m55_952_mode==M55_952_MONO_RETRIG); assert(out.dsp.m55_952_priority==M55_952_PRIO_HIGH); assert(out.dsp.m55_952_retrig_rule==M55_952_RETRIG_NEW_EXTREME); }
        else { assert(out.dsp.m55_952_mode==M55_952_OFF); }
    }
}


static void test_legacy_user1_to4_records_readable(void)
{
    reset_store();
    for (unsigned slot = 0u; slot < 4u; ++slot) {
        m55_saved_patch_t source;
        user_patch_record_t old;
        char name[16];
        snprintf(name, sizeof name, "OLD-USER-%u", slot + 1u);
        init_saved(&source, name);
        source.dsp.master_gain = 0.2f + (float)slot * 0.1f;
        source.aux.seq.patterns[0].steps[0].accent = 1u;
        memset(&old, 0, sizeof old);
        old.magic = USER_PATCH_MAGIC;
        old.schema = USER_PATCH_PREVIOUS_SCHEMA;
        old.state_bytes = (uint16_t)sizeof(m55_saved_patch_t);
        old.state = source;
        raw_write((uint8_t)slot, &old, sizeof old);
    }
    for (unsigned slot = 0u; slot < 4u; ++slot) {
        m55_saved_patch_t loaded;
        char expected[16];
        snprintf(expected, sizeof expected, "OLD-USER-%u", slot + 1u);
        assert(m55_user_patch_load((uint8_t)slot, &loaded) == 1);
        assert(strcmp(loaded.dsp.name, expected) == 0);
        assert(fabsf(loaded.dsp.master_gain - (0.2f + (float)slot * 0.1f)) < 1e-6f);
        assert(loaded.aux.seq.patterns[0].steps[0].accent == 127u);
    }
}

static void test_schema3_migration_defaults_952_off(void)
{
    reset_store();
    m55_saved_patch_t source, loaded; init_saved(&source,"SCHEMA3");
    source.dsp.env_model=M55_ENV_MODEL_911_DUAL;
    source.dsp.eg_a_params=(m55_911_params_t){0.01f,0.02f,0.3f,0.4f,0.5f};
    source.dsp.eg_b_params=(m55_911_params_t){0.02f,0.03f,0.4f,0.5f,0.6f};
    user_patch_record_v3_t old; memset(&old,0,sizeof old);
    old.magic=USER_PATCH_MAGIC; old.schema=USER_PATCH_SCHEMA_3;
    old.state_bytes=(uint16_t)sizeof(m55_saved_patch_v3_t);
    memcpy(&old.state.dsp,&source.dsp,sizeof old.state.dsp);
    old.state.aux=source.aux;
    raw_write(0,&old,sizeof old);
    assert(m55_user_patch_load(0,&loaded)==1);
    assert(loaded.dsp.env_model==M55_ENV_MODEL_911_DUAL);
    assert(fabsf(loaded.dsp.eg_a_params.attack_s-0.02f)<1e-6f);
    assert(loaded.dsp.m55_952_mode==M55_952_OFF);
    assert(loaded.dsp.m55_952_priority==M55_952_PRIO_LOW);
    assert(loaded.dsp.m55_952_retrig_rule==M55_952_RETRIG_ANY_NEW_KEY);
    assert(loaded.aux.seq.patterns[0].steps[0].accent == 0u);
    assert(loaded.aux.seq.patterns[0].steps[1].accent == 127u);
    assert(m55_user_patch_save(0,&loaded)==0);
    user_patch_record_t upgraded;
    memcpy(&upgraded,store_bytes[object_for_slot(0)],sizeof upgraded);
    assert(upgraded.schema==USER_PATCH_SCHEMA);
}

static void test_schema4_boolean_accent_migration(void)
{
    reset_store();
    m55_saved_patch_t source, loaded;
    init_saved(&source, "SCHEMA4-ACCENT");
    source.aux.seq.patterns[0].steps[0].accent = 0u;
    source.aux.seq.patterns[0].steps[1].accent = 1u;
    source.aux.seq.patterns[M55_SEQ_PATTERN_COUNT - 1u].steps[M55_SEQ_STEP_COUNT - 1u].accent = 1u;
    user_patch_record_t old;
    memset(&old, 0, sizeof old);
    old.magic = USER_PATCH_MAGIC;
    old.schema = USER_PATCH_PREVIOUS_SCHEMA;
    old.state_bytes = (uint16_t)sizeof(m55_saved_patch_t);
    old.state = source;
    raw_write(0, &old, sizeof old);

    assert(m55_user_patch_load(0, &loaded) == 1);
    assert(loaded.aux.seq.patterns[0].steps[0].accent == 0u);
    assert(loaded.aux.seq.patterns[0].steps[1].accent == 127u);
    assert(loaded.aux.seq.patterns[M55_SEQ_PATTERN_COUNT - 1u].steps[M55_SEQ_STEP_COUNT - 1u].accent == 127u);
    assert(m55_user_patch_save(0, &loaded) == 0);
    user_patch_record_t upgraded;
    memcpy(&upgraded, store_bytes[object_for_slot(0)], sizeof upgraded);
    assert(upgraded.schema == USER_PATCH_SCHEMA);
}

static void test_schema5_accent_one_is_literal(void)
{
    reset_store();
    m55_saved_patch_t source, loaded;
    init_saved(&source, "SCHEMA5-ACCENT");
    source.aux.seq.patterns[0].steps[0].accent = 1u;
    source.aux.seq.patterns[0].steps[1].accent = 127u;
    assert(m55_user_patch_save(0, &source) == 0);
    user_patch_record_t saved;
    memcpy(&saved, store_bytes[object_for_slot(0)], sizeof saved);
    assert(saved.schema == USER_PATCH_SCHEMA);
    assert(saved.state.aux.seq.patterns[0].steps[0].accent == 1u);
    assert(m55_user_patch_load(0, &loaded) == 1);
    assert(loaded.aux.seq.patterns[0].steps[0].accent == 1u);
    assert(loaded.aux.seq.patterns[0].steps[1].accent == 127u);
    assert(m55_seq_step_velocity(0u) == 90u);
    assert(m55_seq_step_velocity(1u) == 1u);
    assert(m55_seq_step_velocity(127u) == 127u);
}

static void test_schema2_migration_and_resave(void)
{
    reset_store();
    m55_saved_patch_t source, loaded; init_saved(&source,"SCHEMA2");
    source.dsp.env_attack_s=0.12f; source.dsp.env_decay_s=0.34f;
    source.dsp.env_sustain=0.56f; source.dsp.env_release_s=0.78f;
    source.aux.seq.bpm=137; source.aux.arp.octaves=3;
    source.aux.s960.root=67; source.aux.fx.drive=0.71f;
    user_patch_record_v2_t old; memset(&old,0,sizeof old);
    old.magic=USER_PATCH_MAGIC; old.schema=USER_PATCH_SCHEMA_2;
    old.state_bytes=(uint16_t)sizeof(m55_saved_patch_v2_t);
    patch_to_v2(&old.state.dsp,&source.dsp); old.state.aux=source.aux;
    raw_write(1,&old,sizeof old);
    assert(m55_user_patch_load(1,&loaded)==1);
    assert(loaded.dsp.env_model==M55_ENV_MODEL_LEGACY_ADSR);
    assert(fabsf(loaded.dsp.eg_a_params.attack_s-0.12f)<1e-6f);
    assert(fabsf(loaded.dsp.eg_b_params.release_s-0.78f)<1e-6f);
    assert(loaded.aux.seq.bpm==137 && loaded.aux.arp.octaves==3);
    assert(loaded.aux.s960.root==67 && fabsf(loaded.aux.fx.drive-0.71f)<1e-6f);
    assert(m55_user_patch_save(1,&loaded)==0);
    user_patch_record_t upgraded;
    memcpy(&upgraded,store_bytes[object_for_slot(1)],sizeof upgraded);
    assert(upgraded.schema==USER_PATCH_SCHEMA);
    assert(upgraded.state_bytes==sizeof(m55_saved_patch_t));
}

/* Build a structurally valid schema-2 record with a selected S960 clock.
 * This keeps the boundary tests on the real production loader/migration path. */
static void write_schema2_legacy_s960_record(float clock)
{
    m55_saved_patch_t source;
    init_saved(&source, "S960-LEGACY-CLOCK");
    source.aux.s960.clock = clock;
    user_patch_record_v2_t old;
    memset(&old, 0, sizeof old);
    old.magic = USER_PATCH_MAGIC;
    old.schema = USER_PATCH_SCHEMA_2;
    old.state_bytes = (uint16_t)sizeof(m55_saved_patch_v2_t);
    patch_to_v2(&old.state.dsp, &source.dsp);
    old.state.aux = source.aux;
    raw_write(0, &old, sizeof old);
}

/* 20 Hz is inclusive; the next representable float and 25 Hz are rejected. */
static void test_schema2_legacy_s960_clock_boundary(void)
{
    m55_saved_patch_t loaded;
    reset_store();
    write_schema2_legacy_s960_record(20.0f);
    memset(&loaded, 0, sizeof loaded);
    assert(m55_user_patch_load(0, &loaded) == 1);
    assert(loaded.aux.s960.clock == 20.0f);

    reset_store();
    write_schema2_legacy_s960_record(nextafterf(20.0f, INFINITY));
    memset(&loaded, 0xA5, sizeof loaded);
    assert(m55_user_patch_load(0, &loaded) == 0);

    reset_store();
    write_schema2_legacy_s960_record(25.0f);
    memset(&loaded, 0xA5, sizeof loaded);
    assert(m55_user_patch_load(0, &loaded) == 0);
}

static void test_schema1_migration_and_resave(void)
{
    reset_store();
    m55_saved_patch_t source, loaded; init_saved(&source,"SCHEMA1");
    source.dsp.env_attack_s=0.21f; source.dsp.env_decay_s=0.43f;
    source.dsp.env_sustain=0.65f; source.dsp.env_release_s=0.87f;
    factory_aux_calls = 0; /* exclude fixture construction from migration-call accounting */
    legacy_user_patch_record_t old; memset(&old,0,sizeof old);
    old.magic=USER_PATCH_MAGIC; old.schema=USER_PATCH_LEGACY_SCHEMA;
    old.patch_bytes=(uint16_t)sizeof(m55_patch_v2_t);
    patch_to_v2(&old.patch,&source.dsp);
    raw_write(2,&old,sizeof old);
    assert(m55_user_patch_load(2,&loaded)==1);
    assert(loaded.dsp.env_model==M55_ENV_MODEL_LEGACY_ADSR);
    assert(fabsf(loaded.dsp.eg_a_params.attack_s-0.21f)<1e-6f);
    assert(fabsf(loaded.dsp.eg_b_params.sustain-0.65f)<1e-6f);
    assert(factory_aux_calls==1);
    assert(loaded.aux.seq.bpm==120 && loaded.aux.arp.octaves==1);
    assert(m55_user_patch_save(2,&loaded)==0);
    user_patch_record_t upgraded;
    memcpy(&upgraded,store_bytes[object_for_slot(2)],sizeof upgraded);
    assert(upgraded.schema==USER_PATCH_SCHEMA);
}

static void test_corrupt_records_rejected(void)
{
    reset_store();
    m55_saved_patch_t valid; init_saved(&valid,"VALID");
    assert(m55_user_patch_save(0,&valid)==0);
    user_patch_record_t good; memcpy(&good,store_bytes[object_for_slot(0)],sizeof good);

    user_patch_record_t bad=good; bad.magic^=1u; raw_write(0,&bad,sizeof bad);
    m55_saved_patch_t out; assert(m55_user_patch_load(0,&out)==0);
    bad=good; bad.schema=99; raw_write(0,&bad,sizeof bad);
    assert(m55_user_patch_load(0,&out)==0);
    bad=good; bad.state_bytes--; raw_write(0,&bad,sizeof bad);
    assert(m55_user_patch_load(0,&out)==0);
    bad=good; bad.state.dsp.master_gain=NAN; raw_write(0,&bad,sizeof bad);
    assert(m55_user_patch_load(0,&out)==0);
    bad=good; bad.state.dsp.m55_952_mode=(m55_952_mode_t)99; raw_write(0,&bad,sizeof bad);
    assert(m55_user_patch_load(0,&out)==0);
    bad=good; bad.state.dsp.m55_952_priority=(m55_952_priority_t)99; raw_write(0,&bad,sizeof bad);
    assert(m55_user_patch_load(0,&out)==0);
    bad=good; bad.state.dsp.m55_952_retrig_rule=(m55_952_retrig_rule_t)99; raw_write(0,&bad,sizeof bad);
    assert(m55_user_patch_load(0,&out)==0);
    bad=good; bad.state.aux.seq.bpm=0; raw_write(0,&bad,sizeof bad);
    assert(m55_user_patch_load(0,&out)==0);
    raw_write(0,&good,sizeof good-1u);
    assert(m55_user_patch_load(0,&out)==0);
    uint8_t unknown[PLAT_STORE_MAX]; memset(unknown,0,sizeof unknown);
    raw_write(0,unknown,(uint32_t)sizeof good+1u);
    assert(m55_user_patch_load(0,&out)==0);
}

static void test_failed_save_preserves_previous_record(void)
{
    reset_store();
    m55_saved_patch_t first, second, loaded;
    init_saved(&first,"OLD"); init_saved(&second,"NEW");
    assert(m55_user_patch_save(7,&first)==0);
    fail_next_save=1;
    assert(m55_user_patch_save(7,&second)==-7);
    assert(m55_user_patch_load(7,&loaded)==1);
    assert(strcmp(loaded.dsp.name,"OLD")==0);
}

static void test_invalid_slot_and_input(void)
{
    reset_store();
    m55_saved_patch_t s; init_saved(&s,"VALID");
    assert(m55_user_patch_save(M55_USER_PATCH_COUNT,&s)<0);
    assert(m55_user_patch_load(M55_USER_PATCH_COUNT,&s)==0);
    assert(m55_user_patch_save(0,NULL)<0);
    assert(m55_user_patch_load(0,NULL)==0);
}


/* Regression contract: schema-1 loading must fail closed if canonical INIT
 * auxiliary state is unavailable. */
static int test_schema1_factory_aux_failure_fails_closed(void)
{
    reset_store();
    m55_saved_patch_t source, loaded; init_saved(&source,"SCHEMA1-FACTORY-FAIL");
    factory_aux_calls = 0;
    legacy_user_patch_record_t old; memset(&old,0,sizeof old);
    old.magic=USER_PATCH_MAGIC; old.schema=USER_PATCH_LEGACY_SCHEMA;
    old.patch_bytes=(uint16_t)sizeof(m55_patch_v2_t);
    patch_to_v2(&old.patch,&source.dsp);
    raw_write(0,&old,sizeof old);
    factory_aux_fail=1;
    memset(&loaded,0xA5,sizeof loaded);
    int load_result = m55_user_patch_load(0,&loaded);
    assert(factory_aux_calls==1);
    return load_result == 0 ? 0 : 1;
}

int main(void)
{
    test_slot_status_distinguishes_empty_valid_corrupt();
    puts("PASS M55-SLOT-STATUS");
    test_store_map_has_eight_user_slots();
    puts("PASS M55-STORE-MAP-08");
    test_all_eight_slots_roundtrip();
    puts("PASS M55-SLOT-01");
    test_legacy_user1_to4_records_readable();
    puts("PASS M55-SLOT-LEGACY-01-04");
    test_schema3_migration_defaults_952_off();
    puts("PASS M55-MIG-03");
    test_schema4_boolean_accent_migration();
    puts("PASS M55-MIG-04-ACCENT-0-1-TO-0-127");
    test_schema5_accent_one_is_literal();
    puts("PASS M55-SCHEMA5-ACCENT-1-LITERAL");
    test_schema2_migration_and_resave();
    puts("PASS M55-MIG-02");
    test_schema2_legacy_s960_clock_boundary();
    puts("PASS M55-S960-LEGACY-CLOCK-BOUNDARY");
    test_schema1_migration_and_resave();
    puts("PASS M55-MIG-01");
    test_corrupt_records_rejected();
    puts("PASS M55-CORR-01");
    test_failed_save_preserves_previous_record();
    puts("PASS M55-POWER-01 (app-layer failed-save contract only)");
    test_invalid_slot_and_input();
    puts("PASS M55-API-BOUNDARY");
    assert(test_schema1_factory_aux_failure_fails_closed() == 0);
    puts("PASS M55-MIG-01-FAIL-CLOSED");
    puts("COMPLETE M55 user-patch persistence harness");
    return 0;
}
