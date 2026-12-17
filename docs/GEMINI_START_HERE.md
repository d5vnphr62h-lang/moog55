# M55 Pocket — Gemini start here

**Owner:** d5vnphr62h-lang  
**Primary repository:** https://github.com/d5vnphr62h-lang/moog55  
**Project:** M55 Pocket — a historically grounded Moog Modular System 55 reconstruction for the M-VAVE FM-1 ecosystem.  
**Language:** communicate with the owner in Dutch; technical source comments may remain English where appropriate.

## 1. Which source snapshot to inspect

For a current code review, import this repository branch into Gemini:

https://github.com/d5vnphr62h-lang/moog55/tree/docs/gemini-start-here-and-system55-catalog

This branch is the head of the Gemini documentation/source-catalogue PR #17. It includes the first executable host-side module-graph DSP slice through its base branch, plus the current Gemini handoff and source-checked System 55 catalogue. It is a branch snapshot, not a merged release. Check the live branch head and open PRs before making recommendations.

Important current review links:
- Project charter / binding requirements: https://github.com/d5vnphr62h-lang/moog55/issues/1
- Full historical module-catalogue and graph task: https://github.com/d5vnphr62h-lang/moog55/issues/4
- PR #13 — RemoteFM1, MIDI and AudioWorklet: https://github.com/d5vnphr62h-lang/moog55/pull/13
- PR #14 — licensing audit: https://github.com/d5vnphr62h-lang/moog55/pull/14
- PR #15 — handover / C-engine audit: https://github.com/d5vnphr62h-lang/moog55/pull/15
- PR #16 — first executable module-graph DSP slice: https://github.com/d5vnphr62h-lang/moog55/pull/16
- PR #17 — Gemini guide and 1974 source catalogue: https://github.com/d5vnphr62h-lang/moog55/pull/17
- PR #18 — repository map and MPL-2.0 policy: https://github.com/d5vnphr62h-lang/moog55/pull/18

The repository owner currently has one repository visible under the GitHub account `d5vnphr62h-lang`: `moog55`. The names `fm1-base` and `FM1Kit` have appeared as architecture/project references, but are not confirmed as additional repositories under this owner. Do not invent repository access or treat those names as confirmed GitHub repositories.

## 2. Read these project documents first

