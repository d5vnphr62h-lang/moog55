# M55 Pocket — FM-1 Control-Surface Utilization Plan
Date: 2026-12-29
Status: SOURCE AUDIT + FIRST NAVIGATION SLICE IMPLEMENTED — exact-head host and target compile/package passed
Base: `fix/m55-dual-nor-compat-2026-12-29` at `a0aba87f518f56357d71974316302e874c307f0f`

## 1. Purpose

The full 240x240 display is now confirmed by the owner on physical hardware. That resolves the display-area issue, but it does not establish that the FM-1 control surface is fully used. This side branch takes Gemini's `FM1_Physical_Layout_Gemini_Brief.html` (2026-12-15) as the hardware and interaction baseline and audits the current M55 firmware against it.

The objective is not to add more controls or turn the TFT into a generic website. It is to give every existing physical control a stable, meaningful, visible role in the M55 System 55 instrument while preserving the current DSP, patch data, factory protection, and input ownership contracts.

## 2. Immutable physical contract (Gemini baseline + owner hardware photo)

- 1 MASTER potentiometer.
- 7 rotary encoders: SELECT, PRESET, ALGORITHM, K1, K2, K3, K4.
- 14 buttons: OCT-, OCT+, FX, SEL, ENV, LFO, EDIT, GLO, HOME, SAVE, ARP, SEQ, PLAY, REC.
- 27 musical keys: F3–G5 (MIDI 53–79 before octave shift).
- 1 square 240x240 TFT.
- Physical labels and positions do not change. MASTER remains distinct from the seven encoders. OCT-/OCT+ remain separate from the twelve function buttons.

The latest owner photo confirms full TFT use on this build. It does not by itself prove every control's function.

## 3. Source-audited current behavior

Reviewed `firmware/app/app.c`, `firmware/app/app.h`, `firmware/app/fm1.toml`, and `firmware/app/tests/basic.txt` at the base SHA above.

| Control | Current source behavior | Utilization finding |
|---|---|---|
| MASTER | Platform master gain is applied in the render path; panel value is also emitted as 14-bit CC7/CC39 on the panel MIDI channel. | Meaningful; retain as master level. |
| PRESET | Selects factory/user preset; SAVE mode uses it to choose a user slot. | Meaningful; retain. |
| SELECT | Used for ARP octave range, pattern step selection, and 960 stage selection. Outside those modes it is not consumed by the ordinary patch/edit view. | Underused in normal instrument navigation. |
| ALGORITHM | Used for ARP mode, pattern selection, and 960 row selection. Outside those modes it is not consumed by the ordinary patch/edit view. | Underused in normal instrument navigation. |
| K1–K4 | Edit the four displayed parameters only while EDIT is enabled; also drive ARP/SEQ/960 contexts. While locked, ordinary edit detents are drained. | Deliberately gated by EDIT; preserve the lock, but make the active context and parameter availability clearer. |
| FX / ENV / LFO / GLO | Jump to their associated edit pages; FX toggles FX/Reverb, ENV switches EG-A/EG-B. | Meaningful; improve page feedback only. |
| SEL | Advances the current edit page, or changes the relevant ARP/SEQ settings page. | Meaningful; preserve existing behavior for compatibility. |
| EDIT | Enables/disables parameter editing; HOME-to-EDIT opens the selected module. | Safety/lock contract; preserve. |
| HOME | Toggles patch overview and module view; does not load INIT. | Meaningful; preserve. |
| SAVE | Enters the protected user-slot save/confirm flow, including timeout. | Meaningful; preserve. |
| ARP / SEQ / PLAY / REC | ARP start/stop and latch; SEQ mode/record; PLAY starts/stops sequencer or performs panic/release outside sequencer mode. REC is context-dependent. | Functional but context-sensitive; TFT must state the current action/state. |
| OCT-/OCT+ | Transposes physical keys while maintaining held-note ownership. | Meaningful; preserve. |
| 27 keys | Generate per-key note ownership and MIDI output. | Meaningful; preserve exact F3–G5 mapping. |

### Specific underutilization visible in source

1. SELECT and ALGORITHM have no ordinary performance/edit-view role; their reads are confined to ARP/SEQ/960 handlers.
2. K1–K4 are intentionally inactive while EDIT is locked. That protection must not be bypassed. The UI should make the lock state and current soft-parameter assignments unmistakable.
3. Several pages expose fewer than four implemented parameters (e.g. VCF, Reverb, 952). Empty encoder slots must not be given fictitious DSP controls. Only parameters with real engine support and tests may be assigned.
4. Context-sensitive REC and PLAY behavior can surprise the operator unless the TFT shows the exact active mode and action.
5. The HOME overview is a module list, but normal navigation is still largely button/page-driven rather than using the two navigation encoders.

