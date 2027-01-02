# WebPlayer Controller Integration and Regression Audit — 2027-01-02

## 0. Executive disposition

**Audit target:** repository `d5vnphr62h-lang/moog55`, PR #240, branch `webplayer/integrated-bank-controller-bpm-2027-01-02`.

**Code/test audit snapshot:** `c56239e01a4ef98784084ebcca46a3395833e937` (current PR head at report authoring). The BPM runtime/test commit `b6a7e846d4276465570dc76d85a48e68ed01d5b8` is its parent; the report itself is documentation-only.

**PR base:** `webplayer/song-patterns-2027-01-02` at `7b420a4b109b398c73fa014fd915be2e163e12e7`.

**Runtime implementation under review:** `48f1f082dee8402011c82494a810f3d7eebc1503`, confirmed as an ancestor of the current HEAD.

**PR state:** OPEN / DRAFT / NOT MERGED. The PR base is itself the open PR #224 branch, stacked on open PR #215. The features are integrated in this PR stack, not yet integrated into the default branch.

### Overall findings

- **PASS** — the BPM feature is carried on the integrated #215 → #224 controller/bank lineage, rather than the isolated #213-only lineage used by PR #233.
- **PASS** — the M55 decoder-to-UI path works in software tests: ENV, CC19/K1, BPM 138→139, SEL exit and restoration of `seq.note`.
- **PASS** — CI run #270 completed successfully on runtime/test head `b6a7e846…`; CI run #271 then completed successfully on documentation-only report head `c56239e…`. Both ran source and generated standalone Chromium smoke tests with no JavaScript console errors.
- **PASS** — 35 factory patches, RAM-only INIT, eight user slots, bank migration and patch persistence tests passed.
- **INCONCLUSIVE** — K2/K3/K4 behaviour while BPM focus is active. The current focus layout exposes only `seq.bpm`; K2–K4 have no assigned parameters during focus. Whether this is intended needs an explicit owner decision.
- **NOT-RUN** — dedicated lower/upper BPM boundary tests (30 and 300), a full sequencer-parameter immutability snapshot, and a MIDI event-count/duplication test while BPM focus is active.
- **NOT-OBSERVED** — physical USB-C, BLE, physical encoder/SEL, iPhone Safari audio and iPhone MIDI fallback acceptance.
- **UNSUPPORTED** — this WebPlayer source tree has no microphone/file audio-input ingress path. Its audio path is a synthesizer AudioWorklet output path. This is not a regression introduced by PR #240, which does not change audio files.

PR #240 must remain Draft pending the open items and Control Room review.

## 1. Repository and branch identity

| Item | Result | Status |
|---|---|---|
| Repository | `d5vnphr62h-lang/moog55` | PASS |
| PR | #240 — WebPlayer: integrate Pattern BPM focus with controller and 35-patch bank | PASS |
| Branch | `webplayer/integrated-bank-controller-bpm-2027-01-02` | PASS |
| Code/test audit snapshot HEAD | `c56239e01a4ef98784084ebcca46a3395833e937` | PASS |
| Requested historical SHA | `5c113f7862c474e34f24d1279d99944c4da128aa` | PASS — found in ancestry, not current HEAD |
| PR base branch | `webplayer/song-patterns-2027-01-02` | PASS |
| PR base SHA | `7b420a4b109b398c73fa014fd915be2e163e12e7` | PASS |
| Runtime code SHA | `48f1f082dee8402011c82494a810f3d7eebc1503` | PASS — ancestor of current HEAD |
| PR merged | No | PASS — not merged |
| PR draft | Yes | PASS |

The compare from PR base `7b420a4b…` to the code/test audit snapshot `c56239e…` reports 16 commits ahead, 0 behind. The PR diff against its base contains exactly four paths:

1. `web/ui.js` — BPM focus runtime changes.
2. `tests/ui_smoke.py` — BPM and controller-path regression coverage.
3. `docs/audits/WEBPLAYER_INTEGRATION_BRANCH_AUDIT_2027-01-02.md` — branch lineage and integration evidence.
4. `docs/audits/WEBPLAYER_CONTROLLER_INTEGRATION_REGRESSION_AUDIT_2027-01-02.md` — this full controller regression audit.

No patch JSON, patch schema, generated patch bank, MIDI decoder, audio engine, transport implementation, HTML entrypoint or CSS file is changed by PR #240 relative to its base.

