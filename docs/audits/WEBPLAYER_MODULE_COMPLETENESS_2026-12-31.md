# WebPlayer module and feature completeness register — 2026-12-31

**Product:** M55 WebPlayer, independent browser instrument  
**Branch:** `webplayer/standalone-2026-12-31`  
**Status:** implementation inventory and release gate; not a claim that unrun tests have passed.

## 1. Evidence labels

- **Implemented — test pending:** WebPlayer code and a dedicated test exist, but the current independent workflow has not yet returned a completed run.
- **Partial:** useful WebPlayer behaviour exists, but the full module or intended graph behaviour is incomplete.
- **Not implemented:** no working WebPlayer implementation is established.
- **Informational / deferred:** may be shown as historical context, but must not be presented as a working module.
- **Browser/hardware pending:** requires real browser or physical device validation.

Firmware implementation and firmware tests are not evidence for WebPlayer status.

## 2. Module completeness

| Module / family | Current WebPlayer implementation | Status and release disposition |
|---|---|---|
| 921 / 921B oscillator paths | Three VCO paths with waveform, range, fine tuning, pulse width, FM, level and sync-related controls in the JavaScript engine. | **Partial historical reconstruction.** Keep the three implemented VCOs. Do not claim the full historical 921A driver plus six 921B bank, rear-bus distribution or complete AC/DC FM semantics. |
| 921A driver / full six-921B bank | No complete driver or six independently represented 921B instances. | **Not implemented.** Informational/deferred; no active ports or full-bank claim. |
| 903A noise | White/pink noise source and level control. | **Partial.** Keep current source, but do not claim the complete historical panel or arbitrary graph output routing. |
| 984 mixer | Four-input summing helper and inline mix path. | **Partial.** Not a fully freely patchable MIX.IN/MIX.OUT graph node. Explicit graph ports remain required. |
| 904A VCF | Four-pole low-pass kernel used in the active WebPlayer render path. | **Partial.** It is not yet an independently routed arbitrary graph node. |
| 904B HPF | No separate production WebPlayer module or proven DSP path. | **Not implemented.** Informational/deferred. |
| 914 filter bank | No complete WebPlayer module or independently testable filter bank. | **Not implemented.** Informational/deferred. |
| 911 envelopes | Legacy ADSR and EG-A/EG-B contour model and controls exist in the WebPlayer engine/model. | **Implemented in current JS scope; test pending.** Historical trigger, retrigger, delay and contour semantics must be described only to the extent covered by WebPlayer tests. |
| 911A dual trigger delay | No complete two-channel historical 911A module with independent patchable ports. | **Not implemented.** Informational/deferred. |
| 902 VCA | Gain-law helper and envelope/modulation gain path. | **Partial.** Not a complete independently patchable audio input/output graph node. |
| 995 attenuator | No complete independent WebPlayer module, ports or state. | **Not implemented.** Informational/deferred. |
| 994 multiples | No complete independent dual-multiple module or explicit fan-out panel. | **Not implemented.** Informational/deferred. |
| 960 sequential controller | Separate WebPlayer Moog 960 mode with three rows, eight stages per row, chain/skip/stop/rest semantics and timing controls. | **Implemented in WebPlayer scope; test pending.** Keep separate from Pattern Seq. This is a digital reconstruction, not analog CV output. |
| 961 trigger/interface converter | No complete module with separate audio-threshold, voltage-trigger and switch-trigger conversion behaviour. | **Not implemented.** Informational/deferred. |
| 962 sequential switch | No complete three-input switch with trigger advance/reset. | **Not implemented.** The 960 is not a substitute. |
| 992 / 993 routing panels | No complete independent routing-panel state, ports and selectable routing semantics. | **Not implemented.** Informational/deferred. |
| LFO | Waveform/rate and pitch/amplitude modulation exist. | **Partial modern LFO.** Keep current scope and ensure every displayed endpoint is backed by the WebPlayer DSP. |
| Keyboard / note control | 27-key virtual keyboard and MIDI note handling. | **Implemented in WebPlayer scope; browser test pending.** Test all 27 notes, Note On/Off, panic, ownership and mode changes. |
| 952 mono retrigger / DUO | No independently proven WebPlayer implementation of the firmware-specific 952 controller/DUO behaviour. | **Not proven / deferred.** Do not infer WebPlayer support from firmware work. |
| Output / master | Web Audio output chain with master, drive, delay, reverb and limiter. | **Implemented for browser output; browser test pending.** Still part of a fixed renderer path, not a fully free graph output node. |

## 3. Sequencers and musical features

### Pattern Seq

- 16 patterns, each with 16 stored steps.
- Six owner-approved song-linked patterns are preserved as shared patch fixtures.
- Note, gate, accent, rests, tempo, rate, swing, recording and playback controls exist in the WebPlayer implementation.
- Independent Node and browser tests are present; exact-head workflow result is pending.

### Moog 960

- Separate instrument-level sequencer mode, not a Pattern Seq preset subtype.
- Three rows × eight stages, range selection, stage modes, chain length, clock, gate, root and row-three timing.
- The WebPlayer UI defect that exposed only NORMAL, SKIP and STOP has been corrected: REST is now the fourth selectable state (stage values 0–3).
- A regression test verifies all four stage values. Runtime test execution remains pending.