## 4. Proposed navigation model for review

Initial implementation is present in `firmware/app/app.c` on this branch. Host acceptance is pending; physical validation is not claimed.

### ALGORITHM = module family / signal-path group

Use the encoder to move between these M55 families:

1. OSC
2. MIX
3. FILTER
4. ENVELOPE
5. MODULATION
6. AMPLIFIER
7. FX
8. VOICE

This is an M55 module-family selector, not a claim that the instrument is an FM-operator algorithm synth.

### SELECT = module instance within the selected family

| Family | SELECT destinations |
|---|---|
| OSC | VCO 1, VCO 2, VCO 3 |
| MIX | Mixer |
| FILTER | VCF |
| ENVELOPE | Legacy EG, EG-A, EG-B |
| MODULATION | LFO |
| AMPLIFIER | VCA |
| FX | Delay/Drive, Reverb |
| VOICE | 952 mode / voice allocation |

Changing either navigation encoder changes only the selected UI page/focus; it must not alter sound parameters, preset data, voice mode, or patch routing. Navigation remains available while EDIT is locked. K1–K4 remain protected by EDIT.

ARP, pattern SEQ, and Moog 960 keep their existing context-specific meanings for SELECT, ALGORITHM, and K1–K4. Entering and leaving those modes must not lose the normal module-family/page selection.

Existing physical buttons retain their current semantics in the first implementation. In particular, SEL remains the compatibility page-step control; HOME, EDIT, SAVE, ARP, SEQ, PLAY, REC and octave behavior are not silently reassigned.

### First implementation now present

- ALGORITHM selects the eight groups in the table above.
- SELECT selects an instance within the current group.
- Both encoders are consumed in the ordinary patch view, including when EDIT is locked.
- The TFT shows the group name, selected page, and EDIT LOCK state.
- `select_edit_page()` is now navigation-only. Selecting EG-A/EG-B no longer changes the patch model; the dual-911 model is created only when an EG parameter is actually edited.
- Existing ARP / pattern SEQ / 960 handlers retain their context-specific encoder assignments.

## 5. TFT feedback contract

The 240x240 screen should show, without relying on external documentation:

- preset number and name;
- selected family and module instance;
- EDIT LOCKED / EDIT ENABLED state;
- four K1–K4 parameter labels and current values;
- explicit unavailable/unsupported indication for any encoder without a real parameter;
- transport/ARP/SEQ/960 state and REC meaning when those contexts are active;
- existing CPU and XRUN diagnostics.

Do not display a parameter as adjustable unless its control path reaches the canonical engine/aux state and is covered by a test. Keep the four parameter cells aligned with physical K1–K4.

## 6. K1–K4 parameter inventory (source-audited)

The current UI label function and `edit_parameter()` were compared page by page. This is the actual mapping; reserved slots are intentionally not assigned invented controls.

| Page | K1 | K2 | K3 | K4 | Status |
|---|---|---|---|---|---|
| VCO 1–3 | Waveform | Base frequency | Pulse width | FM index | 4/4 implemented |
| MIX | VCO 1 level | VCO 2 level | VCO 3 level | Noise level | 4/4 implemented |
| VCF | Cutoff | Resonance | Unassigned | Unassigned | 2/4 implemented |
| Legacy EG | Attack | Decay | Sustain | Release | 4/4 implemented |
| EG-A / EG-B | Attack | Decay | Sustain | Release | 4/4 implemented; dual model materializes only on edit |
| LFO | Waveform | Rate | Pitch modulation depth | Amplitude modulation depth | 4/4 implemented |
| VCA / OUT | Response curve | Base gain | Glide | Patch master gain | 4/4 implemented |
| FX | Drive | Delay mix | Delay time | Delay feedback | 4/4 implemented |
| REVERB | Reverb mix | Decay | Unassigned | Unassigned | 2/4 implemented |
| 952 MODE | Voice mode | Priority | Retrigger rule | Unassigned | 3/4 implemented |

Notes:
- Physical MASTER remains the global output control; the VCA page's MASTER parameter is the patch-level `master_gain`, not a duplicate physical control.
- The VCF, REVERB and 952 unused positions remain visibly marked unavailable. No additional DSP feature is implied.
- The label buffer was enlarged to 12 bytes so the eight-character label `FEEDBACK` is no longer truncated to seven characters.
- Main patch view now includes compact on-screen hints for ALGORITHM/SELECT navigation and the ENV/LFO/GLO/FX shortcuts.

## 7. Additional engine capability audit — not yet exposed in the FM-1 UI

A second source pass compared the UI against `engine-c/m55_dsp.h` and `engine-c/m55_dsp.c`.

