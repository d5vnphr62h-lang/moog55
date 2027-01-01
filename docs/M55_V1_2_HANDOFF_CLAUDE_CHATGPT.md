# M55 Architecture v1.2 — Shared Handoff Brief (Claude + ChatGPT)

**Date:** 20 December 2026  
**Repository:** `d5vnphr62h-lang/moog55`  
**Working branch:** `prototype/m55-v1-2-registry-simulator-2026-12-20`  
**Related draft PR:** #118 — isolated A+C registry and simulator prototype  
**Status:** Review and validation required. This is not an approved production implementation.

## 1. Objective

Build a faithful, usable M55 / historical Moog System 55-inspired modular architecture for the FM-1. The patch model must drive the validator, simulator, UI, presets and eventually firmware. The HOME diagram must show actual patch data and must not be a decorative, hardcoded illustration.

The first milestone is an isolated A+C simulator prototype: canonical module registry + patch validator + three reference fixtures + 240×240 renderer. Prove the model before firmware integration.

## 2. Non-negotiable project constraints

- FM-1 screen: 240×240; the physical 27-key keyboard must remain visible and usable.
- Device storage is internal memory only; do not assume an SD card.
- UI appearance: charcoal/anthracite hardware look, white labels, dark controls; no green accents.
- Preserve the original System 55 modular signal architecture and meaningful module distinctions.
- Separate historical inventory from implementation status. Use `VERIFIED`, `IMPLEMENTED`, `PLANNED`, `UNSUPPORTED` (or an explicitly documented equivalent).
- Keep simulator limits separate from measured hardware limits.
- Preserve user freedom to create and save patches. Factory patches are read-only; user patches are separate and explicitly saved. Do not silently map a large library onto limited hardware slots.
- iPhone/GarageBand integration is a later track. Do not claim iOS browser Web MIDI support without a verified bridge.
- **No merge, firmware flash, license change, factory-preset mutation, or overwrite of existing production files without explicit user approval.**
- In particular, do not overwrite `web/fm1link.js`, the existing DSP engine, production LCD/UI code, storage contracts or MIDI mappings.

## 3. Development order

Agreed sequence: **A → C → B → E → D**

- **A:** module registry, canonical patch schema and validator.
- **C:** HOME/PATCH UI and simulator driven by the canonical model.
- **B:** C99 firmware model / fixed route pool, only after A+C are validated.
- **E:** external preset library and explicit hardware-slot mapping.
- **D:** StateSync v2 after the schema stabilizes.

Current work is A+C only. Do not jump to firmware porting or StateSync changes.

## 4. PR #118 contents

Folder: `web/m55-v1-2/`

- `m55_v1_2_schema.mjs` — initial registry, route classes, coupling definitions and validator.
- `m55_v1_2_fixtures.mjs` — Classic Lead, Popcorn Study and Lucky Man Sequence Study.
- `m55_v1_2_ui_240.mjs` — isolated 240×240 HOME/PATCH canvas renderer.
- `m55_v1_2_tests.mjs` — Node built-in tests.
- `README.md` — scope, run instructions and known limitations.

This folder is standalone and is not yet wired into the production webplayer entrypoint.

## 5. Immediate review findings / known gaps

Treat the current code as a prototype, not a validated specification.

1. **Run the tests.** The previous commit added tests but did not execute them. Run:
   `node --test web/m55-v1-2/m55_v1_2_tests.mjs`
   Record Node version, exact command, output and exit status. Fix failures on the prototype branch only.
