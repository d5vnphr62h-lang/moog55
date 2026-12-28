/* SPDX-License-Identifier: MPL-2.0
 * M55 contract test for the pinned fm1-base flash range policy.
 * This exercises the same overflow-safe FL_IN / FL_WRITE_OK macros used by
 * the RAM flash driver; it does not pretend to emulate SPI electrical timing. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "fm1_flash_policy.h"
#include "fm1_flash_ok.h"

int main(void)
{
    /* Physical 1 MiB capacity: first and last byte are valid; crossing or
     * overflowing the capacity is rejected without addr + len arithmetic. */
    assert(FL_READ_OK(0u, 1u));
    assert(FL_READ_OK(0x000FFFFFu, 1u));
    assert(!FL_READ_OK(0x00100000u, 1u));
    assert(!FL_READ_OK(0x000FFFFFu, 2u));
    assert(!FL_READ_OK(0xFFFFFFFFu, 2u));
    assert(!FL_READ_OK(0xFFFFFFFEu, 0xFFFFFFFFu));

    /* Exact product JEDEC allowlist: the two approved 1 MiB parts only. */
    assert(FM1B_FLASH_JEDEC_OK(0x856014u));
    assert(FM1B_FLASH_JEDEC_OK(0xB36014u));
    assert(!FM1B_FLASH_JEDEC_OK(0u));
    assert(!FM1B_FLASH_JEDEC_OK(0xFFFFFFu));
    assert(!FM1B_FLASH_JEDEC_OK(0xEF4014u));
    assert(!FM1B_FLASH_JEDEC_OK(0xEF4016u));
    assert(!FM1B_FLASH_JEDEC_OK(0xC84019u));
    assert(!FM1B_FLASH_JEDEC_OK(0x856015u));
    assert(!FM1B_FLASH_JEDEC_OK(0xB36015u));

    /* Writable regions are half-open and each request must fit wholly in one
     * region; a gap or a cross-region span is not implicitly writable. */
    assert(FL_WRITE_OK(0x00097000u, 1u));
    assert(FL_WRITE_OK(0x000DFFFFu, 1u));
    assert(!FL_WRITE_OK(0x000DFFFFu, 2u));
    assert(FL_WRITE_OK(0x000FEFFFu, 1u));
    assert(FL_WRITE_OK(0x000FFFFFu, 1u) == 0);
    assert(!FL_WRITE_OK(0x000E0000u - 1u, 2u));
    assert(!FL_WRITE_OK(0x000FF000u, 1u));
    assert(!FL_WRITE_OK(0xFFFFFFFFu, 1u));

    puts("flash policy bounds passed");
    return 0;
}
