# M55 Pocket — complete conversation handoff
**Snapshot date:** 2026-12-17  
**Repository:** https://github.com/d5vnphr62h-lang/moog55  
**Main baseline currently used in this work:** `c3022e439960c034402b286f2f839b9f153a6062`

This document is a continuity record for the next ChatGPT conversation. Treat repository state and open PRs as authoritative only after re-fetching them from GitHub. This note records what has been discussed, what has been tested, what remains unproven, and what must not be repeated or silently changed.

## 1. User's immediate goals

1. Build a credible M-VAVE FM-1-shaped M55 Pocket webplayer for the Moog System 55 / Modular 55 concept.
2. Keep the webplayer accessible as a Chrome page so a friend can test it on Android and desktop.
3. Later evaluate whether a separate, legally clean C engine can be adapted to FM-1 firmware.
4. Preserve a recognizable FM-1 interface and its actual hardware constraints.
5. Establish robust, evidence-based technical ownership: inspect code, run tests, document failures, and do not delegate unverified claims as fact.
6. Continue work across chats without rethinking settled decisions or reintroducing explicitly excluded approaches.

## 2. Hard product and hardware constraints

- The target physical device is the **M-VAVE FM-1**.
- Preserve the recognizable FM-1 layout: small landscape interface / 240×240 logical display target, mini-display feedback and physical control layout.
- Exactly **27 musical keys**, F3–G5: 16 white and 11 black. Keys are musical input only, never repurposed as menu navigation.
- Hardware inventory is technically **seven encoder-detent inputs plus a separate MASTER potentiometer/ADC control**. User may colloquially call these eight encoders; describe accurately in technical documents.
- Internal memory only. The FM-1 has **no SD-card slot**. Do not design a workflow that requires external SD storage.
- Preserve the existing **13 patches**, their identity and provenance. Do not silently rename, overwrite, remove or fabricate patch history.
- FM-1 screen, physical controls and interaction constraints are the design authority. Do not drift into a generic desktop synthesizer UI.
- Browser player, native iOS/AUv3 and physical firmware are separate targets/adapters. Never claim feature parity or hardware compatibility without target-specific implementation and tests.
- The user currently reports that Chrome webplayer audio works and that when physically connected, audio is routed to the FM-1; the user reports the link is presently one-way. This is a user observation, not an independently verified hardware test.
- The user intends to test Bluetooth MIDI and RemoteFM1. Do not claim two-way MIDI/control until demonstrated.
- Do not flash firmware until a stock-firmware backup and tested recovery procedure exist.

## 3. Product architecture and scope boundaries

### M55 Pocket
A standalone browser webplayer / emulation project, with a possible future firmware target. Keep its browser implementation separate from any physical FM-1 firmware claim.

### Historical Moog System 55
The project aims to model historical modular concepts and module interactions. Keep historical modules and their signal semantics distinct from FM-1 digital conveniences.

### Separate digital FM-1 features
- Pattern Mode
- ARP
- swing
- 960/962/961 sequencing features

These must remain distinct from historical System 55 module semantics. Do not fold them into a single invented “Moog” module graph or claim historical equivalence.

### Planned minimum meaningful modular signal path
The agreed implementation target is:
`950 Keyboard/Gate → 921 VCO → 984 Mixer → 904A Ladder Filter → 902 VCA → Output`
with independent 911-inspired contours for filter and amplitude and 903A noise as an additional source. The signal graph must execute actual connected module instances and explicit ports/cables; a list of cable labels alone is not a modular graph.

Signal domains must remain explicit:
- AUDIO
- CV
- GATE
- TRIGGER

No implicit conversions. Ports should define domain, units, scale and valid range. Cable validation must occur both when interactively creating a cable and when loading a patch. Conversions must be explicit modules/adapters.

## 4. DSP and realtime requirements

