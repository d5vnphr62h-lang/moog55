# M55 proposal reconciliation audit — 2026-12-28

**Repository:** d5vnphr62h-lang/moog55  
**Baseline:** main at 1d26a9df839d86fc3f7d576098d504b62ca99c76  
**Status:** Draft audit and proposal register. Documentation only. It does not approve implementation, merge, firmware flash, release, or hardware testing.

## 1. Scope and source coverage

This reconciliation consolidates recoverable M55 proposals from prior project conversations, the project handoff/audit material available in the user's Library, the current main documentation, and live GitHub PR metadata/descriptions.

Sources inspected include:

- docs/MODULE_CHAIN_AND_EXPANSION_AUDIT_2026-12-18.md on current main.
- ROADMAP.md, docs/FIRMWARE_ROADMAP.md, .github/workflows/ci.yml, tests/run_all.sh.
- The earlier docs/PRIOR_CHAT_IDEAS_BACKLOG.md and docs/SYSTEM55_MODULE_EXPANSION_ROADMAP.md on the unmerged PR #17 branch.
- M55_Modeler55_Gemini_Audit_Handover_2026-12-26.txt, GEMINI_SECOND_PASS_AUDIT_REQUEST_2026-12-23.md, GEMINI_AUDIT_MOOG55_PR58-63_2026-12-18.txt, and the 20 December Gemini audit dossier.
- Current open PR descriptions and selected diffs, including #20, #77, #81, #91–#93, #102–#103, #105–#112, #114–#117, #118, #120, #122, #125, #128–#129, #134, #137, #139–#145, #149–#150, #153, #156–#158, #160–#166.

Coverage limitation: the older backlog states that two unique ChatGPT shared-chat URLs could not be retrieved. Their transcripts are not represented here and have not been reconstructed from guesswork. The current Library folder path /Moog 55 also returned no child files in the folder listing; relevant M55 source files were found through Library-wide search. This register therefore covers the retrievable M55 project material and live repository state, not inaccessible chat text.

This is a proposal/status audit, not a fresh line-by-line audit of every open PR. A PR's description is not treated as proof that its implementation or tests pass.

## 2. Classification rules

- Already implemented / evidence-backed: current source and applicable tests show the work is present. This does not imply hardware validation.
- Already represented by an open Draft: a reviewable PR or design document already exists. Do not create a duplicate proposal; reconcile its status and dependencies.
- Still research-worthy — add proposal: the idea remains relevant but is not yet captured adequately in the current mainline project documentation. It is included in this Draft PR.
- Superseded / not applicable: a later owner decision or architecture change replaces the earlier proposal. Do not revive it.
- HOLD / owner decision required: the subject may be relevant, but implementation is blocked by an explicit owner decision or missing evidence.

## 3. Proposal inventory