1. `README.md`
2. `HANDOVER.md`
3. `ROADMAP.md`
4. `FEEDBACK_AAN_ALLE_AIS.md`
5. `COPILOT_TAKEN.md`
6. `docs/SYSTEM55_FIDELITY.md`
7. `docs/SYSTEM55_GAP.md`
8. `docs/SYSTEM55_MODULE_EXPANSION_ROADMAP.md`
9. `docs/REMOTEFM1_REUSE.md`
10. `docs/FIRMWARE_FEASIBILITY.md`
11. `docs/OVERDRACHT_2026-12-17_LICENTIE.md`
12. `docs/GEMINI_SYSTEM55_WORKING_MODULAR_HANDOFF.md`
13. `docs/GEMINI_PROPOSAL_REVIEW_2026-12-17.md`
14. `docs/MODULE_GRAPH_RUNTIME_SLICE.md)
15. `docs/SYSTEM55_1974_CATALOG.md` (source-checked catalogue added in this documentation branch)
16. `docs/GEMINI_START_HERE.md` (this collaboration guide)
17. `docs/GEMINI_MOBILE_HANDOFF.md` is the consolidated mobile attachment with the key graph source and project guidance.
18. `docs/GEMINI_MOBILE_SOURCE_BUNDLE.md` is an older static RemoteFM1-only snapshot; do not treat it as the full current source tree.

Also inspect the actual implementation and tests. Documentation is not proof that a feature is implemented.

## 3. Non-negotiable product requirements

- The target is a credible, patchable reconstruction of the Moog Modular System 55, not a generic subtractive synth with a decorative patchbay.
- Preserve the recognisable M-VAVE FM-1 panel and its interaction hierarchy.
- Logical LCD: 240 × 240, landscape-first.
- Exactly 27 piano keys, F3–G5, MIDI notes 53–79. Keys are always musical input, never menu controls.
- Eight distinct encoders: MASTER, SELECT, PRESETS, ALGORITHM, KNOB1–KNOB4.
- Preserve the physical button map and show useful mini-display feedback.
- FM-1 has internal memory slots only; no SD card dependency.
- Keep webplayer, native iOS/AUv3 and physical firmware as distinct targets. Do not call a browser demo AUv3 or flashable firmware.
- No hardware, iPhone, BLE, USB, GarageBand or firmware claims without actual target tests.
- Existing 13 patches must remain intact unless a separately reviewed migration is supplied.
- `dsp-c/` is the frozen v0.3.1 reference; do not modify it.

## 4. Architecture and implementation truth

The repository contains:
- `web/`: browser application, AudioWorklet, FM-1 panel, MIDI and module graph code.
- `engine-c/`: newer C DSP implementation.
- `dsp-c/`: frozen C reference implementation.
- `patches/`: 13 existing patch definitions.
- `tests/`: JS, C, parity, graph, transport and protocol tests.
- `docs/` and `feedback/`: design, source notes, audits and device test records.

The module graph in PR #16 is a first host-side proof of concept. It is not yet the production AudioWorklet or portable C engine. The graph runtime still has realtime-allocation concerns. 911 trigger cable routing and 921 FM/PWM/sync behavior are not fully implemented. The 904A graph node is explicitly a placeholder, not a verified historical circuit model. Keep these limitations visible.

The single source of truth must be the patch/module graph. The same canonical state must drive sound, the LCD, cable display and persistence. A visible cable must cause a real DSP/control connection; unsupported ports must be disabled, not decorative.

## 5. Historical fidelity and source provenance

Use the 1974 Moog Synthesizer 55 brochure held by the Bob Moog Foundation as the primary starting source:
https://moogfoundation.org/wp-content/uploads/1974-Synthesizer-55.pdf

It documents the original instrument complement and module features. Distinguish:
- original 1974 Moog System 55 modules;
- later Behringer System 55 bundle additions;
- modern FM-1/browser conveniences;
- reconstructed behavior where original circuit details are unavailable.

Never silently combine these generations. Cite the source page and passage for historical claims. The brochure's rack complement lists 36 instruments including console panels; it shows five 902 amplifiers, five 911 envelopes, six 921B VCOs, two 921A drivers and one standalone 921 VCO, among other modules. See `docs/SYSTEM55_1974_CATALOG.md`.

## 6. Licensing — current decision

The owner delegated the project-licence choice on 2026-12-17. **M55-authored core code uses MPL-2.0.** PR #13 carries the root MPL-2.0 `LICENSE`; its remaining code review and CI gates are still separate and the PR must not be merged automatically.

RemoteFM1 is mixed-licensed. Reuse only files explicitly identified as MPL-2.0 at a pinned, eligible upstream commit, retaining their original headers and notices. Do not copy GPL-3.0-only RemoteFM1 website, host or documentation code into the MPL core. Implement protocol facts independently. The preferred future FM-1 firmware base is `charlesvestal/fm1-base` (MPL-2.0, beta); do not enable its GPL-3.0-only Ableton Link component in an MPL build. Keep M-VAVE SDK/APP integration isolated under its exact GPLv3 linking exception and separate SDK terms.

One additional release blocker: the original FM-1 webplayer HTML has no explicit licence notice, and the audit says its HTML/CSS were reused verbatim in `web/index.html` and `web/style.css`. Do not classify those copied portions as M55-owned MPL-2.0 until the owner confirms rights or the code is replaced/cleared. See [the licensing policy in PR #18](https://github.com/d5vnphr62h-lang/moog55/blob/docs/repository-map-and-license-policy/docs/LICENSING_POLICY.md). Never remove upstream copyright, SPDX or licence notices.

## 7. Collaboration protocol

- Inspect the live branch and PR state before editing.
- Make one task per feature branch and one PR per task. Never commit directly to `main`.
- Do not merge PRs or change PR bases without the owner's explicit approval.
- Do not overwrite another AI's work. Coordinate by reading the current branches, commits and review comments.
- For every code change, provide a concrete diff, exact tests run and their output.
- Mark evidence honestly: executed tests vs static inspection vs not tested.
- Never report PASS for tests that were not run.
- Do not delete tests, patches, features or UI to obtain a green build.
- Do not fabricate sources, protocol details, hardware APIs or line numbers.
- If a capability is incomplete, label it incomplete.

## 8. Next work sequence

1. Finish a source-checked System 55 module/port inventory.
2. Define typed port semantics, units, multiplicity, fan-out, voice/global scope and feedback rules.
3. Build a realtime-safe graph execution plan with state allocated outside the audio callback.
4. Implement one module family at a time with JS/C parity and cable connect/disconnect tests.
5. Integrate into the production AudioWorklet without regressing the 13 patches.
6. Continue RemoteFM1 feedback and MIDI validation.
7. Only then assess AUv3 and firmware paths against actual SDK and target constraints.

## 9. Prompt to use when importing this repository into Gemini

> You are collaborating on M55 Pocket. Read this file and the project charter at Issue #1 first, then inspect the live branch and open PRs. Work only in a dedicated feature branch and submit a PR. Do not modify main, do not merge existing PRs, and do not change the recorded MPL-2.0 policy or upstream file-level licences. Preserve the FM-1 240×240 landscape interface, 27 piano keys F3–G5, eight encoder roles, existing 13 patches, frozen dsp-c reference, and no-SD constraint. Verify all historical module claims against primary sources. Treat PR #16 as a prototype, not production DSP. Give exact diffs and tests actually executed; clearly label static inspection and untested hardware behavior. Communicate with the owner in Dutch.

## 10. Gemini access limitations

The full GitHub repository import is desktop-only; it is not available in the Gemini mobile app. On iPhone, Gemini Apps can receive documents through **Add files → Files** or **Add files → Drive**. For Drive attachments, Google says Keep Activity must be on and Google Workspace must be connected to Gemini Apps; work/school accounts may also require administrator approval. Attach the single Markdown snapshot `docs/GEMINI_MOBILE_HANDOFF.md` from Files/Drive. This is a static handoff, not a live repository or all tracked paths; ask Gemini to inspect the linked public repository/PR pages when it needs files outside the snapshot. Google documents up to 10 attached files and 100 MB per non-video file; ZIP uploads are limited to 10 files.

The desktop GitHub import supports one repository per chat (up to 5,000 files and 100 MB), but the import is a snapshot: later GitHub changes do not sync automatically. It cannot read commit/PR metadata or write to the repository.

Official instructions:
https://support.google.com/gemini/answer/16176929

For continuous GitHub PR review, investigate Gemini Code Assist on GitHub separately; it requires Google Cloud / Developer Connect setup and installation of the GitHub App. It is not the same as the Gemini Apps import flow:
https://docs.cloud.google.com/gemini/docs/code-review/set-up-code-assist-github