| Existing engine capability | Source evidence | Current FM-1 app exposure | Finding |
|---|---|---|---|
| Per-oscillator fine tuning | `m55_patch_t.vco_fine_cents[3]`, clamped to ±100 cents and consumed by oscillator pitch calculation | No dedicated control or displayed value | Genuine parameter not exposed |
| Noise color | `m55_noise_mode_t` supports WHITE and PINK; renderer calls `noise_sample()` using the patch field | MIX page exposes only noise level | Genuine parameter not exposed |
| Modular patch cables | `m55_patch_t.cables[]`, `cable_count`, compatibility validation via `m55_cable_compatible()`; maximum 12 | HOME shows only cable count; no cable editing path found in `app.c` | Major missing instrument workflow |
| VCF modulation | Cable destinations include `M55_DST_VCF_CUTOFF`; VCF is modulated through cable routing | VCF cutoff/resonance are editable, but cable creation/routing is not | Engine capability is difficult to access from hardware |
| VCO PWM / FM / sync modulation | Cable destinations include per-VCO PWM, linear FM and sync | Oscillator base controls exist; modulation matrix is not exposed | Engine capability is difficult to access from hardware |
| LFO / VCA modulation | Cable destinations include LFO rate and VCA gain | Base LFO and VCA controls exist; modulation routing is not exposed | Engine capability is difficult to access from hardware |

### Design consequence

The next major feature should be a **physical patch-cable editor**, not more static parameter labels. It needs a safe workflow for selecting a cable slot, choosing a source, choosing a compatible destination and signal type, adjusting amount, enabling/disabling, adding and removing connections, and seeing the current routing on the 240×240 TFT.

The editor must use `m55_cable_compatible()` as the authoritative compatibility rule and must preserve the 12-cable limit. It must never permit invalid source/destination/signal combinations or silently overwrite an existing cable. A separate host test suite should cover compatibility rejection, slot bounds, add/edit/delete, save/reload persistence, and unchanged sound/ownership when navigating.

Fine tuning and noise color should be added as explicit module subpages after the cable editor contract is settled. They are real engine parameters, but their UI placement and encoder semantics still need to be designed.

## 8. Implementation sequence

1. Add host-testable navigation state and family-to-page mapping for SELECT and ALGORITHM in the ordinary patch view.
2. Add TFT family/module focus and clear EDIT lock / K1–K4 soft labels.
3. Add tests proving navigation is non-destructive: no patch, DSP, preset, cable, voice-mode, or note-owner mutation.
4. Audit every page's four parameter slots against the actual DSP/aux implementation. Fill only genuine gaps with supported parameters; otherwise show a clear unavailable state.
5. Audit button state feedback, especially REC, PLAY, ARP, SEQ, SAVE, and EDIT.
6. Validate all 7 encoders, 14 buttons, and 27 keys with a hardware acceptance matrix on both known flash variants.

## 9. Required regression and acceptance tests

- SELECT traverses only valid module instances in the active family, including reverse direction and wrap/clamp policy.
- ALGORITHM traverses the eight defined families and selects a deterministic default page for each.
- Navigation while EDIT is locked never changes `ui_patch`, `ui_aux`, engine patch state, preset index, SAVE state, or active note ownership.
- Navigation while EDIT is enabled still does not change parameter values until K1–K4 are turned.
- K1–K4 modify only the parameter labels currently shown on the TFT.
- ARP, pattern SEQ, and 960 retain their current encoder mappings and behavior.
- Existing SEL button page cycling and HOME/EDIT/SAVE protections remain unchanged.
- Every page's soft labels match the exact parameter changed by its corresponding encoder.
- No unsupported or reserved parameter is presented as functional.
- All existing host, persistence, target-package, and static FM1Kit checks remain green on the same candidate HEAD.
- Physical verification records each control separately; screen-fit success is not a proxy for control validation.

## 10. Evidence boundary and exclusions

- **Owner-confirmed hardware evidence:** full 240x240 TFT area is visible on the photographed firmware build.
- **Source-verified:** control handling and current context restrictions described in section 3.
- **Design proposal:** family/module navigation and TFT feedback in sections 4–5.
- **Not yet proven:** physical encoder direction/detent counts, button state feedback, every key, sound parameter effect, and both flash variants on hardware.

This branch does not merge anything, flash firmware, change licenses, or alter factory patches. The first navigation slice changes app-level UI routing only; it does not change DSP algorithms. Exact-head host CI is pending and physical encoder validation remains outstanding.


## 11. Exact-head validation update — patch-editor data layer

Validated on PR #181 head `1090e12ca9bcda52f10164453f29c8c5191bf744` (2026-12-29):

