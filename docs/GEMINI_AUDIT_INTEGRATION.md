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
| Dual-flash JEDEC allowlist | The pinned fm1-base revision `aa9042691c1a51c9c0360a708e9f94196cbd4e8b` contains `device/fm1_flash_ok.h`; the allowlist accepts `0x856014` and `0xB36014`. The app boot path reads JEDEC and gates storage/update through `flash_ok`. | Preserve this single source of truth. Do not add a competing M55-only allowlist. Add the missing allowlist test to the M55 storage workflow. | **CI-PROVEN** on exact SHA `41db5302c4887e59c8e96089f338f62d17917d60` (run `52290343537`, job `fm1-base-storage`, success). |
| F-01 known/unknown IDs | Pinned fm1-base has `tests/flash_ok_test.c`; the existing M55 storage workflow previously did not run it. | Added a dedicated compile/run step to `.github/workflows/m55-storage-harness.yml`. It must accept both approved IDs and reject unknown/near-miss IDs. | **CI-PROVEN** on exact SHA `41db5302c4887e59c8e96089f338f62d17917d60` (run `52290343537`, step `Run pinned JEDEC allowlist test (Gemini F-01)`, success). |
| F-02 bounds / overflow | The pinned BSP policy uses overflow-safe half-open range checks; the M55 test exercises `FL_READ_OK` and `FL_WRITE_OK` at zero, final byte, capacity overflow, and write-region crossings. | Added `firmware/app/tests/flash_policy_contract_test.c` and wired it to the pinned BSP header in the storage workflow. | **CI-PROVEN** on exact SHA `2221e406dbafea745523f1f959e3370e38756871` (run `52293728154`). |
| F-03 full 1 MiB image | Existing host simulator can dump/load a complete 1 MiB flash image. | Added a deterministic full-image round-trip through the pinned template host simulator and `flash_image_test.c`. | **CI-PROVEN** for full-image round-trip on exact SHA `5f3f8f6419cd3533c13b9ae25a9616cd4c1d74cc` (run `52293356067`). The requested random-pattern stress vector remains **UNVERIFIED**. |
| F-04 page-boundary writes | `storage_test.c` exercises payload lengths around 256-byte boundaries (255, 256, 257, 511, 512, 600, 1000 and max payload) against a NOR model that rejects page wrap. | Reuse the pinned test; do not duplicate it in M55. This proves storage-layer page splitting, not physical SPI electrical behavior. | **CI-PROVEN** on exact SHA `2221e406dbafea745523f1f959e3370e38756871` (run `52293728154`). |
| F-05 erase isolation | A/B and pool tests verify erased inactive copies and that unrelated objects survive; the low-level driver requires 4 KiB alignment and bounds. | Keep an explicit neighboring-sector sentinel test on the hardware/emulator validation list; the current host storage tests do not independently prove physical adjacent-sector isolation. | **UNVERIFIED**; physical sector-neighbor test **HARDWARE-PENDING**. |
| F-06 WIP timeout / stuck busy | The pinned BSP implements wrap-safe TIMER4 elapsed-time polling, a normal timeout and an extended timeout followed by part/chip reset. | Added the BSP's `bsp/tests/flash_wait_test.c` host model to the M55 storage workflow. | **CI-PROVEN** on exact SHA `2221e406dbafea745523f1f959e3370e38756871` (run `52293728154`). |
| F-07 A/B power-loss recovery | Existing storage and pool tests inject cuts during moves and saves, then check old-or-new valid records and unrelated object integrity. | Reuse the pinned suite. It reports 50 and 39 migration cut points and 4,000 randomized saves with 324 cuts. | **CI-PROVEN** on exact SHA `2221e406dbafea745523f1f959e3370e38756871` (run `52293728154`). |
| F-08 same profile across runtime, loader, rescue and updater | Runtime boot checks are source-inspected. The built loader artifact (run `52291066172`, SHA `cf4bb32932bc61df9d58812ec22a00e1c3cccd1a`) contains `fl_jedec_ram`, `fl_erase4k_ram` and `fl_prog_ram`; the OTA path calls the erase/program routines. A direct call/reference to `fl_jedec_ram` was not found in the disassembly. `fl_erase4k_ram` has hard-coded 1 MiB bounds and 4 KiB erase granularity. This suggests the loader may rely on the app's prior `flash_ok` gate, but every loader entry/handoff path is not yet proven. | Trace the exact pinned dependency graph and every flash-writing entry point. The target-build artifact now retains `loader/loader.dis` so the actual built loader can be inspected alongside the app. Added a local M55 build patch at `firmware/patches/fm1-base-loader-dual-jedec.patch`: it imports the same `fm1_flash_ok.h` allowlist, reads JEDEC once in `ldr_cstart` before clearing the update record, blocks erase/program/record-clear/ROM-UBOOT paths for unknown IDs, and shows an explicit unsupported-flash screen. `firmware/build.sh` applies the patch idempotently to the pinned BSP submodule without changing that upstream repository or its license. The target workflow checks both the patch presence and both IDs in one package. The external mask-ROM rescue entry path remains outside this loader patch. | **CI-PROVEN** on exact SHA `65b35cca618d86477f47d67ef6350900eb6d3998` (host run `52292682077`; target run `52292681963`). The built loader disassembly shows one `fl_jedec_ram` call followed by comparisons against both `0x856014` and `0xB36014`; the target workflow's loader-gate and one-package/two-ID checks passed. Physical behavior remains **HARDWARE-PENDING**. |
| TFT / physical control parity | PR #160 contains a 240x240 canvas allocation and `cv_cuts == 0` host assertion, but its branch is 13 commits behind PR #150 and diverged. The current integration branch now has four full-width parameter rows with proportional bars, preset/module header, an eight-block 960 step footer, the 240x240 canvas and `cv_cuts` acceptance assertions. | Ported the useful screen/canvas work onto this branch rather than merging or basing on stale PR #160. All 27 musical keys remain Note On/Off; panel controls remain separate panel events. Parameter-bar endpoint/midpoint acceptance is now present in `firmware/app/tests/basic.txt` (K3 at 0, 500 and 1000 normalized units); status messages remain visible in the header. Dirty-region rendering is still open. | Host validation passed on exact SHA `db35e4d10f424bb347250cecada2bea36f5275ee` (run `52290564627`). The K3 bar 0/0.5/1 acceptance vector passed host validation on exact SHA `15863b6017481f13cd82bf91cf0c707308cebe09` (run `52290877918`); the status-header correction passed host validation on `d10b56e412ad2883ba880b6a67c10c0015647964` (run `52290974156`). |
| Dirty-region redraw / sequencer status | Current `app_frame` redraws the full screen when `redraw` is set. The 960 screen exposes the play stage while running, but no dedicated dirty-region model or pixel-diff acceptance test is established. | Implement dirty flags in main-loop/UI context only, never in the audio IRQ. Add tests for parameter and sequencer-region changes and unchanged-region stability. Do not trade away legibility or full functional access to fit a cosmetic layout. | **UNVERIFIED**. |
| DSP stability / CV pulse width | Existing `engine-c` regression helper already asserts every rendered sample is finite and within [-1, 1]. The oscillator path computes pulse width as `clamp_finite(base_pw + pw_mod, 0.05, 0.95, base_pw)`; CV routing accumulates each accepted PWM cable at 0.45 scale, matching Gemini's proposed modulation scale. | Added idle-output exact-zero and inactive-cable-slot bit-exact invariance tests to the existing engine-C regression file. The proposed 0.45 scale is retained as a verified implementation fact, not duplicated in a second path. The exact Gemini empty-*module-graph* and VCO1→VCA bypass contracts are not literal matches for this engine's fixed audio topology; they need explicit M55 semantics before implementation. | **CI-PROVEN** on exact SHA `918a712d41880720217d6eaa562a88926a3008b3` (run `52290459187`, success), with the subsequent branch host run `52290877918` also passing. The empty-module-graph and named bypass semantics remain **UNVERIFIED** because they do not map directly to this fixed-topology engine. |
| Callback budget / soak | Firmware uses `APP_BLOCK 256`; at 48 kHz this is 5.333 ms per callback. Existing target-package CI is not a physical real-time soak test. | Add measured worst-case render timing and deadline-miss counters to host/target diagnostics where feasible. Treat 70% as a design target, not a proven guarantee. Run a 30-minute physical soak on hardware later. | **DESIGN PROPOSAL**; **HARDWARE-PENDING**. |
| WASM / fm1-emu | An earlier WASM/emulator experiment has successful builds but repeated browser-smoke failures. At run `52185443099` (SHA `c6a68ed934d970c5396326601e1c6ce26e574513`), the WASM build and 240x240 framebuffer startup succeeded; key and panel-button input succeeded; the sequencer Play control changed the framebuffer. The test observed PRESETS (role 2) and KNOB 1 (role 3) messages sent through the browser MessagePort, but neither action changed the framebuffer; the assertion then failed. No browser page errors were reported. | Treat this as an input-to-app-state/render integration defect or a smoke-test contract mismatch, not a WASM compiler failure. Trace the emulator's encoder delivery and app input polling before promoting the emulator to an acceptance gate. | The failure is **CI-PROVEN** for the exact experiment SHA/run; the precise cause is **UNVERIFIED**. The emulator stage remains **UNVERIFIED**. |

