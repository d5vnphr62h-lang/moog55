# System 55 Cabinet View and Patch-Cable Interaction Contract

Status: design contract / implementation plan  
Date: 2026-12-22  
Scope: M55 Pocket webplayer and future standalone FM-1 firmware  
Release status: design only; not a claim of historical, electrical, or hardware verification.

## 1. Product intent

M55 Pocket must behave as a modular instrument, not merely as a preset player with a Moog-inspired skin. The primary HOME view is a compact cabinet representation. The user can inspect modules in their cabinet context and create, inspect, change, and remove virtual patch cables. A cable is functional only when it changes the engine's signal graph.

The same logical patch graph must drive:
1. the visible cabinet and cable rendering;
2. patch validation and compatibility checks;
3. compilation to the runtime engine;
4. persistence and recall;
5. the future FM-1 firmware UI and runtime adapter.

## 2. Two distinct layout concepts

### 2.1 Historical cabinet reference

The 1974 Synthesizer 55 brochure is now the baseline for the physical layout. The lettered panel positions and module complement are recorded in [SYSTEM55_HISTORICAL_INVENTORY_1974.md](SYSTEM55_HISTORICAL_INVENTORY_1974.md). The layout records 36 instruments plus blank panel I, the separate 951 keyboard cabinet and 930 power supply. This is a brochure-backed baseline, not a claim that every panel has an implemented DSP equivalent. Each placement carries provenance:
- `verified`: directly supported by an identified primary source;
- `inferred`: a cautious reconstruction from partial evidence;
- `unverified`: plausible but not yet checked;
- `unknown`: no defensible placement claim.

Do not infer physical positions from `web/model.js MODULES`. The responsive Cabinet View now uses the lettered 1974 inventory separately from the functional signal graph. Physical panels without a runtime mapping remain informational and have no active jacks. FM-1 additions and software abstractions (pattern sequencer, arpeggiator, generic FX/output, mixer, ADSR abstraction and LFO abstraction) are shown in a separate software area.

### 2.2 Functional cabinet layout

The 240×240 LCD uses a compressed approximation: physical filter/VCA/envelope modules on the top row, oscillator/noise/sequencer modules on the middle row, and software/FM-1 additions on a separate third row. The larger browser Cabinet View shows the full lettered 1974 layout. Neither view implies that every historical panel is implemented in DSP.

## 3. Module and port model

Each module instance has a stable module ID and a set of named ports. Each port declares:
- direction: `input` or `output`;
- signal domain: `AUDIO`, `CV`, `GATE`, or `TRIGGER`;
- channel/width where relevant;
- supported range and units where established;
- provenance and verification status;
- runtime mapping, if implemented.

Port labels and signal domains must not be inferred solely from a module's visual name. A port without a verified runtime mapping may be shown as informational but cannot be compiled into an active patch.

## 4. Virtual patch-cable interaction

The user must be able to:
- start a cable from an output jack;
- see a cable-following interaction state while choosing a destination;
- connect to a compatible input jack;
- cancel an in-progress cable;
- select and inspect an existing cable;
- change a supported cable amount/attenuation;
- remove a cable;
- see incompatible destinations rejected with a clear reason;
- save and recall the edited patch.

The webplayer may provide pointer/touch interaction on the larger cabinet view and an encoder/button workflow on the FM-1. The 240×240 display may use a simplified cable-routing view and focused port selection; it must not require pixel-precise touchscreen interaction.

No cable may be created by guessing an arbitrary source/destination pair. Candidate endpoints must come from the declared port registry and pass validation.

## 5. Signal semantics and engine contract

The canonical patch graph is the source of truth. A successful edit follows this sequence:

1. Build a candidate graph edit without mutating the active graph.
2. Validate endpoint existence, direction, signal-domain compatibility, cardinality, duplicate policy, cable-count limits, and cycle/feedback policy.
3. Validate that every accepted connection has a runtime mapping or an explicitly supported engine route.
4. Compile the candidate graph to a bounded runtime patch representation.
5. Apply the compiled patch atomically at a safe audio boundary.
6. Update the UI only after the engine accepts the new patch.
7. Preserve the previous working graph if validation or compilation fails.

