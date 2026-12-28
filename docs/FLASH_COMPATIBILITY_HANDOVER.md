# Handover — FM-1 dual-flash compatibility

**Status:** documentation / design contract only. No firmware implementation, hardware validation, merge, or flash is authorized by this document.  
**Date:** 2026-12-28  
**Repository:** `d5vnphr62h-lang/moog55`

## 1. Purpose

Continue the Moog Modeler 55 / FM-1 firmware work with an explicit requirement: **one firmware codebase and one distributable firmware package must support both known FM-1 SPI-NOR flash variants**. The flash chip fitted to the owner's unit is a separate fact to measure; it must not determine or narrow the product's compatibility target.

This document is an onboarding brief for a new ChatGPT conversation or another AI agent. Treat it as the working context and preserve the evidence distinctions below.

## 2. Non-negotiable compatibility requirement

The two known 1 MiB SPI-NOR variants are:

| Variant | JEDEC ID | Chip key | Reported device |
|---|---:|---:|---|
| Older | `0x856014` | `0x980F` | Puya P25Q80H |
| Newer | `0xB36014` | `0x980F` | UCUN UC25HQ80 |

The exact part names and IDs are reported by the hardware references linked below. Do not infer the fitted chip from the FM-1 logo, batch label, purchase date, firmware version, or appearance.

**Required product outcome:** the same source revision and same release package must work on both IDs. A device-specific build, a runtime-only whitelist, or support in only one update component is insufficient.

## 3. Owner's device: identity still unverified

The owner's FM-1 has a front M-VAVE logo, batch label `202508`, and was supplied with V15. These observations do **not** prove which flash chip is fitted.

Current identity status:

- Owner's flash JEDEC ID: **UNKNOWN — MEASUREMENT PENDING**.
- Android is intended for read-only identification and, if safely supported, backup/export.
- Do not flash, erase, program, restore, install a bootloader, or run an updater as part of identification.
- A successful ID read on the owner's unit proves only that unit's fitted chip. It does not reduce the dual-variant product requirement.

## 4. Architecture requirement

Keep flash-specific knowledge behind a small flash HAL / storage layer:

```
M55 application / DSP
        |
persistent-storage API
        |
flash HAL + JEDEC identification
        |
recognized chip profile
   |                 |
0x856014          0xB36014
older NOR         newer NOR
```

Requirements:

1. Identify the chip using the JEDEC ID read from the device; do not infer it from board metadata.
2. Use a central, explicit chip-profile table for supported IDs and any genuinely required timing/capability differences.
3. Keep application, DSP, preset logic, UI, and MIDI code independent of the chip vendor.
4. Unknown IDs must fail closed: do not issue erase/program commands or attempt a guessed write sequence. Preserve a safe diagnostic/recovery path.
5. Apply support consistently to every component that can identify, read, erase, program, or update flash: runtime firmware, bootloader, rescue/recovery path, installer/updater, and any auxiliary loader.
6. Do not scatter vendor-ID conditionals throughout application code.

## 5. Required verification matrix

A source-level whitelist is not proof of compatibility. Verify both chip profiles independently.

| Area | Required tests for each ID |
|---|---|
| Identification | Exact 24-bit JEDEC ID, expected chip key, expected 1 MiB capacity; reject unknown IDs safely |
| Read path | Read known patterns, boundaries, and full supported address range |
| Program path | Page boundaries, alignment, minimum/maximum payloads, read-back verification |
| Erase path | Supported erase units, address boundaries, busy polling, timeout handling |
| Status / protection | Status-register reads, write-protect behavior, busy state, error reporting |
| Timing | Worst-case erase/program latency; bounded polling and timeout behavior |
| Persistence | Save/load presets and settings; verify exact contents after reboot |
| Interrupted writes | Power/interruption fault injection; recover without corrupting unrelated records |
| Power cycle | Full power-off, restart, and verify persisted data |
| Update chain | Runtime, bootloader, rescue, installer, updater and recovery all recognize both IDs |
| Package | Same release artifact accepted on both variants; reserved regions and device-specific data preserved |
| Regression | Audio/DSP, MIDI, UI and control behavior unchanged by flash profile |

For every write operation, test write → read-back → compare. For every erase operation, verify the erased range and confirm adjacent data is unchanged.

A displayed “SAVED” message, successful package transfer, successful boot, or one successful preset save is not sufficient. Persistence must be verified after a complete power-off and restart. Update and recovery paths must be tested separately.

