# Issue #46 — EG-A / EG-B architecture, 911 integration and patch-graph contract

Status: implementation contract and design checkpoint. This document does not claim that the C render path or user patching UI has already been implemented.

## Functional envelope roles

EG-A is the independent per-voice **filter contour**. Its primary route is to the 904A low-pass filter cutoff CV. EG-B is the independent per-voice **amplitude contour**. Its primary route is to the 902 VCA gain CV. The A/B names describe destination roles, not historical Moog 911 numbering.

For an adapted reconstruction of *Expressive Lead #1*, the historical 911 connected to the 902 VCA maps to EG-B; the historical 911 connected to 904A cutoff maps to EG-A. A third 911 delayed by a 911A for a separate modulation/vibrato path is a future EG-C concept and is not included in issue #46.

Each contour owns independent parameters and runtime state. No shared mutable envelope state is permitted between EG-A and EG-B.

## 911 contour and event contract

Each contour exposes four independent controls:
- T1: initial rise.
- T2: initial decay from peak.
- Esus: sustain level.
- T3: final decay.

The 911 primitive must model its own trigger and contour behavior. Do not define MIDI Note Off as universally identical to an electrical trigger-end event. The MIDI/host adapter translates Note On, Note Off, legato, retrigger and panic into explicit engine gate/trigger events. Historical trigger polarity and timing must be checked against the original documentation before any claim of hardware-exact behavior.

The C production renderer and browser AudioWorklet now call `m55_911_process()` twice per voice when `env_model/envModel == 1` (dual mode). The legacy ADSR remains the default for schema-1 and existing patches. The primitive remains 911-inspired: its linear segments and optional digital delay are not claims of historical circuit accuracy. The C and JS regression suites now cover independent contour parameters, audible EG-B amplitude response, filter routing and release-to-idle.

## Patch graph: factory wiring and user-created cables

The architecture must support both:
1. **Pre-wired patches** whose module connections are loaded from patch data.
2. **User patching**, where the player can add, remove and adjust connections between compatible module outputs and inputs while editing a sound.

A patch is data, not a hard-coded screen drawing. One validated patch-graph representation must drive the DSP routing, the visible cable diagram and patch serialization. A cable shown on the FM-1 display must correspond to a real, testable signal route in the engine; decorative or non-functional cables are not acceptable.

### Connection model

Represent each connection with explicit source module/output, destination module/input, signal type, amount/attenuation and polarity/scale where relevant. Validate compatibility between AUDIO, CV, GATE and TRIGGER ports. Reject invalid endpoints, unsupported signal conversions, duplicate routes where disallowed, capacity overflow and unsafe feedback cycles. Feedback should be permitted only through explicitly designed and bounded feedback paths; do not allow arbitrary graph cycles.

The graph must be bounded for real-time firmware. Use fixed-capacity storage and a documented maximum cable count; validate or compile edits outside the audio callback. The render callback must perform bounded, allocation-free routing. Apply graph changes through a safe snapshot/version handoff rather than blocking locks or partially-mutated live state.

### FM-1 interaction model — design requirement, not yet implemented

The small landscape FM-1 display and physical controls remain the primary interaction constraint. A user should be able to:
- select a source module and one of its outputs;
- select a compatible destination module and input;
- create/confirm the cable;
- adjust modulation depth/attenuation and polarity where supported;
- inspect, select and remove an existing cable;
- audition the result immediately and undo/cancel an edit.

The encoder/button interaction sequence must be specified against the actual FM-1 control map before implementation. A browser/touch interface may provide an additional way to perform the same operations, but must edit the same graph model. The 27 piano keys remain playable keys and must not be repurposed as patch-menu controls.

### Persistence and safe editing

Editing begins in a working copy. Loading or changing a patch must not silently overwrite a factory patch. Saving a user patch requires an explicit target slot and confirmation. Factory patches must remain protected from accidental overwrite. Patch data needs a versioned schema and backward-compatible loading/migration for existing patches.

## Patch-count and preservation policy — hard limit

The runtime preset bank contains exactly **16 slots**:
- **Slots 1–12: factory patches.** These are fixed and protected against overwrite.
- **Slots 13–16: user patches.** These are writable only through an explicit Save operation with target selection and overwrite confirmation.

The repository currently contains 13 patch JSON files. Preserve all 13 source files and their history. The 12 numbered musical patches (Lucky Man through Tangerine/Schulze) form the protected factory bank. **M55 INIT is the startup/working-buffer template, not a thirteenth factory preset and not a pre-filled user slot.** This keeps the initial sound available without consuming one of the user's four save slots.

The user may freely edit a working copy without consuming a preset slot. Saving to slots 13–16 requires explicit target selection; overwriting an existing user patch requires confirmation. Factory slots 1–12 are never writable through the normal user-save path.

Do not increase the runtime preset count beyond 16. Additional patch candidates remain documented recipes or importable assets until the user explicitly chooses to place one in a user slot. Any future increase above 16 requires a separate measured RAM/flash/UI compatibility decision and explicit approval.

## Integration requirements

1. Review and test the standalone 911 primitive, including trigger-end behavior during T1, T2 and sustain.
2. Integrate the primitive into the C render path with backward-compatible defaults.
3. Add independent per-voice EG-A and EG-B states and parameter sets.
4. Route EG-A → 904A cutoff CV and EG-B → 902 gain CV independently.
5. Give 904A an explicit module interface while preserving the current filter kernel and legacy defaults.
6. Make pre-wired and user-edited connections use the same validated patch-graph representation.
7. Preserve the existing 13 patches and their audible behavior unless a patch explicitly opts into new behavior.
8. Add tests for cable compatibility, graph capacity, invalid connections, graph update safety, actual route effect, and graph/UI/DSP consistency.
9. Extend C regression and JS/C parity tests for simultaneous contours, retrigger, legato, voice stealing, release and route disconnection.
10. Keep the real-time render callback allocation-free, bounded and free of blocking locks.

## Acceptance

- The production C renderer and browser AudioWorklet demonstrably call the 911 primitive in opt-in dual mode; legacy ADSR patches remain on the old path. Schema 2 validates explicit EG-A and EG-B parameter sets.
- EG-A affects filter response without altering EG-B amplitude behavior.
- EG-B affects VCA response without altering EG-A filter behavior.
- Both contours run simultaneously and independently per voice.
- A user can create, inspect, adjust and remove compatible module connections using the FM-1 controls.
- A user cable changes the sound measurably; removing it removes only that route's modulation.
- The display, serialized patch and DSP all describe the same graph.
- The 12 factory patches remain loadable and regression-tested; the M55 INIT source remains the startup template; four user-save slots are reserved; total runtime presets never exceed 16.
- No exact-hardware or physical hardware-validation claim without measurement.

## Explicitly out of scope for issue #46

904B, 914, 911A, EG-C, unrestricted modular feedback, physical firmware flashing and hardware validation. These may be addressed in later issues after the graph contract is established.