- `engine-c/` is the current C engine v2 candidate for firmware integration.
- `dsp-c/` v0.3.1 is frozen as a reference. Do not modify it until JS/model semantics and acceptance tests have been agreed.
- Realtime audio callback: no heap allocation/free, blocking I/O, unsafe locks, or unbounded work.
- Measure worst-case block time and report target, sample rate, block size, compiler, optimization flags and repetitions.
- Host benchmarks do not prove FM-1 SoC performance.
- Adapter boundaries must isolate audio callback, control task, key/encoder/button input, display output and internal storage from the DSP core.
- No target-specific API calls in portable DSP core.
- Validate ownership and cleanup on every partial-init failure.
- SPSC queues require a correct atomic memory-ordering design and target lock-free validation where relevant.
- Events with sample offsets must be applied at the correct sample within a block, not all at block start.
- Polyphony and pitch routing must be tested with simultaneous held notes, not inferred from a single-note test.
- A registered graph must actually drive rendering. A fixed signal chain with unused graph records is not a modular graph.
- Avoid claiming exact circuit fidelity for approximations (e.g. ladder filter transfer function) without circuit-level evidence and A/B testing.

## 5. FM-1 firmware and SDK facts / licensing policy

### Firmware line distinction
- Official M-VAVE FM-1 firmware V16 and the separate FM1 Open / RemoteFM1 software line are not interchangeable labels for the same firmware.
- RemoteFM1 is a remote/control or host-side software path; it is not automatically a replacement firmware image on the physical FM-1.
- The user has not yet confirmed which firmware version is currently installed on their physical FM-1. Ask for the version shown on the device/updater before recommending any flash operation.
- Current safe default: do not flash; preserve stock firmware until the exact version, backup and recovery path are known.
- The webplayer is not firmware and does not install the M55 engine into the FM-1.

### Known public SDK / repository findings from prior audit
- Official public repository inspected: `m-vave/fm1_open`, commit `1c93fc6b3cf8a121bcd1f96c117583972779087`.
- Public API notes: 240×240 RGB565 display, 27 keys F3–G5, seven encoder detents plus separate MASTER ADC knob, 14 button bits.
- `fm1_block.h` notes nominal 44,100 Hz / 128-frame block; board audio rate reference says 44,118 Hz. Resolve actual hardware clocking before hardcoding.
- Control-task API, audio ISR rules, MIDI/SysEx limitations and raw flash-sector API require careful review before adapter implementation.
- SDK app code is GPL-3.0-only with an FM1 SDK linking exception; proprietary binary `libfm1_engine.a` has separate terms; third-party components have their own licenses/notices.
- `felucca-bsp` is MPL-2.0 per-file; preserve notices. NOTICE includes JieLi SDK credits (Apache-2.0).
- Firmware build documentation previously identified Windows x64, PowerShell, JieLi toolchain 2.5.3, PI32v2 clang 4.0.1, target r3 and a manifest SHA256. Firmware was not built in the prior audit due missing toolchain/network in that environment.

### M55 licensing guardrails
- M55-authored portable core target: MPL-2.0, subject to file-by-file provenance audit.
- Preserve all upstream notices.
- GPL-3.0-only RemoteFM1 code must stay outside the MPL core.
- Do not enable Ableton Link in the MPL firmware route. In fm1-base, `link=true` makes the firmware GPL-3.0-only and the build requires `licence = "GPL-3.0-only"`.
- The official M-VAVE repository's licensing does not grant blanket permission to redistribute proprietary engine binaries or SDK assets.
- The original FM-1 player HTML at `reference/original/fm1-system55-webplayer.original.html` has no explicit license notice; portions were copied into `web/index.html` and `web/style.css`. Do not relicense or import archived v0.8 UI source until rights are confirmed or copied portions are replaced/cleared.
- Do not add a root LICENSE, relicense the repository or alter license files without owner approval.
- Pin exact upstream repository HEAD and exact felucca-bsp submodule SHA before pinning dependencies. Audit SDK binary/toolchain redistribution rights.

## 6. Repository state, webplayer and deployment

