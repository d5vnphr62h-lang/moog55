# WebPlayer integration branch audit — 2027-01-02

## Decision

The Pattern-BPM controller change must be carried on top of the integrated WebPlayer controller/visual branch and the 35-factory-patch bank branch. It must not remain isolated on the earlier controller-profile-only stack.

This working branch is based on the current head of PR #224's branch:
- Base branch: `webplayer/song-patterns-2027-01-02`
- Base commit: `7b420a4b109b398c73fa014fd915be2e163e12e7`
- PR #224 is itself stacked on PR #215, so this base includes the integrated controller profile and visual controls as well as the expanded WebPlayer patch bank.

## Branch findings

| PR | Branch | Finding |
|---|---|---|
| #207 | `webplayer/ios-hud-fullscreen-2027-01-01` | HUD / iOS immersive baseline. |
| #213 | `webplayer/fm1-m55-controller-profile-2027-01-02` | Native M55 MIDI profile; not the integrated visual-controls branch. |
| #215 | `webplayer/m55-controller-visual-2027-01-02` | Reconciles #213 and #214 against #207. |
| #224 | `webplayer/song-patterns-2027-01-02` | Stacks on #215; includes 35 factory patches, INIT and eight user slots, schema v3 and migration coverage. |
| #233 | `webplayer/m55-sequencer-bpm-ux-2027-01-02` | Stacks on #213 rather than #215/#224. This is the branch split corrected by this integration branch. |

The compare endpoint showed the #215 exact head and #233 head as divergent (10 commits ahead / 5 behind in the comparison). Comparing #224's tested code head `57fbf97bbbf180a61d67a4c2b40925a5df6e6922` with its current branch tip showed two later documentation-only commits; the current #224 tip used here is `7b420a4b109b398c73fa014fd915be2e163e12e7`.

## BPM implementation carried forward

The implementation is ported from PR #233, preserving its intended interaction:
- ENV toggles Pattern BPM focus only while in the Pattern editor page (page 0), not in Pattern Settings or Moog 960 mode.
- In BPM focus, K1 is assigned to `seq.bpm`; the normal step-note K1 assignment returns after leaving focus.
- SEL exits BPM focus before it performs its ordinary page-navigation action.
- Entering/leaving the SEQ mode and loading a new patch clear BPM focus, preventing a stale temporary K1 assignment from leaking into the next patch.
- The existing transport is not stopped or restarted by BPM focus.

This does not change Moog 960 clock-Hz behavior, patch schema, patch-bank contents, patch editor, MIDI protocol, or firmware.

## Test coverage

`tests/ui_smoke.py` now exercises:
1. Pattern transport is running.
2. SEL moves to Pattern Settings.
3. ENV from Pattern Settings does not activate BPM focus.
4. The test re-enters the Pattern editor through the actual SEQ/SEL navigation path.
5. ENV activates BPM focus and the first K1 assignment is `seq.bpm`.
6. One K1 increment changes BPM by exactly one within the 30–300 range.
7. Transport remains running during the adjustment.
8. SEL exits focus and restores `seq.note` to K1.
9. Loading another patch while focus is active clears the transient focus and restores normal Pattern K1 editing.

The page-context test deliberately follows the real navigation path: ENV is also a mode button outside the Pattern editor page, so the test explicitly re-enters SEQ before checking the positive focus case.

## Source attribution

- PR #215: integrated M55 controller profile and visual controls, including the independent contributions from #213 and #214.
- PR #224: WebPlayer song patterns, 35-patch bank and schema v3.
- PR #233: contextual Pattern-BPM focus interaction and original smoke-test intent.
- This branch: ChatGPT integration/reconciliation of the BPM interaction on top of the #224 branch, with a corrected end-to-end page-navigation test.

## Validation status

- PR #215 exact-head Chromium / standalone CI was reported green on `0ec0b1e1329d58eb2e8a6ac28e6706186587e47e`; physical USB-C/BLE and iPhone Safari acceptance remain open.
- PR #224 WebPlayer CI was reported green on code head `57fbf97bbbf180a61d67a4c2b40925a5df6e6922`; its current branch tip adds documentation-only audit updates.
- PR #233's earlier green run tested `0ca7aed128e48e921ab02a0416d6437bb4f0b656`, not its later page-context correction at `0cf47e8653a13689585c29510e5ec24bea2e9151`. No workflow run was returned for that later head during this audit.
- This integration branch has not yet had exact-head CI. Its full WebPlayer test suite and standalone Chromium smoke test must run before it can be considered validated.
- Physical FM-1 USB-C MIDI, BLE MIDI, encoder behaviour and iPhone Safari acceptance remain hardware-pending.

## Release boundary

Draft/integration work only. No PR was merged, no stable Pages root was replaced, no firmware source was changed, and no physical firmware was flashed.
