/* M55 Pocket user patch persistence.
 * Schema 3 stores DSP (including dual 911 envelopes) + sequence/arp/960/FX metadata; schema 1/2 migrate in RAM.
 * fm1-base supplies CRC-checked A/B sectors and torn-write-safe commits. */
#include "user_patches.h"
#include "factory_aux.h"
#include "factory_patches.h"
#include "app.h"
#include "plat.h"
#include <string.h>

#define USER_PATCH_MAGIC 0x4D355550u /* "M5UP" */
#define USER_PATCH_SCHEMA 5u
#define USER_PATCH_PREVIOUS_SCHEMA 4u
#define USER_PATCH_SCHEMA_3 3u
#define USER_PATCH_SCHEMA_2 2u
#define USER_PATCH_LEGACY_SCHEMA 1u

/* Exact schema-3 DSP layout. Keep frozen for on-device migration. */
typedef struct {
    char name[16]; bool poly_mode; int8_t octave_shift; float master_gain;
    m55_wave_t vco_wave[3]; float vco_base_hz[3], vco_fine_cents[3], vco_pw[3], vco_fm_index[3];
    float lfo_rate_hz; m55_noise_mode_t noise_mode;
    float env_attack_s, env_decay_s, env_sustain, env_release_s;
    float vcf_cutoff_hz, vcf_resonance; bool vca_exponential; float vca_base_gain;
    uint8_t cable_count; m55_cable_t cables[M55_MAX_CABLES];
    uint8_t lfo_wave; float lfo_pitch, lfo_amp;
    float glide_s, noise_mix, mix[3];
    m55_env_model_t env_model;
    m55_911_params_t eg_a_params;
    m55_911_params_t eg_b_params;
} m55_patch_v3_t;

typedef struct { m55_patch_v3_t dsp; m55_patch_aux_t aux; } m55_saved_patch_v3_t;

typedef struct {
    uint32_t magic;
    uint16_t schema;
    uint16_t state_bytes;
    m55_saved_patch_v3_t state;
} user_patch_record_v3_t;

_Static_assert(offsetof(m55_patch_t, m55_952_mode) == sizeof(m55_patch_v3_t),
               "schema-3 DSP prefix must remain stable for migration");

/* Exact schema-2 DSP layout. Keep this frozen for on-device migration. */
typedef struct {
    char name[16]; bool poly_mode; int8_t octave_shift; float master_gain;
    m55_wave_t vco_wave[3]; float vco_base_hz[3], vco_fine_cents[3], vco_pw[3], vco_fm_index[3];
    float lfo_rate_hz; m55_noise_mode_t noise_mode;
    float env_attack_s, env_decay_s, env_sustain, env_release_s;
    float vcf_cutoff_hz, vcf_resonance; bool vca_exponential; float vca_base_gain;
    uint8_t cable_count; m55_cable_t cables[M55_MAX_CABLES];
    uint8_t lfo_wave; float lfo_pitch, lfo_amp;
    float glide_s, noise_mix, mix[3];
} m55_patch_v2_t;

typedef struct { m55_patch_v2_t dsp; m55_patch_aux_t aux; } m55_saved_patch_v2_t;

typedef struct {
    uint32_t magic;
    uint16_t schema;
    uint16_t state_bytes;
    m55_saved_patch_t state;
} user_patch_record_t;

typedef struct {
    uint32_t magic;
    uint16_t schema;
    uint16_t state_bytes;
    m55_saved_patch_v2_t state;
} user_patch_record_v2_t;

typedef struct {
    uint32_t magic;
    uint16_t schema;
    uint16_t patch_bytes;
    m55_patch_v2_t patch;
} legacy_user_patch_record_t;

_Static_assert(sizeof(user_patch_record_t) <= PLAT_STORE_MAX,
               "M55 complete user patch record exceeds fm1-base object capacity");

static int in_range(float value, float lo, float hi)
{
    return value >= lo && value <= hi; /* also rejects NaN */
}