## Important corrections and constraints to Gemini's test proposal

1. **Flash geometry is now manufacturer-datasheet confirmed for both target parts.** Puya P25Q80H and UCUN UC25HQ80 both specify 1 MiB, 256-byte pages and 4 KiB sectors. The loader's 1 MiB/4 KiB erase bounds therefore match both parts. Their maximum timings differ: P25Q80H standard ordering specifies up to 3 ms page program and 20 ms sector erase (the optional Q ordering has a faster program spec); UC25HQ80 specifies up to 3 ms page program and 10 ms sector erase. A single conservative WIP timeout above the 20 ms Puya maximum plus margin can cover both without vendor-specific branches. Datasheets: [Puya P25Q80H v1.7](https://www.puyasemi.com/download_path/%E6%95%B0%E6%8D%AE%E6%89%8B%E5%86%8C/Flash/P25Q80H_Datasheet_V1.7.pdf) and [UCUN UC25HQ80 v1.2](https://www.ucuntech.com/uploads/20220324/d8602ea203b2303c2162d067ce715c4c.pdf).
2. **Bounds checks must avoid overflow.** For capacity `C`, use the equivalent of `addr <= C && len <= C - addr` after rejecting zero length where required; define integer widths explicitly.
3. **Page-crossing vectors need exact intervals.** For example, a two-byte write beginning at `0x0FF` crosses a 256-byte page boundary; a 300-byte write beginning at `0x080` crosses multiple pages.
4. **Timeouts must use a monotonic elapsed-time source** with wrap-safe subtraction. Values must be profile-specific and derived from maximum datasheet timings plus a documented margin.
5. **A/B power-loss testing must prove old-record survival**, not merely that the new record is rejected. Inject interruption at each write/erase/commit boundary and validate sequence, length and CRC selection after reboot.
6. **The 115,200-byte 240x240 framebuffer is a material RAM/pool cost.** The latest target package reports 273,752 B pool use against the 336 KiB (344,064 B) pool budget, leaving 70,312 B. This reconciles the current build's pool headroom; `cv_cuts` still does not prove pixel correctness or physical display alignment.
7. **The UI adapter should expose semantic state, not duplicate the engine.** One engine state should feed both web preview and physical rendering. A framebuffer/TFT renderer must remain outside the audio callback.
8. **No 8-voice polyphony expansion is implied.** Existing M55 architecture direction and acceptance limits remain unchanged unless separately approved.

