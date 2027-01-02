# FM-1 → M55 WebPlayer controller integration — step 1 audit
**Date:** 2027-01-02  
**Scope:** WebPlayer MIDI input/control mapping for the native M55 firmware running on the physical FM-1. This is not the RemoteFM1 AUv3 project and does not change firmware.

## Baselines inspected
- WebPlayer base: PR #207 head `ab514734908217ace7eb041ea3746ac7504c7677`.
- WebPlayer decoder: `web/fm1link.js` (blob `4479aa5e29e60c1846aa32ba958310c0a3843988`).
- WebPlayer UI routing: `web/ui.js` (blob `023bf631a5b5602b8b365da93836403e29f19eec`).
- Existing decoder tests: `tests/fm1link.test.js`.
- Native firmware source cross-check: PR #203 head `67bb45fe4e2d85ca822000c5d30805202ed9b603`, `firmware/app/app.c` (blob `519bebf682f225e3be4782aa2c8d8d42301a83b7`). PR #181's older branch contains the same panel MIDI send routines; do not treat that older branch as the current firmware baseline.

## Confirmed M55 firmware wire format from source
- Musical key events: channel 1, Note On/Off, note number emitted from the firmware's key-note table.
- Panel buttons: channel 15, Note On/Off, IDs 0–13; button release is sent as Note Off.
- Panel encoders: channel 15, CC16–CC22, relative-64 encoding (64 + signed detent, split into packets for large deltas).
- The firmware routes these outbound messages to USB and BLE.
- Source comment explicitly says the M55 custom panel subset keeps musical keys on channel 1 and panel messages on channel 15. This is source evidence, not physical hardware evidence.

## Defect found in WebPlayer
The current `remotefm1` decoder maps panel buttons and encoders on channel 15 but maps the 27 musical keys to channel 16 (notes 53–79). This matches the separately documented RemoteFM1 protocol shape, not the current M55 firmware source. The UI routes only decoded `type: 'key'` events to the 27-key virtual keyboard; therefore channel-1 key messages under the current RemoteFM1 mapping are emitted as generic notes and do not receive the M55 hardware-key path.

The WebPlayer currently offers only `STOCK MIDI` and `REMOTE FM1`. STOCK MIDI intentionally does not infer the M55 panel map; MIDI Learn is the generic fallback. A separate explicit **M55 FIRMWARE** profile is required rather than silently changing RemoteFM1 or generic stock behavior.

## Planned correction (next code step)
1. Add an explicit `m55` profile.
2. In `m55` profile, decode the complete channel-1 range 29–103 as the 27 physical FM-1 keys across the firmware's saved octave shifts (-2..+2); retain channel-1 notes outside that range as ordinary MIDI notes.
3. Decode channel-15 button IDs 0–13 and CC16–22 relative-64 using the same panel mapping already represented in the decoder.
4. Keep `remotefm1` channel-16 key behavior unchanged; keep `stock` and MIDI Learn unchanged.
5. Add regression tests for all 27 M55 channel-1 keys, Note Off/velocity-zero, channel isolation, panel button and encoder messages, and profile separation.
6. Verify the encoder-role order against the firmware platform enum/source before claiming physical knob parity. The firmware sends CC16 + role; WebPlayer currently defaults to select, algorithm, presets, K1–K4. This mapping still needs a source-level role-enum check and physical log.
7. Do not claim physical compatibility until the owner captures a raw USB-C MIDI log on Android Chrome, followed by a separate BLE log.

## Known evidence boundaries
- The source confirms the M55 firmware's intended outbound packet format.
- Existing WebPlayer decoder tests are simulated byte-array tests, not captured hardware logs.
- Prior owner testing on stock V16 showed MIDI note input but did not prove panel encoder/button control; historical BLE testing with RemoteFM1 showed some key/preset behavior but not the complete mapping.
- iOS Safari/Chrome standard Web MIDI remains unavailable in the tested route; Android Chrome + USB-C is the first physical browser acceptance path.
- No firmware change, firmware flash, merge, Pages deployment or license change is part of this WebPlayer step.