Canonical repository: `d5vnphr62h-lang/moog55`, default branch `main`.

A GitHub Pages deployment was previously verified for main commit `c3022e439960c034402b286f2f839b9f153a6062`:
- Workflow: “Deploy M55 Pocket to GitHub Pages”
- Run ID: `50035412800`
- Build and deploy jobs completed successfully.
- Public page: https://d5vnphr62h-lang.github.io/moog55/

This verifies the deployment job for that commit, not independent browser/device testing. Do not claim Android or desktop Chrome testing unless a tester reports results.

The user downloaded and unpacked:
`moog55-c3022e439960c034402b286f2f839b9f153a6062.zip`
Gemini successfully read that snapshot. It contained 160 archive entries and no `.git` directory. Do not ask the user to repeat this unless a newer baseline is required.

## 7. Moog-inspired LCD palette work

The user requested replacing the virtual FM-1 LCD's green/mint palette with a Moog/System 55-inspired palette while preserving strong contrast on the small display.

Palette implemented on branch / PR #33:
- Ebony black background `#090909`
- Warm grey text `#D8D4CC`
- Brass/amber accent `#D6A45E`
- Walnut/dark brown tones `#65584B`, `#332A23`, `#191613`
- Warm ivory highlight `#FFF0D5`
- Distinct cable domains:
  - AUDIO ivory `#E8DDC9`
  - CV blue `#55A9E8`
  - GATE amber `#F2B84B`
  - TRIGGER coral `#E16B65`
- Warning coral `#E16B65`

Files changed only:
- `web/lcd.js`
- `web/style.css`

PR #33: https://github.com/d5vnphr62h-lang/moog55/pull/33  
Branch: `ui/moog-wood-lcd-palette-2026-12-17`  
Head SHA at last check: `503c96cd50165d1d13044ef18c75786c31e3e64f`  
Status at last live check: open, not merged, mergeable true; 2 files, 26 additions / 25 deletions.  
The PR body says GitHub Pages build/deploy has not yet been run for this branch. Existing public URL will not change until the branch is merged and deployment succeeds.

Do not merge PR #33 without the user's explicit approval. The user asked to push changes to the repository, not to merge into main.

## 8. Previous PRs and their known scope

Re-fetch current state before acting; this is a snapshot, not a live PR dashboard.

