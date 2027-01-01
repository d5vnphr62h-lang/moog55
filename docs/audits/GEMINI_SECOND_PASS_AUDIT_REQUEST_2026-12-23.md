# Gemini independent second-pass audit — Moog55

**Prepared:** 2026-12-23  
**Repository:** `d5vnphr62h-lang/moog55`  
**Scope manifest:** `docs/audits/M55_REPOSITORY_AUDIT_SCOPE_2026-12-23.md`  
**Previous audit:** `docs/audits/GEMINI_OPTION2_TECHNICAL_AUDIT_2026-12-23.md`  
**Current audit subject:** Moog55 only. Do not merge this with FM1UNE or Roland S-760 × FM-1.

## 1. Assignment and independence

Perform a fresh, independent source-level and test-level audit of the current Moog55 repository state. This is a second-pass audit after your previous Option 2 review.

You must audit:
1. Every relevant code/document/test change made since your previous audit.
2. The latest Claude-authored claims and commits, especially the factory-render fingerprint test on PR #134 and the cabinet CSS/cable-layer fix on PR #133, plus the standalone bundle rebuild on PR #132.
3. The current PatchGraph v1.1 JS/C11 implementation and its test coverage.
4. The factory-preset protection work.
5. The latest DSP integration-gate findings: empty graph silence (test 9) and VCO1 → VCA → OUT bypass (test 10).
6. Whether the current PR boundaries, dependencies, and CI evidence support the claims being made.

Do not assume that a previous Gemini finding, Claude completion note, ChatGPT audit note, PR description, commit message, or green CI badge is correct. Reopen exact source, compare diffs, reproduce checks where feasible, and independently state what you did and did not execute.

Your report must be skeptical in both directions: identify defects in Claude's work, ChatGPT's work, the owner's changes, and your own prior audit if found. Do not defend any contributor.

## 2. Establish the exact audit baseline first

At audit start:
- Fetch the latest repository default branch SHA.
- Fetch current heads, base SHAs, open/closed/draft/merged states for relevant PRs #124, #125, #128–#135; inspect #118/#120/#122 only where they are direct dependencies.
- Fetch the latest commits and complete diffs for PR #132, #133 and #134.
- Inspect all commits after the previous Gemini audit's recorded current head `36dfe20c50b5e3abe4fa72f4b9c589149463b54d`. At preparation time, GitHub comparison reported 34 commits ahead and 0 behind to PR #134 head `deef27ec3fc5073fa06ea9880ba38ed4bd137453`; refresh this.
- Verify CI runs against exact commit SHAs. A run on an earlier commit or synthetic merge commit is not automatically evidence for the current PR head.
- Record exact toolchain, commands, exit codes, test counts, skipped tests, and artifacts. Do not claim a test ran unless logs prove it.

The repository scope manifest contains a useful map but is not a substitute for live Git inspection.

## 3. Claude claims that require independent verification

### 3.1 PR #134 — factory render fingerprints

Claude-authored commit:
- `fb4f8a5d7e90ac9c34e52f61a0acab4462f57368`
- Message: `test: compare factory patch renders with recorded fingerprints`
- Claude's PR comment (2026-12-23 10:01 UTC) states:
  - `tests/preset_reference.test.js` compares the renders from existing `preset_baseline.js` with `tests/reference/patch_audio_sha256.json` for 13 patches;
  - no engine or preset files changed;
  - CI was green on commit `fb4f8a5`;
  - this is regression monitoring, not an owner-approved golden baseline; an intended sound change would use `--update`.

Verify:
- Exact diff and current file contents.
- Whether the test really compares all 13 outputs, and whether it is deterministic and fail-closed.
- Whether `--update` is exposed and whether it can rewrite the reference without explicit owner approval.
- Whether baseline metadata binds the fingerprint to exact engine source, renderer settings, sample rate, event sequence, build flags and relevant FX/output stage.
- Whether the fingerprint is dry DSP output or post-FX output, and whether the name/documentation says so accurately.
- Whether a test can pass with missing, extra, duplicate, malformed or reordered presets.
- Whether the test is in `tests/run_all.sh` and runs in CI on the latest head.
- Verify Claude's statement that no engine or preset files changed by inspecting the commit diff, not by trusting the comment.
- Distinguish source-file integrity from audio equivalence and perceptual equivalence. A SHA match is not proof of perceptual sound preservation.

