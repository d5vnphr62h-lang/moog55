# Moog Modeler 55 / M55 Pocket — project status and handover

**Snapshot date:** 24 December 2026  
**Repository:** `d5vnphr62h-lang/moog55`  
**Status:** Documentation snapshot only. No DSP, preset, webplayer or firmware code changed.

## Project identity

Moog Modeler 55 / M55 Pocket is a standalone Moog System 55-inspired instrument for the FM-1 form factor. It is not FM Tune and not the Roland S-760 sampler. Keep repository changes and presets isolated.

Core constraints:
- FM-1 layout: 27 musical piano keys and 240×240 landscape display.
- No SD-card dependency; internal storage constraints apply.
- 16 preset slots maximum, with the established reserved slots preserved.
- The graph shown in the UI must be the same patch graph executed by the engine; drawn cables must correspond to real signal connections.
- No hardware/firmware claims without a target build and physical validation.

## Current workstreams and open PR snapshot

GitHub open PRs were checked on 24 December 2026:

| PR | Scope | Status |
|---|---|---|
| #141 | Project status / handover documentation | Draft, open |
| #140 | Protect RemoteFM1's 27 musical keys from MIDI Learn | Draft, open |
| #139 | PatchGraph R-05 legacy adapter fixture parity | Draft, open |
| #137 | Gemini second-pass audit package | Draft, open |
| #134 | Patchable audio path (mixer, VCF, VCA) | Draft, open |
| #129 | Integration of PR #125 PWM parity and PR #128 DSP readiness | Draft, open |
| #128 / #125 | DSP readiness and C/JS PWM parity | Draft, open |
| #120 | M55 v1.2 A2 + strict JSON validator reconciliation | Draft, open |

Relevant heads:
- PR #140: `545346040f7331cff5449a85420f9d6fe695389b`
- PR #139: `1e333726d958c505cea507200841dcbb9d7f618b`
- PR #134: `e276c5cbb8fb263324319f86d8f306e397bc3921`
- PR #129: `b3e14778434032dc74e7657f7f670bc6166ebb93`
- PR #120: `10fe223aeea561ab89f6c2d73f10b9dc6d4b9516`

### PR #134 — patchable audio path

PR #134 remains Draft/open. Earlier host validation and Pages build evidence was reported successful for its design branch, but this snapshot does not claim a new validation of the current head. Contract decisions recorded for Option 2 include:
- G-01: `maxFanIn` defaults to 1 and `allowSumming` defaults to false.
- G-02: remove an unbounded `maxCables = Infinity` default; enforce a platform-budget limit.
- G-03: defensive validation for `options = null`.
- G-04: fixed factory-preset baseline.
- G-05: validator and patchgraph contract details.

### PR #120 — v1.2 validator reconciliation

PR #120 remains Draft/open. The recorded work includes strict JSON/engine contract validation. Earlier test evidence included 33 JS contract tests, strict C11 contract tests and a user-reported 91/91 full test run. Those historical results must not be presented as a fresh run against the current PR head.

## MIDI and FM-1 safety

- The 27 FM-1 musical keys must remain musical keys, not MIDI Learn controls.
- MIDI Learn must filter/guard the protected key range and preserve explicit source/port ownership.
- Avoid duplicate sound paths and MIDI echo loops; retain the established routing and resynchronisation requirements.
- Automatic FM-1 MIDI identification is a desired capability, but it must not override explicit manual selection or break existing controls.

## Owner constraints / change control

- No PR merges without explicit approval.
- No firmware flashing.
- No license changes without permission.
- Do not change or import presets as part of unrelated audit/documentation work.
- Keep the M55 preset bank and project-specific DSP separate from FM Tune.
- Treat host validation, CI, and physical FM-1 testing as distinct evidence classes.

## Next work

1. Continue PR #134 contract review and verify the current head, not merely earlier host-validation evidence.
2. Review PR #139 fixture parity and PR #140's 27-key MIDI Learn guard with targeted negative tests.
3. Reconcile PR #125/#128 evidence through PR #129 without merging.
4. Re-run the PR #120 contract suite against the exact current head if the environment permits.
5. Keep the webplayer release gate separate from firmware readiness and hardware validation.

**This file is a dated snapshot, not a merge, preset, release or firmware approval.**
