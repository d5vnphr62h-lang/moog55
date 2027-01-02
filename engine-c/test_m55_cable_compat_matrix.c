/* Exhaustive typed compatibility contract for the M55 native patch editor.
 * Expected rows are an explicit oracle over source enum x destination enum.
 * A bit set at destination d means that source s -> destination d is legal
 * for the signal type represented by the matrix.
 */
#include "m55_dsp.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#define SRC_ROWS M55_SRC_COUNT
#define DST_BITS M55_DST_COUNT

static const uint16_t expected[M55_SIG_COUNT][SRC_ROWS] = {
    /* AUDIO */
    {
        0x086Au, 0x086Au, 0x086Au, 0x0000u, 0x0000u, 0x086Au,
        0x086Au, 0x0000u, 0x0000u, 0x0000u, 0x0000u
    },
    /* CV */
    {
        0x07F5u, 0x07F5u, 0x07F5u, 0x07F5u, 0x07F5u, 0x0000u,
        0x07F5u, 0x0080u, 0x07F5u, 0x07F5u, 0x0040u
    },
    /* GATE */
    {
        0x0000u, 0x0000u, 0x0000u, 0x00E0u, 0x00E0u, 0x0000u,
        0x0000u, 0x00E0u, 0x0000u, 0x0000u, 0x0000u
    },
    /* TRIGGER */
    {
        0x3000u, 0x2000u, 0x0000u, 0x00E0u, 0x00E0u, 0x0000u,
        0x0000u, 0x00E0u, 0x0000u, 0x0000u, 0x0000u
    }
};

static const unsigned expected_counts[M55_SIG_COUNT] = { 25u, 74u, 9u, 12u };

int main(void)
{
    unsigned totals[M55_SIG_COUNT] = { 0u, 0u, 0u, 0u };
    unsigned total = 0u;
    unsigned src, dst, sig;

    assert(M55_SRC_COUNT == 11);
    assert(M55_DST_COUNT == 14);
    assert(M55_SIG_COUNT == 4);

    for (sig = 0u; sig < M55_SIG_COUNT; ++sig) {
        for (src = 0u; src < M55_SRC_COUNT; ++src) {
            for (dst = 0u; dst < M55_DST_COUNT; ++dst) {
                const int expected_legal =
                    (expected[sig][src] & (uint16_t)(1u << dst)) != 0u;
                const int actual_legal =
                    m55_cable_compatible((uint8_t)src, (uint8_t)dst,
                                         (m55_sig_type_t)sig) ? 1 : 0;
                assert(actual_legal == expected_legal);
                totals[sig] += (unsigned)actual_legal;
            }
        }
        assert(totals[sig] == expected_counts[sig]);
        total += totals[sig];
    }

    assert(total == 120u);

    /* Separate compatibility from the smaller renderer-safe candidate set.
     * AUDIO/CV are candidates pending exact-tuple effect tests. Only the three
     * dedicated VCO sync TRIGGER tuples are candidates from TRIGGER. GATE and
     * non-SYNC TRIGGER tuples remain excluded from Matrix editing. */
    {
        unsigned sync_trigger = 0u;
        unsigned non_sync_trigger;
        for (src = 0u; src < M55_SRC_COUNT; ++src) {
            for (dst = 0u; dst < M55_DST_COUNT; ++dst) {
                if (m55_cable_compatible((uint8_t)src, (uint8_t)dst, M55_SIG_TRIGGER) &&
                    (dst == M55_DST_VCO2_SYNC || dst == M55_DST_VCO3_SYNC))
                    ++sync_trigger;
            }
        }
        non_sync_trigger = totals[M55_SIG_TRIGGER] - sync_trigger;
        assert(totals[M55_SIG_AUDIO] + totals[M55_SIG_CV] == 99u);
        assert(sync_trigger == 3u);
        assert(totals[M55_SIG_GATE] == 9u);
        assert(non_sync_trigger == 9u);
        assert(totals[M55_SIG_GATE] + non_sync_trigger == 18u);
    }

    assert(!m55_cable_compatible(M55_SRC_COUNT, 0u, M55_SIG_CV));
    assert(!m55_cable_compatible(0u, M55_DST_COUNT, M55_SIG_CV));
    assert(!m55_cable_compatible(0u, 0u, M55_SIG_COUNT));

    puts("M55 cable compatibility matrix: 120/120 typed tuples verified; 99 AUDIO/CV + 3 VCO-SYNC candidates, 18 GATE/non-SYNC-TRIGGER excluded");
    return 0;
}
