# M55 dual SPI-NOR compatibility contract — 2026-12-29

## Goal

One M55 firmware package must support both known 1 MiB SPI-NOR variants used in FM-1 units:

- Puya P25Q80: JEDEC `0x856014`.
- UC25HQ80: JEDEC `0xB36014`.

No per-chip firmware package or manual user selection is intended. Runtime detection selects the known-part policy. Any unknown, failed, or all-ones JEDEC read must leave persistent storage and flash writes disabled.

## Source integration checked

The pinned `tidelands/fm1-base` dependency is `e635cda7a27e30d6d20876a5ae2eefac511e4705`.

- `device/fm1_flash_ok.h` is the shared platform allowlist and accepts exactly the two stated IDs by default.
- `device/main_fm1.c` reads JEDEC at boot, sets `flash_ok` from that allowlist, and selects `LCD_BAUD_NEWER` for `0xB36014`.
- `device/plat_fm1.c` gates storage and data writes on `flash_ok`.
- The common BSP RAM SPI driver documents both IDs and routes read, erase and program through the same command paths.
- The M55-local loader patch independently repeats JEDEC detection after reset and refuses writes when the allowlist rejects the part.

## Newer-panel setting

M55 enables `lcd_slow_newer = true`. This selects the documented 12 MHz panel clock only on the newer `0xB36014` hardware; the Puya variant retains the normal panel clock. This is a compatibility setting for newer-panel noise, with the documented tradeoff that busy screen updates take approximately three times longer. Physical panel quality and redraw timing remain hardware-pending.

## Automated contract

`firmware/tests/check_dual_nor_support.sh` compiles the shared allowlist as C static assertions:

- `0x856014` accepted.
- `0xB36014` accepted.
- `0x000000` rejected.
- `0xFFFFFF` rejected.

It also checks the pinned app-side storage gates, newer-panel branch, common driver entry points, and the independently guarded reset-started loader. The check is invoked by `firmware/build.sh`, so it runs before host or target firmware compilation.

## Evidence boundary

This check proves source-level allowlist and wiring contracts only. It does not emulate either physical NOR device, validate their electrical/timing margins, or prove that either chip has been physically exercised by M55. In particular:

- Host storage tests prove the fm1-base storage model, not the physical NOR parts.
- A successful PI32v2 package build proves target compilation/package generation, not physical flash behaviour.
- Physical validation still requires one FM-1 with each JEDEC ID, read/write/erase/readback and persistent SAVE/load cycles, plus unknown-ID rejection where safely simulatable.

No firmware is flashed by this change. No PR is merged and no licence is changed.
