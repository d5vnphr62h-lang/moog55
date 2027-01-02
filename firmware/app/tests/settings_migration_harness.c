#include "settings.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void init_current(m55_settings_t *s, uint8_t preset, uint8_t flags)
{
    memset(s, 0, sizeof *s);
    s->magic = M55_SETTINGS_MAGIC;
    s->octave = 1;
    s->preset = preset;
    s->seq_kind = M55_SEQ_960;
    s->flags = flags;
    s->s960.clock = 17.25f;
    s->s960.gate = 0.625f;
    s->s960.root = 57u;
}

static void test_old_eight_byte_record(void)
{
    const uint8_t old_indices[] = {13u, 14u, 18u};
    for (unsigned i = 0u; i < sizeof old_indices; ++i) {
        m55_settings_legacy_t old = { M55_SETTINGS_MAGIC, -1, old_indices[i], {0u, 0u} };
        m55_settings_t decoded;
        uint8_t needs_store = 0u;
        assert(sizeof old == 8u);
        assert(m55_settings_decode(&old, sizeof old, &decoded, &needs_store) == 1);
        assert(decoded.octave == -1);
        assert(decoded.preset == (uint8_t)(old_indices[i] < M55_SETTINGS_OLD_INIT_INDEX ? old_indices[i] : old_indices[i] + M55_SETTINGS_LEGACY_TO_V3_SHIFT));
        assert(decoded.seq_kind == M55_SEQ_PATTERN);
        assert(decoded.flags == M55_SETTINGS_FLAG_BANK_V3);
        assert(needs_store == 1u);
    }
    puts("PASS M55-SETTINGS-LEGACY-8BYTE-TO-V3");
}

static void test_old_v1_current_record(void)
{
    m55_settings_t old, decoded;
    uint8_t needs_store = 0u;
    init_current(&old, 15u, 0u); /* v1 USER 1 */
    assert(m55_settings_decode(&old, sizeof old, &decoded, &needs_store) == 1);
    assert(decoded.preset == 36u);
    assert(decoded.flags == M55_SETTINGS_FLAG_BANK_V3);
    assert(decoded.seq_kind == M55_SEQ_960);
    assert(fabsf(decoded.s960.clock - 17.25f) < 1e-6f);
    assert(needs_store == 1u);

    init_current(&old, 18u, M55_SETTINGS_FLAG_960_OVERRIDE); /* v1 USER 4 */
    assert(m55_settings_decode(&old, sizeof old, &decoded, &needs_store) == 1);
    assert(decoded.preset == 39u);
    assert(decoded.flags == (M55_SETTINGS_FLAG_960_OVERRIDE | M55_SETTINGS_FLAG_BANK_V3));
    assert(fabsf(decoded.s960.clock - 17.25f) < 1e-6f);
    assert(fabsf(decoded.s960.gate - 0.625f) < 1e-6f);
    assert(decoded.s960.root == 57u);
    assert(needs_store == 1u);
    puts("PASS M55-SETTINGS-V1-CURRENT-TO-V3");
}

static void test_v2_to_v3_migration(void)
{
    m55_settings_t old, decoded;
    uint8_t needs_store = 0u;
    init_current(&old, 31u, M55_SETTINGS_FLAG_BANK_V2); /* last old factory patch */
    assert(m55_settings_decode(&old, sizeof old, &decoded, &needs_store) == 1);
    assert(decoded.preset == 31u);
    assert(decoded.flags == M55_SETTINGS_FLAG_BANK_V3);
    assert(needs_store == 1u);

    init_current(&old, 32u, M55_SETTINGS_FLAG_BANK_V2); /* old INIT */
    assert(m55_settings_decode(&old, sizeof old, &decoded, &needs_store) == 1);
    assert(decoded.preset == 35u);
    assert(decoded.flags == M55_SETTINGS_FLAG_BANK_V3);
    assert(needs_store == 1u);

    init_current(&old, 40u, M55_SETTINGS_FLAG_BANK_V2 | M55_SETTINGS_FLAG_960_OVERRIDE); /* old USER 8 */
    assert(m55_settings_decode(&old, sizeof old, &decoded, &needs_store) == 1);
    assert(decoded.preset == 43u);
    assert(decoded.flags == (M55_SETTINGS_FLAG_BANK_V3 | M55_SETTINGS_FLAG_960_OVERRIDE));
    assert(needs_store == 1u);
    puts("PASS M55-SETTINGS-V2-TO-V3");
}

