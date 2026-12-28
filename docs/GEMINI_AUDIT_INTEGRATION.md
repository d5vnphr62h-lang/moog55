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
| TFT / physical control parity | PR #160 contains a 240x240 canvas allocation and `cv_cuts == 0` host assertion, but its branch is 13 commits behind PR #150 and diverged. The current integration branch now has four full-width parameter rows with proportional bars, preset/module header, an eight-block 960 step footer, the 240x240 canvas and `cv_cuts` acceptance assertions. | Ported the useful screen/canvas work onto this branch rather than merging or basing on stale PR #160. All 27 musical keys remain Note On/Off; panel controls remain separate panel events. Parameter-bar endpoint/midpoint acceptance is now present in `firmware/app/tests/basic.txt` (K3 at 0, 500 and 1000 normalized units); status messages remain visible in the header. Dirty-region rendering is still open. | Host validation passed on exact SHA `db35e4d10f424bb347250cecada2bea36f5275ee`; the later DSP test SHA `918a712d41880720217d6eaa562a88926a3008b3` also passed host validation. The newest bar/footer layout SHA is pending target/host CI. |
| Dirty-region redraw / sequencer status | Current `app_frame` redraws the full screen when `redraw` is set. The 960 screen exposes the play stage while running, but no dedicated dirty-region model or pixel-diff acceptance test is established. | Implement dirty flags in main-loop/UI context only, never in the audio IRQ. Add tests for parameter and sequencer-region changes and unchanged-region stability. Do not trade away legibility or full functional access to fit a cosmetic layout. | **UNVERIFIED**. |
| DSP stability / CV pulse width | Existing `engine-c` regression helper already asserts every rendered sample is finite and within [-1, 1]. The oscillator path computes pulse width as `clamp_finite(base_pw + pw_mod, 0.05, 0.95, base_pw)`; CV routing accumulates each accepted PWM cable at 0.45 scale, matching Gemini's proposed modulation scale. | Added idle-output exact-zero and inactive-cable-slot bit-exact invariance tests to the existing engine-C regression file. The proposed 0.45 scale is retained as a verified implementation fact, not duplicated in a second path. The exact Gemini empty-*module-graph* and VCO1→VCA bypass contracts are not literal matches for this engine's fixed audio topology; they need explicit M55 semantics before implementation. | New vectors pending exact-commit CI. The existing finite/bounded check and PWM formula are source-inspected; branch-level status **UNVERIFIED** pending CI. |
| Callback budget / soak | Firmware uses `APP_BLOCK 256`; at 48 kHz this is 5.333 ms per callback. Existing target-package CI is not a physical real-time soak test. | Add measured worst-case render timing and deadline-miss counters to host/target diagnostics where feasible. Treat 70% as a design target, not a proven guarantee. Run a 30-minute physical soak on hardware later. | **DESIGN PROPOSAL**; **HARDWARE-PENDING**. |
| WASM / fm1-emu | An earlier WASM/emulator experiment has successful builds but repeated browser-smoke failures. At run `52185443099` (SHA `c6a68ed934d970c5396326601e1c6ce26e574513`), the WASM build and 240x240 framebuffer startup succeeded; key and panel-button input succeeded; the sequencer Play control changed the framebuffer. The test observed PRESETS (role 2) and KNOB 1 (role 3) messages sent through the browser MessagePort, but neither action changed the framebuffer; the assertion then failed. No browser page errors were reported. | Treat this as an input-to-app-state/render integration defect or a smoke-test contract mismatch, not a WASM compiler failure. Trace the emulator's encoder delivery and app input polling before promoting the emulator to an acceptance gate. | The failure is **CI-PROVEN** for the exact experiment SHA/run; the precise cause is **UNVERIFIED**. The emulator stage remains **UNVERIFIED**. |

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
3. **UI port and parity:** the four-row/bar/960-footer layout, K3 bar 0/0.5/1 acceptance vector and canvas guard are now on this branch. Confirm the target memory map and pixel correctness; then add dirty flags and region assertions.
4. **DSP contract extension:** add finite/bounded, empty graph, bit-exact bypass and CV clamp/parity vectors to existing engine-C test structure.
5. **WASM/emulator diagnosis:** the current failure is narrowed to PRESETS/KNOB encoder messages reaching the browser worklet bridge without a corresponding LCD change, while key/button input and sequencer Play do change the LCD. Trace the exact emulator bridge/app polling sequence; repair this existing experiment rather than starting another implementation.
6. **Evidence closure:** every claim must name the exact tested commit. Host/CI results do not become hardware validation. Both physical flash variants remain **HARDWARE-PENDING** until separately measured and tested.

## Branch activity

- This branch was created from PR #150 HEAD `d6c66756e63133505a45dc9b60c69d10efd5dcc3`.
- Added the pinned fm1-base JEDEC allowlist test to the existing storage workflow; exact CI run `52290343537` passed both the persistence harness and `Gemini F-01` on commit `41db5302c4887e59c8e96089f338f62d17917d60`.
- Host validation passed the canvas guard and full M55 acceptance script on `68f33a67a200ee213575d99e316b234daf5da547`; host validation passed the added idle-zero/inactive-cable DSP contracts on `918a712d41880720217d6eaa562a88926a3008b3`; host validation passed the four-row/bar/960-footer UI on `db35e4d10f424bb347250cecada2bea36f5275ee`.
- Target build on `db35e4d10f424bb347250cecada2bea36f5275ee` succeeded and produced a dev package. Build sizes: flash 182,528 B; RAM 40,204 B; pool 273,752 B; app slot 581,564 B. Against the 336 KiB pool budget, the reported pool use leaves 70,312 B. Package manifest lists both flash IDs `856014` and `B36014`; package SHA-256: `4f68a417aab3daa51e27517f776df0772b08203cb897c169812147de6be692c3`. This is target-build evidence, not physical flash validation. The separate FM1Kit package/recovery audit was still queued at the time of this note.
- No changes were made to PR #150, PR #160, their branches, firmware on the user's device, or licenses.
