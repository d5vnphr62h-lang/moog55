# Gemini audit integration — Moog Modeler 55

Date: 2026-12-28  
Integration branch: `integrate/gemini-audit-2026-12-28`  
Baseline: PR #150 HEAD `d6c66756e63133505a45dc9b60c69d10efd5dcc3`

This document integrates the independent Gemini audit into the existing M55 firmware work. It is not a competing implementation or a second project. Gemini's findings are treated as hypotheses and test proposals until checked against the pinned source, current M55 code, host tests and exact-commit CI.

## Governance and product invariants

- One M55 source/release must support both approved 1 MiB flash variants:
  - Puya P25Q80H — JEDEC `0x856014`, chip key `0x980F`.
  - UCUN UC25HQ80 — JEDEC `0xB36014`, chip key `0x980F`.
- The owner's physical FM-1 JEDEC ID remains **UNKNOWN**. Do not infer it from batch, firmware version or logo; do not narrow the product target to one chip.
- Unknown JEDEC IDs must fail closed for erase/program/update operations. Read-only diagnostics may remain available.
- No merge, firmware flash, license change, or mutation of protected PR #150 or PR #160 is authorized by this branch.
- Evidence labels used throughout: **DESIGN PROPOSAL**, **CI-PROVEN** (exact SHA required), **HARDWARE-VALIDATED**, **UNVERIFIED**, **HARDWARE-PENDING**.

## Source-verified integration map

| Gemini audit area | Existing M55 / fm1-base work | Integration decision | Evidence |
|---|---|---|---|
| Dual-flash JEDEC allowlist | The pinned fm1-base revision `aa9042691c1a51c9c0360a708e9f94196cbd4e8b` contains `device/fm1_flash_ok.h`; the allowlist accepts `0x856014` and `0xB36014`. The app boot path reads JEDEC and gates storage/update through `flash_ok`. | Preserve this single source of truth. Do not add a competing M55-only allowlist. Add the missing allowlist test to the M55 storage workflow. | **UNVERIFIED** until the new workflow passes on this branch's exact SHA. |
| F-01 known/unknown IDs | Pinned fm1-base has `tests/flash_ok_test.c`; the existing M55 storage workflow previously did not run it. | Added a dedicated compile/run step to `.github/workflows/m55-storage-harness.yml`. It must accept both approved IDs and reject unknown/near-miss IDs. | **DESIGN PROPOSAL** for this branch; pending CI. |
| F-02..F-07 flash bounds, page writes, erase isolation, WIP timeout, power-loss recovery | The M55 app uses `plat_store_size/load/save`; it does not issue raw SPI commands. Pinned fm1-base owns NOR access and A/B storage records with CRC/commit/read-back behaviour. Existing workflow runs storage and pool regression harnesses. | Map each Gemini case to existing pinned fm1-base tests before adding duplicates. Add only missing cases at the owning HAL/storage layer. Confirm the exact geometry and timing from the pinned BSP/device profiles; do not assume 4 KiB sectors or generic timeout values. | **UNVERIFIED** case-by-case; existing storage tests alone do not prove every Gemini vector. |
| F-08 same profile across runtime, loader, rescue and updater | Runtime boot checks are source-inspected. The M55 build pins fm1-base, which itself pins a BSP/submodule. Exact loader gitlink and all recovery/update entry points have not yet been verified against the M55 dependency tree. | Trace the exact pinned dependency graph and every flash-writing entry point. Prefer a generated/shared neutral profile definition over copied tables, if the bootloader and updater can consume it without crossing license/toolchain boundaries. | **UNVERIFIED**. |
| TFT / physical control parity | PR #160 contains a 240x240 layout revision, four parameter cards and a host `cv_cuts == 0` acceptance assertion. Its head `41f2c698b9383a6c71ee22580fae4a737efef751` is 2 commits ahead and 13 behind PR #150 HEAD; the refs diverge from merge base `c8ba607818dc3a684097283626dd0fc5761bc087`. | Do not merge or base this integration on the stale PR #160 branch. Port the relevant screen changes onto this branch only after checking current RAM/pool allocation and host test APIs. Keep all 27 musical keys as Note On/Off; panel controls remain separate panel events. | PR #160 host/target workflow results are **CI-PROVEN** only for its exact old SHA; applicability to this branch is **UNVERIFIED**. |
| Dirty-region redraw / sequencer status | Current `app_frame` redraws the full screen when `redraw` is set. The 960 screen exposes the play stage while running, but no dedicated dirty-region model or pixel-diff acceptance test is established. | Implement dirty flags in main-loop/UI context only, never in the audio IRQ. Add tests for parameter and sequencer-region changes and unchanged-region stability. Do not trade away legibility or full functional access to fit a cosmetic layout. | **UNVERIFIED**. |
| DSP stability / CV pulse width | Existing `engine-c` regression helper already asserts every rendered sample is finite and within [-1, 1]. The oscillator path computes pulse width as `clamp_finite(base_pw + pw_mod, 0.05, 0.95, base_pw)`; CV routing accumulates each accepted PWM cable at 0.45 scale, matching Gemini's proposed modulation scale. | Added idle-output exact-zero and inactive-cable-slot bit-exact invariance tests to the existing engine-C regression file. The proposed 0.45 scale is retained as a verified implementation fact, not duplicated in a second path. The exact Gemini empty-*module-graph* and VCO1→VCA bypass contracts are not literal matches for this engine's fixed audio topology; they need explicit M55 semantics before implementation. | New vectors pending exact-commit CI. The existing finite/bounded check and PWM formula are source-inspected; branch-level status **UNVERIFIED** pending CI. |
| Callback budget / soak | Firmware uses `APP_BLOCK 256`; at 48 kHz this is 5.333 ms per callback. Existing target-package CI is not a physical real-time soak test. | Add measured worst-case render timing and deadline-miss counters to host/target diagnostics where feasible. Treat 70% as a design target, not a proven guarantee. Run a 30-minute physical soak on hardware later. | **DESIGN PROPOSAL**; **HARDWARE-PENDING**. |
| WASM / fm1-emu | An earlier WASM/emulator experiment has both successful and failed CI runs; failure causes have not yet been reduced to a verified root cause. | Diagnose the exact failing workflow logs first. Reuse the same portable engine-C source where the platform allows; emulator output is an additional validation layer, not a substitute for target CI or physical testing. | **UNVERIFIED**. |

