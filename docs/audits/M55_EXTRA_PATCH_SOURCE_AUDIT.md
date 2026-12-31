# M55 extra factory-patch source audit

**Audit date:** 31 December 2026  
**Target integration branch:** `integration/m55-ui-seq-2026-12-31`  
**Scope:** source identity and structural review of the six JSON candidates in PR #189. This is not a sound-quality, copyright-clearance, or firmware-inclusion certification.

## Audited source objects

All six files were fetched from `claude/atomic-patches-2026-12-30`. The SHA values below are Git blob SHAs, not release-artifact checksums.

| Candidate | Source blob SHA | Source metadata says | Display title proposal |
|---|---|---|---|
| `atomic-main-pulse.json` | `653b892e8849f483977717d120c97d3ba4f8c7fc` | Own M55 patch; general sound reference to Blondie, “Atomic” | REACTOR PULSE |
| `atomic-pulse-bass.json` | `b88c89b158335585a7abc0439fd4420de9b85205` | Own M55 patch; general sound reference to Blondie, “Atomic” | REACTOR BASS |
| `atomic-twang-lead.json` | `06b607740d220fc5aaec3d7f00dd1b834b0c3494` | Own M55 patch; general sound reference to Blondie, “Atomic” | CHROME PLUCK |
| `atomic-pad-swell.json` | `baacaf617ce5f5fafac247674bddd67b674a1ce8` | Own M55 patch; general sound reference to Blondie, “Atomic” | AFTERGLOW PAD |
| `child-in-time-bass.json` | `31c2169eb751cbd855f4741faad04e37209ac81f` | Own M55 patch; general sound reference to Deep Purple, “Child in Time” bass tone | LONG ARC BASS |
| `wind-mary-guitar.json` | `101283e0ddf4e169a1a16635ac3a6654134c6178` | Own M55 patch; general sound reference to Jimi Hendrix, “The Wind Cries Mary” clean-guitar tone | RAINGLASS GUITAR |

The six source records state that their parameters, cables and patterns were reconstructed and that no original preset data, melody or bass line was copied. This is recorded as source-provided provenance, not independently established legal clearance.

## Structural findings

- All six candidates have 16 pattern entries.
- In every candidate, all 16 pattern entries are byte-structure-equivalent after JSON parsing: each candidate contains one unique pattern repeated 16 times.
- Every one of those repeated patterns has length 8.
- All six source records use the same internal parameter patch name, `PULSE VAR`; the top-level candidate names distinguish the six candidates.
- The six candidates have distinct parameter configurations and cable definitions. Their main distinctions include oscillator wave/fine/pulse-width/mix values, envelope times, filter cutoff/resonance, LFO settings and cable amounts.
- These files are located under `patches/candidates/`, outside the numbered-file glob used by the current factory generator. They are not currently compiled into the 14-preset factory table.

## Integration decision

1. Treat the six candidates as sound-design sources, not as approved replacements for the six owner-approved sequencer patterns.
2. Port only the independently reviewed sound parameters, cables and required FX data into numbered factory entries.
3. Do not copy the candidate `seq.patterns` arrays into the production bank. Preserve the existing six approved song patterns and the current sequencer contract. The exact safe default sequencer metadata for each new factory patch must be set deliberately during integration and tested.
4. Keep provenance metadata in source documentation. Display-title changes are not a copyright workaround and do not remove the need to avoid copied protected musical expression.
5. The six sources are not yet integrated into firmware; no factory-bank capacity or preset-index change is made by this audit.

## Remaining source audit

The two candidates on `feature/i-feel-love-chariots-preset-port` were subsequently fetched and structurally reviewed:

| Candidate | Source blob SHA | Provenance / limitation recorded in source | Display title proposal |
|---|---|---|---|
| `patches/candidates/i-feel-love.json` | `59022993841f504b0dabff3feb153aae6105c093` | Owner-supplied System 55-inspired parameter brief; explicitly says it is an approximation, not an original hardware-patch transcription. Requested HPF and independent second envelope are not implemented by the current schema. | DISCO CIRCUIT |
| `patches/candidates/chariots-of-fire.json` | `b31c9063bc9a3aec3f25d6d7043f44d1e9819cff` | Owner-supplied System 55-inspired parameter brief; explicitly says it is an approximation, not an original hardware-patch transcription. Requested HPF and independent second envelope are not implemented by the current schema. | SOLAR BRASS |

Both source files contain 16 pattern entries and two unique pattern structures. The I FEEL LOVE source records rests because an exact bassline was not supplied; the Chariots source explicitly describes the melody as live-played and the pattern sequencer as not enabled. Do not treat either candidate's pattern arrays as an approved song pattern. The source branch's generator still selects only the first 12 numbered JSON files, and these two candidates are under `patches/candidates/`; they are not included in its generated factory table.

All eight proposed source files are now identified by exact path and blob SHA. This completes the file-identity and structural review, but not parameter-port validation, duplicate comparison against all canonical factory entries, target validation, or public-distribution clearance.

## Evidence boundary

This audit establishes file identity and the structural findings above only. It does not establish:
- that any candidate sounds correct on physical FM-1 hardware;
- that any patch is legally cleared for public distribution;
- that the candidates are free of all musical similarity to their references;
- that the proposed display names have been committed to source JSON;
- that any candidate is present in a firmware binary.
