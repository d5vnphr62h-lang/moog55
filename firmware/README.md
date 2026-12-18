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
- MASTER level, octave shift, panic/release and 240×240 parameter/status feedback.
- Physical parameter editor: EDIT toggles K1–K4; SEL cycles VCO1/2/3, MIX, VCF, EG, LFO and VCA/OUT; ENV/LFO/GLO jump to their pages. FX reports that effects are not ported. All edits use a main-loop-owned patch mirror and the engine's SPSC patch queue.
- Four persistent user slots after the 12 factory patches and INIT. Empty user slots start from the INIT template; SAVE while a USER slot is selected stores it in its own fm1-base A/B object. The first three object IDs (settings, panel, BLE) are unchanged; the four user objects use bases 0x97000, 0x99000, 0x9B000 and 0x9D000. Records use magic M5UP/schema 2 and persist the DSP patch plus all 16 pattern slots, arp settings, 960 stage metadata and FX parameters. Schema-1 DSP-only user records are migrated on load using the INIT auxiliary template. fm1-base provides CRC and torn-write-safe A/B commits.
- Native 16-step pattern sequencer: 16 patterns × 16 steps per patch, with tempo, rate, gate, swing, rests and accents. B_SEQ opens the pattern editor; ALGO selects pattern, SELECT selects step, K1 edits note, K2 gate, K3 accent and K4 pattern length. SEL switches to tempo/rate/gate/swing settings. REC records physical-key presses into steps; PLAY/STOP runs/stops the pattern. Scheduler uses the 24 MHz platform clock on-device and virtual time in host tests, with bounded one-step processing and note-off ownership.
- Factory sequence metadata is generated from all 13 JSON files (12 factory + INIT). Factory patches marked `kind=960` are deliberately blocked with `960 NOT PORTED`; the 960 engine is not falsely emulated as the pattern sequencer.
- Native arpeggiator for the physical 27-key keyboard: UP/DOWN/INCL/EXCL/RAND/ORDER/REPEAT, 1–4 octaves, latch, tempo/rate/gate/swing, source-owned note gates and bounded no-burst scheduling. B_ARP toggles it; ALGO selects mode, SELECT octaves, SEL opens timing settings, REC toggles latch. MIDI-input arpeggiation and external clock remain outstanding. Native drive is now implemented through an audio-thread FX queue and a 2× interpolated tanh shaper with a short low-pass decimator; delay/reverb playback and the 960 engine remain outstanding.
- USB audio input/output and BLE-MIDI enabled; BLE uses fm1-base's own MPL-2.0 stack without a pairing prompt (iOS/macOS can connect), not the GPL Felucca code or JieLi's closed Bluetooth libraries.

The agreed bank is now represented in firmware: 12 protected factory slots + four persistent user slots, with INIT as a separate RAM working buffer. The preset encoder cycles all 17 positions. Full patch-name editing/deletion, complete cable graph editing, fine tuning and macro parity remain outstanding.

## Concurrency and target assumptions

The main loop is the sole producer of the M55 event and patch queues; the audio callback is the sole consumer. Host builds use C11 atomics. The PI32v2 target uses aligned 32-bit volatile indices with compiler barriers because the target runtime does not provide the required C11 atomic helpers. This is valid only for the documented single-core arrangement; `cpu2 = false` is explicit. Do not add a second producer or enable CPU2 without replacing this queue implementation. The panic handoff uses fm1-base's interrupt lock, documented as safe inside the audio callback.

## Canonical DSP source

`sync_engine.py` copies the selected `engine-c/` files into `firmware/app/dsp/` immediately before building. That directory is generated and Git-ignored. Never edit generated copies; edit the canonical `engine-c/` files instead.

## Explicit non-claims

