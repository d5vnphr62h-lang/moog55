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

# The development package is produced at:
# firmware/app/build/m55pocket.fwsc
```

The exact output name is determined by the pinned builder. Do not flash a package until the target build, backup and recovery gates are satisfied.

## What this first slice includes

- M55 C renderer at 44.1 kHz / 256-frame blocks.
- Mono voice mode as a conservative first CPU budget.
- Physical 27-key input with velocity, MIDI Note On/Off output over USB and BLE.
- USB, BLE and TRS MIDI input into the M55 renderer.
- Per-source/channel/note ownership to avoid duplicate and stuck notes when inputs overlap.
- Twelve factory patches generated from the canonical `patches/01..12` JSON bank, plus a separate INIT working buffer on HOME. The 12 factory sounds retain their oscillator, noise, LFO, ADSR, filter, VCA, glide and supported cable settings. The target currently forces mono pending PI32v2 timing measurements.
- MASTER level, octave shift, panic/release and 240×240 status feedback.
- USB audio input/output and BLE-MIDI enabled; BLE uses fm1-base's own MPL-2.0 stack without a pairing prompt (iOS/macOS can connect), not the GPL Felucca code or JieLi's closed Bluetooth libraries.

The agreed production bank remains 12 protected factory slots + four user slots, with INIT as a separate working buffer. The 12 factory slots and INIT are now selectable in the firmware. Four user slots, versioned patch persistence, and full edit controls are not yet implemented.

## Concurrency and target assumptions

The main loop is the sole producer of the M55 event and patch queues; the audio callback is the sole consumer. Host builds use C11 atomics. The PI32v2 target uses aligned 32-bit volatile indices with compiler barriers because the target runtime does not provide the required C11 atomic helpers. This is valid only for the documented single-core arrangement; `cpu2 = false` is explicit. Do not add a second producer or enable CPU2 without replacing this queue implementation. The panic handoff uses fm1-base's interrupt lock, documented as safe inside the audio callback.

## Canonical DSP source

`sync_engine.py` copies the selected `engine-c/` files into `firmware/app/dsp/` immediately before building. That directory is generated and Git-ignored. Never edit generated copies; edit the canonical `engine-c/` files instead.

## Explicit non-claims

- **Target build passed** on the current firmware source in [Actions run 50333872148](https://github.com/d5vnphr62h-lang/moog55/actions/runs/50333872148), PR source head `c97cc7336e94a96e74e9cf10b56ad48be00d6fe2`.
- Development package identity: `FM-1_1200`; file size 616,895 bytes; SHA-256: `a29caee6ec3cd8dee8f544ae7627464e684a53e3636aede1e8b0490b5c39c717`.
- [Download the verified Actions artifact](https://github.com/d5vnphr62h-lang/moog55/actions/runs/50333872148/artifacts/17244135811). The ZIP includes the `.fwsc`, `firmware.json`, SHA-256 manifest, size report and target disassembly. ZIP size: 646,607 bytes; ZIP SHA-256: `f48656946ace7491c07e26d54ce47d0666e47b71def4193611743af80127a8e8`.
- The current target build includes the 12 factory patches and separate INIT buffer. It proves compilation and packaging only; it does not prove a successful flash, boot, audio performance, USB/BLE operation, or GarageBand routing.
- **Do not flash yet** until the physical FM-1 reports the matching identity `FM-1_1200`, a full-flash backup exists, and a recovery path is confirmed.
- The target package's `firmware.json` is intentionally incomplete (author, licence, install, repository and screenshot metadata are not set); the release builder refuses this metadata state. This is a private development artifact, not a distributable release.
- The build enables USB MIDI, USB audio IN/OUT and BLE-MIDI peripheral operation. BLE central mode, Bluetooth audio, USB MIDI host and CPU2 are not built.
- Host simulator results do not prove physical USB/BLE, USB audio, or GarageBand behaviour.
- The initial mono voice limit is temporary and will be raised only after PI32v2 worst-case render timing is measured.
- The factory patch JSON is canonical. `firmware/generate_factory_patches.py` generates `firmware/app/factory_patches.c` on each build; do not edit the generated C table manually.
- The firmware does not yet execute the webplayer's drive/delay/reverb, 16-step sequencer, arpeggiator or Moog 960 sequencer. Those settings may exist in patch JSON, but are not claimed as live firmware features. See `docs/WEBPLAYER_TO_FIRMWARE_PARITY_PLAN_2026-12-18.md`.

## Current validation result

The pinned fm1-base host build and scripted firmware acceptance test passed in [Actions run 50332395946](https://github.com/d5vnphr62h-lang/moog55/actions/runs/50332395946). It verified physical-key note events, USB/BLE overlapping ownership, key+MIDI ownership, final release, preset selection and octave controls. The complete C/JavaScript host suite and standalone bundle parity passed in [Actions run 50332395943](https://github.com/d5vnphr62h-lang/moog55/actions/runs/50332395943). The earlier host simulator reported 0.6% render time on the host CPU; this is **not** a PI32v2 timing measurement.

The PI32v2 target package passed in [Actions run 50333872148](https://github.com/d5vnphr62h-lang/moog55/actions/runs/50333872148); the firmware source has not changed since that package was built (later commits are documentation/workflow-only). Linker report: app image 141,516 / 581,564 bytes; RAM 37,724 / 98,304 bytes; pool 77,216 / 344,064 bytes; RAM text 3,752 / 32,768 bytes. These are build-time size figures, not a measured runtime CPU/audio budget. Target render timing on physical hardware, boot test, backup/recovery verification and all physical FM-1/GarageBand tests remain outstanding.

## Device build workflow

The **M55 FM-1 host validation** workflow runs the host simulator and scripted firmware tests automatically for firmware / DSP changes. The separate **M55 FM-1 target package** workflow is manual-only; it uses the pinned JieLi compiler + AC79 package files and uploads a development `.fwsc`, SHA-256 manifest, metadata, size report and target disassembly. Neither workflow flashes the device. The target package is a development candidate only; the metadata intentionally does not claim a distributable licence while the repository's root licence decision is unresolved.