## 2. Commit ancestry

The 16 commits on PR #240 through the code/test audit snapshot `c56239e…`, in ancestry order after the PR base:

| Commit | Subject |
|---|---|
| `181466ea1a087162409d70ce768e431e1bc42c05` | feat(webplayer): integrate Pattern BPM focus with controller and bank branch |
| `3432ed94bf32f67ce3cafc719dc94fa784793619` | test(webplayer): cover integrated Pattern BPM focus |
| `45602a9c14e2bfeb00157b8d59a6cf17c43c71a2` | test(webplayer): make BPM focus page-context test follow real navigation |
| `3fc51aa0d231224b4c21ef7f91ff981193885265` | docs(webplayer): record controller bank BPM integration audit |
| `30da9c0750767040e66bea270df2c4ab1cfdfec7` | fix(webplayer): clear transient BPM focus when loading a patch |
| `7fb4c1e3d6198980f50b3230aaefa2fe71268518` | test(webplayer): verify patch load clears transient BPM focus |
| `50b14e17995a9d6824ebdaf1080028e76af35f63` | docs(webplayer): record BPM focus reset regression coverage |
| `db0ed07908e611bcc637c9324b829bab76ad1e2e` | test(webplayer): verify BPM focus reset after returning to Pattern editor |
| `48f1f082dee8402011c82494a810f3d7eebc1503` | test(webplayer): assert post-load pattern editor context directly |
| `73cf46f2ae5d9ec43f747de4fedec206c5789c43` | docs(webplayer): record exact-head smoke failure and correction |
| `5c113f7862c474e34f24d1279d99944c4da128aa` | docs(webplayer): record successful exact-head standalone validation |
| `2c8adf36fc08180e05d51af605b4d0900f884272` | test(webplayer): cover FM-1 panel path for Pattern BPM focus |
| `f0bbd7e87198f4ea51abac530c5f15848fcbe2c0` | test(webplayer): assert FM-1 Pattern BPM event routing |
| `771314de6acebc1b336fab269337768146b1eb04` | docs(webplayer): record FM-1 BPM controller-path audit |
| `b6a7e846d4276465570dc76d85a48e68ed01d5b8` | test(webplayer): restart audio before hardware BPM transport check |
| `c56239e01a4ef98784084ebcca46a3395833e937` | docs(audit): add full WebPlayer controller integration audit |

Runtime code commit `48f1f082…` is in the chain. Commits after it primarily add audit/test coverage; the runtime `web/ui.js` changes do not continue past the implementation commit. The current report commit `c56239e…` adds documentation only.

## 3. Related PR and branch reconciliation

| PR | Branch | Current relationship to PR #240 | Finding |
|---|---|---|---|
| #213 | `webplayer/fm1-m55-controller-profile-2027-01-02` | Its exact branch head is not an ancestor of #240. | M55 protocol profile behaviour is present in the #215 integration lineage, but #213 itself remains a separate open Draft. |
| #215 | `webplayer/m55-controller-visual-2027-01-02` | Exact head `0ec0b1e1329d58eb2e8a6ac28e6706186587e47e` is an ancestor of #224 base. | Integrated controller profile and visual controls are present in the PR stack. #215 remains open Draft, not merged to default branch. |
| #224 | `webplayer/song-patterns-2027-01-02` | Its exact head `7b420a4b…` is the direct base of #240. | 35-factory-patch bank, INIT, eight user slots and schema v3 are inherited. #224 remains open Draft. |
| #233 | `webplayer/m55-sequencer-bpm-ux-2027-01-02` | Divergent; it is not an ancestor of #240. | Its BPM UX change is ported into #240. #240 does not merge or depend on the complete #233 branch history. |

PR #233's relevant patch changes `web/ui.js` and `tests/ui_smoke.py`. The BPM interaction is represented in #240 with the page-context correction and patch-load reset coverage. This is a port of the relevant behaviour, not a merge of #233.

The current ancestry means the #215/#224 work is integrated in the #240 PR stack. It is not yet a merged mainline feature because #215 and #224 remain open Draft PRs.

## 4. Controller architecture and event path

### 4.1 Input route

