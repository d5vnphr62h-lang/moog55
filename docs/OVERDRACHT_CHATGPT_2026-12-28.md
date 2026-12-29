# Handover to ChatGPT — From Separate Proposals to One Firmware Line

Date: 2026-12-28. From: Claude, at the owner's request. Roadmap: issue #168.

## Owner's Assignment

Consolidate everything of value and continue toward firmware that approximates the Moog System 55 as closely as possible: use all FM-1 controls, implement as many modules as feasible, include the two new patches, and support at least two voices through the 952.

Proposals previously set aside are worth investigating. **No proposal may silently disappear.**

## Starting Point

`claude/m55-base-2026-12-28` (Draft PR #169). Code HEAD `e46f8db`: host CI, storage harness and target build succeeded (see #168). Not tested on hardware.

## Working Rules

1. Work on #169 or a branch based on it. One PR/topic per step; after each step, run tests and add a note to #168.
2. Every open PR in the appendix must receive a verdict: **ADOPT**, **TEST**, **ALREADY PRESENT** or **REJECT**, with reason and evidence (SHA, file, test). "Not applicable", "HOLD" or "later" without a reason is not sufficient.
3. "Conflict" means manually port the relevant change, not skip it. First check whether the content is already present through another route.
4. Do not merge everything blindly: nothing to `main`, do not delete anything, do not change licenses and do not flash without the owner's approval.
5. Do not create another audit or proposal document while an existing proposal on the same subject still lacks a verdict.

## Review First, in This Order

| # | Topic | Reference | Required action |
|---:|---|---|---|
| 1 | Second voice through 952 (DUO) | #165, #162 note 3 | #165 is mono retrigger only. Build low note → voice 1, high note → voice 2; measure CPU. |
| 2 | Duplicate audio during USB-host playback | #116 | Not included in #169. Check whether the fault still exists and port the fix if required. |
| 3 | Panic replay and patch ranges / CC / StateSync | #110–#112, #115, #117 | #109 and #106 are included; the others are not. Decide each PR separately. |
| 4 | Display matching the web player (module diagram, graphs) | #160, #162 INT-2 | Control areas are present; the diagram is missing. |
| 5 | Loader with dual-JEDEC check | integrate/gemini-audit-2026-12-28, #162 INT-3 | Repair first: never block UBOOT; read JEDEC again. |
| 6 | Freely patchable audio path | #134, #139, PatchGraph planner on integration branch | The planner does not yet drive audio; define module IDs. |
| 7 | Missing modules 911A, 995, 994, 904B, 914, 961, 962, 921A/B | #167, #17, #16 | One module at a time, with a control scheme (all physical buttons are already assigned to pages/SEL). |
| 8 | 64-step multitrack sequencer and CI partitioning | #167 | Assign a verdict; sequence work after the first flash. |
| 9 | Web-emulator test failure | #162 WP1-1 through WP1-4 | Retain the latest framebuffer; EDIT press must be ≥80 ms. |
| 10 | Bluetooth, CPU, memory and display on a real FM-1 | — | Never demonstrated. Measure during the first flash; do not keep researching this on paper. |

First flash: only with a computer as a fallback, identified chip ID and a complete backup (#162 notes 7 and 8).

## Appendix: Open PRs Compared with e46f8db

Determined with Git and full history. "Already present" means the head commit is contained in #169. "Clean/conflict" describes a trial merge only; it says nothing about quality.

| PR | Trial status | Title | Verdict |
|---:|---|---|---|
| #167 | conflict | Reconcile prior M55 proposals and add missing research plans | |
| #166 | conflict | Add PULSE VAR and SOLAR BRASS VAR patches | |
| #165 | already present | Add bounded 952-inspired mono retrigger controller | |
| #164 | clean | Moog55 repository cleanup and cross-project audit | |
| #163 | already present | Bound fm1-base BLE diagnostic formatting | |
| #161 | clean | Shared FM-1 verification method for M55 | |
| #160 | already present | FM-1 full display and control areas matching the web player | |
| #158 | clean | MIDI event identity and state reconciliation review | |
| #157 | clean | Harden S960 boundary and stereo clipping regressions | |
| #156 | clean | Map PR #150 host evidence and remaining gates | |
| #153 | conflict | Use Intel macOS runner for FM1Kit audit | |
| #150 | already present | M55 firmware candidate: #149 + #103 + #105 + #93 | |
| #149 | already present | Isolated M55 user-patch persistence audit harness | |
| #145 | conflict | RemoteFM1 production opt-in with release safety | |
| #144 | conflict | Isolated RemoteFM1 runtime adapter | |
| #143 | conflict | Selectively port RemoteFM1 protocol modules | |
| #142 | conflict | Document M55 boundary to generic FM-1 interop proposal | |
| #141 | conflict | Moog Modeler 55 project status and handover | |
| #140 | conflict | Protect RemoteFM1's 27 musical keys from MIDI Learn | |
| #139 | conflict | PatchGraph R-05 legacy adapter fixture parity | |
| #137 | conflict | Independent Gemini second-pass audit package | |
| #135 | conflict | Roland audit applicability for Moog55 | |
| #134 | conflict | Freely patchable audio path design (mixer, VCF, VCA) | |
| #133 | conflict | Cabinet display styling and visible patch cables | |
| #132 | conflict | Rebuilt standalone bundle with 27-key protection | |
| #130 | conflict | FM-1 automatic MIDI identification and control-map contract | |
| #129 | conflict | Integrate PR #125 PWM parity and PR #128 DSP readiness | |
| #128 | conflict | Enforce M55 v2 DSP readiness checks (#127) | |
| #126 | conflict | Work log and minor corrections for PR #120 | |
| #125 | conflict | Close C/JS PWM patch-cable parity gap | |
| #124 | conflict | Interactive System 55 cabinet and patch cables | |
| #122 | conflict | M55 v1.2 general architecture and integration contract | |
| #120 | conflict | M55 v1.2 A2 and strict JSON validator reconciliation | |
| #118 | conflict | Isolated M55 v1.2 A+C registry and simulator prototype | |
| #117 | conflict | Fetch pinned AC79 SDK commit from stable mirror | |
| #116 | conflict | Prevent double audio during USB-host playback | |
| #115 | conflict | Enforce 16 total M55 preset positions | |
| #114 | conflict | FM-1 BLE platform findings relevant to Moog55 | |
| #113 | conflict | Harbor Android audio real-time lessons | |
| #112 | conflict | Integrate M55 parameter StateSync and reconnect flow | |
| #111 | conflict | Transactional MIDI parameter state sync | |
| #110 | clean | Versioned M55 parameter snapshot codec | |
| #109 | already present | Fix P1 panic queue replay and DSP patch range truncation | |
| #108 | conflict | Record stock V16 one-way FM-1 MIDI finding | |
| #107 | conflict | Hint when custom FM-1 panel traffic uses STOCK profile | |
| #106 | already present | Bounded MIDI CC input and prioritized note releases | |
| #105 | already present | Clarify M55 preset bank: stored patches plus INIT buffer | |
| #104 | already present | FM-1 panel MIDI control output | |
| #103 | already present | Ordered 921B hard sync between oscillators | |
| #102 | already present | Dual-911 envelope parity in web player | |
| #93 | already present | Android and desktop MIDI compatibility | |
| #92 | already present | Extract 921A/921B oscillator waveform core | |
| #91 | already present | Extract 904A ladder filter into a tested module | |
| #89 | conflict | Align web FX time controls with FM-1 firmware | |
| #88 | conflict | Preserve dual-911 retriggers inside active trigger pulse | |
| #87 | conflict | Expose dual 911 envelopes in the FM-1 web editor | |
| #82 | conflict | Prevent late Moog 960 catch-up bursts and short gates | |
| #81 | already present | Integrate dual 911 envelopes into native M55 firmware | |
| #80 | conflict | Verify dual 911 C and AudioWorklet sample parity | |
| #79 | already present | iPhone FM-1 package audit and install path | |
| #78 | already present | Stereo render path and web player parity | |
| #77 | already present | Native Moog 960 sequencer and FM-1 editor | |
| #75 | conflict | Fix RemoteFM1 panel CC channel decoding | |
| #74 | clean | Universal FM-1 MIDI control paths | |
| #72 | already present | First native M55 FM-1 prototype | |
| #67 | conflict | Integrate PR #56/#59/#60 and add editable patch graph | |
| #60 | conflict | MIDI channel ownership, C/JS parity and patch bank | |
| #59 | conflict | iOS-safe diagnostics, opt-in telemetry and FM-1 plug-and-play | |
| #58 | conflict | Passive iPhone diagnostics in the live web player | |
| #57 | conflict | Opt-in diagnostics telemetry and runtime-aware FM-1 MIDI pairing | |
| #56 | conflict | Fail-closed tests, dual 911 and note ownership | |
| #50 | conflict | Define independent EG-A / EG-B integration contract | |
| #43 | conflict | Moog black, silver, orange and ochre LCD palette | |
| #35 | clean | POSIX clock declarations in host benchmark | |
| #34 | clean | Complete M55 Pocket conversation handoff | |
| #33 | conflict | Moog-inspired palette for FM-1 LCD | |
| #32 | clean | Evaluate Gemini C11 repair report and define implementation gate | |
| #31 | clean | Audit FM-1 public API and Gemini repair ZIP | |
| #30 | clean | Focused Claude handoff for real System 55 implementation | |
| #29 | clean | Review Gemini C11 engine candidate and prepare follow-up audit | |
| #25 | clean | Concrete Gemini M55 engine implementation task | |
| #24 | clean | Gemini review brief for M55 Pocket architecture contract | |
| #23 | clean | Focused Gemini second-pass audit brief | |
| #22 | clean | Maintainer cross-check of fm1-base audit | |
| #21 | clean | Gemini fm1-base firmware audit brief | |
| #20 | clean | Triage Gemini review for firmware path | |
| #19 | clean | Complete M55 Pocket handoff for Claude and Gemini | |
| #18 | clean | Repository map and licensing policy | |
| #17 | conflict | Gemini collaboration guide and source-checked 1974 System 55 catalogue | |
| #16 | conflict | First executable System 55 module-graph DSP slice | |
| #15 | conflict | Audit Claude handover, upstream licenses and C engine | |
| #14 | clean | Code and license audit: M55 Pocket / RemoteFM1 | |
| #13 | conflict | RemoteFM1 MIDI and AudioWorklet test page | |
| #12 | clean | RemoteFM1, full Moog modulation and flashable firmware | |
| #9 | clean | Note that Bluetooth has not been tested | |
| #8 | clean | Gemini project instructions | |
| #3 | clean | M55 Pocket repository and platform feasibility audit | |

---

## ChatGPT Reconciliation and Test Status — 2026-12-28

The full reasoning behind the 97 PR verdicts is in [the PR reconciliation and test plan](audits/PR_RECONCILIATIE_EN_TESTPLAN_2026-12-28.md). The table above is an index only; the audit records the content, evidence boundary and remaining action for each PR.

Verdict summary: **24 ALREADY PRESENT, 11 ADOPT, 41 TEST, 21 REJECT**. PR #166 was corrected: both patch files were included in #169 with the same Git blob SHAs; the earlier statement that there was no common base was wrong. A full merge of #166 is not needed to preserve those two files.

### New Claude input: PR #170 loader

Claude opened PR #170 from #169 HEAD `706a7b44`, branch `claude/m55-loader-2026-12-28`, commit `1aad321bb9c343398f04f8d6e1345e8bf0db9494`.

- Target job run 52389557776: SUCCESS, including loader patch application and package generation.
- Host validation run 52391133309: SUCCESS.
- Dependent FM1Kit static package/recovery audit: QUEUED.
- The workflow checks the loader gate using two `grep` checks. This proves static presence, not runtime behavior for JEDEC errors, UBOOT handoff or flash-write blocking.
- No physical hardware, rescue or unknown-chip test was performed.
- PR #170 remains a separate Draft; do not silently include it in #169.

### Current #169 CI

On HEAD `706a7b4454a662ea35825089286d8e19989b33e8`:
- Host validation run 52389382632: SUCCESS.
- User-patch persistence run 52389382646: SUCCESS.
- Target job run 52389382706: SUCCESS.
- Dependent FM1Kit package/recovery audit: QUEUED.

### Next focused test steps

1. Obtain final status for both queued FM1Kit jobs; adopt #153's Intel runner only after confirming the runner label and capacity are available.
2. Port the #82 S960 scheduler fix selectively and test host + target.
3. Add #128 filter-stability and voice-stealing gates to the current engine test chain.
4. Port #157 persistence and #88/#80 dual-911 regressions separately and test them.
5. Design and test DUO through the 952 as an explicit owner requirement; #165 itself remains mono retrigger.
6. PatchGraph production renderer and module diagram remain open; the current graph planner is not an audio graph.

No merge to main, no flash, no license change and no PRs closed.

### Work after reconciliation — S960 (#82)

The targeted scheduler fix from #82 was added to this base branch in commit `5700603d6b088635283a9c84d12eac103e522905`:
- helper: `firmware/app/s960_scheduler.h`;
- seven unit assertions: `firmware/app/tests/s960_scheduler_test.c`;
- `app.c` re-anchors after a half-stage and calculates gate-off from dispatch;
- host workflow runs the new unit test.

Local strict C11 unit test: **PASS**. GitHub CI on the exact commit initially showed push-host run 52391812708 IN_PROGRESS; PR-host run 52391818011 QUEUED; target run 52391818114 QUEUED; persistence run 52391818113 QUEUED. The fix remained CI-PENDING until those jobs completed.

Final S960 result on commit `5700603d6b088635283a9c84d12eac103e522905`: push-host run 52391812708 **SUCCESS** (scheduler step SUCCESS), PR-host run 52391818011 **SUCCESS**, persistence run 52391818113 **SUCCESS**, target job in run 52391818114 **SUCCESS**. The dependent FM1Kit audit remained QUEUED. The scheduler fix is CI-PROVEN for these host/persistence/target gates; hardware timing remains open.

### DSP readiness #128 — test expansion started

The next step was added without changing production DSP:
- `engine-c/test_m55_filter_stability.c`: 60 filter combinations with finite-value and saturation assertions.
- `engine-c/test_m55_voice_steal.c`: release-first and oldest-held fallback.
- Both tests added to strict-C11 `build_and_test.sh` and ASan/UBSan tests, and to `run_sanitizers.sh`.
- HEAD: `ce95efde5183e3fab0008bff89d888c8e635d356`.

CI initially showed host run 52392064363 QUEUED; target run 52392064462 QUEUED; persistence run 52392064364 QUEUED. The test expansion remained CI-PENDING until exact runs completed.

DSP readiness #128 is now CI-PROVEN on corrected HEAD `947ea8fcaed22ddaa2ccb4dfcd7742c42df80262`. The first run failed only because the upstream test used stale field `vcf_s`; it was adapted to current `vcf.stage`. Corrected host run 52392213604 **SUCCESS** (including 60 filter combinations, voice-steal, ASan/UBSan and S960 test); persistence run 52392213544 **SUCCESS**; target job run 52392213590 **SUCCESS**. FM1Kit package/recovery audit remained QUEUED.

### PR #157 regressions — run on 707ee52

- Stereo near-clipping/fold-down regression added to `engine-c/test_m55_dsp_regression.c`.
- Schema-2 S960 legacy clock boundary added to persistence harness: 20.0 Hz accepted, `nextafter(20.0)` and 25 Hz rejected.
- Persistence run 52392501607: SUCCESS (log contains `PASS M55-S960-LEGACY-CLOCK-BOUNDARY`).
- Host run 52392501701: canonical engine suite and all host steps SUCCESS.
- Target job run 52392501728: SUCCESS.
- FM1Kit package/recovery audit remained QUEUED.

### PR #88 dual-911 retrigger fix — CI-PROVEN on 7a1a8743

C engine and AudioWorklet now both reset their `trigger_prev` flags on every Note On in dual-911 mode. C and JS regression tests prove retriggering within the active 1 ms trigger pulse. Host validation run 52392785324 **SUCCESS**, including C engine suite, JavaScript AudioWorklet tests and other host checks. Target job run 52392785260 **SUCCESS**; FM1Kit audit QUEUED. Persistence run 52392785205 was still IN_PROGRESS at the last check (fm1-base storage job SUCCESS).

### PR #88 / #80 dual-911 regressions — CI-PROVEN

On #88 HEAD `7a1a8743`: C and JS retrigger tests passed in host run 52392785324; persistence run 52392785205 subsequently SUCCESS; target job run 52392785260 SUCCESS; FM1Kit audit QUEUED.

On #80 parity HEAD `9b2069a000c9126d84644dc729c8506180343b84`:
- A 10-second C/AudioWorklet parity test (480,000 samples per EG) was added and run in the host workflow.
- Host run 52393071244 SUCCESS; persistence run 52393071315 SUCCESS; target job run 52393071258 SUCCESS.
- FM1Kit package/recovery audit remained QUEUED.

### WP1 WASM emulator — keep separate from #169

The existing branch `experiment/m55-wp1-wasm-emulator-2026-12-27` is at HEAD `c6a68ed` and is 22 commits ahead / 108 behind the current #169 base (merge-base `d6c6675`). The earlier WASM/browser PASS (run 52180277163) belongs to older HEAD `60f39ee`, not to the current branch or #169.

The WP1 smoke test still has four known gaps: framebuffer overwritten after 120 ms, invalid -1 baseline, pointer press shorter than 80 ms, and only one key/OCT+ checked through aria state. The latest WP1 head has no demonstrated new successful workflow run. Do not merge it into #169; first fix the tests and run a new exact-HEAD WASM workflow on the separate branch.

### Hardware and package gates

FM1Kit package/recovery audit remains QUEUED on recent #169/#170 target runs. No physical flash or hardware test. JEDEC has not been measured; Android readback is not a proven restore. First flash remains blocked until a computer or an independently proven rescue/restore route is available. DUO through the 952 and the PatchGraph production renderer remain open.

### Current HEAD and PR #170 base check

Current #169 HEAD: `43068fecb72158d9f2cca13f35757fe77904c0f1`. The last code change is #80 at `9b2069a`; later commits change only audit/handover documentation. All host/persistence/target jobs on 9b2069a are green; FM1Kit audit remains QUEUED.

PR #170 remains on loader commit `1aad321`, with merge-base `706a7b44`; against the current #169 branch, #170 is **1 ahead / 35 behind**. The earlier #170 target/host PASS applies only to its older base. After approval, selectively port the loader patch to current #169 HEAD and rerun tests. Do not merge the full branch without that step; mask-ROM/rescue remains HARDWARE-PENDING.

### Standalone bundle and latest test baseline

The dual-911 retrigger fix was also updated in both embedded worklet copies in `dist/m55-pocket.html`. Host CI now checks the standalone bundle and tracks changes to the JS worklet, engine tests, parity fixtures and dist bundle.

Latest code/workflow test HEAD: `df5c61a01059d505db0bde59620b30af4b06f4cd`:
- Host validation run 52393766669: **SUCCESS** (C, JS, standalone bundle consistency, dual-911 parity, S960, app harnesses, benchmark, firmware acceptance and USB-host audio).
- Persistence run 52393766665: **SUCCESS**.
- Target run 52393766650: target job **SUCCESS**.
- FM1Kit package/recovery audit: **QUEUED**.

Later commits up to the current branch HEAD change documentation only. No physical hardware validation.
