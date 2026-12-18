# FM1une pack v4 audit — 2026-12-19

**Source:** user-supplied `fm1une_0031_pack_v4.zip`  
**Reviewed against:** `d5vnphr62h-lang/moog55`, branch `feat/webplayer-firmware-parity-2026-12-19`  
**Disposition:** reviewed; no source files imported into M55 Pocket. Transferable engineering observations are carried into the approved iOS/audio work. The voice-processing, pitch-correction and preset content belongs to a different functional domain and is not interchangeable with the Moog System 55 synthesizer engine.

## 1. Package inventory and integrity

The archive contains:
- A nested `fm1une_0031_pack_v3.zip` with C pitch/sequence helpers, a live microphone AudioWorklet/controller, FM-1 knob maps, instrument field sanitizers, two preset banks and a verifier.
- A partial older `fm1une_0031_pack/` tree.
- A `latest/` folder containing the two preset JSON files and a verifier script.
- The same two preset banks and the same knob map are duplicated across the nested v3 and older top-level tree; the `latest/` JSON copies are byte-identical to the v3 JSON copies.

No unsafe path traversal entries or executable binaries were found in the archive. There is no package-level manifest, checksum list, license file, attribution/provenance record or explicit source revision identifier. The pack's README is the only supplied description of intended scope.

## 2. Validation performed

| Check | Result | Notes |
|---|---|---|
| Nested v3 verifier | PASS | `JSON_BANKS_OK (2 bestanden)`, `C11_ALL_OK` |
| Standalone C compile/test | PASS | `-std=c11 -O2 -Wall -Wextra -Werror`; `test_pitch_engine.c` printed `ALL_TESTS_OK` |
| JavaScript syntax | PASS | `node --check` passed for all five supplied JS files |
| Latest-folder verifier | FAIL — packaging/path defect | `latest/verify_fm1une_pack.py` resolves its root to the archive root and searches for root-level `schemas/`; the archive actually nests these under `fm1une_0031_pack_v3/`. It exits with `Geen preset-JSON gevonden`. |
| JS behavior tests | NOT PRESENT | No browser or Node behavioral tests for the supplied controller, knob mappings or AudioWorklet. |
| Real-time/audio-device tests | NOT PERFORMED | No physical iPhone, microphone, latency, feedback, Bluetooth or FM-1 hardware validation is represented by this package. |

The nested verifier is narrow: it validates that both JSON files contain a non-empty preset list with `contract_version == 1`, `read_only == true` and an `input.gain` field, then compiles a temporary C test for a few helper functions. It does not compile/run the supplied `test_pitch_engine.c`, validate all preset fields/ranges/unique IDs, test the JavaScript, or establish DSP/audio quality. The separate C test and JS syntax checks above close only part of that gap.

## 3. Technical review

### 3.1 Pitch engine — promising scaffold, not production pitch correction

Files: `dsp-core/fm1_pitch_engine.c/.h`, `fm1_pitch_ext.c/.h`, `fm1_core.c/.h`.

Useful concepts:
- Explicit pitch state and a ratio-based correction interface.
- Confidence gating and a hysteretic voiced/unvoiced guard.
- Scale-mask quantization, manual note override and tie handling.
- Finite-value clamps and bounded retune/flex/humanize parameters.
- Sequence sanitation and bounded note/step fields.

Issues requiring correction before reuse:
1. `fm1_pitch_step_ratio()` calls `fm1_slew_ratio()` in the low-confidence return path and the flex/deadband return path but does not assign the returned value to `st->current_ratio`. The output can therefore describe a glide that is not retained in state, allowing discontinuities on later blocks.
2. `fm1_quantize_pc()` searches upward only. It is not nearest-note quantization; some out-of-scale notes can be moved farther upward even when a closer allowed note is below. This needs a documented musical policy and tests before adoption.
3. `hold_frames` is not reset when the selected target note changes. Humanize-derived retune time can carry across unrelated notes.
4. `fm1_mask_set_pc()` silently replaces an empty scale with bit 0 (C). This is a policy choice hidden inside a low-level helper and needs explicit API documentation/tests.
5. The supplied pitch-engine test checks only a broad ratio direction and finite output; it does not test state continuity, exact target selection, scale-edge behavior, note changes, tie behavior or sample-rate/block-size invariance.