```text
FM-1 physical keys / panel buttons / encoders
                 |
                 v
USB MIDI or BLE MIDI exposed as a Web MIDI input port
                 |
                 v
FM1LINK.refreshPorts()
  - enumerate inputs and outputs
  - bind one explicitly selected input
  - detach prior input on selection/disconnect
  - no silent failover to a second input
                 |
                 v
selectedInput.onmidimessage
                 |
                 v
FM1LINK.handle(bytes)
  - count RX
  - apply MIDI Learn if active
  - decode profile + channel + message
  - log raw bytes and normalized event
                 |
                 v
FM1LINK.state.onEvent(event)
       |             |              |
       | key         | button       | encoder
       v             v              v
 pressNote()       pressFn()       turnK()
                                     |
                                     v
                              layout().keys[K1]
                                     |
                         +-----------+-----------+
                         |                       |
                  BPM focus active         normal Pattern page
                         |                       |
                      seq.bpm                 seq.note
```

### 4.2 Profile and message mapping

The source implementation in `web/fm1link.js` keeps three distinct profiles:

- `stock`: generic MIDI / MIDI Learn; it does not infer M55 panel messages.
- `m55`: channel-1 musical keys, channel-15 panel buttons and channel-15 CC16–CC22 encoders.
- `remotefm1`: separate channel-16 key map and opt-in panel mapping.

For M55 profile:
- Panel button Note IDs 0–13 map to OCT−, OCT+, FX, SEL, ENV, LFO, EDIT, GLO, HOME, SAVE, ARP, SEQ, PLAY and REC.
- CC16–CC22 map to encoder roles in the configured order.
- CC19 maps to K1 with the default order `select, algorithm, presets, k1, k2, k3, k4`.
- Relative-64 value 65 produces +1; value 63 produces −1.
- M55 channel-1 key notes 29–103 are decoded as exact-pitch hardware keys to account for firmware octave shift −2…+2.

The source-level encoder role order is recorded as matching the pinned `fm1-base/include/plat.h` enum in `docs/audits/FM1_M55_WEBPLAYER_MIDI_MAPPING_AUDIT_2027-01-02.md`. The comment at the top of `web/fm1link.js` still says role order needs source/platform-enum confirmation. That comment is stale/inconsistent with the later audit record and should be reconciled in a separately approved documentation-only change. Physical MIDI capture remains open.

### 4.3 BPM focus lifecycle

- `S.seqBpmFocus` is transient in-memory UI state.
- ENV activates/deactivates focus only in Pattern SEQ editor mode, with no sequencer selector open, Pattern mode selected and page 0 active.
- `layout()` exposes `seq.bpm` as K1 while focus is active.
- `turnK()` resolves the current key through `layout()` and writes the corresponding model parameter.
- SEL exits BPM focus before ordinary Pattern page navigation, unless a save-confirmation transaction is active.
- Entering/leaving SEQ clears focus.
- `loadPatch()` clears focus and resets the K1 accumulator.

The BPM parameter is declared in `web/model.js` as integer 30–300. `turnK()` clamps its normalized accumulator to [0,1] before converting back through `Mo.fromNorm()`.

### 4.4 Important controller-scope finding

**INCONCLUSIVE — K2/K3/K4 during BPM focus.**

The focus branch currently sets `keys = ['seq.bpm']`, not a four-element Pattern page array with only K1 replaced. Consequently, K2, K3 and K4 have no `layout().keys` entries while focus is active. On the ordinary Pattern page those controls edit `seq.on`, `seq.acc` and `seq.len`.

This is a temporary reduction of available controls. It may be intentional for a single-parameter focus mode, but there is no explicit owner-approved contract in the reviewed PR description stating that K2–K4 should be disabled. It therefore cannot be certified as “no existing controller function is overridden”.

**Recommended decision:** confirm whether K2–K4 should retain their normal Pattern assignments while K1 is temporarily rebound to BPM. Do not silently change the mapping until the Control Room decides.

## 5. BPM behaviour reproduction

The runtime/test head `b6a7e846…` was tested by CI run #270, run ID `53260617504`, job `164938555279`. The documentation-only report head `c56239e…` was tested by CI run #271, run ID `53261072974`, job `164939994600`. Both workflows executed the same Chromium smoke test against source WebPlayer and generated standalone HTML.

