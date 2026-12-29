# Firmware Feasibility After Inspecting the SDK and Emulator (2026-12-16)
Sources, 🔵 = inspected; nothing built or run: `m-vave/fm1_open` (V14, shallow clone) and `joakimeriksson/fm1-emu`. No build or hardware test has been performed.

## What the SDK Says
- **Audio:** fixed format, 44,100 Hz, 128-frame blocks, stereo (`sdk/include/fm1_block.h`). M55 currently runs at 48 kHz/WebAudio; the C engine accepts the sample rate as a parameter, but the filter (D1/D5) was tested from 22.05–96 kHz, so 44.1 kHz is covered.
- **Float is allowed:** the bundled synthesizer in `third_party/synth` uses `float`, with its own `dsp_exp2`/`dsp_sin` instead of libm. M55 uses `tanh`, `exp`, `pow`, `tan` → replace these with approximations or tables.
- **Code in RAM:** time-critical functions use `FM1_DSP_CODE`; audio ISR and control task are separate; no blocking or storage calls in MIDI/SysEx callbacks (maximum 1024-byte SysEx).
- **Existing infrastructure:** 8 tracks, 64 steps, 8 voices per source, sources DX7/303/808/PSG/Pluck/Sample; sequencer options with chord, gate, probability and tie bits; MIDI via DIN, USB and BLE (in and out); update protocol and recovery firmware (`FM-1_015.fwsc`, Apache-2.0).
- **Build:** Windows x64 only with JieLi toolchain 2.5.3 (PI32v2 clang 4.0.1), manifest check over 22 files. The engine itself is a binary SDK (`libfm1_engine.a`) with separate terms; APP code is GPLv3 with a linking exception.
- **Web/WASM:** the same C sources build with WASI SDK 27 into a browser preview.

## What the Emulator Adds
- Runs community firmware unchanged in browser/desktop/DAW; memory model with **1 MiB RAM**; `FM1_STRICT` (aligned access, cycles per instruction) and `--bench`, which counts audio-block underruns. This is the lowest-cost route for testing M55 firmware before physical hardware. 🔵 Not yet attempted.
- FM-1 Firmware Hub (thefirmwarehub.com) provides packages; custom firmware uses the `.fwsc` format.

## Implications for M55
1. **Approach:** do not port the Moog engine into the stock engine; build custom M55 firmware alongside stock firmware (like FM-1 SID, a fully custom firmware). Stock firmware remains recoverable through the update tool; an M-VAVE recovery path exists (OTA evidence from a failed flash is still missing).
2. **Engine work before the first build:** (a) port D1–D5 and JS extensions (glide, mix, noiseMix, EXT, LFO shape) to C with parity; (b) replace `tanh/exp/pow/tan`; (c) 44.1 kHz/128-frame blocks; (d) measure CPU budget: on the host, 18.7% of one core for 8 voices, but SoC speed (~240 MHz, 2 cores) is not comparable → measure with `fm1-live --bench`.
3. **Sequencer:** 16 patterns × 16 steps and 960 mode fit the existing SEQ model (64 steps, 8 tracks); storage via project format, not yet inspected.
4. **License:** GPLv3 with exception; preserve source archive + notices when distributing.

## Next Steps (Proposal)
A. Rebuild the custom DSP in C with float approximations and test on the host. B. Build the emulator and run M55 in it (requires Rust toolchain; network access needed). C. Only then should the owner use the toolchain on Windows.
