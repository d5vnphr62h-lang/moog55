# M55 FM-1 physical panel, display and update/recovery audit

**Date:** 2026-12-28  
**Status:** READ-ONLY SOURCE AUDIT / DESIGN PROPOSAL. No hardware validation, implementation approval, merge or flash.  
**Scope:** Moog Modeler 55 native FM-1 candidate, physical controls, TFT path, persistent storage, package/update and recovery chain.  
**Governance:** Product code, PRs, firmware, licenses, hardware and deployment were not modified.

## 1. Exact candidate and evidence identity

### PR #160

- PR: [#160 — FM1 full-screen and control boxes](https://github.com/d5vnphr62h-lang/moog55/pull/160), Draft / open.
- Head: `41f2c698b9383a6c71ee22580fae4a737efef751`.
- Base: `claude/m55-fw-candidate-2026-12-27` at `c8ba607818dc3a684097283626dd0fc5761bc087`.
- The target build and package audit were manually dispatched for the exact PR #160 head:
  - Host validation run `52278353370`: success.
  - Target package run `52278343902`: success.
  - Both target jobs succeeded, including **FM1Kit static package and recovery audit**.
- The package artifact is `m55pocket.fwsc`, SHA-256 `8c9c6fac804410d1ace5f4d1f65243fb2ad4dcb05c2233d0f143284ea62e5b39`.
- The FM1Kit report artifact is `18042229575`, SHA-256 `c58154b51e6b6c895684dffc3593f907005d10aadb211c4a4b0519408b44840f`. It reports `passes: true`, `worst: note`.

PR #160 is not literally stacked on PR #150's head. Its base is the same `c8ba607...` commit used by PR #150. The compare `c8ba607...d6c66756e63133505a45dc9b60c69d10efd5dcc3` reports 13 commits ahead, 0 behind, with one changed file: `docs/M55_PARALLEL_SOUND_PATHS_HYPOTHESIS.md`. Thus the inspected PR #150 delta is documentation-only; it does not add product source code missing from PR #160. Do not describe #160 as a child of #150.

### Static target resource report

The exact PR #160 target artifact contains:

| Item | Value |
|---|---:|
| `m55pocket.fwsc` package | 616,895 bytes |
| Flash image | 181,504 bytes |
| Application slot | 581,564 bytes |
| `.data + .bss` RAM | 40,204 bytes |
| Pool | 273,752 / 344,064 bytes |
| Remaining pool | 70,312 bytes |
| RAM text | 3,752 bytes |

These are build-time sizes. They are not runtime CPU, stack, DMA, audio-deadline or physical-memory measurements.

## 2. Physical control audit

### Hardware inventory

The FM-1 panel is documented as 27 musical keys, 14 separate buttons, seven rotary encoders and one MASTER potentiometer. The seven encoders have no push switches; encoder rotation is relative, not an absolute position. See the [FM-1 Controls reference](https://fm1-dev.github.io/wiki/Controls.html) and [Hardware Overview](https://fm1-dev.github.io/wiki/Hardware-Overview.html).

### M55 source mapping

Inspected candidate files:

- `firmware/app/app.c`, blob `7b3bf5e203105a4d1245830a0a52728adbe21fcb`.
- `firmware/app/app.h`, blob `b97d0c65d6b09eb2b0446c5db1314002182fca0d`.
- `firmware/README.md`, blob `3686202f15b126aa585f079ce4443423713add70`.

Source-confirmed behavior:

- `touch_keys()` is polled in `app_input_only()`. The 27 key bits become note numbers `53 + key_index + 12 * octave_shift`; the app calls `touch_vel()` for each pressed key. The platform reference distinguishes 20 analog-row keys (velocity plus per-key pressure/aftertouch) from seven top-row digital keys (velocity inferred through the LED line; no pressure sensor). Press and release are tracked separately and routed through source/note ownership.
- The 14 buttons are read through `plat_buttons()`. Their order in the panel MIDI map is OCT−, OCT+, FX, SEL, ENV, LFO, EDIT, GLO, HOME, SAVE, ARP, SEQ, PLAY, REC. Button transitions are mirrored as channel-15 MIDI note-style messages.
- `EN_PRESET` is read in the normal input loop and selects the preset.
- `EN_K1`–`EN_K4` are read for patch editing when EDIT is enabled; while EDIT is locked, these four accumulators are explicitly drained.
- `EN_ALGO` and `EN_SELECT` are read by the pattern sequencer, arpeggiator and Moog 960 handlers. The inspected normal patch-edit path does not read either role. Therefore their ordinary patch-edit behavior is **NOT IMPLEMENTED / UNRESOLVED**, despite their visible physical labels and the broader panel MIDI mapping described in the README. The source also does not show them being drained in the ordinary mode. Whether unused detents accumulate depends on the pinned platform implementation and remains to be checked.
- The physical SEL button (`B_SEL`) cycles the edit page in normal mode and switches settings pages in sequencer/arp modes. It is not the SELECT rotary encoder (`EN_SELECT`).
- MASTER is sampled through `plat_master()` and emitted as a 14-bit CC pair (CC7/CC39) when changed or when the output link changes.
- The README describes panel encoder CC16–22 output. In the inspected application, the send occurs inside `read_panel_encoder()`; because EN_ALGO and EN_SELECT are not read in normal patch mode, their normal-mode CC output is not demonstrated by this call path.

### Physical mapping disposition

| Physical control | Source behavior | Evidence status |
|---|---|---|
| 27 musical keys | Note on/off, touch velocity, octave shift, sequencer/arp ownership | SOURCE-CONFIRMED; physical behavior HARDWARE-PENDING |
| 14 buttons | Named application actions and panel MIDI transitions | SOURCE-CONFIRMED; physical behavior HARDWARE-PENDING |
| PRESETS encoder | Preset selection | SOURCE-CONFIRMED |
| K1–K4 | Parameter editor; sequencer/arp/960 controls | SOURCE-CONFIRMED |
| ALGORITHM encoder | Sequencer pattern / arp mode / 960 row; no normal patch-edit mapping found | PARTIAL / GAP |
| SELECT encoder | Sequencer step / arp octave / 960 stage; no normal patch-edit mapping found | PARTIAL / GAP |
| MASTER pot | Master level and 14-bit MIDI feedback | SOURCE-CONFIRMED |
| Encoder push action | No physical push switch on the seven encoders | HARDWARE-REFERENCE-CONFIRMED |

**Required follow-up proposal:** create a per-mode matrix for all seven encoders and 14 buttons. Explicitly decide whether ALGORITHM and SELECT are intentionally reserved in normal patch mode or should have meaningful patch-edit functions. If reserved, drain their deltas and expose the reserved state clearly. Test each encoder clockwise/counter-clockwise, fast/slow, across mode transitions, and verify exactly one intended parameter action per detent. Do not infer the physical encoder position after a page change; the hardware supplies relative deltas.

## 3. TFT and framebuffer audit

Inspected candidate files:

- `firmware/app/app.h`, blob `b97d0c65d6b09eb2b0446c5db1314002182fca0d`.
- `firmware/app/app.c`, blob `7b3bf5e203105a4d1245830a0a52728adbe21fcb`.
- `firmware/app/fm1.toml`, blob `4fee20d941bdb630cdbb36284485f6b7ce28621e`.

Source-confirmed behavior:

- `app_ui_init()` enables touch and clears a 240×240 region with `lcd_fill(0, 0, 240, 240, ...)`.
- The draw functions use `cv_begin(240, 240, ...)` and `cv_blit(0, 0)`.
- PR #160 sets `APP_CANVAS_PX (240u * 240u)`. The source comment gives a 115,200-byte canvas. The previous 240×144 canvas was 69,120 bytes, so the full-height change costs 46,080 bytes.
- PR #160 adds the host assertion `expect cv_cuts 0`; it passed in the exact-head host validation. This detects host-canvas clipping, not physical panel correctness.
- The exact target package reports 273,752 bytes of pool use and 70,312 bytes remaining. The PR author notes that the full canvas removes room for the second delay line in the current pool budget. A strip/band renderer is a design alternative, not yet implemented or measured.

Hardware reference:

- The FM-1 display is documented as 240×240, ST7789-class, RGB565, SPI1, write-only, with no tearing-effect (TE) pin.
- Newer panel revisions can require the complete M-VAVE register initialization sequence; some firmware combinations have shown washed-out colours or a blank screen when only a minimal ST7789 setup was sent.
- The display revision does not reliably identify the flash revision: reports include a newer panel with the older Puya flash.

References: [Display](https://fm1-dev.github.io/wiki/Display.html), [Hardware Overview](https://fm1-dev.github.io/wiki/Hardware-Overview.html).

**Unresolved at the M55 candidate boundary:** `firmware/app/fm1.toml` does not explicitly set panel-initialization or newer-panel SPI fallback options. The M55 app delegates the low-level LCD path to the pinned fm1-base/BSP dependency. The exact initialization defaults in the pinned dependency, the SPI clock behavior on both panel revisions, DMA buffer lifetime and physical 240×240 output remain to be independently confirmed. A passing host screenshot and target link do not establish colour calibration, tearing, refresh timing or display behavior on both panel revisions.

**Required follow-up proposal:** validate the exact pinned fm1-base/BSP display configuration; test both known panel revisions; record initialization sequence, RGB/BGR order, RGB565 byte order, offsets, SPI rate, DMA source lifetime and redraw timing. Test full-screen, sequencer and 960 pages at worst-case redraw load. Keep panel revision and flash JEDEC ID as separate hardware fields.

## 4. Storage and flash compatibility

### M55 application boundary

- `firmware/build.sh`, blob `33d5edaa01000612d17fc9738eb919c25efe0fa4`, pins fm1-base to `aa9042691c1a51c9c0360a708e9f94196cbd4e8b` and runs recursive submodule initialization.
- `firmware/app/fm1.toml`, blob `4fee20d941bdb630cdbb36284485f6b7ce28621e`, enables the own BLE stack, USB audio and single-core operation; it does not contain a separate M55 flash driver.
- `firmware/app/app.h` defines the object map: settings at `0xFC000`, panel at `0xDC000`, BLE at `0xDE000`, and four user-patch objects based at `0x97000`, `0x99000`, `0x9B000`, `0x9D000`.
- `firmware/app/user_patches.c`, blob `aef5d7caae26244f315b3966732aeb4998b7e141`, uses `plat_store_save()` / `plat_store_load()`. It validates records and supports schema migration. The application delegates flash mechanics, A/B storage and commit semantics to fm1-base.
- `firmware/app/tests/USER_PATCH_HARNESS.md`, blob `9cf4e0bd8a1f76a794815e8fa2db24b34a15e309`, explicitly says its app-layer harness uses a mock store and is not a physical power-cut or fm1-base A/B-sector test. The separate pinned-dependency storage tests are host-model evidence only.

### Exact package audit result

The FM1Kit static audit of the exact PR #160 artifact reports:

| Check | Result | Meaning |
|---|---|---|
| Device identity | PASS — `FM-1_1200` | Package identity parses |
| Chip key and image checksums | PASS — `0x980F` | Package is encoded for the FM-1 chip key |
| Flash variants | PASS — code checks `0x856014` and `0xB36014` | Static package/source check; not a physical test of either chip |
| Saved-data map | PASS | Package declares VM `0x93000–0xE8FFF`, BTIF `0xE9000–0xE9FFF`, USR `0xEA000–0xFBFFF`; regions are clear of the image |
| Update loader | PASS | Package contains the Felucca update loader |
| Installer compatibility | PASS | Static compatibility checks report V15, V16, M-VAVE Open and supported Felucca-family update paths |
| Recovery | PASS | App image ends at/before `0x92FFF`, within the FM-1 Transporter recovery boundary |
| Leaving M55 | NOTE | Other firmware installation depends on a fixed Felucca update check |

The static audit does **not** prove that either physical flash variant has been read, erased, programmed, saved to, power-cycled or recovered with this M55 build. It also does not independently prove unknown-JEDEC fail-closed behavior, all bootloader combinations, or that a user’s pre-existing flash data is preserved.

The dual-flash handover remains a product requirement: the same firmware source and release package must support both known 1 MiB variants, `0x856014` and `0xB36014`; the owner's fitted chip remains **UNKNOWN — MEASUREMENT PENDING**. Do not infer it from logo, batch or firmware version.

## 5. Update and recovery chain

### Candidate architecture and static evidence

The M55 app is built against the pinned fm1-base platform and its recursively fetched felucca-bsp dependency. The target package audit reports that the package carries Felucca's update loader and that its app image remains inside the Transporter recovery boundary. This is a package-level result, not a physical install/recovery test.

The relevant chain has separate components:

1. Host installer and package identity/format validation.
2. Running M55 application update handshake and package staging.
3. Bootloader recognition of the update record and transfer to the staged RAM loader.
4. RAM update loader reading, erasing/programming and verifying the app region.
5. Restart and post-install identity check.
6. Independent recovery path if normal boot or the installer path fails.
7. Persistent-data verification after a complete power-off and restart.

The M55 repository does not contain a separate custom bootloader or independent rescue implementation in this candidate; these responsibilities are inherited from the pinned platform/BSP and external recovery tools.

The FM-1 developer references distinguish stock V15/V16 bootloaders, m-bootloader, the Felucca-family staged loader and ROM download-mode recovery. They also document that stock M-VAVE updates can replace the boot area, while Felucca-family loaders do not normally write it. Therefore “the M55 app image fits” is not equivalent to “every bootloader/update/recovery combination is safe.”

References: [Boot Chain and Bootloaders](https://fm1-dev.github.io/wiki/Boot-Chain-and-Bootloaders.html), [Update Protocol and Installers](https://fm1-dev.github.io/wiki/Update-Protocol-and-Installers.html), [Recovery](https://fm1-dev.github.io/wiki/Recovery.html), [Flash Storage](https://fm1-dev.github.io/wiki/Flash-Storage.html).

### Mandatory gates before any physical installation

- Read-only identify the device and record the actual JEDEC ID; do not infer it from appearance.
- Make and independently verify a full-flash backup for that exact unit; label it manually and keep it private.
- Confirm a recovery route independent of the M55 app and installer, with a known-good tool/cable and a tested procedure.
- Confirm package identity, chip key, flash ID support, reserved regions and update-loader compatibility for the actual bootloader state.
- Verify both flash variants separately; a test on one chip does not satisfy dual-variant acceptance.
- After installation, verify boot, app identity, save/read, complete power-off persistence, USB/BLE, audio and physical controls.
- Record read-back/hash evidence and preserve a rollback path.
- Obtain explicit owner approval before any flash/write operation.

No flashing, restore, erase, firmware deployment or physical-device operation was performed during this audit.

## 6. Evidence disposition

| Claim | Disposition |
|---|---|
| 27 keys, 14 buttons, seven encoders and MASTER are the hardware control inventory | HARDWARE-REFERENCE-CONFIRMED |
| M55 source polls key/button/encoder/pot inputs and maps most actions | SOURCE-CONFIRMED at PR #160 head |
| ALGORITHM and SELECT rotary have ordinary patch-edit mappings | NOT FOUND in inspected normal-mode call path |
| Full 240×240 canvas is requested and target-linked | SOURCE-CONFIRMED / CI-PROVEN on exact PR #160 head |
| Physical TFT colour, offsets, tearing and DMA behavior | HARDWARE-PENDING |
| Exact PR #160 host validation | CI-PROVEN, run 52278353370 |
| Exact PR #160 target package and FM1Kit static audit | CI-PROVEN, run 52278343902 |
| Package static checker recognizes both JEDEC IDs | PACKAGE-AUDIT-PROVEN; not hardware proof |
| Both physical flash variants save, update and recover successfully | HARDWARE-PENDING |
| Owner's fitted flash ID | UNKNOWN — MEASUREMENT PENDING |
| Unknown flash IDs fail closed in every layer | NOT ESTABLISHED by this audit |
| Full update and rescue chain on the owner's device | HARDWARE-PENDING |

## 7. Next audit/test proposals

1. Inspect the exact fm1-base commit and nested felucca-bsp gitlink used by the build; pin and record the exact storage, LCD and update-loader source paths.
2. Produce a complete seven-encoder / fourteen-button / twenty-seven-key per-mode mapping matrix and resolve the ordinary-mode ALGORITHM/SELECT gap.
3. Inspect the low-level display driver at the exact dependency pin and validate both physical panel revisions independently of flash ID.
4. Extend persistence testing from app-layer mocks and host storage models to device-level save/read/power-cycle and interruption tests on each flash variant.
5. Audit the complete update/rescue path against V15, V16 and m-bootloader states, including boot-area preservation and the fallback route if the app no longer starts.

This document is a source-backed audit and test backlog, not owner approval to implement, merge, flash, deploy or alter licenses.


## 8. Pinned fm1-base own-BLE diagnostic buffer-overflow report

This follow-on check found a dependency-level risk that is directly relevant to the M55 candidate's selected BLE configuration.

### Exact M55 dependency configuration

- `firmware/build.sh` pins fm1-base to `aa9042691c1a51c9c0360a708e9f94196cbd4e8b`.
- `firmware/app/fm1.toml` enables `ble = true` and `ble_stack = "own"`.
- The M55 app does not set an explicit override for the upstream `BLE_DIAG` diagnostic path.
- The upstream issue says BLE diagnostics are enabled by default with the own stack.

### Upstream report

Issue [fm1-base #131](https://githubhelp.com/charlesvestal/fm1-base/issues/131) cites the exact pinned source location `device/bt_own.c` at commit `aa9042691c1a51c9c0360a708e9f94196cbd4e8b`, lines 306–308. The report states:

- `own_diag_line()` formats eleven traffic counters into `char b[40]`.
- Under sustained received BLE traffic, the line can exceed 40 bytes after roughly 30,000 packets; the diagnostic is emitted every 10 seconds.
- The write overruns the stack buffer in `ble_poll()`. The reported build corrupted the saved `r4`, which happened to hold a smoothed MASTER-pot value. The exact symptom depends on compiler/register allocation in each application.
- A related second line in `own_cal_log()` was also reported to have unbounded number/separator writes.
- The proposed correction adds bounded `put_dec_n()` and `put_c()` helpers and uses them in both output paths. The issue's maintainer comment says the bounded correction was applied to upstream main.

The M55 build remains pinned to the exact SHA named by the report. The issue's upstream-main correction does not automatically alter this immutable dependency pin. I could not independently fetch the upstream source file through the connected GitHub source reader in this audit, so this is classified as **UPSTREAM-ISSUE-REPORTED against the exact pinned SHA**, not as a fresh line-by-line source inspection of fm1-base.

### M55 risk and disposition

**Dependency risk — unresolved.**

The exact PR #160 host validation, target build and package audit are successful, but none is a long-duration physical BLE-MIDI stress test that demonstrates the diagnostic path remains safe after the reported traffic threshold. This report is not proof that the M55 device has reproduced the corruption; it is sufficient to block treating the pinned own-BLE stack as fully cleared.

Do not silently update the dependency pin, disable diagnostics or patch the vendored dependency. Those are implementation/configuration changes and require owner approval.

### Required follow-up proposal

1. Obtain and record the exact upstream commit containing the bounded fix; compare its `device/bt_own.c` and `device/radio.c` with the M55-pinned SHA.
2. Decide, with owner approval, whether the M55 candidate should move to a fixed immutable dependency SHA or explicitly disable the affected diagnostics.
3. Add a sustained BLE-MIDI traffic regression beyond 30,000 received packets, plus a bounded-format unit test for the maximum counter values and separators.
4. Run a physical long-duration BLE-MIDI test on the exact candidate package, monitoring MASTER, audio output, reconnects and crashes.
5. Keep the M55 source, dependency SHA, target artifact SHA and hardware result tied together in the evidence record.

References: [fm1-base issue #131](https://githubhelp.com/charlesvestal/fm1-base/issues/131), [M55 pinned platform build script](https://github.com/d5vnphr62h-lang/moog55/blob/claude/m55-screen-2026-12-27/firmware/build.sh), [M55 platform configuration](https://github.com/d5vnphr62h-lang/moog55/blob/claude/m55-screen-2026-12-27/firmware/app/fm1.toml).


## 9. Upstream fix reconciliation — issue #131

The issue's complete discussion provides a more precise status than the initial report summary.

### Fix evolution

1. The first contributor workaround enlarged `own_diag_line()`'s buffer from 40 to 128 bytes (commit [6e3bddf](https://github.com/yodalf/erik37/commit/6e3bddff6e8fc86f603992c0c268c2f58cbd63c6)). It was subsequently run on that contributor's FM-1 beyond the earlier failure point.
2. The contributor then replaced the workaround with bounded formatting (commit [6755d1f](https://github.com/yodalf/erik37/commit/6755d1f302f2cee6455ab0ff8c13c7e82e4afabd)). It adds `put_dec_n(buffer, end, value)` and `put_c(buffer, end, character)` in `device/radio.c`, and uses both for `own_diag_line()` and `own_cal_log()`'s second line. Both numeric output and separator/character writes are bounded; the buffer remains 40 bytes. The contributor reports host AddressSanitizer coverage for maximum uint32 values and a device run with the long line truncated to the 39 characters that `shim_log` already retains.
3. In the final comment on [fm1-base issue #131](https://githubhelp.com/charlesvestal/fm1-base/issues/131), maintainer Charles Vestal explicitly confirms that he applied the bounded patch as posted to upstream `main`, covering both `own_diag_line` and `own_cal_log`'s second line, while keeping the 40-byte buffer. The issue is closed.

### What this proves — and what it does not

- **MAINTAINER-CONFIRMED UPSTREAM FIX:** the upstream maintainer states that the bounded patch was applied to `main`.
- **PATCH-DIFF-INSPECTED:** the contributor's exact bounded patch is available at commit `6755d1f302f2cee6455ab0ff8c13c7e82e4afabd`. It bounds separators as well as decimal formatting; merely bounding `put_dec` would not have fixed the individual `*q++` writes.
- **HARDWARE-TEST REPORTED BY CONTRIBUTOR:** the bounded version ran on that contributor's FM-1 beyond the previous traffic threshold, with MASTER stable and no reported noise.
- **NOT YET PROVEN FOR M55:** the exact upstream merge commit SHA and current upstream source tree could not be independently retrieved through the connected GitHub source reader in this audit. Therefore no exact fixed upstream SHA is yet recorded as the M55 dependency candidate.
- **M55 PIN STILL AFFECTED BY THE REPORTED BASELINE:** M55's `firmware/build.sh` still pins `aa9042691c1a51c9c0360a708e9f94196cbd4e8b`, the exact pre-fix SHA named in issue #131. No dependency update has been made.

### Updated risk classification

The risk is no longer “upstream fix status unknown.” It is now:

**UPSTREAM FIX CONFIRMED BY MAINTAINER; M55'S PINNED DEPENDENCY REMAINS PRE-FIX; M55 INTEGRATION AND HARDWARE VALIDATION PENDING.**

Do not cherry-pick the contributor's fork commit or change the M55 pin based only on the issue comment. Before proposing an update, retrieve the exact upstream commit SHA, inspect the upstream diff against the pinned source, and check the dependency's full submodule closure. Then separately assess the M55 build/package deltas and long-duration BLE test requirements.

### Test proposal refinement

- Host ASan: `own_diag_line` with ordinary long counters and eleven `UINT32_MAX` fields; verify all writes including separators remain within 40 bytes and output is NUL-terminated.
- Host ASan: `own_cal_log` second line with five `UINT32_MAX` values; verify bounded truncation and termination.
- Regression: ensure the retained 39-character log output matches the existing visible prefix, since `shim_log` already discards later characters.
- Target stress: exceed 30,000 received BLE packets and observe multiple 10-second diagnostic intervals; monitor MASTER, audio, reconnect and crash state.
- M55 acceptance: run the above on the exact candidate package and record package SHA, dependency SHA, hardware identity and raw log evidence.

No upstream repository, M55 dependency, product source, PR, firmware or hardware was changed by this audit.


## 10. BLE diagnostics are enabled by the M55 configuration

The M55 candidate's `firmware/app/fm1.toml` enables `ble = true` and `ble_stack = "own"`, but does not set `ble_diag = false`. fm1-base's upstream README says diagnostics are retained by default and that `ble_diag = false` removes them. Therefore, for the pinned pre-fix dependency, the affected diagnostic path is **CONFIGURATION-RELEVANT**, not merely an optional code path that M55 has disabled.

The same upstream README documents the option and default behavior: [fm1-base README — own Bluetooth stack](https://github.com/charlesvestal/fm1-base#two-bluetooth-stacks). This conclusion combines the inspected M55 config with the upstream documented default; the exact pinned source remains the definitive implementation boundary.

No configuration change was made. Disabling diagnostics could be a temporary mitigation proposal, but it would remove link-layer counters and must not be applied without owner approval. Prefer moving to an immutable upstream commit containing the maintainer-confirmed bounded fix, after the exact diff and dependency closure are verified.
