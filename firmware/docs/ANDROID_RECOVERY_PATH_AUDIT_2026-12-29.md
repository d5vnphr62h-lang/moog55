# Android recovery path audit for the first M55 flash — 2026-12-29

## Purpose and decision

This audit investigates whether the owner can establish a usable FM-1 recovery path with the available Android phone and USB-C data cable, without assuming access to a desktop computer.

**Current decision: candidate recovery path identified; physical recovery proof is still PENDING. Do not flash M55 yet.**

The project integration candidate remains separate and unchanged:

- PR #178, exact code HEAD: `6f1b66b9ec935f8f11c334d622f3125467153767`.
- M55 package SHA-256: `e9666f4ab7fccf6f44cb42abd8d36dcbbb3f52782012079b7d9e170f2ff6416e`.
- FM1Kit static package audit: PASS on that exact package; report says `passes: true`, `worst: note`.

## Important distinction between two Android applications

Two separate projects were inspected:

1. `mightycoco/fm1-flasher-android` (v0.19 source inspected): supports a verified full-flash read-only backup and firmware-package installation, but its README and current source do not expose restoration of a raw `.bin` backup. It is not sufficient as the only rollback tool.
2. `workeffortwaste/fm1-backup-restore` (latest release v0.10.3, signed GitHub release commit `dd0630306e95758bc4cb56cbe6998682b82af26a`): explicitly supports full-flash backup and restore on Android, and includes a reconstructed stock V15 recovery snapshot. This is the stronger candidate for the owner's Android-only workflow.

The second application is a third-party project, MIT-licensed and not part of M55 or M-VAVE. Its published README states Android 8+ and a data-capable USB OTG connection. Its developer reports extensive device testing, but that is a maintainer claim, not independent validation on this owner's FM-1.

References:
- App repository and instructions: https://github.com/workeffortwaste/fm1-backup-restore
- Latest release v0.10.3: https://github.com/workeffortwaste/fm1-backup-restore/releases/tag/v0.10.3
- Release commit: https://github.com/workeffortwaste/fm1-backup-restore/commit/dd0630306e95758bc4cb56cbe6998682b82af26a

## Source inspection of the Android backup/restore application

### Backup

Source inspected at release commit `dd0630306e95758bc4cb56cbe6998682b82af26a`:

- `app/src/main/java/com/workeffortwaste/protocol/FlashBackup.kt`
- `app/src/main/java/com/workeffortwaste/protocol/Fm1Protocol.kt`
- `app/src/main/java/com/workeffortwaste/BackupModel.kt`
- `app/src/main/java/com/workeffortwaste/BackupStore.kt`

The published instructions say the app reads the full 1 MiB flash twice and checks the copies before adding the backup to its library. Export produces a ZIP containing the binary and metadata including SHA-256 and device information.

**Evidence class:** SOURCE-INSPECTED / THIRD-PARTY-DOCUMENTED. Not yet run on the owner's phone or physical FM-1.

### Ordinary restore

Source inspected:

- `app/src/main/java/com/workeffortwaste/protocol/FlashRestore.kt`
- `app/src/main/java/com/workeffortwaste/protocol/Fm1Protocol.kt`
- `app/src/main/java/com/workeffortwaste/BackupModel.kt`
- `app/src/test/java/com/workeffortwaste/protocol/RestoreTest.kt`

The ordinary restore path has explicit boundaries:

- Requires an exact 1 MiB image and confirmed 1 MiB capacity.
- Re-identifies the live device and reads live flash metadata before mutation.
- Requires a WL82 recovery interface and plausible 1 MiB SPI-NOR metadata.
- Preserves the first 16 KiB, `0x00000..0x03FFF`, which contains the bootloader.
- Writes only the remaining range, `0x04000..0xFFFFF`, sector by sector.
- Skips sectors already matching, erases differing sectors, writes non-erased pages and reads back the complete writable range.
- Does not return success until the writable-range readback matches the source image.
- Stops on protocol/write errors; a failed or interrupted restore after mutation can leave the firmware region incomplete.

The protocol unit tests use a strict simulated 1 MiB NOR device. They cover preservation of the bootloader region, erase/write address limits, exact readback, cancellation, failures, invalid capacity/identity and both supported NOR target types.

**Evidence class:** SOURCE-INSPECTED / TESTS-PRESENT. These tests are not evidence of physical USB or flash behaviour on this FM-1.

### Reconstructed stock V15 snapshot

Source inspected: `V15RecoveryImage.kt`.

The application pins the official V15 package size and SHA-256, verifies the package structure and payload CRCs, verifies factory voice data, constructs a 1 MiB image and checks a fixed image SHA-256. Missing data regions are filled with `0xFF` and are expected to be initialized by the firmware on boot.

