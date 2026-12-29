# M55 — Substantive PR Reconciliation and Test Plan

Date: 2026-12-28  
Base branch: `claude/m55-base-2026-12-28`  
Baseline: PR #169, original M0/M1 HEAD `e46f8db5adf74b818bf4e68b48ad26db9229cb69`; currently observed HEAD `706a7b4454a662ea35825089286d8e19989b33e8`.

## 1. Purpose and Review Method

This document provides verdicts for the 97 PRs inventoried in the #169 handover. The four verdicts mean:

- **ALREADY PRESENT** — relevant content is demonstrably included in the #169 baseline or a later commit. This does not automatically approve all original PR content.
- **ADOPT** — a bounded design, test contract or fix is still needed; port only the relevant part and revalidate it on the current base.
- **TEST** — useful content exists, but application, compatibility, regression coverage or evidence on the current base is missing.
- **REJECT** — do not use as a current change or implementation base. Historical observations may be retained as context.

A conflict-free trial merge is not evidence of quality. A conflicting PR must be assessed on its substance, not rejected merely because Git reports a conflict. None of these verdicts authorizes a merge to `main`, flashing, a license change, or closing/deleting PRs.

## 2. Baseline and Evidence

### PR #169 — Current Status

The #169 branch contains #150 + #165 + #160, the 911 release fix, the two new factory patches and the USB-host-audio fix.

| Check on current HEAD `706a7b44` | Run | Status | Meaning |
|---|---:|---|---|
| M55 FM-1 host validation | 52389382632 | **SUCCESS** | Host build, engine regressions, app harnesses and USB-host-audio test |
| User-patch persistence harness | 52389382646 | **SUCCESS** | Persistence/migration harness |
| M55 FM-1 target package — target job | 52389382706 | **SUCCESS** | PI32v2 target build and package generation |
| FM1Kit static package and recovery audit | part of 52389382706 | **QUEUED** | Package audit not yet completed |