- #13 RemoteFM1 MIDI/AudioWorklet work; no physical FM-1 test; keep separate.
- #14 earlier license audit.
- #15 code and license audit; RemoteFM1 mixed licensing and engine findings.
- #16 experimental module graph runtime slice; known gaps: 911 trigger cable not processed, 921B FM/PWM/sync ports unused, 904A one-pole placeholder, allocations in sample loop, incomplete signal semantics. Not integrated into production AudioWorklet/webplayer.
- #17 Gemini guide, mobile handoff, recovered backlog and 1974 catalogue.
- #18 repo map, MPL policy, deletion of exact duplicate `reference/original_fm1_player.html`, preserving canonical nested original file.
- #19 handoff docs for Claude/Gemini and clutter inventory.
- #20 Gemini review triage docs, branch `review/gemini-firmware-triage-2026-12-17`, commit `f7a0b74a2cb0a5f98cd55ef302de926fce67c3e5`; open at last check.
- #21 Gemini fm1-base firmware audit brief; open at last check.
- #22 maintainer cross-check of Gemini fm1-base audit, branch `audit/fm1-base-gemini-crosscheck-2026-12-17`, commit `7342f392fc73c5f11c29c101a4b69444f1ff3369`; https://github.com/d5vnphr62h-lang/moog55/pull/22
- #23 focused Gemini second-pass audit brief, branch `review/gemini-fm1-base-audio-storage-second-pass-2026-12-17`, commit `442b595937cccaad9d92fc7f1cb75d5686b45579`; https://github.com/d5vnphr62h-lang/moog55/pull/23
- #24 architecture-contract Gemini review brief, branch `review/gemini-m55-pocket-architecture-contract-2026-12-17`, commit `bc2eb18e0bf1049df2cfd072c0394accdcb8e5ef`; https://github.com/d5vnphr62h-lang/moog55/pull/24
- #25 Gemini engine implementation assignment, branch `work/gemini-m55-engine-module-implementation-2026-12-17`, commit `e27513e62c0f6a7d931bfb037d6aaea92926dc8d`; draft/open at last check.
- #26 independent 911-inspired envelope module, branch `engine/m55-911-independent-envelope-module`, commit `4ed3fec21230d8bab3822c2cbd6346d5f5d9bc28`; draft/open. C11 digital contour model with initial delay, rise, decay, sustain, final decay; edge-sensitive trigger vs level-sensitive gate; independent instances for filter/VCA contour. Not wired into main engine or patch schema; not historical exact circuit fidelity.
- #27 Moog 984-inspired four-input mixer, branch `engine/m55-984-four-input-mixer`, commit `75d7b059686f1b548b5ed89cf111c7742e5addc8`; draft/open. Four channels, independent linear gain 0..2, polarity inversion, enable; unity default; raw sum, no clipping/normalization; ignores nonfinite samples; no alloc/I/O/locks/global state. Host strict C11 test passed; no target build/timing.
- #28 902 VCA + 911–902–984 chain, branch `engine/m55-902-vca-envelope-mixer-chain`, commit `c7f391bdcd608cc39881043091ddc7a93753acc0`; draft/open. 902 functional linear/exponential model, clamped control and finite handling; not exact historical transfer function. Harness uses two independent 911 instances, 902 VCA and 984 mixer. An incorrect first-sample assertion was corrected: at 1 kHz and 10 ms linear rise, amplitude branch 0.08 + filter contour branch 0.03 = 0.11. Four supplemental host tests then passed.
- #29 Gemini review/follow-up assignment, branch `review/gemini-import-and-integration-audit-2026-12-17`, commit `19cef84e9f982fb9ce3e7e7baf45fa47f5086864`; draft/open. Docs: `docs/GEMINI_ZIP_IMPLEMENTATION_MAINTAINER_REVIEW_2026-12-17.md`, `docs/GEMINI_FOLLOWUP_CODE_AUDIT_AND_TEST_TASK_2026-12-17.md`.
- #30 Claude minimum-effort handoff, branch `prep/claude-minimum-effort-maximum-result-2026-12-17`, commit `b304b1a78240aea8e0aeb71542680dfe5e1763a5`; open, not merged, non-draft at last check. One docs file only: `docs/CLAUDE_MINIMUM_EFFORT_MAXIMUM_RESULT_2026-12-17.md`. No product code. Defines minimum meaningful modular signal path and clear no-flash/no-license-change/no-DSP-C-change boundaries.
- #31 public API & Gemini repair audit, branch `review/public-api-gemini-repair-2026-12-17`, commit `d351b213bdd3564afc8bc72bcbc7c241922527fc`; open/not merged at last check. One doc: `docs/PUBLIC_API_ZIP_AND_GEMINI_REPAIR_REVIEW_2026-12-17.md`. Uploaded `M55_Public_API_Summary_2026-12-17.zip` contained one markdown file only; no C source, full diff, test runner or raw compiler logs.
- #32 Gemini report audit, commit short SHA `72fe7b1`; likely PR #32. Audit says current `web/model.js` and `web/m55-worklet.js` contain cable identifiers/routes but audio execution is not a fully instance-based arbitrary modular graph. Existing tests prove only certain cable effects, not arbitrary topology. Audit checkpoint only, not implementation.
- #33 Moog-inspired LCD palette, details in section 7.

## 9. Gemini engine ZIP review — findings and evidence

User supplied `M55_Pocket_Engine_Implementation.zip`. It contained 37 files.

### Host tests reported as passing
`bash tests/run_all.sh` passed five host programs:
1. oscillator 921
2. filter/VCA
3. envelope 911
4. mixer/graph/keyboard 950
5. sequencer 960/962/961