### 3.2 PR #133 — cabinet CSS and cable z-index

Claude-authored head commit at preparation time:
- `39ccf322e1fdca10286c2279bd9d2f2c677fc25b`
- Message says two CSS lines contained literal backslash-n sequences, preventing following rules from applying, and cable layer was behind opaque module panels.

Verify:
- Exact changed lines and whether the escaped newline defect is genuinely corrected.
- Whether z-index ordering works across stacking contexts, positioned elements, transforms and overflow/scroll containers.
- Whether cables remain visible and interactive on touch and desktop, including after scrolling/resizing.
- Whether all cabinet module panels and connection endpoints align with the physical cabinet layout and the compact 240px display.
- Whether the final standalone bundle contains the exact source changes and is reproducible from branch source.
- Whether CI includes browser/UI tests; distinguish mocked viewport checks from a real iPhone/Android browser test.
- Check console errors, layout overflow, keyboard/touch hit targets, and cable routing.
- Inspect the whole PR cumulative diff because the branch contains many preceding UI/layout commits. Do not limit the audit to the last Claude commit.

### 3.3 PR #132 — standalone bundle rebuild for 27-key MIDI Learn guard

Claude-authored commit:
- `003587f3cf41fd8651f1ac6210cecad9f3cc7e1d`
- Message: `build(webplayer): rebuild standalone bundle for the 27-key MIDI Learn guard`.

Verify:
- Exact source-to-bundle parity and whether the correct branch/source commit was bundled.
- Whether all 27 physical keys remain Note On/Off musical input under all octave settings.
- Inspect octave shift behavior: if the same physical key emits a shifted MIDI note outside the nominal protected range, can MIDI Learn still capture it as a control?
- Check whether MIDI Learn or learned Note mappings can intercept Note On/Off before the normal musical-key path.
- Do not infer stock V16 mapping from a device name or unverified protocol. Mark hardware/firmware-specific behavior unknown unless raw captures prove it.
- Distinguish test fixture coverage from physical FM-1 testing.

## 4. ChatGPT/owner changes since your previous audit — audit all, not just summarize

The following changes were made after the previous audit's recorded head. Reinspect exact code and commits; this list is an index, not an endorsement.

### 4.1 Owner-approved PatchGraph Contract v1.1

File: `docs/architecture/PATCHGRAPH_CONTRACT_V1_1.md`.

Owner-approved decisions:
- `maxFanIn` defaults to 1; `allowSumming` defaults false; over-limit returns `ERR_FANIN_LIMIT`.
- Mandatory `maxCables`, frozen at `M55_MAX_CABLES = 12` for the whole patch across eight voices.
- Topology-only plan; each edge retains original source-array `cableIndex`; disabled edges omitted; zero amount/gain retained.
- Explicit PER_VOICE/GLOBAL scope and registry-declared `VOICE_SUM`.
- Invalid options return structured `ERR_INVALID_OPTIONS`, no TypeError.
- Kahn topological order uses ascending numeric uint16 module IDs.
- Shared JSON fixtures feed JS and C11 tests; DSP tests 9 and 10 are separate integration gates.

Audit whether the code implements the full contract, whether JS and C11 agree in all edge cases, and whether the contract itself has ambiguities or contradictory requirements.

Specific points to challenge:
- Capacity counts all saved cable-array records, including disabled records. Is that the correct interpretation of the owner-approved contract and patch-storage limit?
- Is `maxCables=12` sufficient for a fully explicit audio route plus useful modulation connections, including realistic user patches? The owner approved the current limit for v1; report any capacity/design conflict without silently changing it.
- Does C validation precedence exactly match JS for malformed options, registry, cables, workspace and capacity?
- Are error codes and error precedence stable and identical?
- Are uint16 IDs enforced identically?
- Are `VOICE_SUM` and GLOBAL → PER_VOICE broadcast semantics correctly validated and implemented?
- Are disabled records excluded consistently from active graph, fan-in, cycle detection and planned edge list while still consuming storage slots?
- Are zero amount/gain cables retained in topology?
- Does every `cableIndex` resolve to the original source cable under permutations?
- Are duplicate detection and parallel edges correct?
- Is module-level cycle detection's conservative behavior clearly communicated and acceptable?
- Is deterministic ordering actually identical between C and JS for all fixture permutations?
- Are workspace bounds, null pointers, aliasing and malformed registry cases robust in C?