Audio, CV, Gate, and Trigger are separate signal domains. Visual cable styling must consistently communicate those domains, but color alone must not be the only indication.

Feedback loops, multiple connections to a destination, summing behavior, attenuation, and control-rate/audio-rate conversion must be explicit engine policies. Do not silently assume unrestricted modular routing where the runtime engine is a fixed signal chain or has bounded cable slots.

## 6. Webplayer implementation phases

### W1 — Cabinet view foundation (initial implementation)
- [x] Define physical layout data separately from the signal graph.
- [x] Display the 1974 lettered module/panel positions in the browser Cabinet View.
- [x] Keep panels without a DSP mapping visible but informational, with no active jacks.
- [x] Display FM-1/software additions in a separate area.
- [x] Provide a compact three-row cabinet approximation on the 240×240 LCD.
- [ ] Verify the visual proportions and touch targets on actual FM-1/browser hardware.

### W2 — Interactive cable editing
- Touch/pointer start-output / finish-input interaction.
- Cancel, select, inspect, and remove cables.
- Compatibility feedback and port labels.
- Keyboard/accessible alternative for browser testing.

### W3 — Runtime-backed patch edits
- Route all edits through candidate graph validation and compilation.
- Apply accepted edits to the live engine.
- Add tests proving a displayed cable changes the engine route, and rejected cables do not alter active audio state.
- Ensure SAVE/recall round-trips the graph.

### W4 — FM-1 control workflow
- Implement logical actions (select module, select port, connect, cancel, remove) independently of physical control IDs.
- Bind those actions to FM-1 SELECT / ALGORITHM / EDIT buttons or encoders only after the stock V16 behavior and mapping are documented and verified; do not assume their semantics.
- Never repurpose the 27 piano keys; all remain musical Note On/Off input.
- Show a clear connection state on the LCD.
- Support cancellation and RESYNC after reconnect.

## 7. Firmware porting requirements

The standalone firmware must reuse the same logical graph semantics and validation rules, but not browser-specific code. Use:
- fixed-capacity arrays and bounded identifiers;
- no heap allocation in the audio callback;
- a candidate/active patch double-buffer or equivalent atomic handoff;
- deterministic validation and compilation;
- explicit memory, CPU, cable-count, voice-count, and event-queue budgets;
- a small-screen renderer that shares module/port identity with the webplayer.

The firmware must boot and play without a phone, browser, network, or SD card. The 27 physical keys remain Note On/Off musical input at all times. No stock firmware mapping changes are authorized by this document.

## 8. Acceptance criteria

A release candidate is not accepted until:
- historical positions are sourced or visibly marked provisional;
- every visible patch cable corresponds to a real engine connection;
- every active engine connection is represented in the patch graph;
- incompatible or unmapped ports cannot be compiled;
- add/remove/edit operations are covered by automated tests;
- failed edits leave the active sound and graph unchanged;
- save/recall preserves cable identity and values;
- browser pointer/touch and FM-1 encoder workflows are both exercised;
- C/C++ target builds and memory/CPU budgets are measured before any hardware flash;
- no claim of hardware operation is made without a real hardware test.

## 9. Current implementation observations (baseline)

Current implementation observations:
- `web/cabinet-layout.js` records the lettered physical layout from the 1974 brochure, separately from the runtime module registry.
- `web/cabinet.js` renders the historical panels and exposes active jacks only for explicitly mapped engine modules. Software/FM-1 extensions are shown separately.
- `web/lcd.js` places mapped modules in a compressed three-row cabinet approximation and draws the same validated runtime connections.
- `web/model.js` continues to own signal types, port maps, cable helpers, `toEngine()`, and `connections()`; its functional coordinates are not used as historical evidence.
- Existing DSP and module contracts have differing levels of implementation and verification. The graph editor must not imply that every physical panel or port is implemented in the runtime.

## 10. Safety and release boundaries

This is an architectural design contract. It does not authorize:
- merging this draft architecture PR;
- integrating provisional modules into production DSP;
- changing stock FM-1 firmware, MIDI mappings, factory presets, or storage contracts;
- flashing hardware;
- changing licenses.

All implementation work must remain on isolated branches/PRs until reviewed and explicitly approved.