## Important corrections and constraints to Gemini's test proposal

1. **Flash geometry is per exact part/profile.** The 1 MiB capacity is a product invariant for the two named parts, but page size, erase commands, sector geometry, status bits and maximum timings must be confirmed from the pinned BSP and primary device documentation.
2. **Bounds checks must avoid overflow.** For capacity `C`, use the equivalent of `addr <= C && len <= C - addr` after rejecting zero length where required; define integer widths explicitly.
3. **Page-crossing vectors need exact intervals.** For example, a two-byte write beginning at `0x0FF` crosses a 256-byte page boundary; a 300-byte write beginning at `0x080` crosses multiple pages.
4. **Timeouts must use a monotonic elapsed-time source** with wrap-safe subtraction. Values must be profile-specific and derived from maximum datasheet timings plus a documented margin.
5. **A/B power-loss testing must prove old-record survival**, not merely that the new record is rejected. Inject interruption at each write/erase/commit boundary and validate sequence, length and CRC selection after reboot.
6. **The 115,200-byte 240x240 framebuffer is a material RAM/pool cost.** Do not adopt it from PR #160 without reconciling the exact M55 pool budget and target map. Its `cv_cuts` assertion is useful, but it does not prove pixel correctness or memory headroom.
7. **The UI adapter should expose semantic state, not duplicate the engine.** One engine state should feed both web preview and physical rendering. A framebuffer/TFT renderer must remain outside the audio callback.
8. **No 8-voice polyphony expansion is implied.** Existing M55 architecture direction and acceptance limits remain unchanged unless separately approved.

## Implementation sequence

1. **Flash test coverage (started in this branch):** run the pinned JEDEC allowlist test in the existing M55 storage workflow; then add only missing F-02..F-07 vectors to the owning storage harness.
2. **Dependency and recovery audit:** resolve the exact BSP gitlink at the pinned fm1-base SHA; enumerate runtime, loader, rescue, updater and installer flash-write paths; close F-08.
3. **UI port and parity:** compare PR #160 changes against PR #150 baseline; port the valid layout and canvas guard to this branch only after memory-budget verification; add dirty flags and pixel/region assertions.
4. **DSP contract extension:** add finite/bounded, empty graph, bit-exact bypass and CV clamp/parity vectors to existing engine-C test structure.
5. **WASM/emulator diagnosis:** inspect failing run logs by exact SHA, then repair the existing experiment rather than starting another implementation.
6. **Evidence closure:** every claim must name the exact tested commit. Host/CI results do not become hardware validation. Both physical flash variants remain **HARDWARE-PENDING** until separately measured and tested.

## Branch activity

- This branch was created from PR #150 HEAD `d6c66756e63133505a45dc9b60c69d10efd5dcc3`.
- First change: add the pinned fm1-base JEDEC allowlist test to the existing storage workflow.
- No changes were made to PR #150, PR #160, their branches, firmware on the user's device, or licenses.
