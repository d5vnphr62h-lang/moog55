# M55 Pocket — Android package download and first-install guide

Status: development candidate only. Written 20 December 2026.

## Exact package

- Firmware: `m55pocket.fwsc`
- Reported identity: `FM-1_1200`
- Target: M-VAVE FM-1, PI32v2
- Source commit: `ed22447eef161cc7a02417d4767bfbb5add53f2e`
- Firmware package size: 616,895 bytes
- Firmware package SHA-256: `5cde7db775b14c880f6d2205e622c8599010e7460b4e54f6e2493f5f8526fde6`
- GitHub Actions artifact: `M55-Pocket-FM1-dev-package`
- Artifact ID: `17361807262`
- Artifact ZIP size: 770,171 bytes
- Artifact ZIP SHA-256: `a3a2b711cafbb49e5ad192bdd83071cc04181cdd9ecdcc48cb5a73cafa81ba8a`
- Build run: https://github.com/d5vnphr62h-lang/moog55/actions/runs/50616013839
- Firmware source PR: https://github.com/d5vnphr62h-lang/moog55/pull/111

The target build and FM1Kit 0.8.0 static package/recovery audit passed on the exact source commit. The audit reports identity `FM-1_1200`, chip-key checks, support for both FM-1 flash IDs (`0x856014` and `0xB36014`), saved-data sector separation, compatibility with V15/V16 update loaders, and an image ending at or before `0x92FFF` for the documented FM-1 Transporter recovery route.

This is not physical-device evidence. No FM-1 has been flashed with this package. The package is not a public release and is not listed on The Firmware Hub.

## Download the package on the Nubia Android phone

1. Open Chrome on the Nubia.
2. Open the build run link above. Sign in to GitHub with an account that can read this repository.
3. Scroll to **Artifacts** at the bottom of the run summary.
4. Tap **M55-Pocket-FM1-dev-package**. GitHub downloads a ZIP file.
5. Open Android Files → Downloads.
6. Extract the ZIP. It should contain:
   - `m55pocket.fwsc` — the firmware package;
   - `M55-Pocket-SHA256SUMS.txt` — the package checksum;
   - `firmware.json` — package metadata;
   - `sizes.json` and `m55pocket.dis` — engineering reports.
7. Keep the ZIP and all extracted files. Do not rename or edit `m55pocket.fwsc`.

The artifact expires on 3 January 2027. Download it before then.

## Import and preview with FM-1 Swap

FM-1 Swap is a third-party Android application, not part of this repository:

- Project and installation instructions: https://hyruleanhero1988.github.io/FM-1-Swap/
- Official source/releases: https://github.com/HyruleanHero1988/FM-1-Swap/releases

1. Install the official FM-1 Swap APK from the project's GitHub release page. Do not use APK mirrors.
2. Open FM-1 Swap and accept its first-run notice.
3. In SETUP, leave **KEYBOARD MODE** on **AUTO** or select **FM-1**.
4. Open **SAVED** and tap **IMPORT**.
5. Browse to Downloads and select `m55pocket.fwsc`.
6. Open the imported M55 Pocket package in SAVED and choose **TRY**.
7. Let the virtual FM-1 boot the package. If the emulator shows a red boot warning or stops before the M55 screen appears, stop here. Do not use SKIP CHECK as a workaround.
8. A successful TRY is useful preflight evidence only. It does not prove that the physical FM-1 will boot, produce clean audio, or accept subsequent updates.

## Mandatory stop before FLASH

**Do not press FLASH yet.** The current project gate requires all of the following before the first physical M55 installation:

1. A verified full-flash backup of this individual FM-1, including its factory and saved regions. A backup of presets alone is not equivalent.
2. A tested recovery route available independently of the phone. The package audit confirms the app image fits the FM-1 Transporter recovery placement, but it does not create or test a backup of this particular unit.
3. The starting firmware identity and hardware revision recorded.
4. The owner explicitly approves the first physical flash.

FM-1 Swap only makes an automatic pre-flash backup when the currently running firmware provides its own backup protocol (for example Felucca, SLOOP and FM-1+VA). Official V15/V16 and firmwares that do not answer that request do not receive an automatic copy. The app itself warns that a firmware that cannot start may require a computer for recovery.

The owner has previously used Firmware Hub to switch firmware, but that does not establish that a whole-flash backup exists. Do not assume Firmware Hub can recover a device that no longer boots or enters its update loader.

## After the safety gate is satisfied

Only after the backup and recovery route are verified and the owner explicitly approves:

1. Charge the FM-1 and Nubia. Use a known-good USB data cable and direct USB-C OTG connection; avoid a hub for the first attempt.
2. Close other MIDI apps.
3. Connect the FM-1. In FM-1 Swap, verify the connected device is the FM-1 and not another USB MIDI device.
4. Open SAVED → M55 Pocket → FLASH.
5. Read the app's switching and backup prompts. If it reports that no backup can be made, cancel unless the separate verified full-flash backup is already available.
6. If the app reports an unsupported/unknown chip or package, cancel. Do not override warnings.
7. During writing, keep the app foregrounded, the screen awake, and the USB cable connected. Do not power off the FM-1.
8. If the transfer is interrupted after the device enters its update loader, reconnect and use **RESUME** with the same M55 package. Do not power-cycle the FM-1 while it is waiting in the loader.
9. When complete, confirm the device reports `FM-1_1200`. Record the result before testing audio, USB MIDI, BLE MIDI or StateSync.

If the FM-1 no longer starts and cannot enter its normal update loader, stop repeated flash attempts. Use the separately prepared computer/Transporter recovery procedure.

## Current release blockers

- No physical FM-1 install/boot/audio/USB/BLE test.
- No verified whole-flash backup from the owner's specific FM-1.
- No owner-tested recovery.
- Firmware metadata still lacks release fields (author, licence, install instructions, repository and screenshot); the build log explicitly says a release build refuses this metadata.
- No GitHub Release, no Firmware Hub submission, no merge and no licence change.

The package is therefore a downloadable development candidate for import and emulator preview, not yet an approved first-flash image.
