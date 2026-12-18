# M55 Pocket — first FM-1 firmware prototype

This folder contains the first native FM-1 app scaffold. The selected platform is [fm1-base](https://github.com/charlesvestal/fm1-base), pinned to:

`aa9042691c1a51c9c0360a708e9f94196cbd4e8b`

The dependency is fetched by `build.sh` into `.deps/fm1-base`; it is not copied into this repository. Its own `felucca-bsp` submodule is fetched recursively at the pinned base commit.

## Build

From the repository root:

```sh
# Install the host font-generation dependency once.
python3 -m pip install Pillow

# Compile and run the host simulator first (no Jieli device toolchain needed).
sh firmware/build.sh --host

# Run the scripted host acceptance tests.
firmware/app/build/host/m55pocket_host firmware/app/tests/basic.txt firmware/app/build/host

# Build the device package; the script fetches the pinned JieLi toolchain and package SDK files.
sh firmware/build.sh

# The device package, if the target build passes, is:
# firmware/app/build/m55pocket.fwsc
```

The exact output name is determined by the pinned builder. Do not flash a package until the target build, backup and recovery gates are satisfied.

## What this first slice includes

- M55 C renderer at 44.1 kHz / 256-frame blocks.
- Mono voice mode as a conservative first CPU budget.
- Physical 27-key input with velocity, MIDI Note On/Off output over USB and BLE.
- USB, BLE and TRS MIDI input into the M55 renderer.
- Per-source/channel/note ownership to avoid duplicate and stuck notes when inputs overlap.
- Four provisional test patches selected with the PRESET encoder.
- MASTER level, octave shift, panic/release and 240×240 status feedback.
- USB audio input/output and BLE-MIDI enabled; BLE uses fm1-base's own MPL-2.0 stack without a pairing prompt (iOS/macOS can connect), not the GPL Felucca code or JieLi's closed Bluetooth libraries.

The agreed production bank remains 12 protected factory slots + four user slots, with INIT as a separate working buffer. This prototype exposes only four provisional sounds and does not implement user-patch persistence.

## Canonical DSP source

`sync_engine.py` copies the selected `engine-c/` files into `firmware/app/dsp/` immediately before building. That directory is generated and Git-ignored. Never edit generated copies; edit the canonical `engine-c/` files instead.

## Explicit non-claims

- A pinned PI32v2 target package has now been compiled successfully in GitHub Actions run [50330212500](https://github.com/d5vnphr62h-lang/moog55/actions/runs/50330212500).
- The generated development package is 616,895 bytes; SHA-256: `27130948ee204591d6674c01155d7027a701f1fd4cfb8b06a19deea0523027cf`.
- This proves compilation and packaging only. It does not prove a successful flash, boot, audio performance, USB/BLE operation, or GarageBand routing.
- Do not flash until the exact hardware revision, backup and recovery path are confirmed and the owner explicitly approves.
- Host simulator results do not prove physical USB/BLE, USB audio, or GarageBand behaviour.
- The initial mono voice limit is temporary and will be raised only after target CPU measurements.

## Current validation result

The first pinned fm1-base host build and scripted acceptance test passed in GitHub Actions run [50326404081](https://github.com/d5vnphr62h-lang/moog55/actions/runs/50326404081). It verified physical-key note events, USB/BLE overlapping ownership, key+MIDI ownership, final release, preset selection and octave controls. The simulator reported 0.6% render time on the host CPU; this is **not** a PI32v2 timing measurement.

The PI32v2 target package build passed in runs [50330212500](https://github.com/d5vnphr62h-lang/moog55/actions/runs/50330212500) and [50330716548](https://github.com/d5vnphr62h-lang/moog55/actions/runs/50330716548). The latest artifact includes the `.fwsc`, SHA-256 manifest, `firmware.json`, `sizes.json` and target disassembly. Linker report: flash 137,504 bytes; RAM 37,724 bytes; pool 77,216 bytes; RAM text 3,752 bytes; app slot 581,564 bytes. These are build-time size figures, not a measured runtime CPU/audio budget. Target render timing on physical hardware, boot test, backup/recovery verification and all physical FM-1/GarageBand tests remain outstanding.

## Device build workflow

The repository has a GitHub Actions workflow named **M55 FM-1 host validation**. Its host and PI32v2 target jobs run automatically for firmware / DSP changes on pushes and pull requests; the separate **M55 FM-1 target package** workflow is also available for manual dispatch. Both use the pinned JieLi compiler + AC79 package files and upload a development `.fwsc`, SHA-256 manifest, metadata and (after the latest workflow update) size report/disassembly. Neither workflow flashes the device. The package is a development candidate only; the metadata intentionally does not claim a distributable licence while the repository's root licence decision is unresolved.
