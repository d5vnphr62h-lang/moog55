/* Persistent FM-1 preset-selection settings and bank-index migration. */
#pragma once

#include <stdint.h>
#include "patch_state.h"

#define M55_SETTINGS_MAGIC 0x4D353531u

/* flags byte reuses the old reserved byte without changing current-record size. */
#define M55_SETTINGS_FLAG_960_OVERRIDE 0x01u
#define M55_SETTINGS_FLAG_BANK_V2      0x02u /* 32-factory bank, retained for migration */
#define M55_SETTINGS_FLAG_BANK_V3      0x04u /* 35-factory bank */

/* v1: 14 factory + INIT + USER 1..4.
 * v2: 32 factory + INIT + USER 1..8.
 * v3: 35 factory + INIT + USER 1..8. */
#define M55_SETTINGS_OLD_INIT_INDEX    14u
#define M55_SETTINGS_OLD_PRESET_COUNT  19u
#define M55_SETTINGS_INDEX_SHIFT       18u
#define M55_SETTINGS_V2_INIT_INDEX     32u
#define M55_SETTINGS_V2_PRESET_COUNT   41u
#define M55_SETTINGS_BANK_V3_SHIFT     3u
#define M55_SETTINGS_INIT_INDEX        35u
#define M55_SETTINGS_NEW_PRESET_COUNT  44u

typedef struct {
    uint32_t magic;
    int8_t octave;
    uint8_t preset;
    uint8_t seq_kind;
    uint8_t flags;
    m55_s960_config_t s960;
} m55_settings_t;

/* Original 8-byte record, retained for one-time migration. */
typedef struct {
    uint32_t magic;
    int8_t octave;
    uint8_t preset;
    uint8_t reserved[2];
} m55_settings_legacy_t;

/* Returns 1 for a valid current/legacy record, 0 for invalid or unknown size.
 * needs_store is set when the decoded record must be rewritten in bank-v3 form. */
int m55_settings_decode(const void *raw, uint32_t raw_len,
                        m55_settings_t *out, uint8_t *needs_store);