## Implementation sequence

1. **Flash test coverage (started in this branch):** run the pinned JEDEC allowlist test in the existing M55 storage workflow; then add only missing F-02..F-07 vectors to the owning storage harness.
2. **Dependency and recovery audit:** the loader's missing independent JEDEC check is now patched locally in the M55 build. Prove the patched target artifact and trace remaining SPL/ROM rescue entry points; close F-08 only when every writable path is accounted for.
3. **UI port and parity:** the four-row/bar/960-footer layout, K3 bar 0/0.5/1 acceptance vector and canvas guard are now on this branch. Confirm the target memory map and pixel correctness; then add dirty flags and region assertions.
4. **DSP contract extension:** finite/bounded output is already asserted by the common render helper; idle-zero and inactive-cable bit-exact invariance are implemented. Define a real M55 bypass semantic before adding a bypass test, then add CV clamp endpoint and C/WASM parity vectors to the existing engine-C test structure.
5. **WASM/emulator diagnosis:** the current failure is narrowed to PRESETS/KNOB encoder messages reaching the browser worklet bridge without a corresponding LCD change, while key/button input and sequencer Play do change the LCD. Trace the exact emulator bridge/app polling sequence; repair this existing experiment rather than starting another implementation.
6. **Evidence closure:** every claim must name the exact tested commit. Host/CI results do not become hardware validation. Both physical flash variants remain **HARDWARE-PENDING** until separately measured and tested.

## Branch activity

- This branch was created from PR #150 HEAD `d6c66756e63133505a45dc9b60c69d10efd5dcc3`.
- Added the pinned fm1-base JEDEC allowlist test to the existing storage workflow; added a local idempotent BSP loader patch that applies the same allowlist before any loader record clear or flash write. The patched loader is **CI-PROVEN** on exact SHA `65b35cca618d86477f47d67ef6350900eb6d3998`. exact CI run `52290343537` passed both the persistence harness and `Gemini F-01` on commit `41db5302c4887e59c8e96089f338f62d17917d60`.
- Host validation passed the canvas guard and full M55 acceptance script on `68f33a67a200ee213575d99e316b234daf5da547`; host validation passed the added idle-zero/inactive-cable DSP contracts on `918a712d41880720217d6eaa562a88926a3008b3`; host validation passed the four-row/bar/960-footer UI on `db35e4d10f424bb347250cecada2bea36f5275ee`; host validation passed K3 bar values 0/500/1000 on `15863b6017481f13cd82bf91cf0c707308cebe09` and the status-header correction on `d10b56e412ad2883ba880b6a67c10c0015647964`.
- Target builds succeeded on `db35e4d10f424bb347250cecada2bea36f5275ee`, `d10b56e412ad2883ba880b6a67c10c0015647964` and patched-loader SHA `65b35cca618d86477f47d67ef6350900eb6d3998`. Latest build sizes: flash 182,544 B; RAM 40,204 B; pool 273,752 B; app slot 581,564 B. Against the 336 KiB pool budget, pool use leaves 70,312 B. Package manifest lists both flash IDs `856014` and `B36014`; latest package SHA-256: `76ae21df60ed7085613db7ef1c16dc0c96b6e1fbaa96525ca468ff2dea74068f`. The patched loader disassembly contains one JEDEC read and both allowlist comparisons. This is target-build/disassembly evidence, not physical flash validation. The separate FM1Kit package/recovery audit was still queued at the time of this note.
- No changes were made to PR #150, PR #160, their branches, firmware on the user's device, or licenses.


---

## Independent audit integration — native WebPlayer-to-FM-1 transition (2026-12-28)

### Source identity and scope

This report is integrated into the same M55 feature branch. Its inventory is treated as a source-audit checklist, not as proof that every named module is already implemented or that the live Pages deployment matches the inspected source.

The current branch is based on the PR #150 candidate and is intentionally not merged with PR #134. PR #134's head is 88 commits ahead of the current integration HEAD but 778 commits behind it; the histories are divergent. Only the isolated, owner-approved PatchGraph contract/planner artifacts were ported. No PR was merged or modified.

### Native source-of-truth confirmation

- `firmware/sync_engine.py` copies the canonical `engine-c/` C renderer and module sources into the FM-1 app build directory. This is the intended C11 source-of-truth direction.
- The browser AudioWorklet remains a companion implementation and parity target; DOM, CSS, SVG, Web Audio, Web MIDI, localStorage and Service Worker behavior remain host-only.
- The current native firmware build does not use a separate JavaScript engine as its DSP source.

### PatchGraph v1.1 planner restored to this branch

The current integration branch previously lacked the graph validator/planner files that exist on the separate PR #134 branch. The following isolated artifacts have now been ported without merging or changing PR #134:

- `engine-c/m55_graph.h` / `engine-c/m55_graph.c`
- `engine-c/test_m55_graph.c`
- `web/m55-graph.js`
- `tests/fixtures/patchgraph_v1_1.json`
- `tests/generate_patchgraph_fixtures.js`
- `tests/graph.test.js`
- `docs/architecture/PATCHGRAPH_CONTRACT_V1_1.md`
- `docs/architecture/PATCHGRAPH_RUNTIME_INTEGRATION_PROPOSAL_2026-12-23.md`
- `docs/architecture/PATCHGRAPH_ENDPOINT_REGISTRY_REVIEW_2026-12-24.md`