| Proposal family | Current coverage | Disposition |
|---|---|---|
| CI responsibility split: patch/DSP/parity vs bundle vs browser/UI | Current .github/workflows/ci.yml runs bundle rebuild/diff and then all of tests/run_all.sh. The user supplied a paths-filter proposal, but no reconciled staged migration is recorded on main. | Still research-worthy — new proposal in docs/proposals/CI_VALIDATION_PARTITIONING_2026-12-28.md. |
| 64-step pattern format and staged multi-track sequencer | Mentioned in ROADMAP/backlog material, but the firmware C transport remains a prerequisite and there is no dedicated current proposal with schema, migration, resource and acceptance gates. | Still research-worthy — new proposal in docs/proposals/SEQUENCER_EXPANSION_64STEP_MULTITRACK_2026-12-28.md. |
| System 55 module completion and historical fidelity | docs/MODULE_CHAIN_AND_EXPANSION_AUDIT_2026-12-18.md covers the current signal path and major gaps. PR #17 contains a more complete historical module-expansion roadmap but is unmerged. PR #134 covers the freely patchable audio path. | Still research-worthy — consolidated proposal in docs/proposals/SYSTEM55_MODULE_COMPLETION_PLAN_2026-12-28.md; do not create another graph implementation branch. |
| Patchable audio graph / typed ports / real cable behavior | PR #16 prototype; PR #118/#120 registry and validator; PR #134 design; PR #139 parity fixtures; PR #128/#129 DSP readiness and integration. | Already represented by Drafts. Continue source reconciliation; no duplicate proposal. |
| 921A/921B driver bank, hard sync, PWM and FM | PR #92 oscillator extraction, #103 hard sync, #125 PWM C parity, #129 integration. The full 921A bus and 921B bank model remains a distinct fidelity gap. | Keep existing Drafts; include remaining driver-bank gap in the module-completion proposal. |
| 911 historical contour, dual EG and 911A delay | PR #81, #87, #88, #102 and newer 911/952 tests in #165. Existing 911 tests do not alone prove full production render integration or the complete 911A. | Keep existing Drafts; remaining integration and 911A work is recorded in the module-completion proposal. |
| 904B HPF and 914 fixed filter bank | Identified in the main module audit and historical catalogue material; no complete production C module proposal is evidenced in current main. | Keep research-worthy under the module-completion proposal. |
| 961 interface, 962 sequential switch, 992/993 routing, 994 multiples and 995 attenuator | Historical module catalogue and earlier graph proposal cover these; PR #20 records Gemini's 960/961/962 triage. Exact electrical semantics remain source-limited. | Keep research-worthy under the module-completion proposal; do not enable unsupported ports in the UI. |
| Native Moog 960 and 961/962 behavior | PR #20 documents Gemini review triage; PR #77 contains the native 960/editor work. | Already represented by Drafts. Reconcile exact code/test state before new implementation. |
| C transport parity for Pattern Seq, 960 and ARP | ROADMAP B8/C1 remains open; PR #77 addresses the 960 slice, but not the complete C transport contract. | Keep as a prerequisite to the 64-step/multi-track proposal. |
| 64-step patterns, multi-track, live record, overdub, quantize, song mode, probability/ratchet and arp capture | Present as high-level ideas in the older backlog/ROADMAP, without a dedicated current design gate. | Still research-worthy — new proposal, explicitly staged and resource-gated. |
| MIDI source identity, note ownership, echo prevention and panic | PR #106/#109, #150/#156, #158 and #165 cover different slices. The app owner table remains authoritative in the latest #165 work; full cross-endpoint event identity is not yet a shared complete router. | Already represented by Drafts. Keep #158 as design review; do not infer FullState/RESYNC completion. |
| FullState/RESYNC and inbound 14-bit MASTER pair assembly | PR #110–#112 implement a limited parameter snapshot slice; PR #158 documents broader identity/reconciliation requirements. | Already represented by Drafts. No new protocol proposal. |
| USB/BLE, RemoteFM1 panel transport and iPhone-hosted path | PR #104/#106–#108, #114, #140 and #143–#145 cover panel, protocol and adapter slices. Stock V16, RemoteFM1 and M55 custom firmware remain distinct. | Already represented by Drafts. Keep the iPhone-host route secondary and separately evidenced; no generic stock-V16 panel claim. |
| Native firmware platform, package integrity, emulator and recovery | PR #72/#79, #117, #149/#150, #153, #160/#161 and #163/#164 cover portions of this work. The Gemini D1–D3 blueprint choices remain unresolved. | Already represented by Drafts. The FM1Kit audit and hardware recovery remain open gates where noted by their PRs; no P1 implementation before explicit D1–D3 owner decisions. |
| PI32v2 WCET, stack, RAM/pool, underrun and queue high-water profiling | Identified in the Gemini handover and verification plan; PR #161 and #164 record staged evidence boundaries. No target runtime timing proof is established by a successful package build. | Already represented as a validation gate. Do not create a second generic benchmark proposal; preserve the distinction between package build and runtime measurement. |
| PULSE VAR and SOLAR BRASS VAR patches | PR #166 adds both JSON assets and records structural preflight; CI is pending in that PR. | Already represented by Draft #166. No duplicate patch proposal. |
| 952-inspired mono retrigger | PR #165 contains the bounded helper and later app integration work. The current feature is monophonic and patch-local. | Already represented by Draft #165. Full duophonic audio is not approved by this proposal. |
| Gemini master blueprint / HAL / audio adapter / flash-storage prototype | The supplied candidate contained compile/API mismatches, cross-context 952 state access, render-path powf use, an unverified clock model and incomplete flash transaction/recovery behavior. Mock tests did not establish target WCET, physical clock or power-loss safety. | Do not stack or adopt the prototype. Retain only source-checked questions about target memory, clock ownership, callback boundaries and rollback; these remain gated by the current firmware verification work and D1–D3 decisions. |\n| 8-voice polyphony / full duophonic path | Earlier notes and prototypes mention it, but current native M55 v1 baseline is monophonic and target WCET is not measured. | HOLD. Do not revive as an implementation proposal until the explicit owner gate and target budget are resolved. |
| iPhone browser WebMIDI/WebUSB firmware flashing | Older firmware-roadmap suggestions assume APIs that are unavailable in the tested iOS Safari path; later work separates RemoteFM1/AUv3 and native firmware verification. | Superseded / not applicable as stated. Do not propose a Safari WebUSB flash route. |
| Old generic RemoteFM1 .rfm1 packaging option | Earlier handoff suggested this as a possible route. Later PRs #143–#145 separately implement protocol modules/runtime adapter, while the project priority has shifted to standalone native firmware. | Partially superseded. Retain the RemoteFM1/iPhone-host route as a separate optional target; do not let it become a dependency of native firmware. |
| Earlier 16-total-preset interpretation | PR #115 conflicts with the later owner-approved contract of 16 persistent patches plus INIT as a RAM-only working buffer. | Superseded by #105 and later persistence work. Do not revive the 16-total interpretation. |
| Older module-graph prototype as production engine | PR #16 and the graph-runtime document explicitly label it host-side/experimental, with per-sample allocation and non-RT limitations. Later PR #134 is the current graph design direction. | Prototype remains research material, not production-ready. Preserve its useful tests; do not promote its interpreter into the audio callback. |