| Required behaviour | Observed result | Status |
|---|---|---|
| K1 changes BPM 138→139 | `before=138`, `after=139`, focus key `seq.bpm` | PASS |
| Pattern Settings does not activate BPM focus | `focusFromSettings=false` | PASS |
| Sequencer continues during BPM adjustment | `runningDuringFocus=true`; M55 message-path test also reports `running=true` | PASS |
| SEL exits BPM focus | `exited=true` | PASS |
| K1 returns to `seq.note` | `editorKey=seq.note` | PASS |
| Patch load clears focus | `loadedPatchClearsFocus=true`; post-load key `seq.note` | PASS |
| BPM lower/upper boundary enforcement | Model declares 30–300; normalized encoder path is clamped | PASS — source inspection only |
| Explicit tests at BPM 30 and 300 | No dedicated test observed in current test suite | NOT-RUN |
| No other sequencer fields change during BPM adjustment | Code path writes the parameter selected by layout, which is `seq.bpm`; no full before/after sequencer snapshot test | INCONCLUSIVE |
| No MIDI loss or duplication while focus active | Single selected-port delivery is tested generally; no focus-specific concurrent-event/count assertion | NOT-RUN |

The source and standalone smoke results both observed:
- UI BPM focus: 138 → 139.
- Pattern Settings did not activate focus.
- Transport running during focus.
- SEL exit and `seq.note` restoration.
- Patch-load reset to `seq.note`.
- M55 message path: ENV → CC19/K1 → SEL, 138 → 139.
- `console_errors=[]`.

The test injects MIDI byte arrays through `M55LINK.handle()`. This verifies the software decoder-to-UI route, not the physical FM-1 wire output.

## 6. Existing functionality and regression review

### 6.1 Controller functions

| Area | Finding | Status |
|---|---|---|
| M55 profile selection | Explicit `M55 FIRMWARE` profile remains present | PASS |
| Stock MIDI | Generic stock profile and MIDI Learn remain present | PASS |
| RemoteFM1 | Separate channel-16 key map remains present | PASS |
| 27 physical key decoding | M55 key range and octave-shift cases are covered by decoder tests | PASS |
| Panel buttons | All 14 button IDs are covered by decoder tests | PASS |
| K1 M55 mapping | CC19 relative-64 +1/−1 is tested | PASS |
| K2/K3/K4 M55 mapping | Decoder uses configurable CC16–22 order, but dedicated M55-profile per-role UI assertions are not observed | INCONCLUSIVE |
| SEL in BPM focus | M55 channel-15 SEL event reaches `pressFn('SEL')` and exits focus in Chromium test | PASS |
| Existing K1 behaviour after exit | `seq.note` restored | PASS |
| K2–K4 while focus active | Temporarily unassigned by one-element focus layout | INCONCLUSIVE |
| Physical encoder role and direction | Source enum supports the default order; actual device capture is absent | NOT-OBSERVED |

### 6.2 Preset bank, storage and editor

| Area | Finding | Status |
|---|---|---|
| Factory bank | 35 factory records in the generated WebPlayer bundle | PASS |
| INIT | 36th bundle entry; RAM-only INIT | PASS |
| User slots | Eight slots, indices 36–43 | PASS |
| Bank migration | Legacy index migrations covered by `tests/patches.test.js` | PASS |
| Full preset load smoke | Chromium smoke iterates all 36 bundle entries | PASS |
| User-slot persistence | Eight distinct marker values saved, reloaded and compared | PASS |
| Reload persistence | Slot 43 / cutoff 1859 survived reload | PASS |
| Storage failure fallback | Smoke test observed fallback to slot 36 and preserved saved cutoff | PASS |
| Patch JSON/schema changes in PR #240 | None; no patch/schema path changed | PASS |
| Patch editor cable validation | Compatible/invalid/duplicate/over-capacity cable tests passed | PASS |
| Patch editor/DSP correspondence | Cable changes were checked for measurable output changes | PASS |
| EDIT-lock specific interaction | No dedicated EDIT-lock acceptance assertion was observed in the exact-head smoke output | NOT-RUN |

### 6.3 Sequencer, arpeggiator and transport

- Pattern sequencer timing, swing, gates, accents, rests, restart and throttled-tab behaviour: **PASS**.
- Sixteen pattern slots and pattern switching: **PASS**.
- Arpeggiator modes, octave expansion, held-note handling and latch: **PASS**.
- Moog 960 timing, skip/stop/rest and CV progression: **PASS**.
- BPM focus did not stop the running Pattern transport in both source and standalone browser tests: **PASS**.

### 6.4 MIDI input/output and connection lifecycle