The C planner uses caller-owned workspace and no heap allocation. C fixtures are generated from the same JSON fixture file used by JavaScript. The existing build/test scripts now invoke the C11 and JS contract tests.

The graph planner is **only a validator/topology planner**. It is not the DSP render graph and does not change audio routing. The port is **CI-PROVEN** for the validator/planner on exact SHA `c7a5e2f47afe2b407e2a1f96902d7fed640e5340` (host run `52328427067`): 21 C11 graph cases and 27 JavaScript contract tests passed. This does not prove a production DSP graph.

### Critical renderer finding: PatchGraph is not yet the production audio path

Direct inspection of `engine-c/m55_dsp.c:m55_engine_render_f32()` confirms the current renderer still executes a fixed path:

1. Generate VCO1–3 and noise.
2. Sum through the 984 mixer.
3. Process through the 904A filter.
4. Apply the 902 VCA.
5. Apply master gain and existing FX return.

The JS AudioWorklet has the same fixed mixer → filter → VCA topology. Neither renderer consumes `m55_graph_plan_t`. The current UI/model must therefore not imply that arbitrary visible audio cables already control the production DSP path.

The owner-approved Option 2 design remains authoritative: no hidden/normalized connections; an unconnected audio input is zero; an unconnected OUT is silent. The actual C/JS render graph remains **UNVERIFIED / NOT IMPLEMENTED**.

Runtime decisions R-01 through R-04 are owner-approved: connected-input attenuator semantics for `mix[]`/`noiseMix`, retain the 984 `sum / 3` factor for initial parity, preserve existing CV/GATE/TRIGGER semantics, and exclude FX until equivalent C/JS DSP exists. R-05 remains pending: numeric module IDs and the typed endpoint registry are not frozen. Therefore do not implement a production renderer against guessed IDs or alter the 12-cable limit.

### 911 contour correction

Source inspection found that the C11 and JS 911 contour implementations both entered RELEASE from the non-zero-decay completion branch without explicitly capturing `release_start` / `releaseStart` when `gate == false`. The ordinary gate-fall path already captures the current level; the correction hardens the separate DECAY-completion fallback/restore-state path.

Changes on this branch:
- C11 now captures the sustain level before the ungated DECAY → RELEASE transition.
- The AudioWorklet mirrors the same behavior.
- C regression and JS/C parity fixtures exercise the transition and verify a smooth first release sample.
- The host workflow now runs the parity trace.

An initial JS regression attempt used mixed JS double precision and Float32 fixture values that did not actually reach the decay boundary. The fixture was corrected to use consistent Float32 values and a boundary interval that crosses the threshold. The corrected C/AudioWorklet parity regression is **CI-PROVEN** on exact SHA `c7a5e2f47afe2b407e2a1f96902d7fed640e5340` (host run `52328427067`). The FM-1 target package also succeeded on that exact SHA (run `52328427189`); this is a target build, not hardware validation.

### 904A ladder-filter cost correction

The Gemini estimate correctly identifies a substantial target-performance risk but undercounts the transcendental calls. The current 904A implementation performs 16 `tanhf` evaluations per input sample: each of the two internal substeps uses one input saturation, one stage-0 saturation, and two saturations for each of the remaining three stages. At eight simultaneously rendered voices and 48 kHz (a source-level stress calculation, not the current product acceptance target) that is:

- 3.84 million per-voice input samples per second;
- approximately 61.44 million `tanhf` evaluations per second;
- plus approximately 3.84 million `logf` and 3.84 million `expf` evaluations per second in calibrated mode, or `atanf`/`tanf` in legacy mode.

These are source-derived operation counts, not a measured pi32v2 execution time. Do not introduce an approximation/LUT or change filter semantics solely from this count. The eight-voice calculation is only a stress bound for the current source, not a product acceptance target: the approved M55 direction keeps eight-voice polyphony on HOLD while the System 55 architecture moves toward independently shaped parallel sound paths and duophonic control. Do not extend or optimize the eight-voice mode as part of this audit. First measure the exact target build with 1, 4 and 8 voices, both calibration modes and worst-case cutoff/resonance modulation. Any optimization requires C/JS parity and filter-stability regression.

### Memory and concurrency corrections

- The Gemini 905 estimate of two 2048-float buffers (16 KiB) does not describe the current M55 reverb implementation. The current renderer uses four comb buffers and two all-pass buffers, plus a separate 1.2 s int16 delay buffer. Use the actual linker map and `sizeof`/static array accounting; do not substitute the audit's estimate.
- The pi32v2 engine header deliberately uses a single-core SPSC volatile/barrier implementation because the target toolchain lacks the required lock-free C11 atomic runtime. Host builds use C11 atomics; C++ consumers use `std::atomic`. This is not a general SMP-safe atomic implementation. Enabling CPU2 or adding another producer requires a separately validated queue implementation.
- No malloc/free/new, TFT SPI, flash erase/program, snprintf or blocking operations may be added to the audio IRQ. UI and flash operations remain main/control-thread responsibilities.



### Physical input and TFT source inspection

The current native app source (`firmware/app/app.c`) gives a more precise status than the general Gemini proposal:

- The app scans `NKEYS` physical key bits through `touch_keys()`. Each rising edge creates a note using `53 + key_index + 12 * octave_shift`; the falling edge releases the same note. Physical key ownership is tracked separately per key, and local key events are sent through the MIDI output ownership path. The current octave range is clamped to -2…+2.
- This is evidence of a direct physical-key Note On/Off path in the app, but the definition and physical scan wiring of `NKEYS` live in the pinned external fm1-base/BSP dependency. The exact dependency source was not retrievable in this pass, so a source-level 27-key matrix proof and hardware validation remain **UNVERIFIED / HARDWARE-PENDING**. Do not equate the app's `NKEYS` loop with a measured diode-matrix scan.
- Panel input is abstracted through `plat_buttons()`, `read_panel_encoder()`, and symbolic `B_*`/`EN_*` identifiers from the platform include. The app maps preset selection, four edit encoders, sequencer/arpeggiator, octave up/down, home, save, play/panic, envelope, LFO, global/VCA and FX page actions. The physical encoder/button-to-symbol mapping is owned by the external platform layer; it must be inspected at the exact pinned dependency before declaring every chassis control covered.
- The current screen is a fixed `240 × 240` canvas (`cv_begin(240, 240, ...)`, `lcd_fill(0, 0, 240, 240, ...)`, `cv_blit(0, 0)`). The main page already has a four-row parameter view and an eight-step 960 footer, matching the broad information hierarchy in Gemini's proposal.
- The app uses a single `redraw` flag and redraws/blits the whole canvas when the flag is set; it does not yet implement per-row parameter dirty flags or a separate sequencer-footer dirty region. There is no app-level `fm1_display_cfg_t` abstraction for width, offsets, rotation or RGB/BGR order in the inspected source. The proposed border test and display configuration therefore remain **DESIGN PROPOSAL** pending BSP/controller inspection and target validation.
- Sequencer and arpeggiator pages are separate full-screen modes; they are not constrained to the four-row main-page layout. The 960 page renders three rows × eight values and stage markers.

### Actual native audio callback contract

The current firmware app initializes the engine at `44100.0f`, defines `APP_BLOCK = 256`, allocates two 256-float render scratch buffers and documents the current platform callback as 256-frame blocks. That is a nominal `256 / 44100 = 5.805 ms` block interval. Gemini's 128-frame / 48 kHz example (2.667 ms) is a possible stricter future target, not the current source contract. The target's real callback scheduling, interrupt overhead and worst-case execution still require measurements. Do not change sample rate or callback block size as part of this audit without a separate acceptance decision.

### Dual-flash update-chain status refinement

The M55 repository contains `firmware/patches/fm1-base-loader-dual-jedec.patch`. It adds an independent JEDEC read (`FL_FAR(fl_jedec_ram)()`) in the SPL-started loader and gates erase, program, erase-begin/end, update-record clearing and UBOOT entry on `FM1B_FLASH_JEDEC_OK(jedec)`. This addresses the loader's stale-record/reset boundary and is stronger than relying only on the app's `flash_ok` state.

The build script pins fm1-base to `aa9042691c1a51c9c0360a708e9f94196cbd4e8b`; the target build log confirms its exact BSP submodule gitlink is `e8258822aea502324422b74e9984f8bfce76ac35`. The target package artifact contains the exact `fm1_flash_api.h`, policy, wait and access headers, `device/main_fm1.c`, `device/plat_fm1.c`, and patched SPL `loader.c`/`ldr_core.c` used by the build. The host workflow does not execute this target dependency build. Target compile/package jobs succeeded on code-bearing candidate SHAs `c7a5e2f47afe2b407e2a1f96902d7fed640e5340` (run `52328427189`) and `b021893ef88f7e7b0c5199759139b5f37eae723f` (run `52332233104`); the separate FM1Kit static package/recovery audit job remained queued, so the complete package/recovery workflow is not proven. The exact BSP source is now identified and inspected, but separate rescue, installer/updater and auxiliary-loader code paths have not yet been exhaustively enumerated. Complete all-layers JEDEC enforcement remains **UNVERIFIED**; physical dual-chip validation remains **HARDWARE-PENDING**.

#### Datasheet cross-check of the two approved flash profiles

The actual target package from the pinned build contains the exact `fm1_flash.h`, `fm1_flash_policy.h`, `fm1_flash_wait.h`, `fm1_flash_ok.h` and SPL loader source used by the target build. These were checked against both manufacturers' datasheets:

- **Puya P25Q80H** — official [P25Q80H datasheet, Rev 1.7](https://www.puyasemi.com/download_path/%E6%95%B0%E6%8D%AE%E6%89%8B%E5%86%8C/Flash/P25Q80H_Datasheet_V1.7.pdf), including page program (256-byte maximum), 4 KiB sector erase, JEDEC RDID and 66h/99h software reset.
- **UCUN UC25HQ80** — [UC25HQ80 datasheet, Version 1.2](https://www.ucuntech.com/uploads/20220324/d8602ea203b2303c2162d067ce715c4c.pdf), which explicitly lists RDID `B3 60 14`, 256-byte page program, 4 KiB sector erase and 66h/99h software reset.

For these two exact parts the driver’s shared command geometry is consistent with both datasheets:
- Capacity: 8 Mbit = 1 MiB; 24-bit addressing is sufficient.
- Page program: 1–256 bytes; a command must not cross a 256-byte boundary.
- Sector erase: 4 KiB, opcode `0x20`.
- JEDEC read: `0x9F`, three bytes.
- Software reset: `0x66` then `0x99`.

The target driver enforces one-page program operations (`n <= 256` and `(off & 0xFF) + n <= 256`), uses 4 KiB aligned sector erases, and its normal/extended wait bounds are 10/50 ms for page program and 500/2000 ms for sector erase. The XIP-side `fl_write()` wrapper validates the complete request before the first program operation, then splits it at every 256-byte boundary and calls the RAM page-program primitive once per page. `fl_read()` chunks reads to at most 256 bytes. The target package's `fl_erase4k()` wrapper requires a 4 KiB-aligned writable sector. Datasheet maxima are 3 ms page program for both parts, 20 ms sector erase for P25Q80H and 10 ms for UC25HQ80.  These generic driver bounds are conservative for both documented parts; the driver waits for BUSY to clear before returning to XIP. At the extended timeout it sends `66h`/`99h` while the part is still BUSY, then resets the MCU. Both datasheets warn that resetting during program/erase can damage or lose the data being processed. Treat this as an interrupted write, not a transparent retry. A/B records protect the prior valid storage copy, but firmware-update recovery after this path still needs its separate static/recovery audit.

**Design consequence:** Gemini's suggested profile table need not contain separate page size, sector size or timeout values for these two approved parts, because the documented values match and the current generic bounds cover both. Retain one central JEDEC allowlist/policy and keep the capacity/geometry assumptions explicit. A generated profile manifest could still be useful if future supported parts differ; do not add redundant per-vendor branches for the present pair.

This datasheet check is **DESIGN PROPOSAL / source-backed compatibility evidence**, not **HARDWARE-VALIDATED**. The target driver’s 4 KiB erase-neighbour test, raw page-boundary readback, UCUN timing measurement and physical JEDEC read remain open. The datasheets also do not prove that the exact chips fitted to every production FM-1 unit match the assumed part numbers.


#### Gemini flash test matrix — coverage audit

The integration branch now has an explicit CI workflow section for:
- **F-01**: the pinned fm1-base `flash_ok_test.c` checks both accepted JEDEC IDs and unknown/near-miss IDs.
- **F-02**: a host contract test exercises first/last-byte bounds, capacity crossing, uint32 overflow and writable-region boundaries using the pinned flash-policy macros.
- **F-06**: the pinned BSP's bounded WIP-wait model test is compiled and run.

These tests are wired into `.github/workflows/m55-storage-harness.yml`. The expanded storage workflow passed on exact SHA `e786ce47e25af3fb7b85db9c108157e325428668` (run `52332970371`): F-01 `flash jedec ok`, F-02 `flash policy bounds passed`, and F-06 `flash_wait: all checks passed` after 233,663,833 simulated status reads. The M55-side policy contract explicitly rejects `0xEF4014`, `0xEF4016`, `0xC84019` and near-miss IDs. The M55 app-level persistence harness and pinned A/B storage/pool regression tests also passed in that run.

**F-03/F-04/F-05 now have host-wrapper evidence.** The new `firmware/app/tests/flash_api_contract_test.c` includes the exact pinned BSP `fm1_flash_api.h` and substitutes only the low-level RAM/SFC entry points with a deterministic NOR model. It passed in storage run `52332970371` on exact SHA `e786ce47e25af3fb7b85db9c108157e325428668`:
- **F-03 (wrapper-level)**: filled the full 1 MiB simulated NOR with deterministic pseudo-random bytes, read the entire image through `fl_read()` in 4,096 × 256-byte chunks, and compared bit-for-bit.
- **F-04 (wrapper-level)**: verified 1-byte program, 256-byte page program, a 2-byte write across a page boundary (1+1), a 300-byte write from page offset `0x80` (128+172), readback, and rejection of an invalid full request before any program call.
- **F-05 (model-level)**: invoked the actual XIP-side `fl_erase4k()` wrapper against a mock RAM erase primitive, checked 4 KiB alignment and verified both neighboring sectors remained byte-for-byte unchanged.

These are **CI-PROVEN** host-wrapper/model tests, not physical SPI electrical tests. They do not execute the MCU RAM SFC routines or prove a real NOR sector erase cannot disturb adjacent silicon sectors. The M55 host image dump/load/boot round-trip and the neighboring-sector sentinel patch are now **CI-PROVEN** on exact SHA `72ccc5b68bcc1257149c6f0fbe4d8da1f46df5ca` (host run `52333190939`): the copy-A sector sentinel at `0xFCFFF` and following-sector sentinel at `0xFE000` both survived the copy-B erase/program. This is still a simulator/storage-layer test, not a physical erase measurement.
- **F-07**: partially covered and **CI-PROVEN** at the A/B storage-model level. `storage_test.c` injects torn saves after payload-page and header writes and verifies the previous valid copy remains loadable; `storage_pool_test.c` runs 4,000 randomized saves with cut points and periodic reboots. Both passed in storage run `52332970371` on exact SHA `e786ce47e25af3fb7b85db9c108157e325428668`. The exact Gemini 0/10/50/99% phase matrix and physical power-cut test are still missing.
- **F-08**: a single generated/verified profile definition consumed by runtime, SPL loader, rescue, installer/updater and auxiliary loader. Current runtime and SPL-loader use the shared allowlist macro, but the complete component inventory is not yet proven.

The existing A/B storage/pool regression tests are useful but do not replace raw NOR geometry, page-program, sector-erase or power-interruption tests. Do not mark F-03..F-08 complete based on generic storage tests.


### Module inventory disposition

- Existing native C primitives/render path: 921 oscillator kernel, xorshift32 white-noise source with Paul-Kellet-style pink-noise filtering, 984 mixer, 904A ladder filter, 902 VCA, 911 dual-envelope primitive, LFO, 960 sequencing and current FX implementation.
- Not present as native M55 modules in the inspected branch and therefore **DEFERRED**: 904B, 914 fixed filter bank, 911A, 961, 962 and 995. Do not claim these are portable implementations merely because their high-level behavior is simple.
- The current reverb is a Schroeder-like comb/all-pass implementation, not a validated physical spring-reverb model. Its fixed arrays are 6,708 comb floats + 781 all-pass floats (29,956 bytes at 4 bytes/float), plus the separate 57,601-sample int16 delay buffer (115,202 bytes). This is materially different from the audit's 16 KiB two-buffer estimate.
- The 13 factory patches remain protected. Candidate audio-cable migration is blocked until the typed registry is reviewed, all 13 candidates fit the frozen 12-cable limit, and trace parity is proven. No factory source or hash manifest was changed.

#### Factory-patch capacity preflight (read-only)

The 13 current factory JSON files on this branch were inspected directly. Their existing cable arrays contain 16 records total: 14 CV and 2 AUDIO-rate oscillator-FM modulation records. Those two AUDIO records are not main-bus routes.

A candidate first-renderer route counts one cable per active VCO into its own 984 channel, one noise cable only when `noiseMix > 0`, then MIX.OUT → VCF.IN, VCF.OUT → VCA.IN and VCA.OUT → OUT.IN. FX is excluded per approved R-04. The candidate cable gain is independent of the existing channel attenuators.

| Slot | Factory patch | Existing records | Candidate main-audio links | Candidate total | Spare under 12 |
|---:|---|---:|---:|---:|---:|
| 1 | LUCKY MAN | 0 | 6 | 6 | 6 |
| 2 | TOMITA CHOIR | 1 | 5 | 6 | 6 |
| 3 | FRANKEN SWOOSH | 1 | 5 | 6 | 6 |
| 4 | POP CORN | 1 | 4 | 5 | 7 |
| 5 | ALIEN DRONE | 2 | 7 | 9 | 3 |
| 6 | MONO GLIDE | 1 | 5 | 6 | 6 |
| 7 | MODULAR FX | 3 | 6 | 9 | 3 |
| 8 | ENGINE IN G | 0 | 6 | 6 | 6 |
| 9 | LEAD SEQ | 1 | 5 | 6 | 6 |
| 10 | EPIC BRASS | 1 | 6 | 7 | 5 |
| 11 | KARN EVIL 9 SEQ | 2 | 5 | 7 | 5 |
| 12 | TD SCHULZE SEQ | 2 | 6 | 8 | 4 |
| 13 | M55 INIT | 1 | 6 | 7 | 5 |

This is a cable-capacity preflight only. It does not validate sound equivalence, finalize endpoint IDs, or authorize changing factory data. All 13 current files match the protected Git blob SHA-1 baseline recorded in `docs/architecture/FACTORY_PRESET_BASELINE.md`. A CI integrity check now guards the exact file set, blob hashes, IDs, slots and names; a separate dry-DSP baseline is retained as a review artifact and is not yet a golden acceptance baseline.

The current dry-DSP artifact was generated on exact SHA `eea12db10db6fa65add546556d4ddd5a94f8ae60` in host run `52329065916`. It matches the earlier PR #134 baseline render hashes for 12 of 13 patches. Slot 3 (`FRANKEN SWOOSH`) has a different SHA-256 (`357aa88d3cb665f62f779b2786164579964d112cdb726e323cecee969ee0d180` versus the earlier `13cbdbcaa874a3fa1b45452477bf596e053721ef347bbe535e83fce0f55dced5`), while the recorded RMS and peak metrics are identical to the displayed precision. The cause is **UNVERIFIED**; the old render hashes were explicitly not approved as golden. Do not update or bless either hash until the slot-3 trace difference is explained and reviewed. The two artifacts have identical slot-3 patch metadata, cable data, render frame/sample-rate/block metadata and all six displayed metrics; only the full float32-stream SHA-256 differs. The current patch JSON has no `envModel` override, and the current sanitizer defaults it to legacy ADSR, so the 911 dual-envelope change is not a supported explanation for this drift. The two artifacts also record different WebWorklet and model source hashes. A sample-level diff is unavailable because neither artifact stores the raw trace; the root cause remains **UNVERIFIED**.


### Current evidence labels and next gates

| Item | Evidence |
|---|---|
| PatchGraph v1.1 C/JS validator port | **CI-PROVEN** on exact SHA `c7a5e2f47afe2b407e2a1f96902d7fed640e5340` (run `52328427067`): 21 C11 cases and 27 JS tests |
| PatchGraph connected to production C/JS renderer | **UNVERIFIED / NOT IMPLEMENTED** |
| 911 ungated decay-completion fix | **CI-PROVEN** on exact SHA `c7a5e2f47afe2b407e2a1f96902d7fed640e5340` (run `52328427067`), C and AudioWorklet parity regression passed; target package succeeded in run `52328427189` |
| 904A target execution budget | **HARDWARE-PENDING** |
| 904B / 914 / 911A / 961 / 962 / 995 | **DEFERRED** |
| Full M55 host validation after native-input, flash-isolation and octave-edge additions | **CI-PROVEN** on exact SHA `08e826f89d994b2afb3d33425ea3124fa0540a6d` (run `52333653565`): canonical C engine suite, 911 parity, 21 C11 graph cases, 27 JS graph cases, 13/13 factory source checks, dry-DSP artifact, 27-key Note On/Off sweep, held-key octave transfer, ±2 octave clamp and boundary-note vectors, 1 MiB image round-trip and both neighbouring-sector sentinels passed. |\n| Flash F-01 JEDEC allowlist, F-02 bounds, F-06 WIP timeout model | **CI-PROVEN** on exact SHA `1f0f29fe0ae8c1db8e0f3c8a765da44f4e1b5de4` (storage run `52332334980`): all three checks passed; M55-side test explicitly rejects `0xEF4014`. Host model only; no physical NOR timing. |
| FM-1 target package for the 911/native renderer candidate | **CI-PROVEN** on exact SHA `08e826f89d994b2afb3d33425ea3124fa0540a6d` (run `52333653583`): target compile/package job succeeded. The separate FM1Kit static package/recovery audit job remained queued, so the full workflow is not complete. `m55_graph.c` is not in the target sync/build manifest, so the graph planner is host-only and not part of this package. This is not a hardware test. |
| Main TFT page / input behavior | Source inspected in `firmware/app/app.c`: 240×240 fixed canvas, four parameter rows, 960 footer, physical key-bit Note On/Off path and symbolic panel controls. 27-key scan wiring, physical symbol mapping, display offsets/rotation and hardware operation remain **UNVERIFIED / HARDWARE-PENDING**. |
| All 27 app-level key indices and octave edge behavior | **CI-PROVEN** on exact SHA `08e826f89d994b2afb3d33425ea3124fa0540a6d` (host run `52333653565`): indices 0–26 emitted Note On (53–79) and matching Note Off; a held key moved cleanly to the new octave on shift; octave clamped at −2/+2; endpoint keys emitted notes 29, 55, 77 and 103 at the extremes. This proves app/simulator logic only; physical matrix wiring and real key velocity remain **HARDWARE-PENDING**. |
| Per-row / footer dirty redraw and display configuration | Not implemented in the inspected app source; current redraw is whole-canvas via one `redraw` flag. **DESIGN PROPOSAL**. |
| Native callback timing | Source-derived nominal block is 256 frames at 44.1 kHz = 5.805 ms. Actual target deadline and worst-case execution remain **HARDWARE-PENDING**. |
| Full dual-flash update/recovery chain | Runtime allowlist and SPL-loader patch are present; complete exact dependency audit of rescue/updater/auxiliary loaders remains **UNVERIFIED**. Physical Puya + UCUN validation **HARDWARE-PENDING**. |
| Protected factory source files | **CI-PROVEN** on exact SHA `eea12db10db6fa65add546556d4ddd5a94f8ae60` (host run `52329065916`): all 13/13 Git blob SHA-1 values, IDs, slots and names match the frozen baseline. |\n| Current dry-DSP fingerprint artifact | Generated for 13/13 patches on exact SHA `eea12db10db6fa65add546556d4ddd5a94f8ae60` (run `52329065916`); review artifact only, not an approved golden baseline. One slot-3 hash difference versus the earlier unapproved artifact remains **UNVERIFIED**. |\n| Factory audio-path migration | **HARDWARE-PENDING / blocked on R-05 registry and trace acceptance** |
| User's physical flash JEDEC | **HARDWARE-PENDING**; remains UNKNOWN |

No firmware flash, merge, PR #150/#160 mutation, factory-preset change, license change or hardware action was performed for this audit integration.



### Claude INT-3 — preserve mask-ROM recovery when JEDEC is unknown

Claude's source-review warning was valid for the previous loader patch: when the single JEDEC read did not match the allowlist, both software OTA and the loader's soft-key transition to mask-ROM UBOOT were suppressed. Those operations have different safety properties.

The loader patch has now been revised on this integration branch:
- Software OTA, erase/program, update-record clearing and other flash-mutating loader operations remain fail-closed unless `FM1B_FLASH_JEDEC_OK(jedec)` succeeds.
- The explicit `usb.uboot_req` request now enters mask-ROM UBOOT regardless of `ldr_flash_ok`. Entering ROM UBOOT is a handoff, not a flash write; the ROM/updater remains a separate recovery operation and must perform its own compatibility checks before writing.
- A failed or unknown JEDEC read still does **not** authorize OTA. The current patch still makes one JEDEC read; retry/consistency sampling is not implemented and is not required to preserve the ROM handoff.

This is a deliberate correction to the previous “block UBOOT for unknown JEDEC” behavior. It narrows the write gate to operations that actually mutate flash while retaining the recovery route. It does not prove that every external ROM/updater/rescue path supports both approved flash parts.

**Evidence:** source change on integration branch commit `dd0dd77a7adcef9a3821e22a5315ff86b9651178`, followed by patch-hunk correction `7bf9525ec10fae9c5ba00248c1f5c878b2bc33f9`. Target build and loader-disassembly verification for these exact commits are **NOT YET RUN**. Therefore the change is **DESIGN PROPOSAL / SOURCE-CHANGED, CI-PENDING**, not CI-PROVEN. Required next checks: apply the patch to the exact pinned BSP; compile/package the target; inspect disassembly/control flow to prove unknown JEDEC still reaches the ROM handoff while OTA remains blocked; run a loader-level host test if the loader can be isolated without inventing a simulator contract. Physical recovery remains **HARDWARE-PENDING** and must not be tested by flashing this candidate.



**CI follow-up / correction record (28-12-2026):** The first push-triggered workflow attempt for the loader change failed before compilation because the unified-diff hunk count in the edited patch was malformed (`corrupt patch`). The source logic was not compiled in that attempt. The patch was then rewritten to keep the UBOOT replacement at the original hunk line count and restore the original hunk header; final patch-file commit: `d295af64cdbffd90a14063b381a748df7f15fc0d`. The documentation-only follow-up is commit `2ea2fd28c7573b8fd06ec2353ec416b446672022`. No successful workflow has yet been associated with the corrected patch commit, so target compile, host build, disassembly and FM1Kit audit remain **CI-PENDING**. Do not treat the initial failed workflow as a product-code regression; it exposed a patch-formatting error, now corrected but awaiting a fresh run.


**Second patch-format correction:** A follow-up inspection of every unified-diff hunk found that the edited loader hunk still declared 28/35 lines while containing 27/34. The exact counts are now corrected to `@@ -135,27 +157,34 @@` in commit `c638ae109bac4859ad0ccb6fb3e7f14cbf3eec19`. All seven hunk headers now match their actual old/new line counts under a local structural parser. This verifies patch-file structure only; it does not prove that the patch applies to the pinned BSP. A fresh CI run is still required for `git apply --check`, build and disassembly.