### Arpeggiator

- WebPlayer modes include UP, DOWN, INCL, EXCL, RAND, ORDER and REPEAT, with octave, rate, gate, swing, tempo and latch controls.
- External MIDI clock parity is not established; do not claim it.

## 4. Audio graph and free-patching blocker

The current Cabinet View, Cable View and Patch Matrix operate on real WebPlayer model/engine endpoint maps. They reject incompatible or duplicate cables, bound cable amounts and share one patch state.

However, the current renderer still contains fixed/normalled audio paths. The current patch editor is **not** a fully free audio graph.

The approved free-patching acceptance requirement is:

1. no audio cables means no audible path to OUT;
2. explicit VCO/NOISE → MIX → VCF → VCA → OUT route produces audio;
3. direct VCO → VCA → OUT bypasses MIX/VCF;
4. removing a cable removes only its intended effect;
5. fan-in, summing, gain staging, clipping, voice/global scope and feedback/cycle rules are defined;
6. deterministic fixtures prove DSP behaviour;
7. graph compilation occurs outside the audio callback and the callback remains bounded/allocation-free;
8. all 32 factory patches are explicitly migrated and render-regression checked;
9. Cabinet and Matrix display only real DSP-backed ports and reflect the same graph.

Until those requirements pass, the free-patching feature remains **not implemented** and blocks a next-live release advertised as a fully modular/free-patching WebPlayer. Do not add hidden or normalled routes to mask missing patch connections.

## 5. Patch bank and browser storage

- 32 persistent factory records under `shared/patches/factory/`.
- INIT is separate under `shared/patches/working/13-init.json`; RAM-only, not a persistent factory slot.
- Eight browser-local user slots remain part of the WebPlayer.
- Legacy browser preset index migration is retained.
- Browser smoke test now loads all 32 factory records plus INIT and writes/reloads all eight user slots with distinct parameter markers.
- The browser storage test is present but has not yet passed a completed Playwright workflow.

Display aliases are stored in `shared/contracts/preset-aliases.json`. Alias identity and payload identity must not be conflated. The relationship between WebPlayer payloads and firmware records requires explicit comparison before claiming byte-for-byte or semantic identity.

## 6. Browser audio and MIDI

- Browser audio output uses Web Audio / AudioWorklet and the WebPlayer's own effects chain.
- Microphone and audio-file input are **not implemented** in this WebPlayer build. No `getUserMedia`, media-stream input, file decode or file-ingress path was found in the WebPlayer audio/UI implementation.
- MIDI protocol logic, 27-key mapping, profiles and output selection have WebPlayer-specific JavaScript tests.
- iOS Safari Web MIDI/WebUSB availability must be detected at runtime; do not infer support from the browser name.
- Actual iPhone/Android audio, MIDI, autoplay, touch, device selection and performance remain browser/device acceptance work.

## 7. Test coverage and current evidence

The independent runner is `sh webplayer-test.sh`. It runs:

- `tests/engine.test.js`;
- `tests/patches.test.js`;
- `tests/shared_contract.test.js`;
- `tests/cabinet.test.js`;
- `tests/transport.test.js`;
- `tests/fm1link.test.js`;
- `tests/fm1link.integration.test.js`;
- `tests/fm1link.autoselect.test.js`;
- standalone bundle generation;
- required Playwright Chromium smoke test when run in the dedicated workflow.

The browser smoke test now checks audio output/render activity, all 27 keyboard keys, Pattern Seq, Moog 960, arpeggiator, MIDI key/encoder paths, responsive portrait layout, all 32 factory patches plus INIT and save/reload of all eight user slots.

**Current evidence status:** shared patch JSON was statically checked for all 32 factory records plus INIT. IDs, bank indices, module IDs, sequencer storage, cable endpoint IDs, cable types and cable amount bounds were checked. The WebPlayer-observed port compatibility registry was checked against the engine's compatibility rules across 784 source/destination/type combinations with zero mismatches. These are static/data checks, not a substitute for running the Node and Playwright suites.

No completed GitHub Actions run has yet been returned for the latest independent WebPlayer head. Therefore the Node test suite, Chromium smoke test, browser storage tests and generated-bundle freshness are not yet claimed as passing.

## 8. Next-live disposition

### Preserve and regression-test

Three VCOs, noise, existing filter/envelope/LFO/VCA path, FX, Pattern Seq, separate Moog 960, arpeggiator, 32 factory patches, RAM-only INIT, eight browser user slots, Cabinet/Cable/Matrix and all current WebPlayer parameter controls.

### Implement before advertising as complete

Fully free audio graph, explicit audio routing through MIX/VCF/VCA/FX/OUT, migration and render-regression of all factory patches, and exact-head browser/DSP test passes.

### Keep informational/deferred

Full 921A/six-921B bank, 904B, 914, 911A, 961, 962, 992, 993, 994, 995 and any other module without independent WebPlayer DSP, ports and tests.

### Explicitly unsupported in current build

Microphone and audio-file input. External MIDI clock synchronisation unless separately proven.

This register is WebPlayer-specific. Firmware results do not close any WebPlayer gap, and WebPlayer results do not prove physical FM-1 operation.
