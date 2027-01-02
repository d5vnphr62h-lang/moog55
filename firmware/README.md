# M55 Pocket — first FM-1 firmware prototype

This folder contains the first native FM-1 app scaffold. The selected platform is [fm1-base](https://github.com/tidelands/fm1-base), pinned to:

`e635cda7a27e30d6d20876a5ae2eefac511e4705`

This pin includes the upstream bounded BLE diagnostic formatting fix (upstream commit #131). The M55 build then applies the version-controlled patch in `firmware/patches/fm1-base-main-log-buffer.patch`: it enlarges the independent `log_frame()` scratch buffer from 48 to 96 bytes. The BT link-layer readout can contain eight 32-bit decimal counters; the worst-case line is 93 characters plus its NUL terminator. The 48-byte buffer could therefore be overrun.

The dependency is fetched by `build.sh` into `.deps/fm1-base`; it is not copied into this repository. Its own `felucca-bsp` submodule is fetched recursively at the pinned base commit. The build verifies that the local diagnostic-buffer patch applied and applies the version-controlled dual-JEDEC guard to the SPL-started update loader before compiling. See `firmware/docs/LOADER_DUAL_JEDEC_GUARD_2026-12-29.md` for the scope and evidence boundary.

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
- Native panel MIDI output: 14 buttons as channel-15 momentary notes, SELECT/ALGORITHM/PRESETS/KNOB1–4 as relative CC16–22, and MASTER as 14-bit CC7/CC39. The 27-key musical output remains ordinary channel-1 notes with octave transposition.
- USB, BLE and TRS MIDI input into the M55 renderer.
- Per-source/channel/note ownership to avoid duplicate and stuck notes when inputs overlap.
- Fourteen factory patches generated from the canonical JSON bank (`patches/01..12`, `14`, `15`; `13` is INIT), plus a separate INIT working buffer on HOME. The factory sounds retain their oscillator, noise, LFO, ADSR, filter, VCA, glide and supported cable settings. The target currently forces mono pending PI32v2 timing measurements.
- MASTER level, octave shift, panic/release and 240×240 parameter/status feedback.
- Physical parameter editor: EDIT toggles K1–K4; SEL cycles VCO1/2/3, MIX, VCF, EG, LFO and VCA/OUT; ENV/LFO/GLO jump to their pages. B_FX opens the FX page and a second press toggles REVERB; K1–K4 edit the implemented FX controls when EDIT is enabled. All edits use a main-loop-owned patch mirror and the engine's SPSC patch queue.
- Four persistent user slots after the 14 factory patches (19 positions including INIT); INIT is a separate RAM working buffer. Empty user slots start from the INIT template; SAVE while a USER slot is selected stores it in its own fm1-base A/B object. The first three object IDs (settings, panel, BLE) are unchanged; the four user objects use bases 0x97000, 0x99000, 0x9B000 and 0x9D000. Records use magic M5UP/schema 2 and persist the DSP patch plus all 16 pattern slots, arp settings, 960 stage metadata and FX parameters. Schema-1 DSP-only user records are migrated on load using the INIT auxiliary template. fm1-base provides CRC and torn-write-safe A/B commits.
- Native 16-step pattern sequencer: 16 patterns × 16 steps per patch, with tempo, rate, gate, swing, rests and accents. B_SEQ opens the pattern editor; ALGO selects pattern, SELECT selects step, K1 edits note, K2 gate, K3 accent and K4 pattern length. SEL switches to tempo/rate/gate/swing settings. REC records physical-key presses and external MIDI Note Ons into steps (including velocity-based accents); PLAY/STOP runs/stops the pattern. Scheduler uses the 24 MHz platform clock on-device and virtual time in host tests, with bounded one-step processing and note-off ownership.
- Factory sequence metadata is generated from all 15 JSON files (14 factory + INIT). The native Moog 960 mode now runs independently of the 16-step pattern sequencer: three 8-stage rows, 2/4/8 V ranges, NORMAL/SKIP/STOP stage modes, 8/16/24-stage chaining, row-1/2/3 pitch progression, row-2/3 internal CV buses and optional row-3 timing. The 960 editor uses the existing FM-1 controls and 240×240 display.
- Native Moog 960 sequencer: PLAY starts the selected 960 patch; ALGO selects row, SELECT stage, K1 edits voltage, K2 selects NORMAL/SKIP/STOP, K3 selects the row range and K4 selects chain length. SEL opens clock/gate/root/row-3-time settings. Row 1, then row 2, then row 3 supply pitch in 8/16/24-stage chains; rows 2 and 3 also update the engine's two internal CV sources for normal patch-cable routing. SKIP stages consume no clock time; STOP completes the active gate and halts. The 960 uses a bounded 24 MHz scheduler, a 5 ms minimum gate, wrap-safe deadlines and no-burst late-step recovery.
- Native arpeggiator for the physical 27-key keyboard and external USB/BLE/TRS MIDI input: UP/DOWN/INCL/EXCL/RAND/ORDER/REPEAT, 1–4 octaves, latch, tempo/rate/gate/swing, source-owned note gates and bounded no-burst scheduling. B_ARP toggles it; ALGO selects mode, SELECT octaves, SEL opens timing settings, REC toggles latch. MIDI sources are tracked independently; held MIDI notes transfer into arp ownership on start and return to direct-play ownership on stop. MIDI clock sync remains outstanding. Native drive, delay and reverb are implemented through an audio-thread SPSC FX queue. Drive uses a 2× interpolated tanh shaper; delay uses a fixed 1.2 s dithered 16-bit mono ring; reverb uses four combs and two all-pass diffusers. These are bounded native approximations, not bit-identical copies of the webplayer effects.
- USB audio input/output and BLE-MIDI enabled; BLE uses fm1-base's own MPL-2.0 stack without a pairing prompt (iOS/macOS can connect), not the GPL Felucca code or JieLi's closed Bluetooth libraries.

The agreed bank is now represented in firmware: 14 protected factory slots + four persistent user slots (18 stored presets), with INIT as a separate RAM working buffer. The preset encoder exposes INIT as a working selection in addition to those 18 stored presets. Full patch-name editing/deletion, complete cable graph editing, fine tuning and macro parity remain outstanding.

## Concurrency and target assumptions

The main loop is the sole producer of the M55 event and patch queues; the audio callback is the sole consumer. Host builds use C11 atomics. The PI32v2 target uses aligned 32-bit volatile indices with compiler barriers because the target runtime does not provide the required C11 atomic helpers. This is valid only for the documented single-core arrangement; `cpu2 = false` is explicit. Do not add a second producer or enable CPU2 without replacing this queue implementation. The panic handoff uses fm1-base's interrupt lock, documented as safe inside the audio callback.

## Latest shared oscillator input addition

The canonical `engine-c` renderer now supports per-voice CV modulation of each 921 oscillator's pulse width through `VCO1.PW`, `VCO2.PW` and `VCO3.PW` cable destinations. Firmware builds inherit this path from `engine-c` through `sync_engine.py`; no separate firmware DSP fork or new target translation unit is introduced. Host regression coverage verifies that an LFO-to-PW cable changes the pulse waveform. A PI32v2 target package build and device-side timing measurement are still required before treating the new path as hardware-validated.

## Canonical DSP source

`sync_engine.py` copies the selected `engine-c/` files into `firmware/app/dsp/` immediately before building. That directory is generated and Git-ignored. Never edit generated copies; edit the canonical `engine-c/` files instead.

## Explicit non-claims

> **Historical:** the run, package identity and SHA-256 below belong to an earlier 12-patch build, not to this branch.

- **Latest target build passed** with the parameter editor, four schema-2 user slots, native 16-step pattern sequencer, physical-key arpeggiator, drive, delay and reverb in [Actions run 50353462602](https://github.com/d5vnphr62h-lang/moog55/actions/runs/50353462602).
- Development package identity: `FM-1_1200`; `m55pocket.fwsc` SHA-256: `5da0b5a317f46845b84980a203d06d0d7aab6291c0bfc7b7dbeab5508b80e7b5`.
- [Download the latest development artifact](https://github.com/d5vnphr62h-lang/moog55/actions/runs/50353462602/artifacts/17250424159). Artifact ID `17250424159`; ZIP size 728,673 bytes; ZIP SHA-256 `7e230492b1e581617ca65c5c1205d66359738bf75e199ed0ef7bcd29b8fdf4ce`.
- Linker report: app image 172,088 bytes; RAM `.data+.bss` 40,076 / 98,304 bytes; pool 224,140 / 344,064 bytes; RAM text 3,752 / 32,768 bytes. Remaining pool: 119,924 bytes. Static build sizes only; no PI32v2 runtime CPU measurement.
- The package proves compilation and packaging only; it does not prove physical flash writes, reboot persistence, boot, audio performance, USB/BLE operation, or GarageBand routing.
- **Do not flash yet** until the physical FM-1 reports the matching identity `FM-1_1200`, a full-flash backup exists, and a recovery path is confirmed.
- The target package's `firmware.json` is intentionally incomplete (author, licence, install, repository and screenshot metadata are not set); the release builder refuses this metadata state. This is a private development artifact, not a distributable release.
- The build enables USB MIDI, USB audio IN/OUT and BLE-MIDI peripheral operation. BLE central mode, Bluetooth audio, USB MIDI host and CPU2 are not built.
- Host simulator results do not prove physical USB/BLE, USB audio, or GarageBand behaviour.
- The initial mono voice limit is temporary and will be raised only after PI32v2 worst-case render timing is measured.
- The factory patch JSON is canonical. `firmware/generate_factory_patches.py` generates `firmware/app/factory_patches.c` on each build; do not edit the generated C table manually.
- The Moog 960 implementation currently produces internal engine CV values only. The stock FM-1 firmware exposes no confirmed DC-coupled analog CV output; external analog CV requires a separate DAC/CV interface or MIDI-to-CV device. USB/BLE MIDI is not analog CV. The audio callback now calls the additive stereo DSP API and writes independent left/right buffers. The renderer spreads simultaneously active polyphonic notes by pitch, while mono mode remains centred and the mono render API remains available for compatibility. The FM-1 preset loader still deliberately forces mono until PI32v2 worst-case CPU timing is measured, so the current stock preset path does not yet produce a separated stereo image. Native delay/reverb returns are still centred mono; full independent stereo effect state and a physical DAW recording test remain future work. Drive, delay and reverb playback are implemented as bounded native approximations: drive is a 2× interpolated tanh shaper; delay is a fixed 1.2 s dithered 16-bit mono ring with low-pass feedback; reverb is a Schroeder-style comb/all-pass network. They are not bit-identical to the webplayer's WaveShaper/convolver path. Arpeggiator playback is implemented for physical FM-1 keys and external USB/BLE/TRS MIDI input with source-aware note ownership. External MIDI clock sync remains outstanding. See `docs/WEBPLAYER_TO_FIRMWARE_PARITY_PLAN_2026-12-18.md`.

## Current validation result

The native FM-1 host acceptance passed for the 960 feature branch in [Actions run #406](https://github.com/d5vnphr62h-lang/moog55/actions/runs/50381941586). It covers the existing factory bank/INIT, editor and user-slot state, 16-step sequencer playback/gate release, pattern recording, arpeggiator ownership and settings, FX controls, plus native Moog 960 playback, row-2/3 internal CV values, 8/16/24-stage chaining, SKIP, STOP and 960 editor/playhead controls. These are host simulator results, not physical FM-1 tests.

The PI32v2 target package for the 960 feature branch passed in [Actions run #121](https://github.com/d5vnphr62h-lang/moog55/actions/runs/50381941614). Linker report: flash 175,860 bytes; RAM .data+.bss 40,076 bytes; pool 225,804 / 344,064 bytes (118,260 bytes remaining); RAM text 3,752 bytes; app slot 581,564 bytes. `m55pocket.fwsc` SHA-256 `da57f0429abdb33887a6083fccd13c5bbdf40e697b3a914872e0f4a2e9afc347`. [Development artifact 17263478366](https://github.com/d5vnphr62h-lang/moog55/actions/runs/50381941614/artifacts/17263478366), ZIP size 744,217 bytes, ZIP SHA-256 `ae025fdd2324e7bab4be8f75f3d6a9790a126077d43732fcd685e4603302e781`.

These are build-time size figures, not a measured runtime CPU/audio budget. No PI32v2 render-time measurement, physical flash, boot, audio, USB/BLE, or GarageBand test has been performed. Do not flash until identity `FM-1_1200`, full-flash backup and recovery path are confirmed and the owner explicitly approves.

## Device build workflow

The **M55 FM-1 host validation** workflow runs the host simulator and scripted firmware tests automatically for firmware / DSP changes. The separate **M55 FM-1 target package** workflow runs on changes to `firmware/**` and `engine-c/**` on this feature branch, and can also be started manually; it uses the pinned JieLi compiler + AC79 package files and uploads a development `.fwsc`, SHA-256 manifest, metadata, size report and target disassembly. Neither workflow flashes the device. The target package is a development candidate only; the metadata intentionally does not claim a distributable licence while the repository's root licence decision is unresolved.

## Stereo renderer phase 1 — target package validation

The additive stereo renderer and FM-1 left/right output path compile in the pinned PI32v2 target package. [Target package run #124](https://github.com/d5vnphr62h-lang/moog55/actions/runs/50385087976) passed. Static report: image 176,464 bytes; RAM .data+.bss 40,076 / 98,304 bytes; pool 226,828 / 344,064 bytes (117,236 bytes remaining); RAM text 3,752 / 32,768 bytes. Firmware SHA-256: `32e539fc9f2e7a6981bae3f6afd56da1acd53a2f9386f5a8505312b4075e518f`. Package artifact [17266505295](https://github.com/d5vnphr62h-lang/moog55/actions/runs/50385087976/artifacts/17266505295), ZIP SHA-256 `cba99cebb12332ad6cea84831d5c4ae399fb9cd8f474fc7751f5d64b4260b240`. This is compile/package validation only, not a PI32v2 render-time or physical stereo test. The stock preset loader still forces mono until target CPU timing is measured.

- Initial inbound MIDI control contract: notes on channels 1–14; channel 15 reserved/ignored for panel-echo protection; channel-16 absolute CC40–54 controls existing M55 patch fields through the bounded SPSC patch queue; CC123 releases only the matching input source/channel's notes. Unknown CCs are ignored and there is no MIDI-thru. The event ring reserves 16 entries for Note Off/CC123 release bursts; non-critical events cannot consume that reserve, and a fully exhausted release queue falls back to audio panic.

## Integrated MIDI CC branch — latest static target package audit

The integrated MIDI CC / prioritized Note Off firmware source has a successful PI32v2 target package build on implementation commit `ab9099ccc3b3bc26dbae5652b22d434b81c6d5c8` (Actions target-package run [#154](https://github.com/d5vnphr62h-lang/moog55/actions/runs/50542180794)). The target linker report is:

- App image: 180,528 bytes.
- RAM `.data + .bss`: 40,204 / 98,304 bytes.
- `PLAT_POOL`: 227,672 / 344,064 bytes (116,392 bytes remaining).
- RAM code: 3,752 / 32,768 bytes.
- Development package: `FM-1_1200`, 616,895 bytes; `m55pocket.fwsc` SHA-256 `1f7d59cc063cf634c535abd94867e8e455890a5daee6219b664298cab54d19a4`.

The exact package passed the FM1Kit 0.8.0 static package/recovery audit (same Actions run; audit artifact [17331582358](https://github.com/d5vnphr62h-lang/moog55/actions/runs/50542180794/artifacts/17331582358), report SHA-256 `1f7d59cc063cf634c535abd94867e8e455890a5daee6219b664298cab54d19a4`). FM1Kit reports identity, chip-key checksum, both FM-1 flash chip variants, saved-data sector separation, updater compatibility and Transporter recovery placement as passing. It also emits a non-blocking `leaving` note: once installed, this firmware installs other packages that use Felucca's fixed update check.

This is a static build/package audit only. It does not measure PI32v2 worst-case CPU time, runtime stack high-water, physical USB/BLE/audio behavior, or prove that this individual FM-1 has a whole-flash backup. The package metadata warning remains: author, licence, install, repository and screenshot fields are absent, so this is not release-ready. No flash or license change is authorized.

### Host FX stress benchmark (2026-12-20)

Added `tests/c_perf_fx.c` and wired it into the PR106 host workflow. The benchmark renders 10 seconds of 48 kHz audio with eight active voices and delay/reverb enabled, comparing drive off/on. Host workflow [run #157](https://github.com/d5vnphr62h-lang/moog55/actions/runs/50554988550) passed:

- Drive off: 10 s audio in 1.187 s (8.4x realtime; 11.87% of one host core).
- Drive on: 10 s audio in 1.200 s (8.3x realtime; 12.00% of one host core).
- Drive-on/off host-time ratio: 1.011x.
- `sizeof(m55_engine_t)` on the host ABI: 151,764 bytes.

This confirms the benchmark harness runs and gives a reproducible host baseline. It is not a PI32v2 timing result and must not be used as evidence that the physical FM-1 can sustain eight voices or worst-case FX. Target CPU cycles, stack high-water and audio underruns remain unmeasured.


## BLE diagnostic integration reconciliation — 2026-12-28

The BLE diagnostic source changes from PR #163 are already present in this baseline; the two commits missing from PR #169 relative to PR #163 change documentation only: firmware/README.md and firmware/docs/BLE_DIAGNOSTIC_BUFFER_BOUNDS_2026-12-28.md. No additional BLE firmware source patch is required for this reconciliation.

PR #163 exact head cdd111b9448f14f954c3eb6604f304fc12190df9 passed host validation (run https://github.com/d5vnphr62h-lang/moog55/actions/runs/52397390598), PI32v2 target package build and FM1Kit static package/recovery audit (run https://github.com/d5vnphr62h-lang/moog55/actions/runs/52397390599). The audit job completed successfully. Its audit report is artifact 18090959732; the target package artifact is 18093565862, SHA-256 digest e0e9132db82834d36cf5293c4f60ceeddc38d81b1f8aeee1b93e8f850c6eb7b3.

This is evidence for PR #163's exact head, not for the combined integration branch. The integrated candidate must independently pass host, persistence, target-package and FM1Kit checks on its final exact HEAD. Physical installation, boot, BLE stress/reconnect, audio/MIDI runtime and CPU timing remain HARDWARE-PENDING. No flash or merge is authorized by this evidence.


## Current factory bank revision — 2027-01-02

The current bank candidate contains **35 persistent factory patches** at indices 1–12 and 14–36. Index 13 remains RAM-only INIT. Firmware array indices are 0–34 for factory patches, 35 for INIT, and 36–43 for the eight persistent user slots. Settings bank schema v3 migrates the previous 14-factory v1 and 32-factory v2 layouts without changing the current settings-record size. See [M55_FACTORY_BANK_EXPANSION_2027-01-02.md](docs/M55_FACTORY_BANK_EXPANSION_2027-01-02.md) for the exact mapping, pattern port and validation boundaries.
