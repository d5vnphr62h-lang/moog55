# Android test and recovery options: Harbor and FM1 Recovery

Review date: 20 December 2026
Scope: M55 Pocket on the M-VAVE FM-1. No physical test was performed during this review.

## 1. Harbor — emulator and MIDI test bench

Harbor (Noah's App Lab; package `app.harborsynth`) is an Android FM-1 emulator built on `fm1-emu`. It runs supplied `.fwsc` packages on an emulated FM-1 chip. It does not write to a physical FM-1.

Official links:
- Google Play: https://play.google.com/store/apps/details?id=app.harborsynth
- Source: https://github.com/markterm/harbor
- Project description: https://altstrument.org/firmware/m-vave-fm-1/harbor

Useful for M55:
- Load our own `m55pocket.fwsc` (M-VAVE stock firmware is bring-your-own; Harbor accepts a supplied .fwsc).
- Exercise the emulated panel, keys, screen, firmware boot path and sound.
- Use USB/Bluetooth MIDI input and expose Harbor as a MIDI instrument to other apps.
- Record firmware output to WAV.
- Export/import `.fm1save` emulator state.

Important limits:
- Harbor does not flash, inspect or back up the physical FM-1 flash.
- `.fm1save` is an emulator save, not a whole-chip flash dump or a recovery image.
- Emulation is not a substitute for testing the physical FM-1's USB/BLE hardware, bootloader, flash chip, audio output, timing, power and physical controls.
- Harbor can be used to test M55's MIDI behavior via another MIDI app or a MIDI loopback path, but successful emulated MIDI traffic does not establish physical FM-1 transport behavior.

Recommended Harbor test sequence:
1. Download the exact M55 `.fwsc` artifact from the M55 build run.
2. Open Harbor and use its open/import firmware action to select `m55pocket.fwsc`.
3. Confirm the firmware boots and the panel responds.
4. Play notes and record a short WAV; listen for boot faults, silence, clipping, dropouts or timing instability.
5. Test USB/Bluetooth MIDI input/output with a second MIDI app if available.
6. Export a `.fm1save` for emulator-state preservation only.
7. Save the WAV, emulator save and test observations as evidence. Do not label these as hardware validation.

Harbor requires Android 12+ according to its project page. The Play Store app is already installed on the user's Nubia Focus 2 5G and therefore has passed that device's app-install gate. Actual sustained performance on this phone remains unmeasured.

## 2. FM1 Recovery Android — candidate for full-flash backup/recovery

The Firmware Hub tools page links an Android build of SikkenWorks FM1 Recovery:
- Release: https://github.com/SikkenWorks/FM1recovery/releases/tag/V1.0k
- Direct APK: https://github.com/SikkenWorks/FM1recovery/releases/download/V1.0k/FM1-Recovery-Android-1.0b.apk
- Android source and validation: https://github.com/SikkenWorks/FM1recovery/tree/main/Android%20Source

Published APK SHA-256:
`371fe049fa85f35d97951e64d8c3a35c4425c1821fa29384a79e3b579b5c3f34`

Published Android README says:
- Android 8.0+ (API 26), USB host/OTG, USB data cable, at least 16 MB app storage.
- No root, internet, external firmware download or storage permission required for recovery.
- It uses FM-1 WL82 USB recovery mode (OCT-minus while powering on).
- It reads the full 1 MiB flash twice and requires exact equality, saves the backup and reads it back before writing.
- It writes only the firmware area `0x4000..0x92FFF`, preserving boot head, settings, Bluetooth data, factory voices and key/MAC areas.
- It restores the embedded official V15 image, then reads the entire flash back and checks that V15 bytes match and all other regions equal the original backup.
- It exports session backups and reports through Android's file picker. Backups are lost if app data is cleared/uninstalled unless exported.

Critical limitations:
- Version 1.0b is explicitly a first hardware-test build.
- The APK was compiled and signature-checked; recovery logic and USB protocol were tested with simulations/fault injection, but the README says no physical Android-device or FM-1 test has been performed.
- The published app performs a V15 recovery after making its mandatory full-flash backup; it is not documented as a backup-only utility and it does not flash our M55 package.
- It is a separate recovery tool, not Harbor and not FM-1 Swap.
- The app's own documentation says it does not replace RP2040 Transporter recovery if the FM-1 no longer enumerates over USB.

Therefore: promising route to a phone-based full-flash backup and stock-V15 recovery, but not approved as a proven safe operation yet. Do not start its RESTORE operation without the user's explicit approval and a deliberate decision to restore V15. Export the backup immediately after completion and preserve it in at least one additional location.

## 3. FM-1 Hub on iPhone versus a full flash backup

The iOS FM-1 Hub listing describes backup of:
- the detected firmware identity and firmware package;
- projects, presets, settings and samples on SLOOP/Felucca-family firmware.

It does not describe a raw, whole-chip 1 MiB flash dump. Treat its backup as firmware/project-level backup, not full-flash backup.

Store listing: https://apps.apple.com/us/app/fm-1-hub/id6827025925

## 4. Recommended no-computer workflow

1. **Harbor first:** load the M55 development .fwsc and run emulator, audio and MIDI tests. This is non-destructive.
2. **Recovery decision:** review the Android FM1 Recovery 1.0b APK and its published checksum. Because it is a first hardware-test build, obtain explicit user approval before using it. Its recovery path writes stock V15 after the backup; it is not a backup-only action.
3. **Physical firmware install:** after a verified/exported whole-flash backup and recovery path are available, use the already familiar iOS FM-1 Hub or Android FM-1 Swap to install the exact M55 package. Do not infer that Harbor can flash hardware.
4. **Physical acceptance:** verify boot, sound, 27 musical keys, panel controls, USB MIDI, BLE MIDI, StateSync, restart and the ability to install another firmware (including V16) afterwards.
5. **Hub submission:** only after real hardware acceptance and release metadata/licensing checks.

## 5. M55 candidate package referenced by this review

- Build run: https://github.com/d5vnphr62h-lang/moog55/actions/runs/50616013839
- Source PR: https://github.com/d5vnphr62h-lang/moog55/pull/111
- Source commit: `ed22447eef161cc7a02417d4767bfbb5add53f2e`
- File: `m55pocket.fwsc`
- Firmware SHA-256: `5cde7db775b14c880f6d2205e622c8599010e7460b4e54f6e2493f5f8526fde6`
- Reported package identity: `FM-1_1200`
- FM1Kit static package/recovery audit: `passes: true`

The package audit is static evidence only; it is not a physical installation test.
