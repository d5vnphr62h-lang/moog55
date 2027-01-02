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
- Exact-head CI run #263 (run ID `53258539708`) checked out `db0ed07908e611bcc637c9324b829bab76ad1e2e`. The DSP, patch model/bank, audio graph, cabinet/cable/matrix, transport, MIDI and input-selection suites passed; the browser smoke test then failed on the new post-patch-load assertion.
- Failure diagnosis: the test cleared BPM focus correctly, then incorrectly pressed SEQ and SEL while already in SEQ mode. That navigated out to HOME/list context, so the observed first key was `vcf.cutoff`, not `seq.note`. This was a test-sequencing error, not evidence that patch-load focus reset failed.
- Corrective commit `48f1f082dee8402011c82494a810f3d7eebc1503` removes the unintended navigation and checks `layout().keys[0]` immediately after patch load, while the app remains in Pattern editor context.
- Exact-head CI run #264 (run ID `53258778825`) checked out that corrective commit and completed successfully. The full `webplayer-test.sh` validation passed, including DSP/model/editor/transport/storage and MIDI suites; the Chromium UI smoke test passed against both the source web directory and the generated standalone HTML. The BPM assertion observed 138→139 BPM, confirmed Pattern Settings does not activate focus, confirmed transport remains running, and confirmed SEL and patch load restore `seq.note`. Both smoke runs reported zero console errors.
- The standalone bundle was built as `dist/m55-pocket.html` (511.7 KiB). The workflow generated `BUILD-METADATA.txt` and `SHA256SUMS`, then uploaded artifact ID `18449862940` (artifact ZIP SHA-256 `eef5b72b3fd98cb492537d08822ab68b025dcca97cbb22d17e1e65e01aaae3ba`). This ZIP digest is not the inner HTML file digest; the latter was generated in CI but its value is not exposed in the available log output, so no standalone HTML SHA-256 is asserted here.
- Run #264 validates code commit `48f1f082dee8402011c82494a810f3d7eebc1503`. The current PR head also includes the subsequent documentation-only audit update; no runtime source changed after the validated code commit.
- Physical FM-1 USB-C MIDI, BLE MIDI, encoder behaviour and iPhone Safari acceptance remain hardware-pending.

## Release boundary

Draft/integration work only. No PR was merged, no stable Pages root was replaced, no firmware source was changed, and no physical firmware was flashed.


## Controller-path follow-up — 2027-01-02

Current PR head before this follow-up: `f0bbd7e87198f4ea51abac530c5f15848fcbe2c0`.

### Source-path findings

- `web/fm1link.js` decodes panel button note messages and encoder CC messages into normalized events.
- `web/ui.js` routes button events to `pressFn()` and encoder events to `turnK()`.
- `layout()` selects `seq.bpm` as K1's parameter while Pattern BPM focus is active; otherwise the Pattern page's first parameter remains `seq.note`.
- SEL is handled by `pressFn('SEL')`; BPM focus is cleared before the ordinary Pattern page-navigation branch.
- M55 custom profile currently maps panel buttons and encoders on MIDI channel 15. Stock firmware remains dependent on MIDI Learn; RemoteFM1 uses its separate opt-in map.

### Added regression coverage

Two test commits extend `tests/ui_smoke.py`:

- `2c8adf36fc08180e05d51af605b4d0900f884272`: inject M55-profile panel messages through `M55LINK.handle()` for ENV, K1 CC19 (+1 relative detent), and SEL.
- `f0bbd7e87198f4ea51abac530c5f15848fcbe2c0`: assert focus activation, K1 assignment to `seq.bpm`, one-BPM increment, transport continuity, SEL exit, and restoration of `seq.note`.

This exercises the complete software MIDI decoder-to-UI path, rather than calling only the UI handlers. It does **not** prove that the physical FM-1 emits these exact messages on the target firmware. The source comment still records the M55 hardware encoder role/order as requiring source/platform-enum and raw-hardware-log confirmation.

### Validation status

- The previous CI pass on runtime commit `48f1f082dee8402011c82494a810f3d7eebc1503` does not cover these new test additions.
- No CI run has yet been returned for `f0bbd7e87198f4ea51abac530c5f15848fcbe2c0`; the new hardware-message regression is therefore **pending CI**.
- Physical USB-C and BLE MIDI event capture, K1 detent direction/count, and SEL behaviour remain **hardware-pending**.

No firmware, MIDI protocol implementation, patch-bank content, DSP engine, deployment, or release was changed.
