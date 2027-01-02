# M55 Pocket v1.05 — integrated firmware candidate audit

**Date:** 2027-01-02  
**Control Room:** [Issue #168](https://github.com/d5vnphr62h-lang/moog55/issues/168)  
**Candidate branch:** `firmware/m55-next-2027-01-02`  
**Draft PR:** [#239](https://github.com/d5vnphr62h-lang/moog55/pull/239)  
**Candidate code head at first exact-head validation:** `a96408128fcf8ab11deebd68a3d0035c5bb05ccf`

## Decision and scope

The candidate is built from the 35-factory-patch firmware line (PR #229), then ports the approved HOME BLE pairing and Pattern BPM UX changes from PRs #223 and #231. The test-only Patch Matrix renderer coverage from PRs #235/#236 is included. This is a draft integration candidate, not a release.

Firmware identity is set to `APP_VERSION_CODE 105` and `APP_VERSION_LABEL "v1.05"`. The previous 35-patch artifact remains identified separately as v1.03 in source and must not be relabelled as v1.05.

## Changes integrated

### Factory bank and patch framework
- 35 persistent factory patches; RAM-only INIT; eight user slots; 44 selectable entries.
- Settings bank schema v3 and its v1/v2 migration paths are retained from PR #229.
- Patch description corrections:
  - KARN EVIL 9 SEQ and TD SCHULZE SEQ now distinguish the stored FM-1 16-step pattern from separate saved Moog 960 row data.
  - DISCO CIRCUIT and CHARIOTS FIRE descriptions/reconstruction notes now match their active 16-step patterns.
  - No note, gate, accent, pattern or S960 row data was changed in these description-only corrections.
- The full repository host workflow was re-enabled for the #229 factory-bank branch. The stale patch count was updated from 32 factory + INIT to 35 factory + INIT. Stale 8-step/live-play assertions were replaced with exact 16-step note/gate/accent checks.

### HOME long-press BLE pairing (ported from PR #223)
- Short HOME retains its existing HOME/patch-overview action.
- A wrap-safe, one-shot 800 ms HOME hold calls `plat_ble_enable(1)` and displays Bluetooth MIDI connection state.
- Releasing HOME after the long action does not also trigger the short action.
- `APP_BLE_AT_BOOT 1` keeps the peripheral available on normal boot.
- The implementation is peripheral-facing for phone/computer pairing; it does not enable BLE central scanning.

### Pattern BPM quick-adjust (ported from PR #231)
- ENV toggles BPM focus only in the Pattern editor.
- K1 adjusts BPM using the existing 30–300 clamp and one-unit step.
- SEL exits BPM focus without leaving the Pattern editor; K1 resumes note editing.
- Sequencer selection resets BPM focus. The Moog 960 clock-Hz path is unchanged.
- Host fixture checks that the note remains unchanged while BPM focus is active, then changes again after focus exit.

### Patch Matrix renderer coverage (ported from PRs #235/#236)
- Three dedicated VCO hard-sync render routes are covered.
- Twelve EXT1/EXT2 → VCO1/VCO2/VCO3 pitch/PWM route combinations are covered.
- The original red EXT CV test was caused by the fixture assigning its cable to the baseline patch instead of the routed patch. The fixture now assigns `b.cables[0]`; the route assertions were not weakened.
- Cable compatibility inventory keeps the distinction between compatible typed tuples and renderer-safe routes.

## Source attribution

- PR #229 / `feat/m55-factory-bank-35-2027-01-02`: 35 factory patches and schema v3.
- PR #223 / `firmware/home-ble-pairing-2027-01-02`: HOME long-press BLE peripheral pairing.
- PR #231 / `firmware/m55-sequencer-bpm-ux-2027-01-02`: contextual BPM focus.
- PR #235/#236 / `audit/m55-ext-cv-vco-route-tests-2027-01-02`: VCO hard-sync and EXT CV render tests. Original findings and fixture correction are retained in the source audit docs.

## Validation evidence

### Validated #229 base
At #229 head `a5e3acb0d0ecee3b439c69a9c029cf1a81ce6cec`:
- Complete host suite [run #53257717628](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53257717628): PASS.
- FM-1 host acceptance [run #53257720072](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53257720072): PASS.
- User-patch persistence [run #53257719966](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53257719966): PASS.
- Target package and FM1Kit static package/recovery audit [run #53257719910](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53257719910): PASS / PASS.
- Artifact ID `18448204389`; ZIP SHA-256 `11e822176a1fe09e5630335aee2c61e4e9580e5db4fab75f6c2bc815fea907e0`.
- Extracted `m55pocket.fwsc`: 617,092 bytes; SHA-256 `db6bd7b5f4a602e5c577649ce71677df318cb356106818d53665afd0704e1a28`; independently matches the embedded manifest. This is the #229 v1.03 package, not the v1.05 candidate.

### Integrated candidate — first exact-head validation
At candidate head `a96408128fcf8ab11deebd68a3d0035c5bb05ccf`:
- FM-1 host acceptance [run #53258264448](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53258264448): PASS. Log confirms 35 factory patches render, all ten song patterns pass, `firmware_version == 105`, BPM focus and bounds pass, note 43 is unchanged during BPM focus and becomes 48 after exit, and HOME long/short gesture tests pass.
- User-patch persistence [run #53258264447](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53258264447): PASS.
- Target package [run #53258264478](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53258264478): target build PASS; FM1Kit static package/recovery audit was still running at the time of this note.
- Full repository host suite [run #53258264480](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53258264480): running at the time of this note.

## Open acceptance items

1. Complete exact-head full repository host suite.
2. Complete exact-head FM1Kit static package/recovery audit.
3. Independently hash the candidate FWSC and verify its embedded manifest; record candidate artifact ID, byte size and commit.
4. Physical FM-1 acceptance remains required: USB MIDI enumeration, BLE discovery/pairing/reconnect, MIDI traffic, audio, CPU/XRUN and recovery.
5. WebPlayer BPM parity remains separate in PR #233. The firmware branch does not silently alter WebPlayer source.
6. Song Mode remains out of scope. No song melodies from commercial recordings are added.

## Governance

PR #239 remains Draft/HOLD. No PR was merged to main, no firmware was flashed, and no release/deployment or licence change was performed. Host and static package checks do not prove physical device behavior.

## Final exact-head evidence and remaining library follow-up

The integrated candidate at head `ee95a43f45050a880f8dacf57659aafcef9a5112` passed all four automated gates:
- Complete repository host suite [#53258449411](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53258449411): PASS.
- FM-1 host acceptance [#53258449406](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53258449406): PASS.
- User-patch persistence [#53258449416](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53258449416): PASS.
- PI32v2 target package + FM1Kit static package/recovery audit [#53258449402](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53258449402): PASS / PASS.

The target artifact is ID `18448709728`, ZIP SHA-256 `0040320d8846aaa04f3a567882b426c0d0dd0df6d27cd9046d6bb150a77ed7ce`. Extracted `m55pocket.fwsc` is 617,092 bytes; SHA-256 `54c518a8d0f3759f7ca7fd20954c5ee8d416ca0b36afdf3928332d44987788e6`, independently matching the embedded manifest.

### Library documentation / grouping follow-up
- The source bank audit found 36 unique JSON records, 35 factory + INIT, with unique IDs, names and indices and no numeric prefixes in display names.
- The tracked `docs/PATCH_LIBRARY.md` still has only 13 generated sections. The generator reports `36 patches OK -> web/patches.js, docs/PATCH_LIBRARY.md`, but its generated output is not committed. Regenerate and commit the complete docs and verify generated WebPlayer data before release.
- The requested three display groups are not represented in source metadata: Instrument presets → Inspired by → Actual song-based presets. Add explicit `library_group` metadata and deterministic display sorting in a separate patch-library/WebPlayer follow-up. Preserve all existing persistent firmware indices; do not reorder the v1.05 bank in this candidate.

All automated evidence remains host/static only. Physical MIDI enumeration, BLE pairing/reconnect, audio, CPU/XRUN and recovery checks are still hardware-pending. Draft/HOLD; no merge to main, flash, release or deployment.