static void patch_copy(m55_patch_t *dst, const m55_patch_t *src)
{
    uint32_t i;
    memset(dst, 0, sizeof *dst);
    memcpy(dst->name, src->name, sizeof dst->name);
    dst->poly_mode = src->poly_mode;
    dst->octave_shift = src->octave_shift;
    dst->master_gain = src->master_gain;
    for (i = 0; i < 3u; ++i) {
        dst->vco_wave[i] = src->vco_wave[i];
        dst->vco_base_hz[i] = src->vco_base_hz[i];
        dst->vco_fine_cents[i] = src->vco_fine_cents[i];
        dst->vco_pw[i] = src->vco_pw[i];
        dst->vco_fm_index[i] = src->vco_fm_index[i];
        dst->mix[i] = src->mix[i];
    }
    dst->lfo_rate_hz = src->lfo_rate_hz;
    dst->noise_mode = src->noise_mode;
    dst->env_attack_s = src->env_attack_s;
    dst->env_decay_s = src->env_decay_s;
    dst->env_sustain = src->env_sustain;
    dst->env_release_s = src->env_release_s;
    dst->vcf_cutoff_hz = src->vcf_cutoff_hz;
    dst->vcf_resonance = src->vcf_resonance;
    dst->vca_exponential = src->vca_exponential;
    dst->vca_base_gain = src->vca_base_gain;
    dst->cable_count = src->cable_count;
    for (i = 0; i < M55_MAX_CABLES; ++i) {
        dst->cables[i].src = src->cables[i].src;
        dst->cables[i].dst = src->cables[i].dst;
        dst->cables[i].sig_type = src->cables[i].sig_type;
        dst->cables[i].amount = src->cables[i].amount;
        dst->cables[i].enabled = src->cables[i].enabled;
    }
    dst->lfo_wave = src->lfo_wave;
    dst->lfo_pitch = src->lfo_pitch;
    dst->lfo_amp = src->lfo_amp;
    dst->glide_s = src->glide_s;
    dst->noise_mix = src->noise_mix;
    dst->env_model = src->env_model;
    dst->eg_a_params = src->eg_a_params;
    dst->eg_b_params = src->eg_b_params;
    dst->m55_952_mode = src->m55_952_mode;
    dst->m55_952_priority = src->m55_952_priority;
    dst->m55_952_retrig_rule = src->m55_952_retrig_rule;
}

/* Convert schema-1/2 patches without changing their original ADSR sound. */
static void patch_from_v2(m55_patch_t *dst, const m55_patch_v2_t *src)
{
    uint32_t i;
    memset(dst, 0, sizeof *dst);
    memcpy(dst->name, src->name, sizeof dst->name);
    dst->poly_mode = src->poly_mode;
    dst->octave_shift = src->octave_shift;
    dst->master_gain = src->master_gain;
    for (i = 0; i < 3u; ++i) {
        dst->vco_wave[i] = src->vco_wave[i];
        dst->vco_base_hz[i] = src->vco_base_hz[i];
        dst->vco_fine_cents[i] = src->vco_fine_cents[i];
        dst->vco_pw[i] = src->vco_pw[i];
        dst->vco_fm_index[i] = src->vco_fm_index[i];
        dst->mix[i] = src->mix[i];
    }
    dst->lfo_rate_hz = src->lfo_rate_hz;
    dst->noise_mode = src->noise_mode;
    dst->env_attack_s = src->env_attack_s;
    dst->env_decay_s = src->env_decay_s;
    dst->env_sustain = src->env_sustain;
    dst->env_release_s = src->env_release_s;
    dst->vcf_cutoff_hz = src->vcf_cutoff_hz;
    dst->vcf_resonance = src->vcf_resonance;
    dst->vca_exponential = src->vca_exponential;
    dst->vca_base_gain = src->vca_base_gain;
    dst->cable_count = src->cable_count;
    for (i = 0; i < M55_MAX_CABLES; ++i) dst->cables[i] = src->cables[i];
    dst->lfo_wave = src->lfo_wave;
    dst->lfo_pitch = src->lfo_pitch;
    dst->lfo_amp = src->lfo_amp;
    dst->glide_s = src->glide_s;
    dst->noise_mix = src->noise_mix;
    dst->env_model = M55_ENV_MODEL_LEGACY_ADSR;
    dst->eg_a_params = (m55_911_params_t){0.0f, src->env_attack_s, src->env_decay_s, src->env_sustain, src->env_release_s};
    dst->eg_b_params = dst->eg_a_params;
    dst->m55_952_mode = M55_952_OFF;
    dst->m55_952_priority = M55_952_PRIO_LOW;
    dst->m55_952_retrig_rule = M55_952_RETRIG_ANY_NEW_KEY;
}


