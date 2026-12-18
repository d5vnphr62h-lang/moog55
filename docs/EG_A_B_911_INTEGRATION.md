# Issue #46 — EG-A / EG-B architecture, 911 integration and patch-graph contract

Status (2026-12-18): the dual EG-A/EG-B production slice and C 904A module API are implemented on draft PR #50. The browser has a first-pass 12+4 preset bank/save flow. Full EG editor pages, user-editable patchbay, firmware internal-memory adapter and physical FM-1 validation remain outstanding.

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

### FM-1 interaction model — partially implemented

The small landscape FM-1 display and physical controls remain the primary interaction constraint. A user should be able to:
- select a source module and one of its outputs;
- select a compatible destination module and input;
- create/confirm the cable;
- adjust modulation depth/attenuation and polarity where supported;
- inspect, select and remove an existing cable;
- audition the result immediately and undo/cancel an edit.

The detailed cable-edit interaction still needs implementation and verification against the actual FM-1 control map. The current web UI's SAVE/PRESETS flow is separate from patch-cable editing. A browser/touch interface may provide an additional way to perform the same graph operations, but must edit the same graph model. The 27 piano keys remain playable keys and must not be repurposed as patch-menu controls.

### Persistence and safe editing

Editing begins in a working copy. The browser UI now starts in the M55 INIT working buffer; the first Save flow requires explicit selection of slots 13–16, and overwriting an occupied user slot requires confirmation. Factory slots 1–12 are protected. This browser implementation currently persists to localStorage only; the FM-1 internal-memory adapter is not implemented. Patch data uses versioned schema validation with schema-1 backward compatibility.

## Patch-count and preservation policy — hard limit

The runtime preset bank contains exactly **16 slots**:
- **Slots 1–12: factory patches.** These are fixed and protected against overwrite.
- **Slots 13–16: user patches.** These are writable only through an explicit Save operation with target selection and overwrite confirmation.

The repository currently contains 13 patch JSON files. Preserve all 13 source files and their history. The 12 numbered musical patches (Lucky Man through Tangerine/Schulze) form the protected factory bank. **M55 INIT is the startup/working-buffer template, not a thirteenth factory preset and not a pre-filled user slot.** This keeps the initial sound available without consuming one of the user's four save slots.

The user may freely edit a working copy without consuming a preset slot. Saving to slots 13–16 requires explicit target selection; overwriting an existing user patch requires confirmation. Factory slots 1–12 are never writable through the normal user-save path.

Do not increase the runtime preset count beyond 16. Additional patch candidates remain documented recipes or importable assets until the user explicitly chooses to place one in a user slot. Any future increase above 16 requires a separate measured RAM/flash/UI compatibility decision and explicit approval.

## Integration requirements

1. **Partial:** the 911-inspired primitive and basic stage/retrigger tests exist; exact historical trigger behavior still needs source-level review.
2. **Done:** opt-in C production integration; legacy ADSR remains the default.
3. **Done:** independent per-voice EG-A and EG-B states and parameter sets.
4. **Done for the first slice:** EG-A is the filter contour and can drive 904A cutoff through CV; EG-B directly controls 902 gain and is exposed as EG2 for VCA CV routing.
5. **Done in C:** the 904A kernel is behind `m55_904a_init()` / `m55_904a_process()`; the AudioWorklet equivalent remains inline.
6. **Partial:** pre-wired patch data and validated routes exist; interactive user cable editing and safe graph snapshot updates remain to be built.
7. **Done at source/host-test level:** preserve the 12 factory assets plus M55 INIT template; schema-1 behavior remains default.
8. **Partial:** cable compatibility and measurable-route tests exist; graph-capacity/update-safety/UI consistency tests remain.
9. **Partial:** C and JS tests cover independent contours, amplitude response, release and parity; legato/voice-steal/route-disconnection coverage needs extension.
10. **Done for the current host engine:** fixed-capacity state and allocation-free render path; target FM-1 CPU/RAM remains unmeasured.

## Acceptance

- **Host-verified:** the production C renderer and browser AudioWorklet call two independent 911-inspired contours in opt-in dual mode; legacy ADSR patches remain on the old path. Schema 2 validates explicit EG-A and EG-B parameter sets.
- **Host-verified:** EG-A changes filter response independently from EG-B; EG-B changes VCA response independently from EG-A.
- **Host-verified:** both contours run simultaneously with independent per-voice state.
- **Not yet implemented:** user-created cable create/inspect/adjust/remove workflow on FM-1 controls.
- **Partially host-verified:** visible patch cables are checked for measurable effect; graph-editing and removal behavior still need end-to-end UI/DSP tests.
- **Not yet complete:** the display, serialized patch and DSP need one fully editable shared graph workflow.
- **Implemented in webplayer:** 12 protected factory slots, four user-save slots and separate M55 INIT working template. Hardware internal-memory persistence and physical verification remain pending.
- No exact-hardware or physical hardware-validation claim without measurement.

## Explicitly out of scope for issue #46

904B, 914, 911A, EG-C, unrestricted modular feedback, physical firmware flashing and hardware validation. These may be addressed in later issues after the graph contract is established.