## Step record
- Step 1: source audit and protocol discrepancy identified; this document committed before implementation.


## Step 2 — M55-specific WebPlayer decoder implemented (CI pending)

A separate `m55` profile has now been added; the existing `stock` and `remotefm1` profiles are preserved.

### Code changes
- `web/fm1link.js`: accepts `stock`, `m55`, and `remotefm1` as distinct persisted profiles.
- M55 profile decodes channel-1 notes 29–103 as physical FM-1 key pitches across firmware octave shifts -2..+2. Other channel-1 notes remain ordinary MIDI notes; channel-16 notes are not misclassified as M55 keys. (This range was expanded in step 4 after the firmware octave-shift path was inspected.)
- M55 profile decodes channel-15 Note IDs 0–13 as panel buttons and channel-15 CC16–22 as relative-64 encoder events.
- RemoteFM1 profile retains its channel-16 key mapping; stock MIDI and learned mappings remain generic.
- `web/ui.js`: adds explicit `M55 FIRMWARE` selection and explains the key-channel distinction. Switching away from STOCK disables stock-only key LED mirroring.
- `tests/fm1link.test.js`: adds regressions for all 27 M55 keys, Note Off/velocity-zero, channel isolation, buttons, relative encoder direction, separation from RemoteFM1, and visible profile choices.

### Commits on this branch
- Audit first: `6a57a131a0c743ee592c2cb40b8995c5faebf770`.
- Decoder/profile implementation: `929678b895eae6e74534d04b38038787f7a3c70e`.
- UI profile selection: `ea0acafcedb1549e6982325153e23acacc7eae12`.
- Decoder regressions: `24ff4b63ca048601c947da8da9551bd6d4863a19`.
- Decoder protocol comment clarification: `edf713c1af5f1db223d3c4008241fc943b7712bf`.
- UI/profile regression assertions: `657f56e2bc4aa97902f45edc1fe7f60e7e178f58`.

### Still open
- Exact-head GitHub Actions/Node/browser tests have not yet been observed; do not call this implementation validated until those runs complete.
- Confirm the numeric `EN_SELECT`, `EN_ALGO`, `EN_PRESET`, `EN_K1..EN_K4` role order against the pinned fm1-base `plat.h` dependency before asserting the CC16..22 labels are physically correct.
- Physical USB-C raw MIDI capture on Android Chrome remains required; BLE must be tested separately.
- No firmware change, flash, merge to main, Pages deployment or license change.


## Step 3 — encoder role order verified against pinned platform interface

The platform header was fetched directly from `tidelands/fm1-base/include/plat.h`, current pinned source blob `4108af69869921d9e9138e7c2dea6e13af97d570`. Its enum at line 58 is:

```c
enum { EN_SELECT, EN_ALGO, EN_PRESET, EN_K1, EN_K2, EN_K3, EN_K4, NE };
```

This confirms that the firmware's `CC(16 + role)` sequence corresponds to the WebPlayer's default order:
`select, algorithm, presets, k1, k2, k3, k4`.

This closes the source-level role-order question. It does **not** replace a physical USB/BLE capture: the actual transmitted CC number and relative direction still need to be recorded from the device. The M55 profile's current default order is therefore source-confirmed, hardware-pending.


## Step 4 — firmware octave shift handled without double transposition

A second source-level issue was found while tracing the physical key path:
- M55 firmware stores `octave_shift` in the range **-2..+2**.
- It computes each transmitted musical note as `53 + key_index + 12 * octave_shift` before sending Note On/Off on channel 1.
- The WebPlayer's ordinary `pressNote()` path adds its own `S.oct` transposition. Applying that to already-shifted M55 hardware notes would transpose them twice.

Correction:
- M55 profile now recognises the complete possible hardware-key pitch window **MIDI 29..103** on channel 1 (27 keys × firmware octave settings -2..+2).
- M55 hardware notes are passed to the WebPlayer engine at their exact incoming MIDI pitch; the WebPlayer's local octave transposer is bypassed for these hardware-originated notes only.
- STOCK MIDI and RemoteFM1 input paths retain their existing transposition behavior.
- Tests now cover all 27 keys at each of the five firmware octave shifts, Note Off, velocity-zero, and the boundaries outside the M55 key window.

