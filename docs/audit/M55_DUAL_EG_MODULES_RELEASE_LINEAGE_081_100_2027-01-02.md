# M55 dual-envelope, module extraction and WebPlayer release lineage: PRs #81–#100
Date: 2027-01-02
Repository: d5vnphr62h-lang/moog55
Control Room branch: audit/control-room-baseline-2027-01-02

## Scope
This range follows the native dual-envelope port, WebPlayer parity, Moog 960 timing corrections, module decomposition, browser MIDI priorities and repeated standalone WebPlayer release candidates. The PR descriptions are used as evidence of declared scope; exact source and current branch ancestry still need targeted inspection before treating each feature as integrated.

## PR inventory

| PR | State / base | Scope and evidence |
|---|---|---|
| #81 | Open Draft; base #79 | Native firmware dual 911 EG-A/EG-B. Legacy ADSR remains model 0; EG-A drives filter, EG-B VCA; EG2 typed source restricted to VCA; two editor pages; schema-3 user storage migration. |
| #82 | Open Draft; base #77 | Fixes Moog 960 late-stage catch-up bursts and short gates with deterministic scheduler regression tests. |
| #83 | Closed-unmerged; base #81 | Web AudioWorklet dual-911 integration. Superseded by #84/#85/#86. |
| #84 | Closed-unmerged; base #81 | Same WebWorklet dual-911 work with bundle sync and EG-B assertion fix; superseded by #85. |
| #85 | Closed-unmerged; base #81 | Validated WebWorklet dual-911 variant and standalone bundle correction; superseded by #86. |
| #86 | Closed-unmerged; base #81 | Finalized dual-911 AudioWorklet runtime, C-compatible float quantization and regression coverage. Superseded by #87 editor integration. |
| #87 | Open Draft; base #81 | Current dual-911 Web integration branch in this series: independent per-voice EG-A/EG-B, EG2-to-VCA route, editor pages/controls and old-patch compatibility. Host suite reported green in PR body; physical FM-1 and target CPU remain unproven. |
| #88 | Open Draft; base #87 | Fixes rapid retrigger while previous 1 ms trigger pulse is still active; C and JS regressions. Host workflow reported PASS; target workflow pending. |
| #89 | Open Draft; base #88 | Aligns WebPlayer delay/reverb time control ranges with firmware contract; source and standalone bundle. CI pending in body. |
| #90 | Closed-unmerged; base diagnostics #58 | Diagnostic dock reserves viewport so all 27 keys remain visible; not mainline integration. |
| #91 | Open Draft; base #81 | Extracts 904A ladder filter to caller-state-owned module, preserving oversampling and coefficient paths; per-voice state and multirate stress tests. |
| #92 | Open Draft; base #91 | Extracts 921A/921B oscillator waveform core, preserving sine/triangle/saw/pulse and BLEP/PWM algorithms; adds module tests and firmware source sync. |
| #93 | Open Draft; base #92 | Browser MIDI prioritization and firmware/DSP continuation; generic selected MIDI OUT, browser target priorities and platform policy. |
| #94–#97 | Closed-unmerged; base main | Repeated WebPlayer release candidates from #93. All explicitly avoid merging the full firmware/DSP chain. Superseded/revised snapshots; no PR is marked merged to main. |
| #98 | Closed-unmerged; base main | Later standalone candidate with source/bundle adjustments. Still not mainline merge. |
| #99 | Closed-unmerged; base main | Standalone snapshot adds MIDI diagnostics, generic selected MIDI OUT, browser capability reporting, PWM cable UI and service-worker v0.8.0. Not a merge to main. |
| #100 | Closed-unmerged; base main | Further standalone release candidate based on #93 with diagnostics, generic MIDI OUT and PWM cable UI. Not a merge to main. |

## Main findings

### Native and Web dual-envelope implementation are separate PR branches
#81 is the native firmware implementation. #83–#86 are successive WebWorklet parity attempts stacked on #81, and #87 adds the web editor. These PRs should be treated as a native/Web split until exact source parity is confirmed. #80 is a separate parity harness line stacked on #50; it is not automatically included in #81/#87.

### Retrigger regression is a real cross-runtime acceptance concern
#88 documents a specific race/edge condition: a new Note On arriving inside an existing 48-sample trigger pulse must rearm both EG-A and EG-B. It adds equivalent C and JavaScript tests. This is stronger than a generic envelope test and should remain in the current acceptance suite.

### 960 scheduler reliability
#82 corrects stale-stage catch-up and gate-off timing when the main loop is late. This is a separate scheduler concern from the sequencer's nominal 24 MHz timing model. Later 960 implementations should preserve the late-dispatch and timer-wrap regressions.

### DSP module extraction
#91 extracts the 904A filter and #92 extracts 921A/921B oscillator kernels behind caller-state-owned APIs while preserving algorithms. These are architectural boundaries around existing production DSP, not evidence that every System 55 module is implemented. Verify that both module translation units are present in each target source manifest and that the actual firmware app calls the extracted APIs.

### Repeated release candidates do not equal mainline deployment
#94–#100 are multiple standalone release snapshots, all closed-unmerged according to PR metadata. Their descriptions say the full firmware/DSP chain was intentionally not merged. A candidate may have been used as a deployed artifact or manually inspected, but the PR metadata alone does not establish a mainline merge. Check the actual Pages deployment history and exact bundle SHA before asserting what the public URL served at any time.

### MIDI browser priorities changed over time
#70 prioritized iPhone Chrome, desktop Chrome and Android Chrome as platform-identification targets, while #93 later prioritized Android Chrome and desktop Chrome/Edge for browser MIDI use and deferred iOS transport work to a bridge phase. This is not a contradiction in browser engine support: user-agent hints do not establish Web MIDI capability. The actual runtime API must remain authoritative. iOS Safari's lack of Web MIDI remains a separate constraint.

## Required follow-up comparisons
1. Compare #81 native dual-envelope ABI, patch schema and migration with #87 WebWorklet/editor implementation and current #196 firmware. Verify EG2 source restrictions, per-voice state and panic lifecycle.
2. Verify #88 rapid-retrigger behavior still exists in the exact current C and JS engines and is run by current CI.
3. Verify #82 scheduler late-dispatch and gate-off fixes survive into #190/#196 960 runtime; include timer-wrap and missed-stage tests.
4. Confirm #91/#92 module extraction is present in the current firmware target source manifest and that the production render path uses those module APIs.
5. Identify which #93 browser MIDI changes are in current main and which were superseded by #213/#215. Preserve generic selected output behavior only where it is intended; keep M55/RemoteFM1/stock profiles distinct.
6. Audit actual GitHub Pages deployment records and standalone artifact SHA for the repeated #94–#100 release candidates. Do not equate closed-unmerged PRs with production deployment or mainline source.
7. Confirm #89 delay/reverb ranges against the current firmware patch contract and WebPlayer model.

## Governance
Read-only historical audit. No PR was merged, no product source was changed, no firmware was flashed, and no licence was changed by this Control Room action.