### 4.2 C11 graph validator/planner and JS validator

Inspect:
- `web/m55-graph.js`
- `engine-c/m55_graph.h`
- `engine-c/m55_graph.c`
- `engine-c/test_m55_graph.c`
- `tests/graph.test.js`
- `tests/fixtures/patchgraph_v1_1.json`
- `tests/generate_patchgraph_fixtures.js`
- `engine-c/build_and_test.sh`
- `tests/run_all.sh`

Verify:
- C11 strict flags actually used (`-std=c11 -Wall -Wextra -Wpedantic -Werror`).
- No heap allocation in the planner.
- Caller-owned workspace sizing and bounds.
- Fixture generator faithfully represents the JSON source; no hand-coded divergent fixture semantics.
- Every fixture is actually run by both languages.
- C and JS test the same success/failure cases and same semantic plans.
- Additional defensive tests do not mask parity gaps.
- Check for integer overflow, out-of-bounds access, stale workspace state, undefined behavior, invalid pointer/count combinations, and edge capacity boundary defects.
- Consider static analysis/sanitizers if available, but report exactly which were actually run.

### 4.3 Factory-preset source protection

Inspect:
- `tests/reference/factory_preset_source_sha1.json`
- `tests/factory_preset_integrity.test.js`
- `docs/architecture/FACTORY_PRESET_BASELINE.md`
- `tests/run_all.sh`

Verify:
- Exact 13-file set, no add/remove/rename.
- Correct Git blob SHA-1 construction over raw bytes.
- Manifest slot/index/id/name correctness.
- Whether the manifest is pinned to the intended baseline commit.
- Whether the test is fail-closed and runs on CI.
- Whether any factory preset file was modified in any relevant PR/branch.
- Verify slot 7 SHA independently. The repository baseline recorded by direct fetch is `2595f26387dfe3890d0a7f06246d065eded4be7a`; earlier supplied review text contained a typo. Do not copy the typo.
- Do not update the manifest or any factory preset.

### 4.4 Preset audio render fingerprints

Inspect:
- `tests/reference/patch_audio_sha256.json`
- `tests/preset_reference.test.js`
- `tests/preset_baseline.js`
- `docs/architecture/FACTORY_PRESET_BASELINE.md`

Reconcile two distinct safeguards:
1. source blob identity (SHA-1) detects source preset changes;
2. rendered audio fingerprint (SHA-256) detects output changes under a fixed test protocol.

Do not conflate either with perceptual equivalence. Determine whether the render test is a pinned regression reference, an unapproved snapshot, or both in different layers. Check whether update mode is appropriately gated and documented.

### 4.5 Documentation and latest DSP integration gate

Inspect:
- `docs/architecture/PATCHABLE_AUDIO_PATH_DESIGN.md`
- `docs/architecture/PATCHGRAPH_CONTRACT_V1_1.md`
- `docs/audits/OPTION2_BUNDLE_AUDIT_2026-12-23.md`
- `docs/audits/PATCHGRAPH_DSP_INTEGRATION_GATE_2026-12-23.md`
- `engine-c/m55_dsp.c`, especially `m55_engine_render_f32()`
- `engine-c/m55_dsp.h`
- `engine-c/modules/m55_984.c`
- `engine-c/modules/m55_902.c`
- JS AudioWorklet/render implementation.

The latest integration gate recorded:
- Test 9 (empty graph → exact 0.0f output): FAIL by source-level execution trace because production render still unconditionally sums oscillator/noise through 984 → 904A → 902.
- Test 10 (VCO1 → VCA → OUT bypass unaffected by MIX/VCF registry presence): BLOCKED because no production graph renderer consumes `m55_graph_plan_t`.
- These were source-level findings, not compiled runtime test results, and no DSP source was changed in that audit.

Independently verify these conclusions. If possible, create a minimal host reproduction against the production render entry point, but do not modify production source. If a valid runtime test cannot be constructed, state why. Do not create a test-only evaluator and call it a production DSP pass.

Also determine whether:
- the existing fixed path is still reachable when cable_count=0;
- all module calls in the render loop correspond to visible patch connections;
- the JS worklet has the same hidden route;
- there are any existing graph-plan handoff/ownership mechanisms;
- the current audio endpoint registry exists anywhere outside the prototype;
- factory patches can produce sound only because of legacy `mix[]`/`noiseMix` hidden routing.

## 5. Related PRs and cross-project boundaries