Source references:
- Current firmware source: PR #203 head `67bb45fe4e2d85ca822000c5d30805202ed9b603`, `firmware/app/app.c`, key note calculation in `app_input_only()` and `change_octave()`.
- Platform role order: `tidelands/fm1-base/include/plat.h`, blob `4108af69869921d9e9138e7c2dea6e13af97d570`.

**Known UI limitation:** because the firmware does not transmit its saved absolute octave-shift state at connection time, the WebPlayer cannot always infer which of the 27 physical key positions produced a shifted pitch. The M55 profile therefore guarantees correct sounding pitch and Note Off pairing, but does not yet claim exact virtual-key highlighting for non-zero firmware octave offsets. This is preferable to guessing a key index or applying a second transpose.

### Step 4 commits
- Expanded decoder pitch window: `43f5334fb3be563d8db0000599dc1ceb7d015390`.
- Exact-pitch UI handling: `6c684693598fb1f849496f4bde29cb7dd807cc11`.
- Octave-shift regressions: `8bf8dcc70714e28e7570488b89c986f9819fc445`.
- UI behavior clarification: `a1a632151ec71411ae8332b3ac40ab73cbe461c1`.
- Test copy correction: `bbf0372b16ae8809c3d639d9c40675939ac012b4`.

CI must be checked on the new exact head after these commits; previous workflow results do not validate this follow-up.


## Step 5 — first CI failure triaged; RemoteFM1 behavior preserved

The first completed WebPlayer workflow (`53226816593`, commit `1acbbecce71b1b3b6150cb54f3a9ffedc45b89bf`) failed in `tests/fm1link.test.js` before reaching the new M55 tests. The failure was a regression in the old RemoteFM1 invalid-key boundary: the new shared branch returned a generic MIDI note for an out-of-range channel-16 key, whereas RemoteFM1 historically returned `type: 'unknown'`.

Correction:
- Restored the original strict RemoteFM1 channel-16 key-range rejection.
- Kept the expanded M55 channel-1 octave window isolated to `profile === 'm55'`.
- Fix commit: `8b77da11913744fe26706fe8517117ad472e2527`.

This was a genuine compatibility regression found by CI, not a physical-device finding. A fresh exact-head WebPlayer validation is required; earlier failed/in-progress runs are not evidence for the corrected head.


## Step 6 — exact-head validation checkpoint

- Current PR #213 HEAD: `1d85c343f8f0af75e775244975a0c9eda78974a0`.
- Exact-head WebPlayer standalone validation run: [`53227041381`](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53227041381).
- At the last poll the run was **IN_PROGRESS** in `Run independent WebPlayer validation`; setup, Node/Python and Chromium dependency installation had succeeded.
- Earlier failed runs are understood:
  - `53226816593`: RemoteFM1 invalid-key behavior regression, fixed by restoring the strict boundary.
  - `53227002199`: same boundary regression on the intermediate head before the fix was pushed.
  - `53226958712`: stale static UI assertion after the help text was clarified; corrected in `bbf0372b16ae8809c3d639d9c40675939ac012b4`.
- Do not use any of those intermediate failures as the status of the latest head. Do not mark the latest head green until run `53227041381` completes.

No hardware acceptance, flash, merge, deployment or release has occurred.


## Step 7 — latest exact-head CI failure and narrow test correction

- Exact tested head: `88660e74b331e3962a73981b0ab0368ce1f25c16`.
- Workflow run: [`53227192799`](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53227192799), completed **FAILURE**.
- All setup stages passed. The independent WebPlayer validation ran through DSP, patch model/bank, graph, cabinet, transport and the new M55 MIDI profile tests. The M55 27-key octave-window, button, encoder, channel-isolation and RemoteFM1 separation tests passed.
- The terminal failure was the final stock-profile panel-warning assertion in `tests/fm1link.test.js`: it searched for the obsolete text `Mogelijke M55/RemoteFM1-paneldata`, while `web/fm1link.js` correctly emits `Panel-MIDI op kanaal 15 gedetecteerd`. The test observed zero matches; the failure was a stale assertion, not a decoder failure.
- Narrow correction committed: `a5e3c9645f5b333e625b7a54534bc96da5ed3b98` — `test(webplayer): align panel hint assertion with current message`. The assertion now matches the actual emitted diagnostic text. No runtime behavior was changed.
- A fresh exact-head CI run is required for this correction. Do not treat run `53227192799` as green and do not claim physical hardware acceptance.
- No merge, firmware flash, deployment or release occurred.


