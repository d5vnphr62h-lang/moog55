/* SPDX-License-Identifier: MPL-2.0
 * Host contract test for the exact pinned felucca-bsp XIP-side fm1_flash_api.h.
 * The low-level RAM entry points are simulated; this proves wrapper bounds,
 * page splitting, read chunking and sector isolation, not SPI electrical timing.
 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static uint8_t nor[0x100000u];
static uint32_t prog_calls, read_calls, erase_calls;
static uint32_t prog_off[8192], prog_len[8192];

static uint32_t irq_save(void) { return 0u; }
static void irq_restore(uint32_t flags) { (void)flags; }
#define FL_ERASE_SLICED 0
#define FL_FAR(fn) (&fn)
#define FM1_FLASH_ENTER() ((void)0)
#define FM1_FLASH_LEAVE() ((void)0)
#define FL_XIP(off) ((uintptr_t)(nor + (uint32_t)(off)))

#include "fm1_flash_policy.h"
#undef FL_RAM_OK
#define FL_RAM_OK(p, n) ((p) != NULL)

/* Mock the RAM-only SFC routines called by the real XIP-side API wrappers. */
static uint32_t fl_jedec_ram(void) { return 0x856014u; }
static uint32_t fl_status_ram(void) { return 0u; }

static int fl_prog_ram(uint32_t off, const uint8_t *src, uint32_t n, uint32_t *took_us)
{
    uint32_t i;
    if (!src || !took_us || !n || n > 256u || ((off & 0xFFu) + n) > 256u ||
        !FL_WRITE_OK(off, n) || prog_calls >= 8192u)
        return FL_ERR_RANGE;
    prog_off[prog_calls] = off;
    prog_len[prog_calls] = n;
    prog_calls++;
    for (i = 0; i < n; i++)
        nor[off + i] &= src[i];
    *took_us = 100u;
    return 0;
}

static int fl_read_ram(uint32_t off, uint8_t *dst, uint32_t n)
{
    if (!dst || !n || n > 256u || !FL_READ_OK(off, n))
        return FL_ERR_RANGE;
    read_calls++;
    memcpy(dst, nor + off, n);
    return 0;
}

static int fl_erase4k_ram(uint32_t off, uint32_t *took_us)
{
    if (!took_us || (off & 0xFFFu) || !FL_WRITE_OK(off, 0x1000u))
        return FL_ERR_RANGE;
    erase_calls++;
    memset(nor + off, 0xFF, 0x1000u);
    *took_us = 10000u;
    return 0;
}

#include "fm1_flash_api.h"

static void reset_counts(void)
{
    prog_calls = read_calls = erase_calls = 0u;
}

int main(void)
{
    static uint8_t src[300], got[300];
    static uint8_t whole[0x100000u], whole_back[0x100000u];
    uint32_t i, took;
    uint32_t rng = 0x5A17C3E1u;

    memset(nor, 0xFF, sizeof nor);
    for (i = 0; i < sizeof src; i++)
        src[i] = (uint8_t)(i * 37u + (i >> 2));

    /* One byte and a full page. */
    reset_counts();
    assert(fl_write(0x97020u, src, 1u) == 0);
    assert(prog_calls == 1u && prog_off[0] == 0x97020u && prog_len[0] == 1u);
    reset_counts();
    assert(fl_write(0x97100u, src, 256u) == 0);
    assert(prog_calls == 1u && prog_off[0] == 0x97100u && prog_len[0] == 256u);

    /* A 2-byte write straddling a page boundary becomes two 1-byte programs. */
    reset_counts();
    assert(fl_write(0x970FFu, src, 2u) == 0);
    assert(prog_calls == 2u);
    assert(prog_off[0] == 0x970FFu && prog_len[0] == 1u);
    assert(prog_off[1] == 0x97100u && prog_len[1] == 1u);

    /* 300 bytes from page offset 0x80 become 128 + 172, never page-wrap. */
    reset_counts();
    assert(fl_write(0x97280u, src, sizeof src) == 0);
    assert(prog_calls == 2u);
    assert(prog_off[0] == 0x97280u && prog_len[0] == 128u);
    assert(prog_off[1] == 0x97300u && prog_len[1] == 172u);
    assert(fl_read(0x97280u, got, sizeof got) == 0);
    assert(memcmp(src, got, sizeof src) == 0);

    /* Whole-request preflight: a request crossing the final writable boundary
     * must fail before the first byte is programmed. */
    reset_counts();
    assert(fl_write(0xFEFFFu, src, 2u) == FL_ERR_RANGE);
    assert(prog_calls == 0u);
    assert(fl_write(0x92000u, src, 1u) == FL_ERR_RANGE);
    assert(prog_calls == 0u);
    assert(fl_write(0xFFFFFFFFu, src, 2u) == FL_ERR_RANGE);
    assert(prog_calls == 0u);
    assert(fl_write(0xFFFFFFFFu, NULL, 0u) == 0);

    /* The wrapper permits a page-aligned split across two adjacent writable
     * regions, validating each page before any programming begins. */
    reset_counts();
    assert(fl_write(0xDFFFFu, src, 2u) == 0);
    assert(prog_calls == 2u && prog_len[0] == 1u && prog_len[1] == 1u);

    /* Full-capacity deterministic pseudo-random read through the real wrapper:
     * 4096 RAM reads of at most 256 bytes, compared bit-for-bit. */
    for (i = 0; i < sizeof nor; i++) {
        rng ^= rng << 13;
        rng ^= rng >> 17;
        rng ^= rng << 5;
        nor[i] = (uint8_t)rng;
    }
    reset_counts();
    assert(fl_read(0u, whole_back, sizeof whole_back) == 0);
    assert(read_calls == 4096u);
    memcpy(whole, nor, sizeof whole);
    assert(memcmp(whole, whole_back, sizeof whole) == 0);

    /* 4 KiB erase model: only the selected aligned sector may change. */
    memset(nor + 0x96000u, 0x5Au, 0x1000u);
    memset(nor + 0x97000u, 0x00u, 0x1000u);
    memset(nor + 0x98000u, 0xA5u, 0x1000u);
    reset_counts();
    assert(fl_erase4k(0x97000u, &took) == 0);
    assert(erase_calls == 1u && took == 10000u);
    for (i = 0; i < 0x1000u; i++) {
        assert(nor[0x96000u + i] == 0x5Au);
        assert(nor[0x97000u + i] == 0xFFu);
        assert(nor[0x98000u + i] == 0xA5u);
    }
    assert(fl_erase4k(0x97001u, &took) == FL_ERR_RANGE);

    puts("flash API page/read/erase contract passed");
    return 0;
}
