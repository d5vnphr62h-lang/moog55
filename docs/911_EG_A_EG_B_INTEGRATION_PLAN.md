# 911 EG-A / EG-B integration plan

**Status (2026-12-18):** the first production slice is implemented on draft PR #50. The C renderer and browser AudioWorklet have opt-in independent EG-A / EG-B contours per voice; schema-1 patches remain on the legacy ADSR path. The C 904A filter is extracted behind a module API and used by the production renderer. The 12+4 browser preset bank is implemented at first-pass level. No physical FM-1 validation or firmware flash has taken place.

## 1. Verified implementation

### Envelope engine
- `engine-c/modules/m55_911.c/.h` implements a caller-owned, allocation-free 911-inspired contour state.
- The production C renderer calls the primitive twice per voice when `env_model == M55_ENV_MODEL_911_DUAL`.
- `web/m55-worklet.js` contains the matching JavaScript contour implementation and calls two independent states per voice when `envModel === 1`.
- EG-A is the independent filter contour. It is exposed as `M55_SRC_EG1_OUT` / `EG1` and can modulate the 904A cutoff through a CV cable.
- EG-B is the independent amplitude contour and directly controls the 902 gain in dual mode. It is exposed as `M55_SRC_EG2_OUT` / `EG2`; the cable validator restricts this source to the VCA CV destination.
- Each voice owns separate EG-A and EG-B state. The legacy ADSR remains the default; old schema-1 patches are not silently reinterpreted.
- Schema 2 uses numeric `envModel: 1` and requires separate `egA` and `egB` parameter objects. Each object carries delay (digital extension), attack, decay, sustain and release values.
- The contour is described as **911-inspired**, not circuit-exact. The optional digital delay and trigger-edge retrigger behavior are implementation extensions; historical transfer curves and trigger polarity are not claimed to be reproduced exactly.

### 904A filter
- `engine-c/modules/m55_904a.h` defines `m55_904a_state_t`.
- `engine-c/modules/m55_904a.c` provides `m55_904a_init()` and `m55_904a_process()`.
- The production C renderer calls `m55_904a_process()`; the filter state is owned per voice.
- The browser AudioWorklet still has its equivalent ladder implementation inline. C/JS parity and filter regression tests are part of the host suite.
- This remains a 904A-like four-pole resonant low-pass implementation, not a complete transistor-level circuit simulation.

### Patch bank
- The source assets contain 12 musical factory patches plus the M55 INIT template (13 JSON assets total).
- Runtime allocation is 16 slots: 1–12 protected factory, 13–16 user-save.
- M55 INIT is the startup/working-buffer template; it is not a factory slot or a user slot.
- The webplayer's first Save flow uses SAVE to enter save mode, PRESETS to select slots 13–16, and SAVE again to store. Occupied user slots require overwrite confirmation.
- Current persistence is browser `localStorage` only. It does **not** yet write to FM-1 internal hardware memory.

## 2. Envelope roles and historical terminology

EG-A and EG-B are logical engine roles based on destination, not historical Moog module serial numbers:
- **EG-A:** filter contour; primary destination is 904A cutoff CV.
- **EG-B:** amplitude contour; primary destination is 902 VCA gain.

For an adapted reconstruction of *Expressive Lead #1*, the historical 911 connected to the 902 VCA maps to EG-B, while the historical 911 connected to 904A cutoff maps to EG-A. A third 911 delayed by a 911A for a separate modulation/vibrato path is a future EG-C concept and is not included here.

The 1965 R. A. Moog Model 911 specification describes T1, T2, Esus and T3:
- closing the trigger switch starts the rise (T1);
- at the peak, the contour falls toward sustain (T2 / Esus);
- the output remains at Esus while the switch remains closed;
- opening the switch starts the final decay (T3).

Reference: [R. A. Moog, Model 911 Envelope Control Voltage Generator specifications (10/65)](https://modularsynthesis.com/moog/911/911%20Envelope%20Generator%20specifications.pdf).

The original specification does not define a separate delay parameter or a complete numeric transfer curve. Do not claim exact circuit behavior. The MIDI/host adapter must translate Note On, Note Off, legato, retrigger and panic into explicit engine gate/trigger events; MIDI Note Off is not universally identical to an electrical trigger-end event.

## 3. Compatibility and serialization

- Schema 1 selects legacy ADSR and remains loadable without rewriting source data.
- Schema 2 explicitly selects dual 911-inspired mode with `envModel: 1`, `egA` and `egB`.
- Invalid or out-of-range schema-2 contour values must fail validation or be safely clamped at the engine boundary.
- A schema-1 patch must keep its previous sound unless the user explicitly edits and saves a schema-2 patch.
- Preserve all 12 factory patches and the separate M55 INIT working template.

## 4. Real-time and event behavior

- No heap allocation, blocking locks, I/O or unbounded loops in the render callback.
- Each contour owns its parameters and runtime state; no shared mutable state between EG-A and EG-B.
- The 911 primitive handles its own gate and trigger semantics. Do not hard-code a universal MIDI Note Off = electrical trigger-end rule.
- Note-off during delay, retrigger, legato, voice stealing, STOP and PANIC must leave no stuck note or stale contour state.
- A voice reassignment must reset/retrigger the contour deterministically and avoid clicks caused by accidental state reuse.
- Patch changes are applied through the bounded patch queue; no allocation is performed in the render loop.

## 5. Verified tests and remaining acceptance tests

Current host validation includes:
- C production-render regression for independent EG-A / EG-B settings.
- JavaScript AudioWorklet regression for independent contour parameters and audible EG-B amplitude response.
- 911 contour stage, retrigger and delay-cancellation tests.
- 904A filter stability and C/JS parity tests.
- Legacy patch validation and audible cable-effect tests.
- Sanitizers, C++17 header compatibility and FM-1 MIDI integration tests.

Still required:
1. Dedicated automated tests for browser SAVE mode, slot selection, overwrite confirmation, cancellation and storage failure.
2. A firmware storage adapter for the FM-1's internal memory; no SD-card dependency.
3. Distinct EG-A / EG-B parameter pages and clear module endpoints on the 240×240 FM-1 interface.
4. Full user patch-graph editing: create, remove, adjust, inspect, audition and undo compatible cables.
5. Physical FM-1 testing for control mapping, persistence, audio and performance before making hardware claims.

## 6. Next implementation order

1. Complete automated browser tests for the 12+4 bank and Save flow.
2. Add independent EG-A / EG-B editor pages and show the actual engine routes.
3. Complete the typed, editable patch graph shared by DSP, UI and serialization.
4. Adapt System 55 patch templates only when each required module/path is represented by real DSP connections.
5. Add 904B as a separate HPF path; do not model it as another 904A or simply cascade it without an explicit topology.
6. Consider 914 fixed filter-bank and 911A delay only after their signal models and resource costs are defined.
7. Test on real FM-1 hardware only after a separately authorized firmware build/flash stage.

**Safety boundary:** no firmware has been flashed and no physical FM-1 behavior is claimed by this PR.