## Step 8 — corrected exact-head CI passed

- Corrected exact head: `a5e3c9645f5b333e625b7a54534bc96da5ed3b98`.
- GitHub Actions: [run `53227491248`](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53227491248) — **completed / success**.
- The independent WebPlayer validation step passed, the exact standalone HTML artifact was tested, metadata/checksum files were generated, and the artifact upload completed.
- The log explicitly reports:
  - shared patch/runtime contract conformance: PASS;
  - audio graph tests: 8/8;
  - cabinet patch tests: 9;
  - FM1LINK integration tests: PASS;
  - M55 profile and UI tests: PASS as part of the full validation;
  - standalone browser artifact: audio state `running`, 27 physical key geometry represented as 16 white + 11 black, 32 factory patches (33 total including INIT), hardware key/button/encoder smoke paths active, no browser console errors.
- Uploaded artifact: [`m55-webplayer-a5e3c9645f5b333e625b7a54534bc96da5ed3b98`](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53227491248/artifacts/18435279536), artifact ID `18435279536`, 14-day retention. Uploaded ZIP SHA-256: `5620f17b6112737fb1e00c217eaac4c0c27bbdca3a542338af4081e47701e16`.
- This validates automated source/browser behavior and the standalone build only. It is not a physical FM-1 USB/BLE hardware acceptance result. The known shifted-key highlighting limitation remains.
- PR #213 remains Draft/open and unmerged. No firmware flash, deployment or release occurred.

## Step 9 — cross-PR reconciliation (#213 + #214 → #215) and publication candidate

**Reconciliation baseline**
- #213 head reviewed: `e5cee4611dd1d17fcbd98bc3bfa7af4a8aeac80` — native M55 controller profile.
- #214 head reviewed: `2f908c364036f686f722c91715590bd3d9bf4c29` — connection controls and event-log UX.
- Integrated candidate #215 head: `0ec0b1e1329d58eb2e8a6ac28e6706186587e47e`.
- #215 is the preferred integration candidate: it contains both feature sets on the common #207 base and reconciles their overlapping edits. The two source PRs remain open Drafts; neither should be merged independently in sequence.

### Audit-point disposition

| Audit / PR item | Applies to current WebPlayer? | Implemented / merge status | Remaining evidence or action |
|---|---|---|---|
| M55 keys on channel 1, notes 29–103 across octave shifts | Yes; native M55 firmware profile | Implemented in #213 and carried into #215; separate from RemoteFM1 channel 16 | Physical USB-C capture still required |
| M55 panel buttons on channel 15, IDs 0–13 | Yes | Implemented in #213 and carried into #215 | Confirm each physical button event on device |
| M55 encoders CC16–22 relative-64 | Yes | Implemented in #213 and carried into #215; role order source-confirmed against pinned `plat.h` | Physical CC/direction capture still required |
| Avoid double octave transposition | Yes | Implemented: M55 hardware pitch is passed verbatim; STOCK/RemoteFM1 paths retain existing behavior | Physical pitch verification still required |
| Preserve RemoteFM1 channel-16 mapping and strict invalid-key rejection | Yes; compatibility requirement | Preserved and regression-tested | No further code action identified |
| Keep STOCK MIDI and MIDI Learn generic | Yes; compatibility requirement | Preserved | No further code action identified |
| Event log hidden on initial load; accessible from connection drawer | Yes; UX improvement | Implemented in #214 and carried into #215 | iPhone Safari touch/layout check remains |
| Event count, filters, copy and clear | Yes | Preserved in the new event-log drawer | Device usability check remains |
| Distinguish native Fullscreen API from in-page Focus mode | Yes; avoids a false browser capability claim | Implemented in #214 and carried into #215 | Verify on target iOS Safari |
| Shared edits to `web/ui.js` and `tests/fm1link.test.js` | Yes; merge-critical | #213 and #214 independently touch both files; #215 reconciles them on one branch and updates stale assertions | Do not merge #213 and #214 independently; use #215 integration |
| DSP, patch bank, storage schema, Cabinet/Matrix and sequencer | Not changed by these PRs | Explicitly out of scope; no implementation was silently pulled in | Keep separate roadmap work |
| Microphone/audio-file ingress and firmware changes | Not part of this WebPlayer controller/UI integration | Excluded from #215 | Separate workstreams; no firmware flash |