Four supplemental host tests also passed:
- PR26 911 envelope
- PR27 984 mixer
- PR28 902 VCA
- PR28 911–902–984 chain after assertion correction

These are host-side tests only. No verified ASan/LSan/UBSan result, FM-1 target build, SoC benchmark, firmware flash or physical hardware test.

### Serious defects found in Gemini `src/m55_core.c`
1. `m55_core_process()` repeatedly calls module constructors each audio block. Constructors allocate state/buffers; it frees only `tmp_*.state`, leaking constructor-created buffers per block. Realtime heap allocation/leak.
2. Core init constructs modules and frees only `.state`, then copies state structs into core; internal buffers remain copied pointers and are later freed at shutdown. Ownership is questionable; inspect exact source.
3. `m55_core_push_event()` uses ordinary `uint32_t` producer/consumer indices, not atomics, despite being described as SPSC. Concurrent data race.
4. `m55_core_process()` drains all queued events at block start and ignores per-event `sample_offset`.
5. Graph records are registered but process uses fixed routing. `find_mod()` scans `core->modules[0..num_modules-1]`, while `num_modules` remains zero in init, so graph connect fails.
6. Polyphony is `M55_MAX_VOICES 4`, whereas architecture calls for eight. Process loops held voices but overwrites `pitch_v`, so only one pitch CV (last held slot) appears to drive oscillator. Test simultaneous notes explicitly.
7. Partial init failure leaks because early returns occur and shutdown returns if `initialized == false`; constructors may not clean partial allocations.

Do not merge or use this candidate as firmware before issues are fixed and exact patch compatibility is verified.

### Gemini repair report limitations
The later `M55_Public_API_Summary_2026-12-17(1).zip` contained one markdown report only (`public_api_summary_en_reparatie.md`, 14,069 bytes), not repaired source files, full diff, test program or raw logs.

It claims: no alloc/free in `m55_core_process`, once-only buffers, partial-init cleanup, atomic SPSC, sample-accurate events, active cable routing, eight independent voices, 902 -80 dB exact powf, `M55_MAX_VOICES=8`.

Evidence is insufficient:
- Diff is incomplete: header snippets plus only a comment replacing 100+ lines of `m55_core.c`, plus one SPSC push function.
- No complete source or full graph/event/voice implementation.
- Claims GCC ASan/UBSan and no leaks, but only summary output; no exact stdout/stderr, standalone test binary/source.
- Full dynamic graph of all 10 modules not verified.
- TSan, clang, Node tests, FM-1/Web/iOS targets not verified.
- Atomic lock-free behavior on target is not guaranteed by C11 without checking `atomic_is_lock_free` / target docs.
- `m55_rt_free` bytes accounting may mask mismatches; reset while allocations live invalidates accounting. Counters only prove no allocation if every allocation path uses wrappers; not proven.

Do not accept report claims without actual source, full diff and reproducible test artifacts.

## 10. STOP/PANIC and signal-domain requirement

User explicitly asked for deterministic STOP/PANIC behavior under load while `moog960`/`moog962`/`moog961` clocking and `fm1PatternMode`/ARP/swing are active, with F3–G5 keys pressed and envelope/gate states active.

PR #30 is only a documentation handoff. No STOP/PANIC implementation exists there. STOP/PANIC and explicit signal-domain enforcement are **not implemented**.

Required behavior:
- Central transport stop handler.
- Cancel pending timers/events/steps and clock callbacks.
- Lower all active gates and clear gate latches.
- Release active notes and envelope states deterministically; use a controlled release/fade to avoid clicks.
- PANIC clears all notes, gate latches, pending events and stuck states.
- Use transport generation/epoch guard so stale scheduled callbacks cannot restart notes after STOP/PANIC.
- PLAY after STOP/PANIC starts from a clean deterministic state.
- Test under concurrent sequencer clocks, Pattern Mode, ARP, swing and held F3–G5 keys.
- Keep 960/962/961 semantics independent from Pattern Mode/ARP/swing.
- Enforce AUDIO/CV/GATE/TRIGGER domain compatibility at both cable-creation and patch-load time; explicit converters only.
- Acceptance tests must prove no stuck gate/note, no stale event resurrection, no cross-domain cable acceptance, no audio callback allocation and deterministic restart.

