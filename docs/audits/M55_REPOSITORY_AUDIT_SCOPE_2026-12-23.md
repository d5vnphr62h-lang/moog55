# M55 repository and audit scope manifest

**Prepared:** 2026-12-23  
**Purpose:** source map for the independent Gemini second-pass audit  
**Repository:** [d5vnphr62h-lang/moog55](https://github.com/d5vnphr62h-lang/moog55)  
**Audit branch base:** `deef27ec3fc5073fa06ea9880ba38ed4bd137453`  
**Default/base branch:** `main` at `1d26a9df839d86fc3f7d576098d504b62ca99c76`

## 1. Repository boundary

A GitHub repository search in the owner's namespace for `moog` returned one matching repository: `d5vnphr62h-lang/moog55`. The current audit therefore treats that as the Moog55 source of truth.

Do **not** merge project contexts or claim that adjacent projects are Moog55 repositories:
- `d5vnphr62h-lang/fm1une` is the separate FM1UNE / FM Tune project.
- `d5vnphr62h-lang/rs760-for-fm1` is the separate Roland S-760 × FM-1 project.

PR #135 in moog55 discusses which general engineering principles from the Roland audit may transfer to Moog55. It is a documentation-only applicability assessment, not a transfer of Roland implementation assumptions. The Gemini audit may review that assessment in the moog55 repository, but must not audit or modify the Roland repository as part of this task.

## 2. Current immutable reference points

| Item | Reference |
|---|---|
| Moog55 main baseline | `1d26a9df839d86fc3f7d576098d504b62ca99c76` |
| Previous Gemini Option 2 audit's recorded current PR head | `36dfe20c50b5e3abe4fa72f4b9c589149463b54d` |
| Current PR #134 head at audit-package preparation | `deef27ec3fc5073fa06ea9880ba38ed4bd137453` |
| Current audit branch starting point | `deef27ec3fc5073fa06ea9880ba38ed4bd137453` |
| Commits between previous audit head and current PR #134 head | 34 commits ahead; 0 behind, per GitHub compare |
| Current PR #134 status | Open, Draft, unmerged |
| Latest host validation at current PR #134 head | Run #1049, ID `51307383541`, completed SUCCESS |
| Previous host validation | #1048 on `a698fe32c1844bcf5b2903295a012cf5d1e9a9f3`, SUCCESS; #1047 on `42ae59885cf6b0a0da194faed965e3b3132cba01`, SUCCESS |

Gemini must refresh all branch heads, PR states, commit IDs, and CI runs before auditing. These are preparation-time references, not permission to assume no later changes exist.

## 3. Relevant pull requests and work lanes

The following open Draft PRs are relevant to the present Moog55 review. Verify their current state and exact head before making claims.

| PR | Preparation-time head | Branch | Audit relevance |
|---:|---|---|---|
| #124 | `4def6a38b464dbe423f09ccd25a8d3919e4a9966` | `preview/system55-cabinet-patching-2026-12-22` | Cabinet / patch-editor baseline and integration context |
| #125 | `e3bee6fa361856e955f99e4f3d9f5bb0de4c01a5` | `firmware/engine-c-pwm-cable-parity-2026-12-22` | C/JS PWM cable parity dependency |
| #128 | `fc15df44b8aca310100328024bdebf5dce5f073d` | `audit/issue-127-dsp-readiness-2026-12-22` | DSP readiness, sanitizer and runtime-readiness lane |
| #129 | `b3e14778434032dc74e7657f7f670bc6166ebb93` | `audit/m55-pr125-pr128-integration` | Combined integration of #125 + #128; remains Draft |
| #130 | `4d8f9b09d4d914e2cac7c16443e987428418dea2` | `feature/fm1-auto-midi-profile-design-2026-12-22` | FM-1 auto-identification/control-map contract |
| #131 | `f9e9f618f84e51b006ece908bb47286cd2f3b488` | `fix/fm1-midi-learn-protect-27-keys-2026-12-22` | 27-key MIDI Learn protection; inspect octave-shift edge cases |
| #132 | `003587f3cf41fd8651f1ac6210cecad9f3cc7e1d` | `claude/pr131-rebuild-bundle-2026-12-22` | Standalone bundle rebuild for #131 |
| #133 | `39ccf322e1fdca10286c2279bd9d2f2c677fc25b` | `claude/pr124-cabinet-css-2026-12-22` | Cabinet UI/CSS and cable-layer fixes; large cumulative UI branch |
| #134 | `deef27ec3fc5073fa06ea9880ba38ed4bd137453` | `claude/design-patchable-audio-path-2026-12-23` | Option 2 patchable audio design, PatchGraph v1.1 and preset protection |
| #135 | `9dda19ed45915b36dcb55f78ca30fc429378eeae` | `docs/roland-audit-cross-check-2026-12-23` | Documentation-only Roland-audit applicability check for Moog55 |

Older M55 v1.2 work (#118, #120, #122) may be inspected where it is a direct dependency or changes assumptions used by the current work. Do not silently treat their Draft branches as merged or integrated. Explain precisely if a claim depends on code in a different branch.

## 4. Relevant source/document paths on PR #134

At minimum inspect the current versions and their full diffs, not just these filenames:

- `web/m55-graph.js`
- `tests/graph.test.js`
- `tests/fixtures/patchgraph_v1_1.json`
- `tests/generate_patchgraph_fixtures.js`
- `engine-c/m55_graph.h`
- `engine-c/m55_graph.c`
- `engine-c/test_m55_graph.c`
- `engine-c/build_and_test.sh`
- `tests/run_all.sh`
- `tests/factory_preset_integrity.test.js`
- `tests/reference/factory_preset_source_sha1.json`
- `tests/preset_reference.test.js`
- `tests/reference/patch_audio_sha256.json`
- `tests/preset_baseline.js`
- `docs/architecture/PATCHGRAPH_CONTRACT_V1_1.md`
- `docs/architecture/PATCHABLE_AUDIO_PATH_DESIGN.md`
- `docs/architecture/FACTORY_PRESET_BASELINE.md`
- `docs/audits/GEMINI_OPTION2_TECHNICAL_AUDIT_2026-12-23.md`
- `docs/audits/OPTION2_BUNDLE_AUDIT_2026-12-23.md`
- `docs/audits/PATCHGRAPH_DSP_INTEGRATION_GATE_2026-12-23.md`

Production DSP paths must be inspected independently, especially `engine-c/m55_dsp.c`, `engine-c/m55_dsp.h`, the JS AudioWorklet/render implementation, and any module implementations called by those paths. The validator is not proof of DSP integration.

## 5. Governance

- No merge, no change to `main`, no firmware flash or deployment.
- No changes to PR #125, #128 or #129.
- Do not modify the 13 protected factory preset files or their source manifest.
- `dsp-c/` remains frozen as the v0.3.1 reference.
- Do not change licensing.
- Do not copy Roland-specific PI32v2, PCM, or block-size assumptions into Moog55 without reproducing them against Moog55 source and toolchain.
- Treat every PR as independent unless a verified merge/base relationship proves otherwise.