Software tests cover:
- Web MIDI permission denial and unsupported API paths.
- Secure-context and Permissions Policy checks.
- Default input selection rules.
- Explicit input selection.
- One selected input bound at a time.
- Disconnect detaches the selected input and invokes note-release callback.
- No silent failover to another input.
- Same-ID reconnect rebinds the selected input.
- Output disconnect/reconnect callbacks.
- Explicit output routing and selected-port ownership.
- No fan-out to unrelated outputs unless explicit broadcast is requested.
- MIDI Learn and input/output counters.

These are mock Web MIDI API tests, not physical USB/BLE acceptance.

**PASS** — generic software input selection and output ownership tests passed.

**NOT-RUN** — dedicated test for duplicate or lost MIDI events while BPM focus is active.

**UNSUPPORTED** — RemoteFM1 LED/TFT SysEx output is explicitly not implemented in the current decoder/link file. This is not a regression introduced by PR #240.

### 6.5 Audio, DSP and monitoring

- JS DSP engine tests passed.
- Audio graph tests passed.
- Patch render tests confirm finite, bounded and audible output across the patch bank.
- Chromium smoke observed running AudioContext, key-driven envelope activity and scope output.
- Audio status and MIDI status are separate; event log and MIDI diagnostic overlay open/close in smoke tests.
- Worklet processor error logging is present.

**UNSUPPORTED** — no `getUserMedia`, `MediaStream`, audio-input selector or audio-file input route was found in the current WebPlayer `web/` source. `web/audio.js` builds an AudioWorklet synthesizer output graph to the browser destination. Therefore live microphone/file audio ingress is not part of this WebPlayer implementation. This is not a regression caused by PR #240 because the PR changes only `web/ui.js`, tests and documentation.

**NOT-RUN** — C-engine regression/sanitizer/parity suite from `tests/run_all.sh`. CI ran `sh webplayer-test.sh`, not `tests/run_all.sh`.

### 6.6 Standalone and responsive layout

- Standalone build generated `dist/m55-pocket.html`, 511.7 KiB: **PASS**.
- The exact standalone HTML was opened and tested in Chromium: **PASS**.
- Browser viewport smoke at 844×390 tested portrait transform/rotation: **PASS**.
- Actual 240×240 FM-1 TFT rendering, physical controls and hardware-specific scaling: **NOT-OBSERVED**.

## 7. Exact CI evidence

### 7.1 Current code/test head and report head

- Runtime/test commit: `b6a7e846d4276465570dc76d85a48e68ed01d5b8`.
- Report/code audit snapshot: `c56239e01a4ef98784084ebcca46a3395833e937` (documentation-only child of the runtime/test commit).
- Workflow: WebPlayer standalone validation.
- Run #270 / `53260617504`, job `164938555279`, tested runtime/test commit `b6a7e846…`: success.
- Run #271 / `53261072974`, job `164939994600`, tested report head `c56239e…`: success.
- Environment: Ubuntu 26.04 runner; Node.js 22.24.0; Python 3.12.16; Playwright Chromium installed.
- Command: `sh webplayer-test.sh`, with `REQUIRE_WEBPLAYER_BROWSER_TESTS=1`.
- The script generated patch assets, ran the JS DSP/model/bank/contract/audio-graph/cabinet/transport/song-pattern/MIDI tests, built the standalone HTML, then ran Chromium smoke tests against both `web/` and `dist/m55-pocket.html`.

Observed test summaries in the exact-head logs:
- JS engine: 23 tests passed.
- Additional engine/D5/D6 checks: 25 tests passed.
- Patch/model/bank: 23 tests passed.
- Audio graph: 8/8 passed.
- Cabinet/cable/matrix: 9 tests passed.
- Transport/ARP/Moog 960: 10 tests passed.
- Song-inspired factory patterns: 10 passed.
- FM1LINK decoder: 27 tests passed.
- FM1LINK integration: passed.
- FM1LINK auto-selection/platform: 10 tests passed.
- Chromium source smoke: passed, `console_errors=[]`.
- Chromium standalone smoke: passed, `console_errors=[]`.
- Standalone build: passed.

