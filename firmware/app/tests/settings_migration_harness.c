#include "settings.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static m55_settings_t make_current(uint8_t preset, uint8_t flags)
{
    m55_settings_t value;
    memset(&value, 0, sizeof value);
    value.magic = M55_SETTINGS_MAGIC;
    value.octave = 1;
    value.preset = preset;
    value.seq_kind = M55_SEQ_PATTERN;
    value.flags = flags;
    return value;
}

static void test_v1_current_record_migration(void)
{
    m55_settings_t raw = make_current(14u, M55_SETTINGS_FLAG_960_OVERRIDE);
    m55_settings_t out;
    uint8_t needs_store = 0u;
    assert(m55_settings_decode(&raw, (uint32_t)sizeof raw, &out, &needs_store));
    assert(needs_store == 1u);
    assert(out.preset == 35u); /* old INIT 14 -> v2 INIT 32 -> v3 INIT 35 */
    assert((out.flags & M55_SETTINGS_FLAG_960_OVERRIDE) != 0u);
    assert((out.flags & M55_SETTINGS_FLAG_BANK_V3) != 0u);
    assert((out.flags & M55_SETTINGS_FLAG_BANK_V2) == 0u);

    raw = make_current(15u, 0u);
    assert(m55_settings_decode(&raw, (uint32_t)sizeof raw, &out, &needs_store));
    assert(out.preset == 36u); /* old USER 1 -> v3 USER 1 */

    raw = make_current(18u, 0u);
    assert(m55_settings_decode(&raw, (uint32_t)sizeof raw, &out, &needs_store));
    assert(out.preset == 39u); /* old USER 4 -> v3 USER 4 */

    raw = make_current(13u, 0u);
    assert(m55_settings_decode(&raw, (uint32_t)sizeof raw, &out, &needs_store));
    assert(out.preset == 13u); /* last old factory slot is not shifted */
}

static void test_v2_current_record_migration(void)
{
    m55_settings_t raw = make_current(32u, M55_SETTINGS_FLAG_BANK_V2);
    m55_settings_t out;
    uint8_t needs_store = 0u;
    assert(m55_settings_decode(&raw, (uint32_t)sizeof raw, &out, &needs_store));
    assert(needs_store == 1u);
    assert(out.preset == 35u); /* v2 INIT -> v3 INIT */
    assert((out.flags & M55_SETTINGS_FLAG_BANK_V3) != 0u);
    assert((out.flags & M55_SETTINGS_FLAG_BANK_V2) == 0u);

    raw = make_current(33u, M55_SETTINGS_FLAG_BANK_V2);
    assert(m55_settings_decode(&raw, (uint32_t)sizeof raw, &out, &needs_store));
    assert(out.preset == 36u); /* v2 USER 1 -> v3 USER 1 */

    raw = make_current(40u, M55_SETTINGS_FLAG_BANK_V2);
    assert(m55_settings_decode(&raw, (uint32_t)sizeof raw, &out, &needs_store));
    assert(out.preset == 43u); /* v2 USER 8 -> v3 USER 8 */
}

static void test_v3_current_record_and_invalid_values(void)
{
    m55_settings_t raw = make_current(43u, M55_SETTINGS_FLAG_BANK_V3);
    m55_settings_t out;
    uint8_t needs_store = 1u;
    assert(m55_settings_decode(&raw, (uint32_t)sizeof raw, &out, &needs_store));
    assert(needs_store == 0u);
    assert(out.preset == 43u);

    raw.preset = 44u;
    assert(!m55_settings_decode(&raw, (uint32_t)sizeof raw, &out, &needs_store));

    raw = make_current(32u, M55_SETTINGS_FLAG_BANK_V2);
    raw.preset = 41u;
    assert(!m55_settings_decode(&raw, (uint32_t)sizeof raw, &out, &needs_store));

    raw = make_current(18u, 0x80u);
    assert(!m55_settings_decode(&raw, (uint32_t)sizeof raw, &out, &needs_store));

    raw = make_current(35u, (uint8_t)(M55_SETTINGS_FLAG_BANK_V2 | M55_SETTINGS_FLAG_BANK_V3));
    assert(!m55_settings_decode(&raw, (uint32_t)sizeof raw, &out, &needs_store));
}

static void test_legacy_eight_byte_record(void)
{
    m55_settings_legacy_t raw;
    m55_settings_t out;
    uint8_t needs_store = 0u;
    memset(&raw, 0, sizeof raw);
    raw.magic = M55_SETTINGS_MAGIC;
    raw.octave = -1;
    raw.preset = 18u;
    assert(m55_settings_decode(&raw, (uint32_t)sizeof raw, &out, &needs_store));
    assert(needs_store == 1u);
    assert(out.preset == 39u);
    assert(out.octave == -1);
    assert(out.seq_kind == M55_SEQ_PATTERN);
    assert(out.flags == M55_SETTINGS_FLAG_BANK_V3);
}

int main(void)
{
    test_v1_current_record_migration();
    test_v2_current_record_migration();
    test_v3_current_record_and_invalid_values();
    test_legacy_eight_byte_record();
    puts("PASS settings migration v1 -> v3 and v2 -> v3, including INIT and user slots");
    return 0;
}
