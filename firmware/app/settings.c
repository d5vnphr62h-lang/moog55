#include "settings.h"

#include <string.h>

_Static_assert(sizeof(m55_settings_legacy_t) == 8u,
               "legacy FM-1 settings record must remain exactly 8 bytes");

int m55_settings_decode(const void *raw, uint32_t raw_len,
                        m55_settings_t *out, uint8_t *needs_store)
{
    if (needs_store) *needs_store = 0u;
    if (!raw || !out) return 0;

    if (raw_len == (uint32_t)sizeof(m55_settings_t)) {
        m55_settings_t current;
        const uint8_t known_flags = (uint8_t)(M55_SETTINGS_FLAG_960_OVERRIDE |
                                               M55_SETTINGS_FLAG_BANK_V2 |
                                               M55_SETTINGS_FLAG_BANK_V3);
        memcpy(&current, raw, sizeof current);
        if (current.magic != M55_SETTINGS_MAGIC ||
            current.octave < -2 || current.octave > 2 ||
            current.seq_kind > M55_SEQ_960 ||
            (current.flags & (uint8_t)~known_flags) != 0u) {
            return 0;
        }

        if ((current.flags & M55_SETTINGS_FLAG_BANK_V3) != 0u) {
            if ((current.flags & M55_SETTINGS_FLAG_BANK_V2) != 0u ||
                current.preset >= M55_SETTINGS_NEW_PRESET_COUNT) return 0;
            *out = current;
            return 1;
        }

        if ((current.flags & M55_SETTINGS_FLAG_BANK_V2) != 0u) {
            /* v2: factory 0..31, INIT 32, USER 1..8 at 33..40.
             * v3 inserts three factory entries before INIT; shift only
             * INIT and user slots, preserving all existing factory indices. */
            if (current.preset >= M55_SETTINGS_V2_PRESET_COUNT) return 0;
            if (current.preset >= M55_SETTINGS_V2_INIT_INDEX)
                current.preset = (uint8_t)(current.preset + M55_SETTINGS_V2_TO_V3_SHIFT);
            current.flags &= (uint8_t)~M55_SETTINGS_FLAG_BANK_V2;
            current.flags |= M55_SETTINGS_FLAG_BANK_V3;
            *out = current;
            if (needs_store) *needs_store = 1u;
            return 1;
        }

        /* v1 current-size record: preserve the 960 override while mapping
         * INIT 14 -> 35 and USER 1..4 15..18 -> 36..39. */
        if (current.preset >= M55_SETTINGS_OLD_PRESET_COUNT) return 0;
        if (current.preset >= M55_SETTINGS_OLD_INIT_INDEX)
            current.preset = (uint8_t)(current.preset + M55_SETTINGS_LEGACY_TO_V3_SHIFT);
        current.flags |= M55_SETTINGS_FLAG_BANK_V3;
        *out = current;
        if (needs_store) *needs_store = 1u;
        return 1;
    }

    if (raw_len == (uint32_t)sizeof(m55_settings_legacy_t)) {
        m55_settings_legacy_t legacy;
        memcpy(&legacy, raw, sizeof legacy);
        if (legacy.magic != M55_SETTINGS_MAGIC ||
            legacy.octave < -2 || legacy.octave > 2 ||
            legacy.preset >= M55_SETTINGS_OLD_PRESET_COUNT) {
            return 0;
        }

        memset(out, 0, sizeof *out);
        out->magic = M55_SETTINGS_MAGIC;
        out->octave = legacy.octave;
        out->preset = legacy.preset;
        if (out->preset >= M55_SETTINGS_OLD_INIT_INDEX)
            out->preset = (uint8_t)(out->preset + M55_SETTINGS_LEGACY_TO_V3_SHIFT);
        out->seq_kind = M55_SEQ_PATTERN;
        out->flags = M55_SETTINGS_FLAG_BANK_V3;
        if (needs_store) *needs_store = 1u;
        return 1;
    }

    return 0;
}