/* Schema 3 is the exact pre-952 m55_patch_t layout; its prefix is frozen. */
static void patch_from_v3(m55_patch_t *dst, const m55_patch_v3_t *src)
{
    memset(dst, 0, sizeof *dst);
    memcpy(dst, src, sizeof *src);
    dst->m55_952_mode = M55_952_OFF;
    dst->m55_952_priority = M55_952_PRIO_LOW;
    dst->m55_952_retrig_rule = M55_952_RETRIG_ANY_NEW_KEY;
}

static void aux_copy(m55_patch_aux_t *dst, const m55_patch_aux_t *src)
{
    uint32_t p, s, r;
    memset(dst, 0, sizeof *dst);
    dst->seq.bpm = src->seq.bpm;
    dst->seq.rate = src->seq.rate;
    dst->seq.gate_percent = src->seq.gate_percent;
    dst->seq.swing_percent = src->seq.swing_percent;
    dst->seq.pattern = src->seq.pattern;
    dst->seq.kind = src->seq.kind;
    for (p = 0; p < M55_SEQ_PATTERN_COUNT; ++p) {
        dst->seq.patterns[p].length = src->seq.patterns[p].length;
        for (s = 0; s < M55_SEQ_STEP_COUNT; ++s) {
            dst->seq.patterns[p].steps[s].note = src->seq.patterns[p].steps[s].note;
            dst->seq.patterns[p].steps[s].gate = src->seq.patterns[p].steps[s].gate;
            dst->seq.patterns[p].steps[s].accent = src->seq.patterns[p].steps[s].accent;
        }
    }
    dst->arp.mode = src->arp.mode;
    dst->arp.octaves = src->arp.octaves;
    dst->arp.rate = src->arp.rate;
    dst->arp.gate_percent = src->arp.gate_percent;
    dst->arp.swing_percent = src->arp.swing_percent;
    dst->arp.bpm = src->arp.bpm;
    dst->arp.latch = src->arp.latch;
    for (r = 0; r < 3u; ++r) {
        dst->s960.ranges[r] = src->s960.ranges[r];
        for (s = 0; s < 8u; ++s)
            dst->s960.rows[r][s] = src->s960.rows[r][s];
    }
    for (s = 0; s < 8u; ++s) dst->s960.stage[s] = src->s960.stage[s];
    dst->s960.chain = src->s960.chain;
    dst->s960.clock = src->s960.clock;
    dst->s960.gate = src->s960.gate;
    dst->s960.root = src->s960.root;
    dst->s960.row3_time = src->s960.row3_time;
    dst->fx.drive = src->fx.drive;
    dst->fx.delay_mix = src->fx.delay_mix;
    dst->fx.delay_time = src->fx.delay_time;
    dst->fx.delay_feedback = src->fx.delay_feedback;
    dst->fx.reverb_mix = src->fx.reverb_mix;
    dst->fx.reverb_decay = src->fx.reverb_decay;
}

static int patch_name_terminated(const char *name)
{
    uint32_t i;
    for (i = 0; i < 16u; ++i)
        if (!name[i]) return 1;
    return 0;
}