## 4. Existing open PRs (Draft and non-Draft) that should remain separate

The following open PRs already contain distinct research or implementation proposals and should not be duplicated by this audit:

- Graph and DSP: #16, #118, #120, #122, #125, #128, #129, #134, #139.
- Historical modules / sequencer: #17 (catalogue/backlog), #20, #77, #81, #87, #88, #91, #92, #102, #103.
- MIDI and state convergence: #104, #106, #109–#112, #114, #140, #143–#145, #158.
- Firmware, persistence and verification: #117, #149–#150, #153, #156–#157, #160–#161, #163–#165.
- Patches: #166.

PR #17 contains an earlier recovered backlog and source catalogue, but remains unmerged and is not the current mainline source of truth. This audit promotes the still-relevant gaps into current, bounded proposal documents without assuming PR #17 has been integrated.

## 5. Superseded, deferred or non-actionable items

1. Do not restore the old 16-total preset model; the later 16-persistent-plus-INIT decision controls.
2. Do not make 8-voice polyphony or duophonic audio a default target. Keep the current monophonic v1 baseline and require target runtime evidence before expanding it.
3. Do not treat stock FM-1 V16, RemoteFM1 and M55 custom firmware as one MIDI protocol.
4. Do not treat browser success, WASM/emulator output or a PI32v2 package build as physical FM-1 validation.
5. Do not treat the host-only module graph prototype as production AudioWorklet/C firmware.
6. Do not add modules to the visible patchbay until their port semantics and DSP effects are implemented and tested.
7. Do not resurrect iOS Safari WebMIDI/WebUSB flashing as a supported path.
8. Do not adopt the Gemini master blueprint/HAL/audio adapter/flash prototype as an implementation baseline; its source and concurrency defects require redesign and independent verification.\n9. Do not use the older docs/FIRMWARE_ROADMAP.md as current implementation truth without reconciling its references to the earlier dsp-c/ engine path and its old platform assumptions.

## 6. Work added by this Draft PR

Three proposals remain sufficiently useful to formalise now:

- CI/test-suite responsibility partitioning, without weakening current validation.
- Versioned 1–64-step patterns and staged multi-track transport, dependent on C transport parity and measured target resources.
- A source-backed System 55 module-completion sequence, reconciling the old catalogue with current production/C/graph status.

These are design/research proposals only. No implementation, merge, firmware flash, license change, factory-patch rewrite or hardware claim is authorised by this PR.