### Integration assessment
- **Complementary:** #213 supplies protocol correctness; #214 supplies diagnostic/UI usability. Neither supersedes the other.
- **Mergeable as a combined candidate:** yes, in #215. Both source PRs have overlapping files, so merging them separately into the common base creates avoidable conflict/order risk.
- **Recommended merge unit:** #215 only, after publication and physical acceptance gates are resolved. Keep #213/#214 as source/audit branches; do not merge them separately.
- **No new controller implementation gap identified by comparing these two PRs.** The open items are hardware acceptance and platform publication, not a missing protocol decoder change.

### Exact-head CI evidence for integrated candidate #215
- PR #215 head: `0ec0b1e1329d58eb2e8a6ac28e6706186587e47e`.
- GitHub Actions run [`53227579820`](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53227579820): completed successfully on that exact head.
- All eight workflow steps succeeded, including independent validation, standalone artifact identity recording and upload.
- Logged test groups: 23, 25 (including D5/D6), 23, 9 Cabinet patch, 27 FM1LINK integration, and 10 tests; a further 10-test platform/input group also passed.
- Standalone output: `dist/m55-pocket.html`, 488.0 KiB. Chromium smoke checks passed on source and standalone build: event log hidden/open/close, audio running, 16 white + 11 black keys, 32 factory patches, sequencer/ARP/960 smoke path, simulated hardware key/button/encoder paths, user-slot persistence and zero console errors.
- Uploaded artifact [`m55-webplayer-0ec0b1e1329d58eb2e8a6ac28e6706186587e47e`](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53227579820/artifacts/18436093845), artifact ID `18436093845`, ZIP SHA-256 `8798345328bcfe08a3b7511409721ba43ee08ae53dfd8b02ee9dee8792e3351a`.

### Remaining release gates
1. Capture and inspect real FM-1 USB-C MIDI input/output on Android Chrome.
2. Capture BLE independently; do not infer BLE acceptance from USB-C or simulator tests.
3. Confirm iPhone Safari layout/touch behavior; Web MIDI support remains unavailable in the tested iOS browser route.
4. The saved firmware octave offset is not announced at connection, so exact virtual-key position/highlighting for non-zero offsets remains intentionally unresolved; pitch and Note Off pairing are handled.
5. **Completed:** published the exact #215 candidate under the isolated Pages `/test/` path while preserving the existing root page from `main`. Pages run [`53229424673`](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53229424673) completed successfully; deployment commit `cecfee02a28ccc3a2e69406fb3f4875fa8a393da`.

**Release boundary:** CI-green means the automated and standalone Chromium candidate passed. It is not physical hardware acceptance. No PR merge, firmware flash or stable-root replacement is authorized by this audit.


### Step 10 — isolated Pages preview published
- The default-branch Pages workflow was updated in commit `cecfee02a28ccc3a2e69406fb3f4875fa8a393da`.
- The build checks out `main` for the stable root and the exact #215 candidate commit `0ec0b1e1329d58eb2e8a6ac28e6706186587e47e` for `/test/index.html`.
- Pages workflow run [`53229424673`](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53229424673): build job succeeded and the deployment log reports **success**.
- Published preview URL: https://d5vnphr62h-lang.github.io/moog55/test/
- Stable root remains sourced from `main`; it was not replaced by the feature branch.
- This is a test preview, not a production release or physical FM-1 acceptance result.