static int patch_valid(const m55_patch_t *p)
{
    uint32_t i;
    if (!p || !patch_name_terminated(p->name) ||
        p->octave_shift < -2 || p->octave_shift > 2 ||
        (unsigned)p->noise_mode >= M55_NOISE_COUNT ||
        p->lfo_wave > 3u || p->cable_count > M55_MAX_CABLES ||
        (p->env_model != M55_ENV_MODEL_LEGACY_ADSR && p->env_model != M55_ENV_MODEL_911_DUAL) ||
        (p->m55_952_mode < M55_952_OFF || p->m55_952_mode > M55_952_DUO) ||
        p->m55_952_priority < M55_952_PRIO_LOW || p->m55_952_priority > M55_952_PRIO_LAST ||
        p->m55_952_retrig_rule < M55_952_RETRIG_NONE ||
        p->m55_952_retrig_rule > M55_952_RETRIG_NEW_EXTREME)
        return 0;
    if (!in_range(p->master_gain, 0.0f, 2.0f) ||
        !in_range(p->lfo_rate_hz, 0.0f, 30.0f) ||
        !in_range(p->env_attack_s, 0.0f, 10.0f) ||
        !in_range(p->env_decay_s, 0.0f, 10.0f) ||
        !in_range(p->env_sustain, 0.0f, 1.0f) ||
        !in_range(p->env_release_s, 0.0f, 10.0f) ||
        !in_range(p->vcf_cutoff_hz, 1.0f, 20000.0f) ||
        !in_range(p->vcf_resonance, 0.0f, 1.0f) ||
        !in_range(p->vca_base_gain, 0.0f, 2.0f) ||
        !in_range(p->lfo_pitch, 0.0f, 2.0f) ||
        !in_range(p->lfo_amp, 0.0f, 2.0f) ||
        !in_range(p->glide_s, 0.0f, 5.0f) ||
        !in_range(p->noise_mix, 0.0f, 2.0f) ||
        !in_range(p->eg_a_params.delay_s, 0.0f, 10.0f) ||
        !in_range(p->eg_a_params.attack_s, 0.0f, 10.0f) ||
        !in_range(p->eg_a_params.decay_s, 0.0f, 10.0f) ||
        !in_range(p->eg_a_params.sustain, 0.0f, 1.0f) ||
        !in_range(p->eg_a_params.release_s, 0.0f, 10.0f) ||
        !in_range(p->eg_b_params.delay_s, 0.0f, 10.0f) ||
        !in_range(p->eg_b_params.attack_s, 0.0f, 10.0f) ||
        !in_range(p->eg_b_params.decay_s, 0.0f, 10.0f) ||
        !in_range(p->eg_b_params.sustain, 0.0f, 1.0f) ||
        !in_range(p->eg_b_params.release_s, 0.0f, 10.0f))
        return 0;
    for (i = 0; i < 3u; ++i) {
        if ((unsigned)p->vco_wave[i] >= M55_WAVE_COUNT ||
            !in_range(p->vco_base_hz[i], 1.0f, 20000.0f) ||
            !in_range(p->vco_fine_cents[i], -1200.0f, 1200.0f) ||
            !in_range(p->vco_pw[i], 0.0f, 1.0f) ||
            !in_range(p->vco_fm_index[i], 0.0f, 16.0f) ||
            !in_range(p->mix[i], 0.0f, 2.0f))
            return 0;
    }
    for (i = 0; i < p->cable_count; ++i) {
        const m55_cable_t *c = &p->cables[i];
        if (c->enabled &&
            (c->src >= M55_SRC_COUNT || c->dst >= M55_DST_COUNT ||
             (unsigned)c->sig_type >= M55_SIG_COUNT ||
             !in_range(c->amount, -8.0f, 8.0f) ||
             !m55_cable_compatible(c->src, c->dst, c->sig_type)))
            return 0;
    }
    return 1;
}

