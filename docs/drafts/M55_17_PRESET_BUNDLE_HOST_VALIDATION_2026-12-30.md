# M55 17-preset bundle — host validation report

**Date:** 2026-12-30  
**Scope:** isolated bundle fixtures and JavaScript AudioWorklet renderer  
**Status:** host validation passed; native C migration and firmware persistence remain unproven.

## Source and isolation

The original source document `m55_17_presets_bundle.md` is preserved unchanged. Its 17 JSON objects were copied into the test-only fixture file:

- `tests/fixtures/m55-17-presets.json`
- Test runner: `tests/m55-17-presets.test.js`

The fixture file is not in `patches/*.json`, is not consumed by `tools/build_patches.js`, and does not change the existing WebPlayer library, factory bank, INIT buffer, or four persistent user slots.

The bundle-local indices 16–32 are identifiers only. They are not FM-1 storage object numbers or user slots.

## Host validation

The test uses the current `web/model.js` validator and `web/m55-worklet.js` renderer.

Validated in GitHub Actions:

- Run #1527 — commit `cbb94b794e4fe142b45ea229290784b859f5efd9`
- Result: **success**
- Workflow: M55 FM-1 host validation
- Run URL: https://github.com/d5vnphr62h-lang/moog55/actions/runs/52755747029

Run #1526 also passed the same dedicated preset test before the Monitor's target-math refinement.

The dedicated bundle test verifies:

1. Exactly 17 objects, with unique IDs and names.
2. All 17 pass `M55MODEL.validate()`.
3. Every object retains `origin.status = INSPIRED`.
4. Each contains 16 sequencer patterns, each with 16 steps.
5. Cable counts remain within the WebPlayer engine limit.
6. Every patch renders finite, bounded, non-silent output in the JS AudioWorklet engine.
7. Every stored patch cable measurably changes the rendered signal when removed.

The full host workflow also passed the canonical C regression suite, JS engine regressions, dual-911 parity, app-level panic and CC/INIT harnesses, FX performance benchmark, scheduler test, firmware acceptance script and USB host audio routing test.

## Correction found by testing

The first render test found `FILTER PING` silent: all three oscillator mix levels and noise mix were zero, and its only stored cable was EG → VCF. The original source document was not edited.

The isolated test fixture now adds VCO1 to the module list and sets VCO1 mix to 0.28 to provide a low-level excitation for the resonant filter. The revised fixture passes the full host validation. Its measured JS render remains quiet (RMS approximately 0.00061; peak approximately 0.00765), so its playback level still needs a deliberate listening/balance review.

This is a proposed audible-patch correction, not yet an owner-approved change to the original bundle or factory library.

## Remaining compatibility gaps

Host validation does not establish native firmware compatibility.

- The four macro target strings pass JS validation, but the native C patch structure does not currently expose an equivalent four-macro table/binding API. Macro behaviour is therefore not proven in firmware.
- Sequencer and arpeggiator metadata are validated and rendered in the JS worklet, but the complete native firmware import/transport path for these 17 objects has not been demonstrated.
- The S960-shaped data is structurally valid but remains all-zero/default; it does not contain a populated 960 sequence.
- Native C cable endpoint mapping and C-engine render equivalence for all 17 objects still need a dedicated migration/parity test.
- `FILTER PING` resonance 0.92 remains close to the engine's upper range and requires a dedicated stability/listening check on native C and hardware.
- FX behaviour and exact output parity between JS and native C have not been established for the 17 objects.

## Decision

**Do not import these 17 fixtures into the persistent FM-1 bank.** Keep them isolated until a native migrator maps supported fields, explicitly rejects or records unsupported fields, and proves C/JS render parity. Any later library integration must preserve the canonical 16 persistent-patch contract and INIT as RAM-only.
