# M55 Pocket — iPhone installation and recovery path

Status: engineering integration note, 18 December 2026.

## Decision

Use the existing FM-SWITCH iOS app and its FM1Kit transport rather than writing a second USB-MIDI updater. FM-SWITCH already imports arbitrary `.fwsc` packages from the iOS Files picker, stores them in its on-device library for offline use, checks the package, connects to the FM-1 over USB-MIDI, installs, verifies the reported identity and can resume an interrupted loader write.

This is the supported no-computer path for routine package installation once the first-hardware safety gate below has been met. FM-SWITCH is currently distributed to iOS/iPadOS testers through TestFlight; do not describe it as a public App Store release unless that distribution status changes.

References:
- FM-SWITCH: https://github.com/ocean/FM-SWITCH
- FM1Kit: https://github.com/ocean/FM1Kit
- FM1Kit 0.8.x API and iOS 17+ requirements: https://github.com/ocean/FM1Kit/tree/0.8.0
- FM1Kit package checks: `fm1probe check`

## iPhone test-install workflow

1. Build the target `.fwsc` package in GitHub Actions. The target workflow uploads the package, metadata and SHA-256 manifest as an Actions artifact.
2. On the iPhone, open that Actions run in Safari, download the artifact ZIP, and extract it in Files. For a future approved test release, download the standalone `.fwsc` asset instead.
3. In FM-SWITCH, open the saved-firmware library and import the `.fwsc` file from Files. The app reads and validates the package before it is offered for installation.
4. Connect the FM-1 directly to the iPhone with a USB data cable. Use a suitable USB-C cable; Lightning devices need Apple's camera adapter. Avoid a charge-only cable.
5. Check the detected model, current firmware identity, package identity and flash-chip compatibility. Read the switching/recovery guidance shown by FM-SWITCH.
6. Keep FM-SWITCH in the foreground, the display awake and the cable connected throughout the update. Do not switch apps, lock the phone or power off the FM-1 while writing.
7. Confirm the final identity reported by the FM-1 after it restarts. Save the package SHA-256 and reported identity with the test record.

FM-SWITCH can also keep the package on the phone for later offline installation. A dedicated M55-branded installer is not currently necessary: it would duplicate the already implemented FM1Kit USB-MIDI protocol, package parser, progress UI and resume handling.

## Important iOS recovery boundary

FM1Kit's iOS target supports package validation, USB-MIDI installation, post-install identity checking and resuming a cut-off update. The full-flash backup/restore path (`FM1Rescue`, USB download mode) is macOS-only; it is not available to an iPhone app. The iOS app's bundled V15 package is a firmware fallback, not a byte-for-byte backup of this individual FM-1's flash, factory data and saved regions.

Therefore:

- An iPhone-only install is technically supported by the updater, but it does **not** satisfy this project's existing first-flash requirement for a verified full-flash backup and recovery path.
- Do not flash M55 Pocket to the owner's physical FM-1 until a full-flash backup has been captured and verified using a supported recovery setup, and the owner explicitly approves the test.
- After that initial safety setup, normal M55 `.fwsc` switching can be performed from the iPhone using FM-SWITCH, provided the currently installed firmware's update loader accepts the package.
- A V15 package on the phone is useful for switching back when the active update loader supports it; it must not be presented as a substitute for restoring the original full flash.
- If the firmware fails before its USB-MIDI updater can run, iOS alone cannot perform the documented full-flash rescue. Keep a known recovery route available.

## Package audit in CI

The target workflow runs FM1Kit's `fm1probe check` against the generated `.fwsc` package. This is a static pre-release audit, not a hardware test. It checks package identity, chip-key integrity, flash-chip support, saved-data layout, installation routes, switching-away guidance and recovery findings.

Hard failures fail the audit job. Warnings are retained in a JSON report for engineering review; they are not silently treated as proof of hardware compatibility. A later release gate may use `--strict` after each warning is resolved or explicitly accepted.

The package audit does not:
- connect to a physical FM-1;
- verify USB-C cable/host behaviour or iOS background execution;
- prove that the device boots or produces audio;
- create a full-flash backup;
- replace the Firmware Hub's real-hardware acceptance tests.

## Release policy

Do not publish an untested package as a stable release or submit it to The Firmware Hub. Keep development packages as CI artifacts until the package audit, backup/recovery gate and supervised physical acceptance are complete. When a hardware-approved test is available, attach the exact tested `.fwsc` and SHA-256 manifest to a GitHub prerelease so the iPhone can download/import that exact build.