This corrects the earlier snapshot, which showed the entire target run as queued: the target job has since succeeded, but the dependent macOS FM1Kit audit remains queued. See [run 52389382706](https://github.com/d5vnphr62h-lang/moog55/actions/runs/52389382706).

### PR #170 — Latest Claude Input: Loader

After #169, Claude created PR #170 from #169 HEAD `706a7b44`, branch `claude/m55-loader-2026-12-28`, commit `1aad321bb9c343398f04f8d6e1345e8bf0db9494`.

- Target job in run [52389557776](https://github.com/d5vnphr62h-lang/moog55/actions/runs/52389557776): **SUCCESS**. Applying the loader patch to the pinned BSP, target build, package check and artifact upload succeeded.
- Host validation run 52391133309: **SUCCESS**.
- Dependent FM1Kit audit in run 52389557776: **QUEUED**.
- The workflow checks the loader gate with two `grep` checks. This proves static presence, not runtime behavior for JEDEC errors, UBOOT handoff or flash-write blocking.
- No physical hardware, rescue or unknown-chip test was performed.

The patch gates erase/program and update paths with `ldr_flash_ok`, attempts to read JEDEC up to three times and reports `UNSUPPORTED / NO FLASH WRITES` for an unknown chip. The PR title correctly notes that mask-ROM recovery remains open. Code and build evidence do not prove that an external rescue tool or ROM updater can safely recover both chip variants. PR #170 therefore remains a separate Draft topic and must not silently be treated as complete recovery evidence in #169.

### Evidence Labels

- **CI-PROVEN:** only for the exact stated commit and the specific successful job.
- **DESIGN PROPOSAL:** architecture, module order or test contract without execution evidence.
- **UNVERIFIED:** a substantive claim without a suitable test.
- **HARDWARE-PENDING:** physical FM-1, chip ID, display, MIDI, audio, CPU/WCET and recovery.
- A target build proves compile/link/package for the pinned SDK; it does not prove correct operation on the device.

## 3. PR Verdicts — ALREADY PRESENT (24)

### Native Firmware, DSP and MIDI

- **#165 — ALREADY PRESENT.** `engine-c/modules/m55_952_ctrl.[ch]` and `test_m55_952_ctrl.c` are in #169. This is the bounded 952-inspired monophonic note-priority/retrigger controller. It is explicitly not a two-voice DUO implementation. The owner's requirement for at least two simultaneous voices remains open.
- **#150 — ALREADY PRESENT.** The firmware candidate provides the platform, engine and storage base for #169. The current candidate uses fm1-base pin `e635cda7a27e30d6d20876a5ae2eefac511e4705`; older branches using `aa90426` must not be treated as identical.
- **#149 — ALREADY PRESENT.** The isolated user-patch persistence harness is included as `firmware/app/tests/user_patches_harness.c`; its workflow on current #169 HEAD is SUCCESS.
- **#109 — ALREADY PRESENT.** Panic queue ownership/replay and patch-range handling are included through app code and `panic_ownership_harness.c`. The current host workflow runs this harness.
- **#106 — ALREADY PRESENT.** Bounded CC input and prioritized note release/patch handoff are present in app code and `cc_handoff_harness.c`; current host validation is SUCCESS.
- **#105 — ALREADY PRESENT.** The old factory-bank/INIT/user-patch distinction has been replaced by the current explicit layout of 14 factory + INIT + 4 user. The old total of 16 is no longer the current storage layout.
- **#104 — ALREADY PRESENT.** FM-1 panel MIDI output is present in the firmware app. This does not prove that every physical button/encoder has been validated on a real FM-1.
- **#103 — ALREADY PRESENT.** Ordered 921B hard sync is present in the current DSP engine. Exact physical FM-1 control behavior and hardware WCET remain separate gates.
- **#102 — ALREADY PRESENT.** Dual-911 AudioWorklet/web-player parity is present in the existing web engine. This is not proof that every native firmware route is connected to both envelopes.
- **#93 — ALREADY PRESENT.** Android/desktop MIDI compatibility foundations exist in the web player. This does not prove every USB/BLE combination on the FM-1.
- **#92 — ALREADY PRESENT.** The 921A/921B oscillator core has been extracted in the existing DSP implementation. This is not a complete historical 921 bank or all modulation paths.
- **#91 — ALREADY PRESENT.** The 904A ladder filter is an existing engine module with regression tests. Further filter modules from #167 remain separate work.
- **#81 — ALREADY PRESENT.** Native dual-911 contour state and test foundations exist in engine-c. This does not satisfy the 952 DUO owner requirement.
- **#78 — ALREADY PRESENT.** The stereo render path exists in engine-c. This does not prove a stereo FM-1 output; the firmware baseline remains mono.
- **#77 — ALREADY PRESENT.** The native 960 sequencer and editor exist. The late-dispatch/gate-deadline fix from #82 is still missing and is adopted separately.
- **#72 — ALREADY PRESENT.** The native M55 FM-1 prototype is part of the firmware line on which #150/#169 build.
- **#50 — ALREADY PRESENT.** Independent EG-A/EG-B state and contour parameters exist in the current engine through later dual-911 work. Not every possible EG2 modulation route is thereby supported.
- **#116 — ALREADY PRESENT.** The USB-host-audio exclusivity fix is included on #169 HEAD `706a7b44`. `firmware/app/tests/usb_host_audio.txt` proves in host simulation that the internal synth remains silent while the host audio stream is open and returns after it closes. A silent but open stream also mutes; BLE-only is not detected. No hardware test.
- **#125 — ALREADY PRESENT.** PWM destinations and DSP render logic exist in the current engine; `test_pwm_and_per_voice_filter_state()` is in `engine-c/test_m55_dsp_regression.c`. The additional filter-stability and voice-stealing gates from #128 are not thereby included.
- **#163 — ALREADY PRESENT.** The bounded BLE diagnostic patch and check script are in #169. This is platform diagnostics, not BLE-MIDI hardware evidence.
- **#160 — ALREADY PRESENT.** The 240×240 display and four control areas are in the #169 baseline. The web-player module diagram/graphs are still missing. Canvas buffer: 115,200 bytes total; incremental cost over 240×144 is 46,080 bytes.
- **#79 — ALREADY PRESENT.** The FM1Kit package-audit workflow exists. Workflow presence is not a successful audit on current HEAD: the macOS job is queued.
- **#9 — ALREADY PRESENT as an evidence boundary.** The note that Bluetooth has not been tested on real hardware remains correct. This is not an implementation PR; hardware testing remains HARDWARE-PENDING.
- **#166 — ALREADY PRESENT.** Both new patch files are included in #169 with the same Git blob SHAs as PR #166. Generator/header use 14 factory patches, INIT index 14 and 4 user slots: 19 positions total. The earlier claim that #166 had no common base was incorrect; the content-level trial merge conflicted, but the two patch files were copied separately and identically.

## 4. PR Verdicts — ADOPT (11)

- **#167 — ADOPT as the guiding design.** Module sequencing, a 64-step multitrack sequencer and CI validation partitioning are useful plans. None is implementation evidence by itself. First define missing module/control contracts; do not assume eight-voice polyphony as the v1 baseline.
- **#164 — ADOPT as project-specific audit findings.** The cross-project audit helps prevent duplicate implementation and scope mixing. Bring only M55-relevant findings into M55 documentation; generic interop agreements belong in fm1-interop-specs.
- **#161 — ADOPT as a verification method.** V0 host → V1 emulator/WASM → V2 target build → V3 package/emulator → V4 physical FM-1 is a useful ladder. Explain the relationship between fm1-base and fm1-emu pins and map generic labels to formal M55 statuses. A package audit is not execution of native firmware.
- **#158 — ADOPT as the MIDI state contract.** Event identity, ownership, full-state reconciliation and Master/CC contracts are needed for reliable reconnect/panic. First check compatibility with existing note ownership and #165; do not change wire format or CC behavior without separate test vectors.
- **#142 — ADOPT as a scope boundary.** Keep the M55 project protocol, RemoteFM1 and generic FM-1 interop separate. Preserve the documentation boundary; do not adopt a placeholder ID such as experimental `0x7D` as a production protocol.
- **#134 — ADOPT as the audio-graph design.** The freely patchable route must eventually drive the real production renderer. The current planner/validator is insufficient: empty graph → silence and VCO→VCA→OUT must become real renderer tests. First define module IDs, typed ports, cycle policy and DSP parity.
- **#130 — ADOPT as a profile contract.** Automatic MIDI identification must not assign a custom RemoteFM1 knob map to stock V16. Profile detection must fail closed; unknown devices receive no guessed mapping.
- **#128 — ADOPT as test gates.** The PR describes 60 filter-stability combinations, release-first voice stealing and a safe C++ opaque-handle test. Current `engine-c/build_and_test.sh` in #169 does not run the two new filter/voice tests. Add the relevant tests selectively, preserve `dsp-c` as a historical reference and revalidate on #169.
- **#82 — ADOPT as a focused 960 fix.** Current `s960_tick()` still uses the old `late > duration * 2u` re-anchor and calculates gate-off from the ideal start time. PR #82 contains a wrap-safe helper, deadline from actual dispatch and boundary tests. Port the helper/test separately and validate host + target on the current branch.
- **#20 — ADOPT as triage information.** Preserve useful firmware triage, but do not present outdated pin/status claims as current evidence.
- **#17 — ADOPT as the historical System 55 catalogue.** Use the source-checked module list as historical reference and module inventory. A catalogue entry proves neither current implementation nor license rights.

## 5. PR Verdicts — TEST (41)

- **#153:** Test the proposed `macos-15-intel` runner and branch trigger. Current #169 workflow uses `macos-15`; FM1Kit is queued on both #169 and #170. Confirm runner availability and actual FM1Kit execution before adopting the runner change.
- **#145:** Test RemoteFM1 production opt-in as a separate custom-firmware mode; do not enable it in the default M55 route.
- **#144:** Test runtime adapter lifecycle, ownership and transport boundaries; do not add a native-app dependency before the contract is proven.
- **#143:** Port protocol modules selectively only after file-by-file upstream and license review. No license changes.
- **#140:** The 27-key MIDI Learn guard is RemoteFM1-profile-specific. Test all 27 keys, encoder/panel CCs and unwanted learn messages under the correct profile.
- **#139:** R-05 legacy adapter fixture parity is a useful test source. Successful PR CI does not prove that the current production renderer executes PatchGraph.
- **#157:** Port stereo near-clipping assertions and schema-2 S960 legacy boundary tests; current #169 tests do not contain these additions. Rerun persistence harness.
- **#156:** Remap RAM/workspace evidence and remaining gates to the exact #150 baseline. Do not repeat old free-RAM claims without current map/linker output.
- **#133:** Cabinet UI styling/cable display is a web-player reference. Do not port the wide web layout directly to 240×240; first check physical pixels, readability and encoder focus.
- **#129:** PWM is already present through #125; compare the extra readiness integration with #128 and current CI to avoid duplicate tests or inconsistent limits.
- **#126:** Review the v1.2 work log and corrections as historical source. Do not treat old architecture claims as current product decisions.
- **#124:** Interactive System 55 cabinet/cables are a web-player/UI reference. Test standalone bundle, 27-key guard and controls; this is not native DSP-graph evidence.
- **#122:** Compare v1.2 architecture contracts with the current engine, patch bank and #167. Retain only current, non-conflicting contracts.
- **#120:** Test A2 and strict JSON validation separately against current patch files. The isolated registry is not a native runtime.
- **#118:** Keep the A+C registry/simulator as a separate experiment; test schema validation, determinism and error handling before considering runtime integration.
- **#114:** Reconcile BLE platform findings with exact firmware and Android/iOS test context. Do not confuse platform observations with M55 BLE-MIDI end-to-end evidence.
- **#113:** Use Harbor Android audio real-time lessons only as hypotheses/measurement plans. They are not PI32v2 WCET evidence.
- **#112:** Test web MIDI StateSync/reconnect for stale state, disconnect, panic, ownership and bounded queues. The complete native/web end-to-end path is not demonstrated.
- **#111:** Test transactional native parameter StateSync for partial apply, duplicate/out-of-order updates and reset. Do not assume #169 synchronizes all patch parameters.
- **#110:** Test snapshot codec version, length, CRC, unknown fields and round-trip. The current protocol contract is not full patch-state convergence.
- **#107:** Test the STOCK-profile hint for custom FM-1 panel traffic without changing stock V16 CC mapping.
- **#89:** Compare FX time ranges with current DSP units and web-player semantics; test min/max, zero, extreme sample rate and stored-patch migration.
- **#88:** Test dual-911 retrigger inside the active 1 ms trigger pulse on the current engine and AudioWorklet; the full specific regression was not yet demonstrably in the #169 engine suite at this audit point.
- **#87:** Compare dual-911 editor controls and UI-to-state mapping with native controls; test both parameter changes and audible effect.
- **#80:** Rerun the 10-second C/AudioWorklet parity test on exact current 911 code and Float32 semantics. An old parity run is not automatic evidence for the current commit.
- **#75:** Test RemoteFM1 panel CC-channel decoding and reset behavior on the custom profile; keep stock V16 separate.
- **#74:** Check universal control-path architecture against USB-MIDI, BLE-MIDI, TRS and local controls. The central router must not introduce a second note-ownership table.
- **#60:** The older ownership/patch-bank branch partly contains later-integrated work. Compare remaining C/JS parity and EG2 modulation routes with current `m55_cable_compatible()`; adopt only missing, proven cases.
- **#59:** Recheck telemetry opt-in, consent, rate limiting and plug-and-play. No telemetry without explicit opt-in; web diagnostics are not firmware diagnostics.
- **#58:** Test passive iPhone diagnostics for privacy, lifecycle and non-invasive audio. No impact on the real-time audio callback.
- **#57:** Test runtime-aware MIDI pairing and opt-in telemetry with disconnect/reconnect and incorrect profiles. Do not automatically include it as a firmware feature.
- **#56:** Rerun fail-closed remediation and dual-911 regressions against current #169 code; some functionality was later included, but not the complete test matrix.
- **#43:** Compare the Moog black/silver/orange/ochre LCD palette with the physical FM-1 housing and screen contrast. Do not introduce green/mint accents.
- **#33:** Compare older Moog color themes with #160 and the physical FM-1; do not apply as a separate UI baseline.
- **#31:** Use API and Gemini ZIP audit as a source, but recheck every upstream code origin against exact SHA and license.
- **#22:** Reassess fm1-base maintainer cross-check against current pin `e635cda`; old pin assumptions are no longer current.
- **#18:** Retain repository map/license policy where correct; do not execute proposed cleanup without current dependency and provenance review.
- **#15:** Reconcile upstream license audit with files actually intended for porting. No LICENSE or license-header changes without owner permission.
- **#14:** Check RemoteFM1/M55 license boundaries against exact upstream sources. Do not infer generic permission.
- **#13:** Run RemoteFM1 MIDI/AudioWorklet test page on the relevant browser/device matrix. Not native FM-1 evidence.
- **#12:** Use RemoteFM1 source index and protocol references for comparison; copy code only with explicit provenance and compatibility review.

## 6. PR Verdicts — REJECT (21)

- **#141:** Reject as the current handover. Superseded by #169 and this report. Retain only unique historical findings not recorded elsewhere.
- **#137:** Reject as a standalone change. It is an audit assignment, not implementation evidence; useful reconciliation was later developed in #167.
- **#135:** Reject as an M55 implementation. Do not port Roland-specific audit context. Generic lessons may be recorded only in the appropriate shared interop documentation.
- **#132:** Reject as a separate fix. The older 27-key MIDI Learn guard is superseded by the more specific RemoteFM1 profile control in #140.
- **#117:** Reject as the current SDK fetch fix. The branch uses an older fm1-base pin; #169 uses `e635cda`. Current build must retain its own pinned fetch.
- **#115:** Reject as the preset limit. The 16-position strategy is obsolete after the owner-approved 19-position layout: 14 factory + INIT + 4 user. Do not blindly apply old index migration.
- **#108:** Reject as a current universal conclusion. The old one-way MIDI observation is too broad and dated; later Android/BLE observations show at least inbound notes. Retain the old test context, but do not make a universal transport claim.
- **#67:** Reject as a combined integration branch. It combines multiple subsystems and overlapping changes. Useful components were later included separately through #150/#160/#165 and related PRs.
- **#35:** Reject as a current host-build fix. The POSIX clock declaration concerned an older benchmark context; reopen only if the current build reproducibly fails.
- **#34:** Reject as the current handover. Superseded by #169 and this report.
- **#32:** Reject as the current audit assignment. Older Gemini C11 repair report; current source-backed gates are more specific.
- **#30:** Reject as the development direction. The web-player-first port strategy has been superseded by the firmware-first product direction.
- **#29:** Reject as an implementation base. Do not adopt the old Gemini C11 engine candidate as production code; recheck source and parity per module.
- **#25:** Reject as a standalone assignment. The old request to build a new engine has been replaced by current native-engine and module plans.
- **#24:** Reject as the current review brief. Superseded by #167 and the current handover.
- **#23:** Reject as the current audit assignment. Historical second-audit brief with no new implementation or test value.
- **#21:** Reject as the current platform baseline. The old fm1-base audit brief is superseded by later pin and maintainer checks.
- **#19:** Reject as the current handover. Superseded by this handover; retain unique historical technical details only if not recorded elsewhere.
- **#16:** Reject as a production audio graph. The first executable module-graph prototype is not proven to be integrated into the production renderer. Tests/algorithms may be retained as reference; do not adopt the implementation claim.
- **#8:** Reject as current project instructions. Older Gemini instructions are superseded by current project governance and exact evidence statuses.
- **#3:** Reject as the current feasibility baseline. Initial platform feasibility audit uses an outdated repository baseline.

## 7. Test Inventory and Execution Status

### Already Executed on Current #169 HEAD

1. **Host validation — SUCCESS** (run 52389382632): firmware host build, engine-C regressions, 911/952 tests, panic ownership, CC handoff, FX benchmark, basic host simulation and USB-host audio.
2. **Persistence harness — SUCCESS** (run 52389382646): user-patch persistence/migration.
3. **Target build — SUCCESS** (target job in run 52389382706): pinned FM-1 target build, package generation, artifact and SHA-256 manifest.
4. **FM1Kit package/recovery audit — QUEUED** (same run): no final status. This is the only outstanding CI job result for current #169 HEAD.

### Already Executed on #170 Loader Branch

1. **Target build — SUCCESS** (target job in run 52389557776), including static loader-gate checks and artifact.
2. **Host validation — SUCCESS** (run 52391133309).
3. **FM1Kit audit — QUEUED** (run 52389557776).
4. **Loader runtime, unknown-JEDEC and mask-ROM recovery — NOT TESTED.** The grep step is not a behavior test.

### Existing Tests Still Requiring Focused Porting/Execution

- **S960 #82:** selectively add `s960_scheduler.h` and `s960_scheduler_test.c`; test deadline jitter, re-anchor, unsigned wrap and gate-off from dispatch. Current #169 app code still uses the old deadline calculation.
- **DSP readiness #128:** add the 60-case filter-stability sweep and release-first/oldest-held voice-steal assertions to `engine-c/build_and_test.sh`. Keep legacy `dsp-c` diagnostics separate from v2 gates.
- **Dual 911 #88/#80:** run C/JS sample parity and retrigger-inside-active-trigger-pulse regressions on exact current engine/worklet commits.
- **Persistence #157:** port stereo near-clipping assertions and schema-2 S960 clock-boundary tests into the current harness.
- **PatchGraph #134/#139:** add real renderer tests; planner-only tests are insufficient. Empty graph must produce silence; VCO→VCA→OUT must work audibly and measurably.
- **WP1 emulator:** retain the latest framebuffer; pre-frame signature must be valid (not -1); hold EDIT/SEQ/PLAY for at least 80 ms; test all 27 keys and panel buttons for app effects, not only `aria-pressed`.
- **FM1Kit:** investigate the queued job. #169 and #170 both have queued macOS package audits. #153 proposes `macos-15-intel`; first confirm runner label/availability, then change workflow if justified.
- **Loader #170:** test fail-closed behavior for unknown/unstable JEDEC, at most three read attempts, no erase/program, UBOOT handoff and recovery. Without suitable hardware/emulator, these remain HARDWARE-PENDING.
- **952 DUO:** do not build a second ownership table. Use #165 as the existing owner-transition authority and test a separate low/high voice assignment. A single JS/C test matrix covering five keys, ordering, release and retrigger is required.
- **Hardware:** chip ID, complete backup, V15 baseline, boot, 27 keys, LCD, audio, CPU/XRUN, USB-MIDI, BLE-MIDI, flash/recovery. Not executable in CI.

## 8. Priorities After This Reconciliation

1. Obtain final status for queued FM1Kit audits on #169 and #170; verify runner capacity and retain exact SHA/artifact.
2. Port the #82 S960 scheduler fix as one bounded step; run host + target.
3. Port #128 filter/voice-steal readiness tests as the next separate step; run engine suite, sanitizers and host CI.
4. Add #157 and #88/#80 regressions separately; do not combine undocumented changes.
5. Plan DUO through the 952 as an explicit owner requirement: design contract first, then C/JS tests, then implementation. Eight-voice polyphony is not a substitute.
6. Keep #170 loader as a separate Draft PR. Target build is green, but mask-ROM/rescue and unknown JEDEC remain unproven on hardware.
7. Then address module control scheme and PatchGraph renderer. One module at a time, with module ID, CV/audio type, UI assignment, CPU budget, parity and rollback.

## 9. Scope and Governance Confirmation

This reconciliation changes no product code, merges no PR, closes no PR, changes no license and performs no flash. The only code cited as existing evidence is what was observed on the named commit/branch. Open CI jobs are not represented as successful. Physical FM-1 validation remains HARDWARE-PENDING.

## 10. Work After Reconciliation — PR #82 S960 (2026-12-28)

The first targeted adoption was performed on the #169 base branch as one separate topic.

- Integration commit and workflow test: `5700603d6b088635283a9c84d12eac103e522905`.
- `firmware/app/s960_scheduler.h`: bounded re-anchor helper and dispatch-based gate deadline.
- `firmware/app/tests/s960_scheduler_test.c`: seven assertions for exact deadline, small jitter, late re-anchor, wrap-around and gate-deadline wrap.
- `firmware/app/app.c`: S960 now uses `m55_s960_schedule_start()`; gate-off deadline is calculated from actual dispatch.
- `.github/workflows/m55-fm1-host.yml`: scheduler unit test added to host CI.

**Exact local unit test:** `cc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror` and all seven assertions executed: **PASS**.

**GitHub CI on commit 5700603** initially showed:
- push host validation run 52391812708: IN_PROGRESS;
- pull-request host validation run 52391818011: QUEUED;
- target package run 52391818114: QUEUED;
- persistence harness run 52391818113: QUEUED.

The local unit test does not replace full host/target CI. The #82 fix became CI-PROVEN only after the relevant GitHub jobs succeeded.

### Final CI Result for the S960 Fix on Commit 5700603

- Push host validation run 52391812708: **SUCCESS**; scheduler arithmetic step SUCCESS.
- PR host validation run 52391818011: **SUCCESS**; same scheduler step SUCCESS.
- Persistence harness run 52391818113: **SUCCESS** (persistence and fm1-base storage jobs).
- Target package run 52391818114: target job **SUCCESS**; artifact upload completed.
- Dependent FM1Kit package/recovery audit: **QUEUED**.

The #82 scheduler fix is therefore **CI-PROVEN on commit 5700603** for host, persistence and target-build gates. FM1Kit package audit remains open; physical sequencer timing/gate output remains HARDWARE-PENDING.

## 11. Work After the S960 Step — DSP Readiness #128 Started

The #128 test expansion was added to #169 as a separate step. Production engine code was not changed in this step.

- `engine-c/test_m55_filter_stability.c`: 60 combinations (5 sample rates × 4 resonances × 3 cutoffs), finite-state and filter-state saturation assertions.
- `engine-c/test_m55_voice_steal.c`: release-first voice stealing and oldest-held fallback.
- `engine-c/build_and_test.sh`: both tests added to the normal strict-C11 test chain and ASan/UBSan run.
- `engine-c/run_sanitizers.sh`: both tests also added to the separate ASan/UBSan script.
- Latest #169 commit during this step: `ce95efde5183e3fab0008bff89d888c8e635d356`.

GitHub Actions on this commit initially showed host run 52392064363 QUEUED, target run 52392064462 QUEUED and persistence run 52392064364 QUEUED. The #128 test expansion was CI-PENDING until exact runs completed.

### Final #128 Result on Commit 947ea8f

The first host run 52392064363 failed while compiling `test_m55_filter_stability.c`: the upstream test used stale field `vcf_s`, while the current #169 engine uses `m55_voice_t.vcf.stage[4]`. The test port was corrected to `vcf.stage`; the initial failure remains recorded as a historical test-adaptation issue.

On corrected HEAD `947ea8fcaed22ddaa2ccb4dfcd7742c42df80262`:
- Host validation run 52392213604: **SUCCESS**. Canonical engine suite, 60 filter combinations, voice-steal assertions, ASan/UBSan, S960 helper, panic/CC harnesses, benchmark, firmware acceptance and USB-host-audio step all passed.
- Persistence run 52392213544: **SUCCESS**.
- Target package run 52392213590: target job **SUCCESS**.
- Dependent FM1Kit package/recovery audit: **QUEUED**.

The #128 filter and voice-steal gates are now CI-PROVEN on 947ea8f for host. Target build is also CI-PROVEN on the same HEAD. FM1Kit and physical hardware remain separate open gates.

## 12. Work — PR #157 Boundary and Stereo-Clipping Regressions

PR #157 content was ported to the current #169 test structure, not merged as a complete branch.

- `engine-c/test_m55_dsp_regression.c`: high-polyphony stereo clipping/fold-down test added. It checks finite/range, center clipping, active side information near clipping and mono-equivalent fold-down.
- `firmware/app/tests/user_patches_harness.c`: schema-2 legacy S960 clock boundary test added: 20.0 Hz accepted, `nextafterf(20.0f, INFINITY)` rejected, 25.0 Hz rejected.
- HEAD: `707ee52e1e00f2da73af27219effb70abc6770d1`.

CI:
- Persistence run 52392501607: **SUCCESS**, log contains `PASS M55-S960-LEGACY-CLOCK-BOUNDARY`.
- Host run 52392501701: canonical engine suite and all subsequent host steps **SUCCESS**; new stereo-clipping test is included.
- Target run 52392501728: target job **SUCCESS**.
- Dependent FM1Kit package/recovery audit: **QUEUED**.

The #157 regressions are CI-PROVEN on host/persistence; target build on the same HEAD succeeded. No hardware stereo/display claim is made.

## 13. Work — PR #88 Dual-911 Retrigger Fix

The dual-911 retrigger fix was selectively ported to the current C engine and AudioWorklet. This is a production behavior fix, not only a test change.

- `engine-c/m55_dsp.c`: every new Note On in dual-911 mode resets both `trigger_prev` flags, so a second Note On within the still-active 1 ms trigger pulse creates another rising edge.
- `engine-c/test_m55_dsp_regression.c`: C regression test verifies EG-A and EG-B restart during an active trigger pulse.
- `web/m55-worklet.js`: same trigger-edge reset in the JS engine.
- `tests/engine.test.js`: corresponding AudioWorklet engine test.
- `.github/workflows/m55-fm1-host.yml`: Node engine regressions are explicitly run by host CI.
- HEAD: `7a1a8743c0c09f33d0afcfdb8a07545ca0160097`.

CI:
- Host validation run 52392785324: **SUCCESS**. Canonical C-engine suite, JavaScript AudioWorklet engine regressions, scheduler test, panic/CC harnesses, benchmark, firmware acceptance and USB-host-audio succeeded.
- Target run 52392785260: target job **SUCCESS**; FM1Kit package/recovery audit **QUEUED**.
- Persistence run 52392785205: fm1-base storage job SUCCESS; persistence job was still in progress at the last status check.

The #88 C and JS retrigger regressions are CI-PROVEN on 7a1a8743. Persistence is not needed to prove this retrigger claim, but remains an open full-candidate gate until that job completes. No physical MIDI/EG hardware test.

## 14. Work — PR #80 Dual-911 Sample Parity

The 10-second C/JavaScript sample-parity test was added and executed on #169 HEAD `9b2069a000c9126d84644dc729c8506180343b84`.

- `tests/911_parity_dump.c` produces 480,000 sample pairs (48 kHz × 10 s) for two independent 911 contours.
- `tests/911_parity.js` uses the production AudioWorklet helper and checks max error, RMS, outliers, contour separation and final release.
- `.github/workflows/m55-fm1-host.yml` explicitly runs the parity test.
- Existing `tests/run_all.sh` step 13 now also includes the previously missing source files.

CI on exact HEAD:
- Host validation run 52393071244: **SUCCESS**. C engine, JavaScript engine, 10-second dual-911 parity, S960, panic/CC, benchmark, firmware acceptance and USB-host-audio steps succeeded.
- Persistence run 52393071315: **SUCCESS**.
- Target run 52393071258: target job **SUCCESS**; FM1Kit package/recovery audit **QUEUED**.

The #80 sample-parity gate is CI-PROVEN on 9b2069a. This proves 911 primitive parity in the host environment, not the complete audio graph or physical FM-1.

## 15. WP1 WASM Emulator Gate — Separate and Currently Blocked

Issue #162 WP1 notes were reread. Existing experiment branch: `experiment/m55-wp1-wasm-emulator-2026-12-27`, HEAD `c6a68ed934d970c5396326601e1c6ce26e574513`.

- The branch is **diverged** from the current #169 base: 22 commits ahead, 108 behind; merge-base `d6c66756e63133505a45dc9b60c69d10efd5dcc3`.
- Earlier WASM/browser success was run #9 / ID `52180277163` on older candidate HEAD `60f39ee6b386afc2fd96f53111cfce7d35bd2124`; it does not validate current #169 or current WP1 HEAD.
- The latest smoke test still has four documented weaknesses:
  1. Reads only the latest `window.emuLast.fb` after 120 ms rather than retaining the latest non-empty framebuffer.
  2. Allows a missing pre-framebuffer signature (`-1`) to make any later frame count as a change.
  3. Releases pointer buttons immediately after `aria-pressed` instead of holding for at least 80 ms.
  4. Presses only White key 1 and OCT+ and checks `aria-pressed`, not all 27 keys or actual app response.
- Current WP1 HEAD `c6a68ed` changes the Playwright init hook to an immediately invoked function, but no matching current-head workflow run was returned by the run lookup. Issue #162 records PRESETS/EDIT/KNOB1 failures and the four test corrections.
- The WP1 workflow builds a WASM emulator with Emscripten 3.1.74 and pinned fm1-base `aa904269...`. It is not the native `.fwsc` target package and cannot be treated as target or hardware evidence.

**Disposition:** do not merge the diverged WP1 branch into #169. Make the four smoke-test corrections on an isolated WP1 experiment branch and rerun the WASM workflow on its exact new HEAD. A later source/fixture reconciliation is needed before claiming WP1 applies to the current #169 candidate. The existing browser test cannot be represented as passing on current #169.

## 16. Remaining Non-CI Gates

- **FM1Kit package/recovery:** queued on current target workflow runs for #169 and #170. No completed result at last check. PR #153's Intel runner proposal has no demonstrated successful run; do not switch runner labels on assumption.
- **Physical flash/recovery:** no flash. The device JEDEC has not been measured; suspected chip identity is not evidence. Android-only readback is not a proven restore path. No first flash until a computer or independently proven restore/rescue path is available.
- **Physical audio/MIDI/display:** no physical FM-1 validation. Host and target builds do not prove LCD, key/encoder, USB, BLE, CPU/XRUN, stack or WCET behavior.
- **PatchGraph production renderer:** no current proof that the graph planner controls the production renderer. Empty-graph silence and VCO→VCA→OUT runtime tests remain open.
- **952 DUO:** owner requirement remains open. Existing #165 is mono retrigger; no second voice assignment is implemented by this reconciliation.

## 17. PR #170 Loader Branch After Later #169 Test Steps

After the S960, DSP-readiness, #157, #88 and #80 steps, current #169 HEAD is `43068fecb72158d9f2cca13f35757fe77904c0f1`. The last code change is #80 at `9b2069a000c9126d84644dc729c8506180343b84`; subsequent commits change only these handover/audit documents.

PR #170 / `claude/m55-loader-2026-12-28` remains on its original loader commit `1aad321bb9c343398f04f8d6e1345e8bf0db9494` and is now **1 commit ahead / 35 commits behind** the current #169 branch, with merge-base `706a7b4454a662ea35825089286d8e19989b33e8`.

The loader patch is a separate three-file change:
- `.github/workflows/m55-fm1-target-build.yml`
- `firmware/build.sh`
- `firmware/patches/fm1-base-loader-dual-jedec.patch`

PR #170's earlier target-build and host PASS remain evidence for its own older base. They do not prove that the loader patch applies to the later #169 HEAD. After approval, selectively rebase/port the loader patch to current #169 HEAD and rerun host/target/package tests. Do not merge the full #170 branch or treat it as part of #169 before that is done. Mask-ROM/rescue remains HARDWARE-PENDING.

## 18. Standalone Web Player Bundle Updated and Validated

The #88 dual-911 fix was also updated in `dist/m55-pocket.html`. The bundle contains two embedded worklet copies (plain-text source and executable script); both were updated with the new `triggerPrev` reset.

An explicit host-CI regression was added:
- `tests/engine.test.js` checks that the standalone bundle contains exactly two current dual-911 retrigger rules.
- `.github/workflows/m55-fm1-host.yml` checks the same bundle and now also tracks changes to `web/m55-worklet.js`, `tests/engine.test.js`, dual-911 parity fixtures and `dist/m55-pocket.html`.

CI on #169 HEAD `df5c61a01059d505db0bde59620b30af4b06f4cd`:
- Host validation run 52393766669: **SUCCESS**, including JS engine regressions, standalone bundle consistency, C/JS 911 parity, S960, app harnesses, benchmark, firmware acceptance and USB-host audio.
- Persistence run 52393766665: **SUCCESS**.
- Target run 52393766650: target job **SUCCESS**; FM1Kit package/recovery audit **QUEUED**.

This is the latest code/workflow test baseline on the current #169 branch; subsequent commits in the report are documentation-only. The bundle is source-consistent across the two embedded worklet copies. No physical hardware validation.