The README correctly describes formant-preserving pitch correction as a scaffold. The C engine returns a frequency ratio; it does not itself implement a high-quality pitch shifter.

### 3.2 Live voice controller — not safe to transplant as the M55 player audio path

Files: `web-player/live-voice-controller.js`, `worklet/fm1-live-voice-processor.js`.

The feature is a microphone input → worklet → stereo monitor chain, with high-pass filtering, gate, envelope follower, simple robot/telephone processing, delay/ADT and metering. This is a voice processor, not the polyphonic M55 oscillator/filter/VCA engine.

Important findings:
1. `start()` awaits `stop()`, creates an AudioContext and awaits `audioWorklet.addModule()`, but never calls `audioCtx.resume()`. This is not a robust iOS user-gesture startup path and may leave the context suspended.
2. If `getUserMedia()` rejects, the newly created context/worklet is not rolled back in a catch/finally path.
3. Knob mapping and controller state do not line up: for example, the HOME map writes `input.gain` and `input.gate.threshold_db`, while `sync()` reads `inputGain` and `gateDb`. LFO maps write `lfo.vibrato_depth/rate_hz`, while `sync()` reads `vibratoDepth/vibratoRateHz`. Those encoder turns therefore do not update the worklet values as written.
4. Several mapped controls (pitch retune/flex/humanize, compressor ratio, de-esser, MIDI channel and sequencer values) are not consumed by this worklet at all.
5. The pitch engine is not imported or connected to the AudioWorklet. The current `robot` mode is ring modulation, not pitch correction.
6. The monitor output clamps samples to ±0.98. This is a hard sample clamp, not a look-ahead/true-peak limiter. The README's feedback warning is appropriate; the clamp must not be presented as a guarantee against acoustic feedback or unsafe levels.
7. No JS behavioral test verifies controller/worklet parameter mapping, cleanup after permission failure, or monitoring/bypass behavior.

### 3.3 Preset banks and knob maps

The X01–X08 and H01–H06 banks are read-only voice/studio profiles with fields such as input gain, gate threshold, pitch retune, EQ high-pass, compressor ratio, de-esser, character drive and output gain. These are not M55 patch records and do not match the existing `M55MODEL` patch schema.

The knob maps reuse FM-1 page names (HOME/ENV/LFO/GLO/SEQ), but their parameters and ranges are specific to the voice processor. Copying them into the Moog player would create misleading controls and false firmware parity. Keep them in the separate FM1une voice/pitch product until a dedicated shared control contract exists.

### 3.4 Sequence helpers

The supplied `Fm1Sequence` is a generic 32-step data structure with note/tie/FX-punch/retune fields. M55 Pocket already has its own patch/transport contract, 16-pattern sequencer and Moog 960 mode. The supplied struct has no clock scheduler, MIDI event ownership or M55 patch integration. Do not replace or merge the current M55 transport with it.

## 4. What is carried forward into M55 Pocket

Only general engineering requirements are adopted; no FM1une source or voice preset is copied:
- Preserve the existing M55 audio startup invariant: create/resume AudioContext synchronously inside the initiating gesture before awaiting module loading.
- Add explicit feature detection for AudioContext and AudioWorklet, and ensure failures do not leave a half-initialized engine marked ready.
- Test missing-WebMIDI behavior independently from local browser audio.
- Add cleanup/retry tests for worklet/module initialization failures.
- Treat microphone capture as an optional, separately permissioned capability; the M55 synthesizer must not require `getUserMedia()`.
- Keep FM1une pitch correction and voice presets in their own module/repository boundary unless a separate integration design is approved.

These requirements align with the already approved M55 parity plan; they do not justify importing the voice-processing DSP into the Moog engine.

## 5. Licensing and provenance

The ZIP has no license or attribution manifest. The fact that it was supplied by the user does not establish third-party rights for redistribution. No files from the ZIP are copied into production source. Before publishing or merging the FM1une implementation, record authorship and licenses for its source, preset names/data, any referenced algorithms and assets.

## 6. Decision

**Do not transplant the pack into the M55 Pocket synthesizer repository.** It is a useful, partially validated FM1une voice/pitch prototype, but it is not functionally equivalent to the Moog System 55 engine. Keep it as a separate project input. Continue the approved M55 plan using the transferable iOS startup, capability detection and test requirements above.