## 11. Stage 1 benchmark task — Gemini report received

User supplied Gemini Stage 1 report dated 2026-12-17 21:47 CET.

Baseline ZIP: `moog55-c3022e439960c034402b286f2f839b9f153a6062.zip`, extracted to `work_stage1/moog55-c3022e439960c034402b286f2f839b9f153a6062`. Archive had 160 entries and no `.git`.

Only change: `tests/c_perf.c`, adding:
```c
#define _POSIX_C_SOURCE 199309L
/* POSIX-dependent host benchmark (clock_gettime / CLOCK_MONOTONIC); not pure ISO C11. */
```
No other files modified; `dsp-c/` untouched; later stages not started.

Strict compile flags: `-std=c11 -O2 -Wall -Wextra -Wpedantic -Werror`. Compiler Debian GCC 12.2.0. Pre-fix strict compile failed because `clock_gettime` was implicitly declared and `CLOCK_MONOTONIC` undeclared. Post-fix compile passed with zero warnings/errors.

Three benchmark runs for 10 seconds of audio:
- 1.869 s → 5.3× realtime, 18.69% of one host core
- 1.803 s → 5.5×, 18.03%
- 1.798 s → 5.6×, 17.98%
Mean wall time about 1.823 s; mean core use about 18.23%.
`engine-c/build_and_test.sh` exited 0: `PASS: M55 DSP regression tests`.

Assessment: Stage 1 is a valid narrow portability fix and benchmark baseline. No before/after benchmark comparison was possible because baseline did not compile. Do not compare the reported 4.8× from another environment. These are host measurements, not FM-1 SoC measurements. The actual modified source file or ZIP was not attached; only the report and diff were supplied.

Next proposed Gemini task was a bounded Stage 2 isolated `m55_fast_tanhf()` experiment: compare numerically against `tanhf`, benchmark separately, do not integrate into filter path until accuracy and stability are proven, and do not touch `dsp-c/`.

## 12. Current user report about physical connection

User says:
- The webplayer is audible in Chrome.
- When connected physically to FM-1, sound goes to the FM-1.
- Link is currently one-way.
- User will investigate Bluetooth MIDI and what RemoteFM1 version/setup is installed.

Treat these as user-reported observations only. Next useful diagnostic is to ask which firmware version is currently installed on the FM-1 and whether RemoteFM1 connects over BLE MIDI or USB. Do not flash anything. Do not claim the webplayer already has two-way hardware control.

## 13. Immediate next steps for the next ChatGPT conversation

1. Read this note first. Do not ask the user to repeat established constraints.
2. Re-fetch main HEAD and current status of PRs #13–#33; statuses may have changed.
3. Confirm PR #33 still contains exactly the palette change in `web/lcd.js` and `web/style.css`; do not merge without approval.
4. Confirm this handoff note branch/PR status and keep the note current when significant decisions change.
5. Ask the user for the physical FM-1 firmware version only when relevant to the next hardware test; do not recommend flashing without backup/recovery.
6. For engine development, insist on full source + exact diff + reproducible commands + raw logs + test source, not a narrative-only ZIP/report.
7. Keep DSP-C frozen. Do not merge experimental PRs just because host tests pass.
8. Prioritize a correct, real modular graph and explicit signal domains, deterministic STOP/PANIC, event timing, voice routing, memory ownership and realtime safety before firmware integration.
9. Preserve user approval boundaries: pushing a branch/PR is allowed when requested; merging to `main`, flashing hardware, changing licensing or replacing canonical artifacts requires explicit approval.

## 14. Communication rules for this project

