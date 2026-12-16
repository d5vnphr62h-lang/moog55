# Review: Gemini M55 Pocket FM-1 proposal

Date: 2026-12-17  
Source reviewed: user-supplied HTML proposal (single-file browser mockup).

## Executive assessment

The proposal contains useful module inventory, parameter ideas and an initial attempt at independent module state. It is not an acceptable FM-1 interface implementation and it is not yet a working System 55 audio graph. It should be treated as a concept sketch, not merged into the M55 Pocket application or used as a firmware baseline.

The primary product requirement remains: reproduce the recognisable M-VAVE FM-1 hardware panel and its interaction model. The display is a compact 240x240 LCD within the FM-1 chassis; the real eight encoders have distinct roles (MASTER, SELECT, PRESETS, ALGORITHM, KNOB1-4); the hardware buttons and 27-key F3-G5 keybed retain their actual mapping. Do not replace this with a generic responsive dashboard containing recreated buttons and a separate keyboard.

## Critical defect explaining silent / failing audio

Inside `applyPatchGraphToAudio()`, in the `banked921bNodes.forEach((node) => ...)` callback, the code uses:

```js
osc.type = waveEnumToOscType(m.wave);
```

There is no `osc` variable in that scope. The node owns the oscillator, so this line must at minimum refer to `node.osc.type`. As written, the first update throws a ReferenceError and aborts the remainder of the audio graph update. This is a direct runtime defect, not merely an audio-level or browser-permission issue.

Other runtime and functional issues:
- The code has no visible error handling around AudioContext creation/resume or graph updates. A rejected `resume()` or thrown graph error leaves the UI claiming audio is active.
- The initial 921B cables feed the CP3A destination, but the code only creates a fixed serial Web Audio chain. Cable edits are interpreted by hard-coded conditionals rather than by compiling arbitrary graph edges.
- `hasAudioCableToMix` is a broad boolean gate; it does not create actual source-to-destination connections or preserve per-edge signal flow.
- The 921A pitch bus is treated as a global pitch offset for all 921B oscillators; the graph does not actually route the 921A output bus to selected 921B inputs.
- The 911 instances are not five independent contour generators in the audio path. Their levels are assigned immediately to `Esus` or zero; T1/T2/T3 stages are not run as an envelope state machine.
- The five 902 instances are mostly parameter records. Only two global GainNodes (`vca1Gain`, `vca2Gain`) are in the audio chain. The individual 902 instances are not independently patchable VCAs.
- The 904A/904B/914 chain is a set of generic BiquadFilterNodes. It is useful as a placeholder, not a faithful 904A ladder, 904B or 914 implementation.
- The 960 timer uses `setInterval`, not an audio-clock/frame-scheduled sequencer. It advances `stageIdx` before the LCD reads it, creating potential display/state ambiguity. Stop/skip logic and output routing need a proper transport model.
- Many selectable source/destination jacks are not implemented in the audio evaluator. A cable can be added to a UI list without affecting sound.
- The displayed 1974 inventory and quantities are useful, but the catalogue and live DSP do not yet agree on which modules and ports actually exist.

## Useful ideas to retain

1. **Explicit inventory and instance IDs.** Keep independent 921B-1..6, EG-1..5 and VCA-1..5 records. A user must be able to edit each instance independently.
2. **911 contour terminology.** Retain T1, T2, Esus and T3 as the parameter vocabulary for the 911. Do not relabel it as a generic ADSR without clearly marking the approximation.
3. **Three-row, eight-stage 960 view.** The compact 3×8 presentation is a useful LCD view concept. Its clock and outputs must later be driven by the shared transport and graph.
4. **Module-focused LCD page.** A focused module inspector is appropriate for the small FM-1 display, provided navigation is through the real controls and it fits the 240×240 LCD.
5. **Signal categories and attenuation.** Keep typed AUDIO/CV/GATE/TRIGGER/S-TRIGGER ports, signed attenuation amounts and fan-out. Validate signal type and direction before accepting a cable.
6. **Provenance labels.** Distinguish documented original System 55 modules from later additions and modern browser conveniences.
7. **Noise source modes and parameter ranges.** White/pink/random source options are useful, but the exact historical module behaviour and available outputs must be source-checked.

## Required architecture for our implementation

- Keep the existing FM-1 front-panel application as the visual and interaction baseline. Do not import the proposal's page layout.
- Use `web/module-graph.js` as the structural schema foundation, but do not claim it drives audio yet. It currently validates instances and typed edges only.
- Replace the fixed `SRC`/`DST` cable matrix in the current AudioWorklet with a graph compiler/runtime that consumes the same canonical module graph. No visual-only cables and no module names that have no DSP implementation.
- Allocate independent DSP state for each module instance outside the audio callback. The callback must process a precompiled graph without dynamic allocation, DOM access, timers or blocking operations.
- Implement a vertical end-to-end slice first: two independent 911 instances, two independent 902 instances, 995 attenuation and 994 fan-out, with tests proving that changing or disconnecting each edge changes rendered samples as expected.
- Add the remaining 911/902 instances, 921A-to-921B driver routing, filters and sequencer in testable slices. Each module must have declared ports, units, parameters, DSP implementation, graph integration, LCD mapping and automated tests.
- The same patch graph must drive sound, LCD highlighting, cable list, persistence and future firmware representation.
- Use the actual FM-1 panel mapping: MASTER, SELECT, PRESETS, ALGORITHM and KNOB1-4; preserve the 27 keys as notes, not menu controls. Do not render eight generic encoder cards.
- Audio start must report success only after AudioContext is running and the worklet/engine is ready. Surface exceptions in the UI and test a note-on/note-off path, not just button clicks.
- Keep browser AudioWorklet, RemoteFM1 `.rfm1`/AUv3 and standalone flashable firmware as separate build targets. A single-file HTML page is not evidence of firmware compatibility.

## Acceptance tests

- Starting audio produces no uncaught exception; a key press produces non-zero output samples; key release follows the envelope release; PANIC releases all voices.
- Two 911 instances can be triggered and parameterised independently.
- Two 902 instances process different audio routes independently.
- A 995 amount change changes the routed signal level, including negative polarity if supported by the documented hardware model.
- A 994 output can fan one input out to multiple destinations; disconnecting one edge removes only that route.
- 921A driver CV affects only 921B oscillators actually connected to its bus.
- Every visible cable corresponds to a validated graph edge and audible/control effect.
- FM-1 LCD and physical controls operate the same selected module/edge state; the 27-key keybed remains playable.
- Automated Node tests and browser AudioWorklet smoke tests pass. Physical FM-1, iPhone and GarageBand tests are reported separately and never inferred from host CI.
