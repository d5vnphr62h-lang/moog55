# WebPlayer integration handover — 2027-01-02

Repository: `d5vnphr62h-lang/moog55`
Control Room branch: `audit/control-room-baseline-2027-01-02`
Scope: WebPlayer preset bank/editor continuity, M55 FM-1 controller profile, contextual Pattern BPM control.
Audit type: GitHub branch/PR metadata, commit ancestry comparison, source inspection and exact-head workflow evidence.

## Executive finding

The active standalone WebPlayer foundation is the PR #207 line, not the older PR #195 branch. PR #195 remains an historical source/audit reference on a firmware-integration-derived branch and must not be used as the current integration base.

The 32-factory-patch bank, RAM-only INIT, eight browser-local user slots, WebPlayer AudioWorklet, Cabinet/Cable/Matrix editor and transport are present in the standalone line inherited by PR #207. PR #233 is based on the controller-profile line descended from that standalone baseline, so it retains the bank/editor foundation. However, PR #233 and PR #215 are sibling candidates and have diverged. PR #233 contains controller-profile work plus BPM UX, but does not contain the later visual-controls/event-log refinement from PR #214 that is included in PR #215.

**Do not treat PR #233 as the integrated WebPlayer candidate.** The next integration candidate should be based on PR #215's exact head and carry the BPM-specific runtime/test changes from PR #233 after conflict-aware reconciliation.

## Branch and PR inventory

| PR | Branch / head | Base | State / evidence | Disposition |
|---|---|---|---|---|
| #195 | `feature/webplayer-expanded-editor-2026-12-31` @ `6c0468c15c49b4891880b33ec57651e744030577` | `claude/m55-integration-2026-12-31` | Open Draft; historical 32-bank/editor candidate | Keep as audit/source reference only; not the clean standalone baseline |
| #207 | `webplayer/ios-hud-fullscreen-2027-01-01` @ `ab514734908217ace7eb041ea3746ac7504c7677` | `shared/m55-contracts-v1-2026-12-31` | Open Draft; exact-head standalone validation reported successful | Active standalone foundation, with earlier #199/#206 work in its ancestry |
| #213 | `webplayer/fm1-m55-controller-profile-2027-01-02` @ base used by #233: `7cbf8d4c2aae6106754fcfd1995f1d5e3b858ca6` | PR #207 line | Open Draft; M55 profile mapping source-audited; physical USB/BLE captures outstanding | Controller-profile contribution |
| #214 | `webplayer/visual-controls-2027-01-02` @ `2f908c364036f686f722c91715590bd3d9bf4c29` | PR #207 line | Open Draft; event-log and HUD refinement; its own latest CI not confirmed here | Visual-controls contribution |
| #215 | `webplayer/m55-controller-visual-2027-01-02` @ `0ec0b1e1329d58eb2e8a6ac28e6706186587e47e` | `webplayer/ios-hud-fullscreen-2027-01-01` @ `ab514734908217ace7eb041ea3746ac7504c7677` | Open Draft; exact-head workflow #53227579820 SUCCESS | Preferred integration base for controller + visual-controls |
| #233 | `webplayer/m55-sequencer-bpm-ux-2027-01-02` @ `0cf47e8653a13689585c29510e5ec24bea2e9151` | `webplayer/fm1-m55-controller-profile-2027-01-02` @ `7cbf8d4c2aae6106754fcfd1995f1d5e3b858ca6` | Open Draft; latest exact-head workflow #53254281321 FAILURE | BPM implementation exists, but latest browser test is red |

## Verified ancestry and divergence

GitHub compare result:

- Base: PR #215 head `0ec0b1e1329d58eb2e8a6ac28e6706186587e47e`
- Head: PR #233 head `0cf47e8653a13689585c29510e5ec24bea2e9151`
- Status: `diverged`
- BPM branch ahead by 10 commits; controller/visual branch behind by 5 commits.
- Merge base: `88660e74b331e3962a73981b0ab0368ce1f25c16`.

The reverse comparison confirms the same relationship. The PR #215 side contains the visual-controls changes from #214; the BPM side contains the BPM runtime/test changes. The diff inventory includes `web/ui.js`, `tests/ui_smoke.py`, `tests/fm1link.test.js`, `web/index.html`, `web/style.css`, and the MIDI mapping audit document. This is a genuine sibling-branch integration task, not a simple fast-forward.

## BPM feature contract currently present in PR #233