- Be direct and technically precise. Distinguish implemented, tested, reported, inferred and unverified.
- Never claim to have tested on a physical FM-1, Android device, iPhone, AUv3 host or target SoC unless actual test evidence exists.
- Do not invent firmware versions, SDK capabilities, licenses, test results or repository changes.
- Avoid re-proposing rejected paths: no SD-card dependency, no generic desktop UI, no repurposing musical keys for menus, no copying Roland/Moog firmware or copyrighted sound libraries, no GPL contamination of MPL core, no modifying frozen DSP-C without explicit agreement.
- Do not merge PRs, flash firmware or rewrite licenses without the user's explicit approval.


## 15. Firmware / RemoteFM1 clarification verified 2026-12-17

The official M-VAVE product/download page lists **PC Firmware: FM-1 Version V16 · 2026_10_21**. M-VAVE's release note describes V16 as eight timbral parts with 20 total synthesis voices shared across the parts (not 20 voices per part). Official source links:
- https://www.m-vave.com/product?id=fm-1
- https://forum.m-vave.com/topic/23

**RemoteFM1 is a separate host-side app**, not the same thing as installing M-VAVE V16 on the physical FM-1. Its App Store description says it runs supported open-source FM-1 firmware on iPhone/iPad/Mac (standalone or AUv3), and that a real FM-1 can connect over BLE or USB and act as a control surface with mirrored screens/buttons/LEDs. It does not say it runs the stock V16 firmware, nor does it promise arbitrary control of the M55 Pocket webplayer:
- https://apps.apple.com/us/app/remotefm1/id6827935496

M-VAVE's FM1 Open is another distinct firmware/development project with its own browser workbench and SDK. The official forum announcement describes its firmware, source and workbench separately from stock firmware:
- https://forum.m-vave.com/topic/4

**Practical baseline until the user's installed version is known:** do not flash. Ask the user to check the exact firmware shown on the FM-1 or updater. If the goal is to preserve normal stock FM-1 operation while testing M55 Pocket in Chrome, leave the current stock firmware untouched. Treat RemoteFM1 as a separate iOS/AUv3 firmware-host/control-surface experiment; verify its supported firmware list and connection mode before assuming it can bridge to the browser player.


## 16. Repository updates made in this handoff session

These changes have been pushed as separate branches / PRs. None has been merged into `main`.

- **PR #33 — LCD palette:** https://github.com/d5vnphr62h-lang/moog55/pull/33  
  Branch `ui/moog-wood-lcd-palette-2026-12-17`; head `503c96cd50165d1d13044ef18c75786c31e3e64f`. Two files: `web/lcd.js`, `web/style.css`. Palette-only UI change. Live status at 2026-12-17: open, not merged, mergeable true.
- **PR #34 — this handoff note:** https://github.com/d5vnphr62h-lang/moog55/pull/34  
  Branch `docs/complete-chat-handoff-2026-12-17`; latest content commit after firmware clarification: `a6ef787e230218327946e099e339a5a761877f91`. One documentation file: `docs/CHAT_HANDOFF_2026-12-17.md`. Live status at 2026-12-17: open, not merged, mergeable true.
- **PR #35 — POSIX host benchmark fix:** https://github.com/d5vnphr62h-lang/moog55/pull/35  
  Branch `fix/posix-clock-feature-macro-c-perf`; commit `5745e92379930d896b4880f200f6bf6fe85a9a70`. One file: `tests/c_perf.c`, adding `_POSIX_C_SOURCE 199309L` and a comment explaining the POSIX dependency. This reproduces the minimal two-line fix from Gemini's Stage 1 report. Gemini's strict-build and benchmark results are reported results, not independently rerun by the maintainer in this PR. Live status at 2026-12-17: open, not merged; mergeability should be rechecked.

No other code, firmware, DSP, patch data or license files were changed in this handoff session. The public GitHub Pages deployment remains the previously verified main deployment until changes are merged and a new deployment succeeds.