Inspect current status and direct dependencies:
- #125 PWM C/JS cable parity.
- #128 DSP readiness.
- #129 combined #125/#128 integration.
- #124 cabinet patch editor.
- #130 automatic FM-1 identification contract.
- #131 MIDI Learn key protection.
- #132 standalone bundle rebuild.
- #133 cabinet CSS/cable visibility.
- #134 fully patchable audio design/graph validator.
- #135 Roland-audit applicability for Moog55.

Do not assume any of these Draft PRs is merged or integrated into main. Where one branch depends on another, identify the exact dependency and whether the target branch includes it.

PR #135 is documentation-only. Evaluate whether it correctly separates transferable real-time/MIDI ownership/RESYNC/verification principles from Roland-specific PI32v2, PCM/sample and callback/block assumptions. Do not import Roland-specific assumptions into Moog55 without exact Moog55 evidence.

Do not access or modify the separate `fm1une` or `rs760-for-fm1` repositories for this task. If you need a source from those projects to assess PR #135, cite the source URL and mark it as external context; do not broaden the audit.

## 6. Required audit methodology

For each material claim, classify evidence as one of:
- **Source-confirmed:** verified in exact current source/diff.
- **Test-confirmed:** reproduced by an identified command/test on an identified SHA.
- **CI-confirmed:** exact GitHub Actions run and commit SHA verified.
- **Static inference:** reasoned from code, not executed.
- **Unverified:** insufficient evidence or access.
- **Hardware-confirmed:** only with actual physical device logs; never infer from host/CI.

Run the most relevant tests you can. Include exact command, toolchain/version, commit SHA, exit status, number of tests passed/failed/skipped, and log/artifact references. If you cannot run locally, say so and do not imply execution.

Use severity:
- P0: unsafe/corrupting, fundamental correctness or governance violation.
- P1: blocks claimed functionality or reliable integration.
- P2: material defect or missing validation before merge.
- P3: documentation/maintainability issue.

For each finding include:
- ID and severity;
- exact file/path and line range or symbol;
- affected commit/PR;
- evidence and reproduction;
- consequence;
- minimal corrective action;
- whether it blocks merge, DSP integration, factory migration, target build, or hardware release.

Explicitly separate design-contract correctness, validator correctness, production DSP integration, web UI, factory-preset integrity, firmware readiness, and physical hardware validation.

## 7. Required report structure

Produce a concise but technically complete report:

1. Executive verdict: GO / CONDITIONAL GO / NO-GO for each lane, not one blended verdict.
2. Exact audit baseline and branch/PR map.
3. Claude claim verification (#132, #133, #134).
4. ChatGPT/owner changes since previous Gemini audit.
5. PatchGraph v1.1 contract-vs-code matrix.
6. C11/JS parity and memory-safety findings.
7. Factory source-integrity and render-fingerprint findings.
8. DSP tests 9 and 10 independent verdict.
9. Related PR dependency map and cross-project boundaries.
10. CI/test evidence table, including skipped or unrun tests.
11. Findings prioritized P0–P3 with exact source locations.
12. Minimal next-step plan and explicit blockers.
13. Hardware status: UNKNOWN unless exact target build and physical measurements exist.

End with a clear list:
- what is proven;
- what is only source-inferred;
- what remains untested;
- what must not be claimed yet.

## 8. Non-negotiable governance

This is an audit-only assignment.

- Do not push commits, edit files, generate code changes, or create PRs.
- Do not merge or close PRs.
- Do not modify `main`.
- Do not flash, deploy, or write to hardware.
- Do not change licenses.
- Do not modify any of the 13 protected factory presets or their SHA manifest.
- Do not modify `dsp-c/`; it is frozen as v0.3.1 reference.
- Do not modify PR #125, #128 or #129.
- Do not turn a Draft PR into a ready-for-review PR.
- Do not call a design prototype a production renderer.
- Do not call a host/CI result hardware validation.
- Do not mark an unapproved render fingerprint as a golden baseline.

Return the audit report as a separate document or review artifact. If you find a defect, describe it and propose a minimal patch, but leave all changes to the owner.

## 9. Final instruction

Your task is to challenge every assertion above, including the previous Gemini review and the ChatGPT-authored DSP integration-gate report. The desired outcome is an evidence-backed, independent GO/NO-GO matrix that helps the owner decide what can safely proceed next. Accuracy is more important than a positive verdict.
