/* M55 Pocket user patch persistence.
 * Uses fm1-base's CRC-checked, A/B-sector, torn-write-safe object store.
 * The record has an explicit schema/version/size guard. Bump the schema if
 * m55_patch_t's serialized meaning or layout changes. */
#include "user_patches.h"
#include "app.h"
#include "plat.h"
#include <string.h>

#define USER_PATCH_MAGIC 0x4D355550u /* "M5UP" */
#define USER_PATCH_SCHEMA 1u

typedef struct {
    uint32_t magic;
    uint16_t schema;
    uint16_t patch_bytes;
    m55_patch_t patch;
} user_patch_record_t;

_Static_assert(sizeof(user_patch_record_t) <= PLAT_STORE_MAX,
               "M55 user patch record exceeds fm1-base object capacity");

static int in_range(float value, float lo, float hi)
{
    return value >= lo && value <= hi; /* also rejects NaN */
}

/* Copy members rather than struct padding: stored records are deterministic. */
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
        p->lfo_wave > 3u || p->cable_count > M55_MAX_CABLES)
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
        !in_range(p->noise_mix, 0.0f, 2.0f))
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

static uint32_t user_object(uint8_t slot)
{
    return (uint32_t)OBJ_USER_PATCH0 + slot;
}

int m55_user_patch_load(uint8_t slot, m55_patch_t *out)
{
    user_patch_record_t record;
    int n;
    if (slot >= M55_USER_PATCH_COUNT || !out)
        return 0;
    if (plat_store_size(user_object(slot)) != (int)sizeof record)
        return 0;
    n = plat_store_load(user_object(slot), &record, sizeof record);
    if (n != (int)sizeof record || record.magic != USER_PATCH_MAGIC ||
        record.schema != USER_PATCH_SCHEMA || record.patch_bytes != sizeof(m55_patch_t) ||
        !patch_valid(&record.patch))
        return 0;
    patch_copy(out, &record.patch);
    return 1;
}

int m55_user_patch_save(uint8_t slot, const m55_patch_t *patch)
{
    user_patch_record_t record;
    if (slot >= M55_USER_PATCH_COUNT || !patch || !patch_valid(patch))
        return -1;
    memset(&record, 0, sizeof record);
    record.magic = USER_PATCH_MAGIC;
    record.schema = USER_PATCH_SCHEMA;
    record.patch_bytes = (uint16_t)sizeof(m55_patch_t);
    patch_copy(&record.patch, patch);
    return plat_store_save(user_object(slot), &record, sizeof record);
}