## 6. CI and evidence contract

All software evidence for a candidate must identify the exact same commit SHA. Record:

- host tests and fault-injection tests;
- target PI32v2 build and linker/map checks;
- package validation and artifact SHA-256;
- FM1Kit or equivalent package/device compatibility checks;
- flash-emulator results for both IDs;
- hardware test results separately for each physical flash variant.

Use these evidence labels precisely:

- **DESIGN PROPOSAL** — architecture, contracts, test plan; no execution proof.
- **CI-PROVEN** — automated checks passed on the exact named commit SHA.
- **HARDWARE-VALIDATED** — tested on the named physical hardware and chip ID, with procedure and result recorded.
- **UNVERIFIED** — plausible or reported, but not demonstrated.
- **HARDWARE-PENDING** — a physical test remains outstanding.

Never promote a design claim to CI-proven or hardware-validated without evidence.

## 7. Android identification boundary

The owner intends to use an Android phone because no computer is currently available. Treat Android work as a separate, read-only identification task.

Before recommending any Android utility, verify its current source, exact version, permissions, protocol behavior, and whether its selected operation is truly read-only. Distinguish “Device Info / JEDEC read” from backup, download mode, restore, and firmware installation. Do not assume that a tool's README claim means it has been tested on this exact FM-1.

If a full 1 MiB backup is performed, preserve the original file unchanged, record its SHA-256, verify repeatability/read integrity, and keep it private because it may contain device-specific data. Do not restore it or use an installer during identification.

## 8. Current project context and guardrails

- Main project: Moog Modeler 55 firmware for M-VAVE FM-1.
- PR #160 is a draft UI/full-screen candidate, not an approval to merge or flash. The last reported HEAD was `41f2c698b9383a6c71ee22580fae4a737efef751`; target CI was reported green for that commit. That is target-build evidence, not physical hardware validation.
- The reported PR #160 target artifact was `M55-Pocket-FM1-dev-package`, SHA-256 `8c9c6fac804410d1ace5f4d1f65243fb2ad4dcb05c2233d0f143284ea62e5b39`. Recheck current repository state before relying on these values.
- Claude's audit reported that `fm1_flash_ok.h` accepts both known IDs and that flash wait logic allows extended erase waits. These are audit findings, not independent proof of end-to-end compatibility.
- The audit also identified a need to validate every boot/update component, not only the main runtime.
- The separate WP1 WASM emulator investigation must remain a distinct evidence track; do not conflate emulator input-path failures with flash-chip compatibility.

**Owner's standing restrictions:**
- No merge.
- No firmware flash or installation.
- No changes to protected PR #150.
- No license changes.
- No destructive flash operations.
- Do not silently change branches, scope, architecture, or acceptance criteria. Ask before any action that crosses these boundaries.

## 9. External technical references

Use these as references to verify claims; do not treat them as substitutes for testing:

- FM-1 Developers' Wiki — Hardware Overview: https://fm1-dev.github.io/wiki/Hardware-Overview.html
- M-VAVE compatibility notice: https://forum.m-vave.com/topic/89
- M-VAVE FM-1 Notes — flash chip variants: https://daviddwlee84.github.io/M-VAVE_FM-1/hardware/flash-chips/
- M-VAVE FM-1 Notes — backup and chip identification: https://daviddwlee84.github.io/M-VAVE_FM-1/getting-started/backup-and-chip/
- Clipper firmware example with dual-ID support across firmware/update components: https://github.com/isod89/clipper-fm1
- Third-party firmware compatibility history: https://github.com/bit-wmike/fm1-companion/blob/main/docs/firmware-support.md

## 10. First tasks for the next AI session

1. Read this handover and re-check current GitHub state before making claims about branches, PRs, CI, or artifacts.
2. Keep the owner's physical chip identity marked UNKNOWN until an actual read-only JEDEC result is supplied.
3. Review the current Moog55 source and every flash-related component for both-ID coverage; cite exact paths and commit SHA.
4. Turn the verification matrix above into executable host/flash-emulator tests before proposing hardware writes.
5. Confirm the Android identification route is read-only and safe before guiding the owner through it.
6. Report gaps and evidence labels explicitly. Do not merge or flash.

**Decision rule:** the owner's chip measurement is useful for device support and debugging, but the release acceptance target remains both `0x856014` and `0xB36014` on the same firmware candidate.