- **PASS — HOST:** M55 FM-1 host validation run #1435, run ID `52595577773`. The canonical engine C regression suite, including the newly integrated cable-compatibility matrix and patch-editor transaction tests, completed successfully; the full host workflow completed successfully.
- **PASS — TARGET COMPILE/PACKAGE:** M55 FM-1 target package run #375, run ID `52595577756`. The pinned FM-1 toolchain compiled `firmware/app/build/o2/dsp_m55_patch_editor.o`; package creation and the dual-JEDEC loader gate passed.
- **Package identity:** the resulting `m55pocket.fwsc` is 617,092 bytes with SHA-256 `634f771b966565e036ea8f3351c788b14b14960bdd454ec204a5ec544c33a715`. The hash is identical to the preceding #181 target package because the editor API is not yet called by `app.c`; the object is compiled but its unreferenced functions are not linked into the final image. This is expected at this integration stage and is not evidence that the Cable View is implemented.
- **Still open:** FM1Kit static package/recovery audit for run #375 was queued when this note was written. No runtime editor integration, linked-size delta, or physical control validation is claimed.

The next UI step must use an explicit, reviewed physical-control mapping. Do not repurpose the existing ALGORITHM/SELECT navigation or EDIT protection implicitly. The data layer is now available to the app, but no cable editor view is presented to the musician yet.


## 12. First native Cable View and physical-control proposal

### Implemented in the app

The first native Cable View is now reachable through the existing navigation model:

1. Turn **ALGORITHM** to the **PATCHING** family.
2. **SELECT** enters the CABLES page and scrolls the stored cable rows.
3. The 240×240 TFT shows each stored row's slot, source, destination, signal type, amount and enabled state.
4. Empty patches display an explicit empty state. Invalid stored tuples are identified rather than silently rendered as valid connections.
5. The first slice is deliberately read-only. K1–K4 are drained on this page even when EDIT is enabled; no cable data can be modified accidentally.

The view uses `m55_patch_editor_build_cable_view()` as its source and reads only the main-loop-owned `ui_patch`. It does not inspect the audio thread's `current_patch`.

### Proposed physical control mapping for the editable Cable View

This is a proposal for the next implementation slice, not yet active firmware behavior:

| Physical control | Proposed role in Cable View | Safety rationale |
|---|---|---|
| ALGORITHM | Select PATCHING family | Preserves current global family navigation |
| SELECT | Select/scroll cable row | No patch mutation |
| EDIT | Enter/leave cable-edit mode | Reuses the existing explicit edit lock |
| K1 | Select stored slot 1–12 | Selection only; no implicit overwrite |
| K2 | Select source | Candidate list filtered by authoritative compatibility |
| K3 | Select destination | Candidate list filtered by source + signal type |
| K4 | Adjust amount | Bounded to the editor API's ±1.0 range |
| SEL | Cycle signal type AUDIO/CV/GATE/TRIGGER | Changing type must revalidate the complete tuple |
| FX | Toggle enabled state of selected cable | Contextual only while Cable View is active |
| SAVE | Existing protected user-patch save flow | No new persistence path |
| REC | Proposed add/remove action selector, followed by an explicit confirmation | Avoids destructive single-press deletion |
| HOME | Return to patch overview | Keeps the established HOME role |

Important interaction rules:
- Adding a cable must never overwrite an occupied slot or silently replace a duplicate typed tuple.
- Source/destination choices must be filtered using `m55_cable_compatible()`; invalid combinations must not be selectable.
- A newly composed cable remains a pending candidate until an explicit ADD confirmation. Removing an existing cable requires a separate REMOVE selection and confirmation.
- SAVE continues to use the existing protected user-slot flow. Cable edits must first commit into `ui_patch`; no parallel save format or direct flash writes.
- Existing ARP, SEQ and 960 mappings retain precedence while those modes are active.
- The EDIT lock remains authoritative. No K1–K4 detent may mutate a cable while locked.

### Open design choice

The proposed use of REC for ADD/REMOVE is not yet validated against the physical interaction contract. Before implementing destructive actions, inspect REC's exact normal-mode semantics and confirm that a press-and-confirm sequence is ergonomically acceptable. If not, prefer a non-destructive on-screen action selector plus a second confirmation on an existing context button. Do not introduce long-press semantics unless the panel API exposes reliable press duration.

### Evidence boundary

- **Source-implemented:** Cable View rendering and read-only row navigation.
- **Host/target validation:** pending on the new exact head.
- **Proposal only:** K1–K4 cable editing, SEL signal selection, FX enable toggle, REC add/remove confirmation.
- **Not claimed:** physical hardware operation, touch interaction, or persistence of edits from the new view.
