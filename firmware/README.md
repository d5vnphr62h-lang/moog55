# M55 Pocket — first FM-1 firmware prototype

This folder contains the first native FM-1 app scaffold. The selected platform is [fm1-base](https://github.com/tidelands/fm1-base), pinned to:

`e635cda7a27e30d6d20876a5ae2eefac511e4705`

This pin includes the upstream bounded BLE diagnostic formatting fix (upstream commit #131). The M55 build then applies the small, version-controlled patch in `firmware/patches/fm1-base-main-log-buffer.patch`: it enlarges the independent `log_frame()` scratch buffer from 48 to 96 bytes. The BT link-layer readout can contain eight 32-bit decimal counters; the worst-case line is 93 characters plus its NUL terminator. The 48-byte buffer could therefore be overrun.

The dependency is fetched by `build.sh` into `.deps/fm1-base`; it is not copied into this repository. Its own `felucca-bsp` submodule is fetched recursively at the pinned base commit. The build verifies that the local patch applied before compiling.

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
- Twelve factory patches generated from the canonical `patches/01..12` JSON bank, plus a separate INIT working buffer on HOME. The 12 factory sounds retain their oscillator, noise, LFO, ADSR, filter, VCA, glide and supported cable settings. The target currently forces mono pending PI32v2 timing measurements.
- MASTER level, octave shift, panic/release and 240×240 parameter/status feedback.
- Physical parameter editor: EDIT toggles K1–K4; SEL cycles VCO1/2/3, MIX, VCF, EG, LFO and VCA/OUT; ENV/LFO/GLO jump to their pages. B_FX opens the FX page and a second press toggles REVERB; K1–K4 edit the implemented FX controls when EDIT is enabled. All edits use a main-loop-owned patch mirror and the engine's SPSC patch queue.
- Four persistent user slots after the 12 factory patches; INIT is a separate RAM working buffer. Empty user slots start from the INIT template; SAVE while a USER slot is selected stores it in its own fm1-base A/B object. The first three object IDs (settings, panel, BLE) are unchanged; the four user objects use bases 0x97000, 0x99000, 0x9B000 and 0x9D000. Records use magic M5UP/schema 2 and persist the DSP patch plus all 16 pattern slots, arp settings, 960 stage metadata and FX parameters. Schema-1 DSP-only user records are migrated on load using the INIT auxiliary template. fm1-base provides CRC and torn-write-safe A/B commits.
- Native 16-step pattern sequencer: 16 patterns × 16 steps per patch, with tempo, rate, gate, swing, rests and accents. B_SEQ opens the pattern editor; ALGO selects pattern, SELECT selects step, K1 edits note, K2 gate, K3 accent and K4 pattern length. SEL switches to tempo/rate/gate/swing settings. REC records physical-key presses and external MIDI Note Ons into steps (including velocity-based accents); PLAY/STOP runs/stops the pattern. Scheduler uses the 24 MHz platform clock on-device and virtual time in host tests, with bounded one-step processing and note-off ownership.
- Factory sequence metadata is generated from all 13 JSON files (12 factory + INIT). The native Moog 960 mode now runs independently of the 16-step pattern sequencer: three 8-stage rows, 2/4/8 V ranges, NORMAL/SKIP/STOP stage modes, 8/16/24-stage chaining, row-1/2/3 pitch progression, row-2/3 internal CV buses and optional row-3 timing. The 960 editor uses the existing FM-1 controls and 240×240 display.
- Native Moog 960 sequencer: PLAY starts the selected 960 patch; ALGO selects row, SELECT stage, K1 edits voltage, K2 selects NORMAL/SKIP/STOP, K3 selects the row range and K4 selects chain length. SEL opens clock/gate/root/row-3-time settings. Row 1, then row 2, then row 3 supply pitch in 8/16/24-stage chains; rows 2 and 3 also update the engine's two internal CV sources for normal patch-cable routing. SKIP stages consume no clock time; STOP completes the active gate and halts. The 960 uses a bounded 24 MHz scheduler, a 5 ms minimum gate, wrap-safe deadlines and no-burst late-step recovery.
- Native arpeggiator for the physical 27-key keyboard and external USB/BLE/TRS MIDI input: UP/DOWN/INCL/EXCL/RAND/ORDER/REPEAT, 1–4 octaves, latch, tempo/rate/gate/swing, source-owned note gates and bounded no-burst scheduling. B_ARP toggles it; ALGO selects mode, SELECT octaves, SEL opens timing settings, REC toggles latch. MIDI sources are tracked independently; held MIDI notes transfer into arp ownership on start and return to direct-play ownership on stop. MIDI clock sync remains outstanding. Native drive, delay and reverb are implemented through an audio-thread SPSC FX queue. Drive uses a 2× interpolated tanh shaper; delay uses a fixed 1.2 s dithered 16-bit mono ring; reverb uses four combs and two all-pass diffusers. These are bounded native approximations, not bit-identical copies of the webplayer effects.
- USB audio input/output and BLE-MIDI enabled; BLE uses fm1-base's own MPL-2.0 stack without a pairing prompt (iOS/macOS can connect), not the GPL Felucca code or JieLi's closed Bluetooth libraries.

The agreed bank is now represented in firmware: 12 protected factory slots + four persistent user slots (16 stored presets), with INIT as a separate RAM working buffer. The preset encoder exposes INIT as a working selection in addition to those 16 stored presets. Full patch-name editing/deletion, complete cable graph editing, fine tuning and macro parity remain outstanding.

## Concurrency and target assumptions

The main loop is the sole producer of the M55 event and patch queues; the audio callback is the sole consumer. Host builds use C11 atomics. The PI32v2 target uses aligned 32-bit volatile indices with compiler barriers because the target runtime does not provide the required C11 atomic helpers. This is valid only for the documented single-core arrangement; `cpu2 = false` is explicit. Do not add a second producer or enable CPU2 without replacing this queue implementation. The panic handoff uses fm1-base's interrupt lock, documented as safe inside the audio callback.

## Canonical DSP source

`sync_engine.py` copies the selected `engine-c/` files into `firmware/app/dsp/` immediately before building. That directory is generated and Git-ignored. Never edit generated copies; edit the canonical `engine-c/` files instead.

## Explicit non-claims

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
- The Moog 960 implementation currently produces internal engine CV values only. The stock FM-1 firmware exposes no confirmed DC-coupled analog CV output; external analog CV requires a separate DAC/CV interface or MIDI-to-CV device. USB/BLE MIDI is not analog CV. The audio callback now calls the additive stereo DSP API and writes independent left/right buffers. The remaining release metadata and hardware-validation gates are intentionally separate from this firmware engineering branch.
