# Song patch expansion — 2027-01-02

## Scope and owner decisions

This branch is based on `fix/song-patterns-2027-01-02` and preserves the three earlier pattern corrections (DISCO CIRCUIT, CHARIOTS FIRE, RAINGLASS GTR).

Owner approved:
- Update the sequencer patterns for ALIEN DRONE (Riders on the Storm), MONO GLIDE (Oxygène Part IV), PULSE VAR (Blue Monday), and ENGINE IN G (Da Funk).
- Prepare three additional factory patches for Shine On You Crazy Diamond, Autobahn, and Cars.
- Do not change the sound parameters of the four existing patches.

## Implemented in this branch

Four existing factory patch JSON files have had only the sequencer tempo and active pattern replaced:

| Existing patch | Track reference | BPM | Pattern |
|---|---|---:|---|
| ALIEN DRONE | Riders on the Storm | 104 | 16 steps; alternating gates; supplied accents |
| MONO GLIDE | Oxygène Part IV | 118 | 16 steps; alternating gates; supplied accents |
| PULSE VAR | Blue Monday | 130 | 16 active gates; supplied accents |
| ENGINE IN G | Da Funk | 111 | supplied mixed gate sequence and accents |

The following fields were deliberately preserved in those four files: `params`, `fx`, `macros`, `cables`, `arp`, `s960`, patch identity, module list and factory index. Existing rate, gate and swing settings were also preserved because the supplied brief did not specify replacements for them.

## Factory expansion: implementation gate

The current shared patch schema declares `index.maximum = 33`. The current factory directory has 32 JSON records, using indices 1–12 and 14–33; index 13 is unused. Three additional factory records would therefore require indices 13, 34 and 35 and a schema/runtime capacity change.

The current schema also only models two audio oscillators in the user-facing sound description supplied here; chorus is not a first-class effect in the shared patch format. The supplied macro name/value pairs are not directly representable as macro defaults: `macros` is currently an array of parameter-key strings. Before marking the three new patches as complete, the following must be resolved and tested:
1. Raise the shared schema/runtime factory capacity from 33 to 35, and verify all consumers accept 35 factory records.
2. Confirm firmware bank storage, patch enumeration and WebPlayer loading can carry 35 factory patches without truncation or slot collisions.
3. Map each supplied parameter to supported runtime fields, and explicitly document unsupported chorus/tremolo semantics rather than implying they are implemented.
4. Preserve the supplied macro values in a supported representation or extend the macro schema/runtime; do not silently discard them.

No new factory patch has been added in this commit set because adding JSON files with indices 34/35 against the current schema would be invalid and would risk a WebPlayer/firmware bank mismatch.

## Validation status

- Repository JSON files were fetched and edited through the GitHub API.
- No local runtime test suite was executed in this session.
- No green CI result is claimed for this branch.
- CI must validate the four changed patterns and the eventual schema/bank expansion before merge.

## Safety and release boundaries

- No PR was merged.
- No firmware was flashed.
- No release or deployment was performed.
- No licence was changed.

## Changed files

- `shared/patches/factory/05-jarre-alien-drone.json`
- `shared/patches/factory/06-jarre-mono-glide.json`
- `shared/patches/factory/08-jarre-engine-g.json`
- `shared/patches/factory/14-m55-disco-pulse-var.json`
- `docs/audits/SONG_PATCH_EXPANSION_2027-01-02.md`