Runtime/test-head smoke observations (also repeated on documentation-only report head by run #271):
- 36 bundle patches; 35 factory patches.
- 16 white + 11 black keys.
- 138→139 BPM on UI path and M55 protocol path.
- Pattern Settings focus guard false.
- Sequencer running during focus.
- SEL exit restores `seq.note`.
- Patch-load clears focus.
- ARP and Moog 960 run.
- All eight user slots saved/reloaded.
- Stored preset index 43 survived reload.
- No browser console errors.

### 7.2 Historical failure and correction

- Run #269 / `53260561783` tested commit `771314de6acebc1b336fab269337768146b1eb04`.
- It failed at the newly added hardware-message smoke assertion because `hw_bpm_focus.running` was false after reloading the page to change the MIDI profile.
- The test had not restarted Web Audio after reload. The failure was in the test setup's transport precondition; it did not demonstrate a BPM decoder or UI routing failure.
- Commit `b6a7e846…` added an explicit `M55START()` call before starting the Pattern transport.
- Exact-head run #270 on `b6a7e846…` passed the source and standalone smoke tests, both reporting transport running and zero console errors.

### 7.3 Artifact identity

- Artifact: `dist/m55-pocket.html`.
- Size: 511.7 KiB.
- Artifact ID: `18450397509`.
- Uploaded ZIP SHA-256: `b5c402973f28e49c3cbb4fc1420388ccd051dbe1da13b115f7be10761b80d5cf`.
- The workflow generated `dist/BUILD-METADATA.txt` and `dist/SHA256SUMS`. The inner HTML SHA-256 value is not present in the exposed job log, so it is not asserted here. The ZIP digest must not be presented as the HTML digest.

### 7.4 Historical runs #264 and #265

Runs #264 and #265 remain historical references for the earlier runtime commit and documentation update. They do not replace current-head evidence. Current-head evidence is run #270 on `b6a7e846…`.

## 8. Missing tests and evidence

| Gap | Status | Required evidence |
|---|---|---|
| BPM exactly at 30; negative encoder input cannot go below 30 | NOT-RUN | Add boundary test on model/UI control path |
| BPM exactly at 300; positive encoder input cannot exceed 300 | NOT-RUN | Add boundary test on model/UI control path |
| Full sequencer state snapshot before/after BPM-only adjustment | NOT-RUN | Assert all fields except `seq.bpm` unchanged |
| K2/K3/K4 assignments while BPM focus active | INCONCLUSIVE | Owner decision and focused regression assertions |
| MIDI key/button/encoder events delivered once while BPM focus active | NOT-RUN | Count input events and verify no drop/duplication during focus |
| SEL while save-confirmation mode is active | NOT-RUN | Decide precedence and add lifecycle test |
| Physical M55 raw USB-C MIDI capture | NOT-OBSERVED | Owner-supplied event log from target firmware |
| Physical BLE MIDI capture | NOT-OBSERVED | Separate BLE event log |
| Physical K1 direction/detent count and SEL | NOT-OBSERVED | Device test on target firmware |
| iPhone Safari audio start/resume | NOT-OBSERVED | Device acceptance |
| iPhone MIDI fallback in selected browser/app | NOT-OBSERVED | Device acceptance |
| Physical FM-1 240×240 display fit | NOT-OBSERVED | Device display/controls acceptance |
| C-engine `tests/run_all.sh` | NOT-RUN | Run separately if C-engine validation is part of this PR's release gate |

## 9. Regressions and integration risks

### 9.1 Confirmed integration gap: K2–K4 during focus

**Status: INCONCLUSIVE**

Cause: `layout()` returns a one-element array `['seq.bpm']` while BPM focus is active. K2–K4 therefore receive no parameter descriptor in `knobDesc()` and `turnK()` returns without changing a parameter.

Impact: normal Pattern page controls `seq.on`, `seq.acc` and `seq.len` are unavailable until focus exits.

Proposed resolution: Control Room to decide whether BPM focus should only replace K1 while preserving K2–K4, or whether disabling K2–K4 is an intentional interaction contract. No code change is made by this audit.

### 9.2 Evidence gap: BPM boundaries and state isolation

**Status: NOT-RUN / INCONCLUSIVE**

Cause: exact-head UI smoke verifies one step from 138 to 139, not the endpoints 30 and 300, and does not compare the full sequencer object before and after the edit.

Impact: model bounds and the normalized clamp are source-confirmed, but the explicit regression requirements are not independently demonstrated by dedicated assertions.

Proposed resolution: add boundary and sequencer-state snapshot tests after approval.

### 9.3 MIDI echo/duplication during BPM focus

**Status: NOT-RUN**

Cause: existing MIDI integration tests verify one selected input source and no silent input failover, but the BPM focus smoke does not count concurrent key/button events or prove absence of loopback/duplicate messages while the focus is active.

Impact: general routing tests pass, but the exact BPM-focus concurrency requirement remains unproven.

Proposed resolution: add a focus-active test that sends a K1 event plus a separate note/button event, checks one normalized delivery per injected message and checks note ownership/release.

### 9.4 Documentation inconsistency in encoder mapping

**Status: INCONCLUSIVE**

Cause: the mapping audit records that the pinned platform enum confirms encoder role order, while the top comment in `web/fm1link.js` still says source/platform enum confirmation is outstanding.

Impact: no observed runtime failure; evidence is inconsistent and could mislead later maintainers.

Proposed resolution: reconcile the comment with the source-level evidence. Physical capture must remain a separate acceptance requirement.

### 9.5 Audio input expectation

**Status: UNSUPPORTED**

Cause: no microphone/file audio ingress implementation is present in this WebPlayer source tree.

Impact: synth output/DSP monitoring is covered; live audio-input monitoring is not a feature of this branch. This is not a regression caused by PR #240.

Proposed resolution: if the Control Room expects audio ingress in this WebPlayer project, define it as a separate scoped feature and architecture decision. Do not treat it as part of this BPM PR.

## 10. Files inspected

### Runtime and UI
- `web/ui.js`
- `web/fm1link.js`
- `web/model.js`
- `web/index.html`
- `web/audio.js`
- `web/audio-graph.js`
- `web/transport.js`
- `web/style.css`
- `web/patches.js`

### Tests and build
- `tests/ui_smoke.py`
- `tests/fm1link.test.js`
- `tests/fm1link.integration.test.js`
- `tests/fm1link.autoselect.test.js`
- `tests/song-pattern-contract.test.js`
- `tests/patches.test.js`
- `tests/transport.test.js`
- `tests/run_all.sh` (inspected; not run by current workflow)
- `webplayer-test.sh`

### Existing audit evidence
- `docs/audits/FM1_M55_WEBPLAYER_MIDI_MAPPING_AUDIT_2027-01-02.md`
- `docs/audits/WEBPLAYER_INTEGRATION_BRANCH_AUDIT_2027-01-02.md`

## 11. Physical acceptance boundary

All of the following remain separate from software CI:

| Physical acceptance item | Status |
|---|---|
| FM-1 USB-C MIDI enumeration and bidirectional communication | NOT-OBSERVED |
| FM-1 BLE MIDI communication | NOT-OBSERVED |
| Actual K1 encoder direction and detent count during BPM focus | NOT-OBSERVED |
| Actual physical SEL exit behaviour | NOT-OBSERVED |
| iPhone Safari audio path and resume lifecycle | NOT-OBSERVED |
| iPhone MIDI fallback | NOT-OBSERVED |
| FM-1 240×240 TFT fit and physical control usability | NOT-OBSERVED |

No physical hardware test is claimed by this report.

## 12. Recommendations and next actions

1. **Control Room decision:** confirm whether K2–K4 should remain active with their ordinary Pattern assignments while BPM focus is active.
2. Add explicit BPM boundary tests for 30 and 300.
3. Add a full sequencer-state snapshot assertion to prove BPM focus changes no other sequencer fields.
4. Add MIDI event count/ownership assertions while BPM focus is active.
5. Reconcile the stale encoder-order comment with the source-level mapping audit.
6. Perform USB-C and BLE physical capture separately; then verify K1 and SEL on the actual FM-1.
7. Perform iPhone Safari audio and MIDI-fallback acceptance separately.
8. Keep audio-input ingress out of this PR unless the Control Room explicitly scopes it in.
9. Keep PR #240 Draft until these findings and evidence are reviewed.

## 13. Change and release boundary

This audit adds documentation only. No runtime source, MIDI mapping, preset data, patch schema, storage structure, DSP engine or firmware was changed by the audit report.

- PR merge: not performed.
- Firmware changes: none.
- Firmware flash: not performed.
- Deployment/release: not performed.
- Preset bank mutation: none.
- Controller mapping mutation: none.

**Final audit conclusion:** the Pattern BPM feature is integrated into the correct WebPlayer PR stack and passes exact-current-HEAD software CI, including source and standalone Chromium runs. The integration is not yet fully regression-certified because K2–K4 focus behaviour, boundary/state-isolation tests and focus-specific MIDI concurrency evidence remain unresolved. Physical hardware acceptance remains open. PR #240 should remain Draft.


## 14. Control Room governance and exact-current-HEAD update — 2027-01-02

This addendum supersedes any earlier statement in this report that run #272 or #273 was queued/in progress. It does not change the runtime findings above.

### Control Room reference checked
- Action plan branch: `audit/control-room-action-plan-2027-01-02`.
- Action plan HEAD recorded in central intake issue #245: `41401d43882e0364cca23f3c2405b074bf38c73b`.
- Applicable WebPlayer direction: action-plan section WS-WEB — preserve #213/#215 ancestry, reconcile #233 Pattern BPM with firmware lifecycle, prove browser behaviour only at browser level, and keep patch-bank/editor integration explicit.
- Central intake: [issue #245](https://github.com/d5vnphr62h-lang/moog55/issues/245).
- No specific `CR-DEC-M55-WEB-###` decision was present in the central inbox at this check. No decision code is inferred or invented.
- New firmware lifecycle work is on separate PR #243, branch `fix/pr239-bpm-focus-lifecycle-2027-01-02`, HEAD `c54fa09e62245274eee2015dfc8d89b8dc2e9336`. It is not part of PR #240 and has not been merged into the WebPlayer branch. Firmware PR #239 remains Draft/HOLD and not approved for flash.

### Current PR and branch identity at handoff
- PR #240: OPEN / DRAFT / NOT MERGED.
- Branch: `webplayer/integrated-bank-controller-bpm-2027-01-02`.
- HEAD at the time of this addendum: `f73a19f8191c2e6638a0650017d580a0a7427def`.
- PR base: `webplayer/song-patterns-2027-01-02` at `7b420a4b109b398c73fa014fd915be2e163e12e7`.
- The runtime/test implementation is unchanged after `b6a7e846d4276465570dc76d85a48e68ed01d5b8`; commits `c56239e`, `238f4ede` and `f73a19f` are audit-document changes.

### Updated exact-head CI evidence
- Workflow: WebPlayer standalone validation.
- Command: `sh webplayer-test.sh`, with `REQUIRE_WEBPLAYER_BROWSER_TESTS=1`.
- Run #273 / ID `53262900368`: **PASS** on exact branch HEAD `f73a19f8191c2e6638a0650017d580a0a7427def`.
- Run #272 / ID `53262874182`: **PASS** on earlier documentation HEAD `238f4ede9108fe80a6a2ddd49048a339c4b3f947`; it is supporting history, not a substitute for #273.
- Environment for #273: GitHub Actions Ubuntu 26.04.1, Node 22.24.0, Python 3.12.16, Chromium headless.
- The exact #273 run generated 36 shared patch records, ran the WebPlayer test suite and Chromium smoke tests against source and the generated standalone HTML. Browser output included BPM 138→139, Pattern Settings guard false, transport running during focus, SEL exit restoring `seq.note`, patch-load focus reset, and `console_errors: []`.
- Exact standalone HTML SHA-256 recorded by #273: `d3e81eddb75fb85eb6371920597f4da258d58899dcf04a04f1dacada18f10110`.
- These are browser/host results only. Physical FM-1 acceptance remains **NOT-OBSERVED**.

### Open dependencies retained
1. K2/K3/K4 behaviour during BPM focus remains **INCONCLUSIVE** pending an explicit Control Room decision.
2. Dedicated BPM boundary tests (30 and 300), full sequencer-state immutability assertion, focus-specific MIDI duplication/loss test and SEL-during-save-confirmation test remain **NOT-RUN**.
3. Physical USB/BLE, physical K1/SEL, iPhone Safari audio/MIDI and physical 240×240 TFT fit remain **NOT-OBSERVED**.
4. WebPlayer HOME/preset/SEQ/sequencer-mode BPM-focus reset parity must be reconciled against firmware PR #243. The firmware branch is separate and not integrated into PR #240.
5. C-engine `tests/run_all.sh` remains **NOT-RUN** by the WebPlayer workflow.

### Handoff
The workshop's first governance/status report was posted directly to [Moog Control Room issue #245](https://github.com/d5vnphr62h-lang/moog55/issues/245) as comment [8301558879](https://github.com/d5vnphr62h-lang/moog55/issues/245#issuecomment-8301558879).

No merge, firmware change/flash, deployment, release, branch deletion, licence change, controller mapping change or persistent factory-bank change was performed by this addendum.
