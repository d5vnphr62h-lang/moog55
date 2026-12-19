# Repository clutter inventory — conservative review (2026-12-17)

## Scope and evidence

This is a first-pass inventory based on the supplied COMPLETE handoff ZIP, the current main README and open PR metadata, plus the earlier repository audit recorded in PR #18. It is not a fresh exhaustive filesystem/tree walk. Therefore it records safe decisions and candidates for inspection; it does not assert that every current repository path has been classified.

## Classification

| Area / item | Classification | Action |
|---|---|---|
| `dsp-c/` v0.3.1 | Frozen reference implementation | Preserve unchanged |
| `patches/` (13 current patches) | Canonical user data | Preserve; regression-test |
| `review/patches_v0.6/` (13 historical snapshots) | Historical but unique | Preserve; prior audit found they differ from current patches |
| `reference/original/fm1-system55-webplayer.original.html` | Canonical provenance evidence | Preserve unchanged |
| `reference/original_fm1_player.html` | Proven byte-identical duplicate | Already removed in PR #18; do not repeat |
| `review/`, audit reports, test evidence | Evidence-bearing history | Preserve; improve index/navigation rather than delete |
| Older webplayer/source snapshots | Historical; uniqueness not fully rechecked here | Preserve until byte-level comparison and provenance review |
| `dist/`, generated bundles, screenshots, temporary exports | Potential generated clutter | Candidate only; verify reproducibility, tracked status and release use before removal |
| Archived COMPLETE ZIP source / Claude patches | Supplied source snapshot with unresolved provenance | Do not import/relicense as product source yet |
| Old branches and stacked PRs | Collaboration history/dependency graph | Do not delete/merge/close without explicit review |

## Safe cleanup already completed elsewhere

PR #18 records deletion of one exact duplicate original-player reference while preserving the canonical nested copy. It also records that all 13 files under `review/patches_v0.6/` differ from the current patch files and were retained.

## Recommended next cleanup pass

1. Obtain a fresh recursive tracked-file inventory from the default branch and all active PR branches.
2. Compute SHA-256 for candidate duplicates; inspect line-ending/metadata differences separately.
3. Identify generated artifacts by build scripts and workflow references. Delete only if reproducible and not used as committed release inputs.
4. Check every historical HTML/JS snapshot for unique code, patch data, source provenance and issue/PR references.
5. Repair stale links and consolidate navigation into `docs/INDEX.md`.
6. Propose deletions in a separate cleanup PR with a manifest: path, hash, duplicate target or generator, reference search, and reason.

## Current conclusion

No additional repository deletion is justified by the evidence available in this pass. This is intentional: deleting unique historical code or provenance material would make the project less auditable. The best immediate decluttering is navigational—one current status/index, clearly labelled historical snapshots, and separate review/implementation branches.