- Pattern sequencer only; Moog 960 remains on its independent clock-Hz page.
- On the Pattern editor page (`S.page === 0`), ENV toggles temporary BPM focus.
- While focused, K1 is assigned to `seq.bpm`; the normal step-note assignment is restored when focus exits.
- SEL exits BPM focus before performing normal page navigation.
- BPM adjustment commits through the existing patch/transport state; the stated firmware range is 30–300 BPM.
- The latest test adds a page-context restriction so ENV does not activate BPM focus from Pattern Settings.

## Exact-head CI finding for PR #233

Workflow run: [53254281321](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53254281321)
Tested head: `0cf47e8653a13689585c29510e5ec24bea2e9151`
Job: `164918458872`
Result: **FAIL** in the independent WebPlayer validation job, at the new `tests/ui_smoke.py` BPM-focus assertion.

The preceding checks in the same job passed, including:
- patch bank and generator checks: 32 factory patches + RAM-only INIT;
- patch editor / Cabinet / Matrix checks (9);
- WebPlayer transport checks (10);
- M55 FM1LINK tests (27) and input auto-selection tests (10);
- standalone bundle generation.

The failure is in the BPM browser-smoke sequence. After the test moves from Pattern page 0 to another page, it presses ENV. Since BPM focus is intentionally restricted to Pattern page 0, ENV follows its normal mode-button behaviour and enters the ENV module. The test then presses SEL and ENV without first returning to SEQ, so the final observed layout is `eg.model`, not `seq.bpm`. This is a test-navigation/fixture defect in the current sequence; it is not evidence that the K1 BPM path itself has failed. The feature remains **NOT-ACCEPTED** until the fixture is corrected and the exact new head passes.

Earlier run #53253331969 tested ancestor `0ca7aed128e48e921ab02a0416d6437bb4f0b656`, not the current head; it cannot be used to claim current-head success. The current head has no successful combined status.

## Integration recommendation

1. Use PR #215 head `0ec0b1e1329d58eb2e8a6ac28e6706186587e47e` as the integration base. It already combines #213 controller mapping and #214 visual controls on the clean standalone WebPlayer line.
2. Port/reconcile only the BPM-specific changes from PR #233:
   - `web/ui.js`: `seqBpmFocus`, page-0 guard, K1 assignment and SEL exit;
   - `tests/ui_smoke.py`: BPM interaction coverage, with corrected navigation.
3. Correct the smoke test by explicitly returning to Pattern SEQ editor after verifying that ENV on Pattern Settings does not activate BPM focus. The current test incorrectly assumes the ENV button leaves the app in SEQ mode.
4. Preserve and rerun the full standalone WebPlayer suite, including bank, user-slot persistence, editor, transport, FM1LINK and exact standalone HTML Chromium tests.
5. Check the integrated candidate's ancestry and changed-file list; no duplicate or stale UI/MIDI test logic may be silently dropped.
6. Tie all green claims to the exact integrated head and workflow. Physical USB-C/BLE and iPhone Safari acceptance remain separate L4/device gates.

## Acceptance matrix

| Area | Current evidence | Status |
|---|---|---|
| 32 factory patches + RAM-only INIT | PR #233 failed-run log passed bank checks | PASS on tested head for bank checks |
| Eight browser-local user slots | PR #233 failed-run log reached persistence checks; all eight slot values round-tripped | PASS on tested head for storage checks |
| Cabinet/Cable/Matrix editor | 9 tests passed in PR #233 failed-run log | PASS on tested head for host tests |
| Pattern transport / Moog 960 | 10 tests passed in PR #233 failed-run log | PASS on tested head for host tests |
| M55 MIDI profile | 27 FM1LINK tests passed in PR #233 failed-run log | PASS on tested head for software tests |
| BPM focus runtime interaction | Browser assertion failed due to test navigation sequence | NOT-ACCEPTED; fix fixture and rerun |
| PR #215 visual-controls changes present in PR #233 | Commit comparison says branches diverged; #233 does not contain #214 side | NOT-INTEGRATED |
| Physical FM-1 USB-C/BLE | No physical capture in this audit | NOT-RUN |
| iPhone Safari | No device acceptance in this audit | NOT-RUN |

## Change controls

- No PR was merged or closed.
- No firmware was built, flashed or deployed by this audit.
- No product runtime or patch-bank source was modified.
- No release or Pages root change was made.
- PR #195 remains a historical reference; do not silently merge it into the standalone line.
- Keep this handover and subsequent exact-head evidence linked from the Moog Control Room.