static void test_new_v3_bank_record_not_shifted(void)
{
    m55_settings_t current, decoded;
    uint8_t needs_store = 1u;
    init_current(&current, 43u, M55_SETTINGS_FLAG_BANK_V3);
    assert(m55_settings_decode(&current, sizeof current, &decoded, &needs_store) == 1);
    assert(decoded.preset == 43u);
    assert(decoded.flags == M55_SETTINGS_FLAG_BANK_V3);
    assert(needs_store == 0u);
    current.flags |= M55_SETTINGS_FLAG_960_OVERRIDE;
    assert(m55_settings_decode(&current, sizeof current, &decoded, &needs_store) == 1);
    assert(decoded.preset == 43u);
    assert(decoded.flags == (M55_SETTINGS_FLAG_BANK_V3 | M55_SETTINGS_FLAG_960_OVERRIDE));
    assert(needs_store == 0u);
    puts("PASS M55-SETTINGS-V3-RECORD");
}

static void test_corrupt_and_short_records_rejected(void)
{
    m55_settings_t current, decoded;
    m55_settings_legacy_t legacy;
    uint8_t needs_store = 0u;
    init_current(&current, 14u, 0u);
    current.magic ^= 1u;
    assert(m55_settings_decode(&current, sizeof current, &decoded, &needs_store) == 0);
    init_current(&current, 14u, 0u);
    current.octave = 3;
    assert(m55_settings_decode(&current, sizeof current, &decoded, &needs_store) == 0);
    init_current(&current, 14u, 0u);
    current.seq_kind = 2u;
    assert(m55_settings_decode(&current, sizeof current, &decoded, &needs_store) == 0);
    init_current(&current, 14u, 0x08u);
    assert(m55_settings_decode(&current, sizeof current, &decoded, &needs_store) == 0);
    init_current(&current, 19u, 0u); /* outside v1 bank */
    assert(m55_settings_decode(&current, sizeof current, &decoded, &needs_store) == 0);
    init_current(&current, 41u, M55_SETTINGS_FLAG_BANK_V2);
    assert(m55_settings_decode(&current, sizeof current, &decoded, &needs_store) == 0);
    init_current(&current, 44u, M55_SETTINGS_FLAG_BANK_V3);
    assert(m55_settings_decode(&current, sizeof current, &decoded, &needs_store) == 0);
    init_current(&current, 10u, M55_SETTINGS_FLAG_BANK_V2 | M55_SETTINGS_FLAG_BANK_V3);
    assert(m55_settings_decode(&current, sizeof current, &decoded, &needs_store) == 0);
    memset(&legacy, 0, sizeof legacy);
    legacy.magic = M55_SETTINGS_MAGIC;
    legacy.preset = 19u;
    assert(m55_settings_decode(&legacy, sizeof legacy, &decoded, &needs_store) == 0);
    init_current(&current, 0u, 0u);
    assert(m55_settings_decode(&current, sizeof current - 1u, &decoded, &needs_store) == 0);
    assert(m55_settings_decode(&current, sizeof current + 1u, &decoded, &needs_store) == 0);
    assert(m55_settings_decode(&current, 7u, &decoded, &needs_store) == 0);
    puts("PASS M55-SETTINGS-CORRUPT-AND-TOO-SHORT");
}

int main(void)
{
    test_old_eight_byte_record();
    test_old_v1_current_record();
    test_v2_to_v3_migration();
    test_new_v3_bank_record_not_shifted();
    test_corrupt_and_short_records_rejected();
    puts("COMPLETE M55 settings migration harness");
    return 0;
}