- **Latest target build passed** with the parameter editor, four schema-2 user slots, native 16-step pattern sequencer, physical-key arpeggiator and native drive stage in [Actions run 50351180845](https://github.com/d5vnphr62h-lang/moog55/actions/runs/50351180845).
- Development package identity: `FM-1_1200`; `m55pocket.fwsc` SHA-256: `326404b8902e17987976dd24125278c4d3248e92c8b8ea99cdc7c40cfcbe6f75`.
- [Download the latest development artifact](https://github.com/d5vnphr62h-lang/moog55/actions/runs/50351180845/artifacts/17251396151). Artifact ID `17251396151`; ZIP size 716,352 bytes; ZIP SHA-256 `70e6985a4af21d68e7d6d6ccc58fc59dc33b7361a242e27d2f30e55dd3521207`.
- Linker report: app image 168,476 bytes; RAM `.data+.bss` 40,076 / 98,304 bytes; pool 78,900 / 344,064 bytes; RAM text 3,752 / 32,768 bytes. Static build sizes only; no PI32v2 runtime CPU measurement.
- The package proves compilation and packaging only; it does not prove physical flash writes, reboot persistence, boot, audio performance, USB/BLE operation, or GarageBand routing.
- **Do not flash yet** until the physical FM-1 reports the matching identity `FM-1_1200`, a full-flash backup exists, and a recovery path is confirmed.
- The target package's `firmware.json` is intentionally incomplete (author, licence, install, repository and screenshot metadata are not set); the release builder refuses this metadata state. This is a private development artifact, not a distributable release.
- The build enables USB MIDI, USB audio IN/OUT and BLE-MIDI peripheral operation. BLE central mode, Bluetooth audio, USB MIDI host and CPU2 are not built.
- Host simulator results do not prove physical USB/BLE, USB audio, or GarageBand behaviour.
- The initial mono voice limit is temporary and will be raised only after PI32v2 worst-case render timing is measured.
- The factory patch JSON is canonical. `firmware/generate_factory_patches.py` generates `firmware/app/factory_patches.c` on each build; do not edit the generated C table manually.
- The firmware does not yet execute delay/reverb or the Moog 960 sequencer. Drive playback is implemented; its 2× interpolated tanh shaper is an approximation of the webplayer's WaveShaper oversampling, not a bit-identical match. Arpeggiator playback is implemented for physical FM-1 keys; MIDI-input arpeggiation and external clock are not yet implemented. Delay/reverb and 960 parameters are retained in generated factory/user patch state but not executed. See `docs/WEBPLAYER_TO_FIRMWARE_PARITY_PLAN_2026-12-18.md`.

## Current validation result

The native FM-1 host acceptance passed in [Actions run 50351180800](https://github.com/d5vnphr62h-lang/moog55/actions/runs/50351180800). It covers factory bank/INIT, editor and user-slot state, 16-step sequencer playback/gate release, arpeggiator modes/range/latch/tempo settings, held-note ordering and stop release, FX-page drive editing and user-slot persistence. The complete C/JavaScript host suite, DSP drive regression and standalone bundle parity passed in [Actions run 50351191512](https://github.com/d5vnphr62h-lang/moog55/actions/runs/50351191512).

The PI32v2 target package passed in [Actions run 50351180845](https://github.com/d5vnphr62h-lang/moog55/actions/runs/50351180845). Linker report: app image 168,476 bytes; RAM .data+.bss 40,076 / 98,304 bytes; pool 78,900 / 344,064 bytes; RAM text 3,752 / 32,768 bytes. Package identity `FM-1_1200`; `m55pocket.fwsc` SHA-256 `326404b8902e17987976dd24125278c4d3248e92c8b8ea99cdc7c40cfcbe6f75`. [Development artifact 17251396151](https://github.com/d5vnphr62h-lang/moog55/actions/runs/50351180845/artifacts/17251396151), ZIP size 716,352 bytes, ZIP SHA-256 `70e6985a4af21d68e7d6d6ccc58fc59dc33b7361a242e27d2f30e55dd3521207`.

These are build-time size figures, not a measured runtime CPU/audio budget. No PI32v2 render-time measurement, physical flash, boot, audio, USB/BLE, or GarageBand test has been performed. Do not flash until identity `FM-1_1200`, full-flash backup and recovery path are confirmed and the owner explicitly approves.

## Device build workflow

The **M55 FM-1 host validation** workflow runs the host simulator and scripted firmware tests automatically for firmware / DSP changes. The separate **M55 FM-1 target package** workflow runs on changes to `firmware/**` and `engine-c/**` on this feature branch, and can also be started manually; it uses the pinned JieLi compiler + AC79 package files and uploads a development `.fwsc`, SHA-256 manifest, metadata, size report and target disassembly. Neither workflow flashes the device. The target package is a development candidate only; the metadata intentionally does not claim a distributable licence while the repository's root licence decision is unresolved.