2. **Inspect fixture correctness.** Confirm every route is semantically valid, especially keyboard pitch/gate routing, envelope trigger/gate semantics and filter/VCA control.
3. **921A/921B relation.** Current registry has a preliminary driver relation only. Design an instance-level relationship for master frequency, PWM and FM; do not pretend a simple CV cable fully models the 921A.
4. **Mixer.** The prototype adds a four-input `984_MIXER` abstraction to make multi-source summing explicit. Verify whether this matches the historical module inventory and intended signal architecture. Do not silently claim it is an original System 55 module if not verified. If necessary, model a generic internal summing bus separately from a historical module.
5. **Historical inventory.** Registry is deliberately incomplete. Verify the complete 1974 Synthesizer 55 brochure inventory before calling it complete. Keep 904B, 914, 911A, 961, 962, 992, 993, 995 and other historically relevant equipment visible in the catalog with correct status.
6. **Validator robustness.** Review malformed inputs, route ID collisions, duplicate connections, domain-specific cycles, port multiplicity, aggregation, switch-route semantics, normal-route provenance, numeric bounds, payload size and parameter schemas. Current AUDIO-cycle check is conservative; CV-loop semantics are incomplete.
7. **UI correctness.** HOME currently draws abstract module-to-module lines and may omit endpoints when modules are paginated. PATCH lists port-to-port names but is not yet an interactive editor. Make sure route visualization never implies a connection that is not present in the patch. Implement layout overflow and pagination deliberately.
8. **Capability semantics.** Strict capability must distinguish module, port and feature status. Planned modules can be displayed in the simulator but must not be presented as working DSP.
9. **No production integration yet.** The renderer is not connected to the existing webplayer. First validate isolated behavior; then propose a minimal, reversible integration plan.

## 6. Three reference fixtures

- **Classic Lead:** keyboard pitch/gate → 921B oscillator → 904A filter → 902 VCA → output; 911 envelope controls amplitude.
- **Popcorn Study:** oscillator + noise → explicit summing/mixer stage → filter → VCA; short transient envelope. Original study patch, not a copied factory preset.
- **Lucky Man Sequence Study:** planned 960 sequencer supplies CV and gate; fixture may render structurally but strict-capability validation must flag the sequencer as not implemented.

Do not label these as exact historical factory patches. They are original educational/reference fixtures inspired by System 55 signal-flow concepts.

## 7. Historical architecture and signal semantics

Preserve distinct roles:
- 921 oscillator, 921A oscillator driver and 921B VCO are not interchangeable generic oscillators.
- 903A provides separate white/pink noise.
- 904A low-pass, 904B high-pass and 914 fixed filter bank are distinct.
- 902 VCA has linear/exponential response behavior.
- 911 envelope and 911A dual trigger delay are distinct.
- 960 sequencer, 961 interface and 962 sequential switch are distinct.
- 992/993 switching panels and 995 attenuators represent routing/control behavior, not merely decorative modules.

Route classes: `PATCH_CABLE`, `NORMAL_ROUTE`, `SWITCH_ROUTE`. Do not collapse their provenance. Signal domains: AUDIO, CV, GATE, TRIGGER. Distinguish linear/exponential FM, AC/DC coupling, sync trigger, gate/trigger/retrigger and attenuation. Apply domain-specific feedback rules; AUDIO feedback, CV modulation cycles and GATE/TRIGGER loops are not equivalent.

## 8. Hardware and memory guardrails

Known planning estimates (not a substitute for target measurement):
- Full 240×240 RGB565 framebuffer = 115,200 bytes; avoid allocating a full framebuffer. Prefer tiles/dirty rectangles.
- The reported free platform pool was about 116,392 bytes, leaving almost no headroom beyond one framebuffer; stack, audio queues, MIDI and DMA also need memory.
- A compact patch snapshot is expected to be small relative to audio buffers, but exact serialized size and RAM/flash costs must be measured.
- External preset catalog should not consume scarce device flash. Keep the large catalog in the webplayer/external host; store only selected factory/user patches on FM-1 within verified internal-memory limits.
- Preserve user-created patch capacity. Determine actual patch serialization size, slot count and flash wear/atomic-save behavior before fixing catalog size or hardware user-slot count.

## 9. Required outputs from Claude's independent review

Please return a concise, evidence-based review with:
- exact files/lines reviewed and commit SHA;
- tests executed, environment, commands and full pass/fail summary;
- correctness defects ranked P0/P1/P2;
- historical claims requiring source verification;
- proposed fixes limited to this isolated prototype branch;
- explicit statement whether PR #118 is safe to keep as draft.

Do not merge, flash hardware, change licenses, edit factory presets, or modify protected production files. Do not treat successful JS tests as proof of DSP parity or physical FM-1 behavior.

## 10. Required outputs from ChatGPT continuation

Continue from this shared brief and the latest branch state. First verify the branch and PR contents, then independently inspect the implementation and test results. Keep Claude's findings separate from your own until both reviews are available; reconcile disagreements with code evidence. Only then propose the next implementation increment.

**Decision authority remains with the user.** All merges, firmware flashes, license changes and production integration require explicit approval.