This offers a fallback clean stock V15 image if no pre-flash backup exists. It is not byte-for-byte recovery of the owner's individual original state. A verified backup taken from the actual FM-1 is preferable.

### Emergency bootloader repair is separate

The app has a separate emergency stock-bootloader recovery path that writes the first 16 KiB. Its own README warns that an interrupted or incorrect bootloader write can prevent normal boot or SysEx recovery and may require additional hardware.

**Do not use the emergency bootloader-recovery function as part of the ordinary rollback plan.** The M55 ordinary rollback plan should preserve the existing bootloader and restore the saved original image only outside that protected area.

## Device-specific compatibility questions

The owner's FM-1 was previously described as having the M-VAVE logo and batch label 202508. A newer flash identity such as `0xB36014` was considered likely, but it has not been measured.

The M55 package's FM1Kit audit statically accepts both supported FM-1 flash variants and reports the package identity `FM-1_1200`. That does not prove that the Android restore application has been exercised on this physical unit.

The inspected Android protocol validates the live WL82 identity, SPI-NOR type and 1 MiB density. Its tests exercise both NOR target-type codes, but the inspected restore test does not explicitly exercise the two FM-1 JEDEC IDs `0x856014` and `0xB36014`. Therefore the physical device's reported JEDEC ID and the app's own device classification must be read and recorded before any write.

## Owner-run, non-writing preflight

The following steps do not authorize a firmware flash or restore:

1. Install only the published v0.10.3 release from the project above; do not use an APK mirror.
2. Confirm Android grants USB host access and the cable/connection is data-capable OTG.
3. Open the app and complete its background-transfer setup.
4. Connect the FM-1 and use the app's normal connection flow to enter/observe recovery mode. Do not select Restore, Emergency Recover or any firmware write.
5. Record the app's device family, WL82 recovery identity, flash type, JEDEC ID and capacity. Confirm it recognizes this unit as FM-1 and reports exactly 1 MiB.
6. If identification is ambiguous, unsupported, or the USB connection is unstable, stop. Do not proceed to a backup or write operation.
7. If identified correctly, take a full read-only backup, export the backup ZIP to storage outside the app, and verify that the export and its SHA-256 metadata are present. Keep at least two copies.

The app's manual recovery-mode entry must also be shown to work without relying on M55's normal MIDI firmware path. This is essential if the custom firmware does not boot. Record the actual recovery-mode entry method and a successful Android USB reconnection before treating the path as usable.

## Required physical rollback proof before M55 installation

A backup alone is not a proven rollback. The minimum owner-approved recovery proof should be:

1. Complete the non-writing preflight and export a verified backup of the actual FM-1.
2. Confirm that the device can enter its recovery USB mode independently of normal M55 MIDI operation.
3. With the owner explicitly authorizing the write, restore that same known-good backup using the app's ordinary Restore function (not Emergency Recover).
4. Keep USB and power connected throughout the operation.
5. Require the app to report full writable-range readback verification.
6. Reboot the FM-1 and confirm the original V15 firmware, screen, keys, audio and USB/MIDI connection.
7. Reconnect to recovery mode once more and confirm the device remains accessible.

Only after that exact physical test passes can the Android rollback path be promoted from CANDIDATE to HARDWARE-VERIFIED for this unit.

A desktop/independent rescue route remains preferable as a second fallback. The community MvaveFM1Unbricker currently documents Windows/Linux command-line workflows; do not assume it runs directly on Android or iOS.

## Current evidence ledger

| Claim | Status |
|---|---|
| M55 exact package target build and SHA-256 | CI-PROVEN |
| M55 exact package FM1Kit static audit | CI-PROVEN |
| Android backup/restore source contains a protected-bootloader restore path | SOURCE-INSPECTED |
| Android restore protocol has extensive simulated NOR tests | TESTS-PRESENT; run status not independently confirmed here |
| App maintainer reports repeated physical testing | THIRD-PARTY-REPORTED |
| App recognizes this owner's FM-1 and its actual JEDEC ID | HARDWARE-PENDING |
| Full backup and export on this owner's Android phone | HARDWARE-PENDING |
| Recovery-mode entry independent of normal firmware | HARDWARE-PENDING |
| Restore of original backup and successful V15 reboot on this unit | HARDWARE-PENDING |

## Release decision

**HOLD — no M55 flash.**

The Android-only rollback route is no longer an unknown: a concrete third-party Android application with a source-inspected ordinary restore path has been identified. However, the application has not been operated on the owner's FM-1, and its restore protocol has not been physically proven on this device. The owner must explicitly approve any physical restore test. No merge, firmware flash, or license change is authorized by this audit.