static int aux_valid(const m55_patch_aux_t *a)
{
    uint32_t p, s, r;
    if (!a || a->seq.bpm < 30u || a->seq.bpm > 300u ||
        a->seq.rate > M55_RATE_1_32 || a->seq.gate_percent < 20u || a->seq.gate_percent > 100u ||
        a->seq.swing_percent < 50u || a->seq.swing_percent > 75u ||
        a->seq.pattern >= M55_SEQ_PATTERN_COUNT || a->seq.kind > M55_SEQ_960 ||
        a->arp.mode >= M55_ARP_MODE_COUNT || a->arp.octaves < 1u || a->arp.octaves > 4u ||
        a->arp.rate > M55_RATE_1_32 || a->arp.gate_percent < 20u || a->arp.gate_percent > 100u ||
        a->arp.swing_percent < 50u || a->arp.swing_percent > 75u ||
        a->arp.bpm < 30u || a->arp.bpm > 300u || a->arp.latch > 1u ||
        a->s960.chain < 1u || a->s960.chain > 3u || a->s960.root > 127u ||
        !in_range(a->s960.clock, 0.1f, 20.0f) || !in_range(a->s960.gate, 0.05f, 1.0f) ||
        a->s960.row3_time > 1u ||
        !in_range(a->fx.drive, 0.0f, 1.0f) || !in_range(a->fx.delay_mix, 0.0f, 1.0f) ||
        !in_range(a->fx.delay_time, 0.01f, 1.2f) || !in_range(a->fx.delay_feedback, 0.0f, 0.95f) ||
        !in_range(a->fx.reverb_mix, 0.0f, 1.0f) || !in_range(a->fx.reverb_decay, 0.1f, 6.0f))
        return 0;
    for (p = 0; p < M55_SEQ_PATTERN_COUNT; ++p) {
        if (a->seq.patterns[p].length < 1u || a->seq.patterns[p].length > M55_SEQ_STEP_COUNT) return 0;
        for (s = 0; s < M55_SEQ_STEP_COUNT; ++s) {
            const m55_seq_step_t *st = &a->seq.patterns[p].steps[s];
            if (st->note > 127u || st->gate > 1u || st->accent > 127u) return 0;
        }
    }
    for (r = 0; r < 3u; ++r) {
        if (!in_range(a->s960.ranges[r], 0.1f, 16.0f)) return 0;
        for (s = 0; s < 8u; ++s)
            if (!in_range(a->s960.rows[r][s], 0.0f, 16.0f)) return 0;
    }
    for (s = 0; s < 8u; ++s) if (a->s960.stage[s] > 3u) return 0;
    return 1;
}

/* Schemas 2-4 encoded accent as a boolean. Validate that legacy contract
 * before converting it, so corrupt values are not silently normalized. */
static int aux_legacy_valid(const m55_patch_aux_t *a)
{
    uint32_t p, s;
    if (!aux_valid(a)) return 0;
    for (p = 0; p < M55_SEQ_PATTERN_COUNT; ++p)
        for (s = 0; s < M55_SEQ_STEP_COUNT; ++s)
            if (a->seq.patterns[p].steps[s].accent > 1u) return 0;
    return 1;
}

static void aux_migrate_legacy_accents(m55_patch_aux_t *a)
{
    uint32_t p, s;
    for (p = 0; p < M55_SEQ_PATTERN_COUNT; ++p)
        for (s = 0; s < M55_SEQ_STEP_COUNT; ++s)
            a->seq.patterns[p].steps[s].accent =
                a->seq.patterns[p].steps[s].accent ? 127u : 0u;
}

static uint32_t user_object(uint8_t slot)
{
    return (uint32_t)OBJ_USER_PATCH0 + slot;
}

static int init_legacy_aux(m55_patch_aux_t *aux)
{
    return m55_factory_aux_get(M55_INIT_PATCH_INDEX, aux) ? 1 : 0;
}

m55_user_slot_status_t m55_user_patch_status(uint8_t slot)
{
    m55_saved_patch_t probe;
    int size;
    if (slot >= M55_USER_PATCH_COUNT) return M55_USER_SLOT_CORRUPT;
    size = plat_store_size(user_object(slot));
    if (size < 0) return M55_USER_SLOT_EMPTY;
    return m55_user_patch_load(slot, &probe) ? M55_USER_SLOT_VALID : M55_USER_SLOT_CORRUPT;
}

int m55_user_patch_load(uint8_t slot, m55_saved_patch_t *out)
{
    user_patch_record_t record;
    user_patch_record_v3_t previous_v3;
    user_patch_record_v2_t previous_v2;
    legacy_user_patch_record_t legacy;
    struct { uint32_t magic; uint16_t schema; uint16_t state_bytes; } header;
    int n, size;
    if (slot >= M55_USER_PATCH_COUNT || !out) return 0;
    size = plat_store_size(user_object(slot));
    /* Schema 3 and the current record can have equal total sizes. Dispatch by
     * the stable header before interpreting either payload layout. */
    if (size == (int)sizeof record || size == (int)sizeof previous_v3) {
        n = plat_store_load(user_object(slot), &header, sizeof header);
        if (n != (int)sizeof header || header.magic != USER_PATCH_MAGIC) return 0;
        if (header.schema == USER_PATCH_SCHEMA_3 && size == (int)sizeof previous_v3) {
            n = plat_store_load(user_object(slot), &previous_v3, sizeof previous_v3);
            if (n != (int)sizeof previous_v3 || previous_v3.state_bytes != sizeof(m55_saved_patch_v3_t) ||
                !aux_legacy_valid(&previous_v3.state.aux)) return 0;
            patch_from_v3(&out->dsp, &previous_v3.state.dsp);
            if (!patch_valid(&out->dsp)) return 0;
            aux_copy(&out->aux, &previous_v3.state.aux);
            aux_migrate_legacy_accents(&out->aux);
            return 1;
        }
        if (size != (int)sizeof record) return 0;
        n = plat_store_load(user_object(slot), &record, sizeof record);
        if (n != (int)sizeof record || record.magic != USER_PATCH_MAGIC ||
            record.state_bytes != sizeof(m55_saved_patch_t) || !patch_valid(&record.state.dsp)) return 0;
        n = plat_store_load(user_object(slot), &record, sizeof record);
        if (n != (int)sizeof record || record.magic != USER_PATCH_MAGIC ||
            record.state_bytes != sizeof(m55_saved_patch_t) ||
            !patch_valid(&record.state.dsp))
            return 0;
        if (record.schema == USER_PATCH_SCHEMA) {
            if (!aux_valid(&record.state.aux)) return 0;
            patch_copy(&out->dsp, &record.state.dsp);
            aux_copy(&out->aux, &record.state.aux);
            return 1;
        }
        if (record.schema == USER_PATCH_PREVIOUS_SCHEMA) {
            if (!aux_legacy_valid(&record.state.aux)) return 0;
            patch_copy(&out->dsp, &record.state.dsp);
            aux_copy(&out->aux, &record.state.aux);
            aux_migrate_legacy_accents(&out->aux);
            return 1;
        }
        return 0;
    }
    /* Schema 2 stored the expanded DSP patch plus sequence/arp/960/FX state. */
    if (size == (int)sizeof previous_v2) {
        n = plat_store_load(user_object(slot), &previous_v2, sizeof previous_v2);
        if (n != (int)sizeof previous_v2 || previous_v2.magic != USER_PATCH_MAGIC ||
            previous_v2.schema != USER_PATCH_SCHEMA_2 ||
            previous_v2.state_bytes != sizeof(m55_saved_patch_v2_t) ||
            !aux_legacy_valid(&previous_v2.state.aux))
            return 0;
        patch_from_v2(&out->dsp, &previous_v2.state.dsp);
        if (!patch_valid(&out->dsp)) return 0;
        aux_copy(&out->aux, &previous_v2.state.aux);
        aux_migrate_legacy_accents(&out->aux);
        return 1;
    }
    /* Schema 1 stored only the schema-2 DSP patch. Preserve its ADSR behavior
     * and supply canonical INIT sequence metadata; the next SAVE upgrades it. */
    if (size == (int)sizeof legacy) {
        n = plat_store_load(user_object(slot), &legacy, sizeof legacy);
        if (n != (int)sizeof legacy || legacy.magic != USER_PATCH_MAGIC ||
            legacy.schema != USER_PATCH_LEGACY_SCHEMA || legacy.patch_bytes != sizeof(m55_patch_v2_t))
            return 0;
        patch_from_v2(&out->dsp, &legacy.patch);
        if (!patch_valid(&out->dsp)) return 0;
        if (!init_legacy_aux(&out->aux)) return 0;
        if (!aux_valid(&out->aux)) return 0;
        return 1;
    }
    return 0;
}

int m55_user_patch_save(uint8_t slot, const m55_saved_patch_t *patch)
{
    user_patch_record_t record;
    if (slot >= M55_USER_PATCH_COUNT || !patch ||
        !patch_valid(&patch->dsp) || !aux_valid(&patch->aux))
        return -1;
    memset(&record, 0, sizeof record);
    record.magic = USER_PATCH_MAGIC;
    record.schema = USER_PATCH_SCHEMA;
    record.state_bytes = (uint16_t)sizeof(m55_saved_patch_t);
    patch_copy(&record.state.dsp, &patch->dsp);
    aux_copy(&record.state.aux, &patch->aux);
    return plat_store_save(user_object(slot), &record, sizeof record);
}
