# M55 song-patch / Moog 960 fit audit — 2027-01-02

## Owner direction

Use the Moog 960 sequencer for song-oriented patches wherever the musical data and the implemented 960 chain can represent the intended phrase. Use the ordinary FM-1 16-step pattern sequencer when the 960 cannot preserve the required note, rest, accent, gate, meter or timing structure. This is a 960-first selection policy, not permission to discard musical information.

No patch bank, DSP, firmware, or runtime data was changed in this audit.

## Repositories, branches and evidence inspected

Repository: `d5vnphr62h-lang/moog55`

- PR #191 — Draft, open, not merged. Head: `feat/webplayer-firmware-parity-2026-12-30`. Base: `feature/m55-six-song-sequencer-patterns-2026-12-30`.
- PR #230 — Draft, open, not merged. Head: `feat/m55-patch-framework-tier-p-2027-01-02`, commit `a70bbce13783e426b12ab8bcef665de91ff50eda`.
- PR #232 — Draft, open, not merged. Head: `feat/m55-song-arrangement-expansion-2027-01-02`, commit `c2fbfe697a69a4905efcc8c2d59f1ff380c4605c`, based on PR #230's branch.
- Inspected PR #191's `web/model.js`, `web/transport.js`, `web/ui.js`, and `tests/transport.test.js`.
- Inspected the six owner-supplied song-linked factory fixtures in `tests/patches.test.js` and their source patch records.
- Inspected all 33 JSON candidates in `shared/patches/candidates/` on the PR #230 framework branch, and the two new pattern additions on PR #232.

The owner-reported Tier P run #86 on PR #230 is not evidence for PR #232's later head. PR #232's exact head `c2fbfe697a69a4905efcc8c2d59f1ff380c4605c` had no associated workflow run in the workflow-run lookup performed for this audit. Its Sweet Dreams and Whip It Pattern 2 changes therefore remain without exact-head automated validation.

## What the implemented 960 can and cannot represent

The inspected WebPlayer transport implements these 960 semantics:

- Three CV rows, each with eight stage values.
- Chain lengths of 8, 16 or 24 pitch stages (`chain: 1|2|3`). Chained rows are traversed as successive pitch lanes; this is not three independent note tracks.
- One eight-entry stage-mode array, applied by column as the chained rows are traversed.
- NORMAL plays a note; SKIP advances without consuming stage time; STOP plays its stage and then halts; REST advances time and CV without emitting a note.
- One global clock and one global gate length for the 960 sequence.
- Row 3 can modulate stage duration when `r3t` is enabled. That uses the row-3 lane for timing rather than leaving it as an independent expressive lane.
- The 960 transport currently emits fixed note velocity 100. It has no per-stage velocity/accent field.

The ordinary pattern transport supports per-step note, gate and accent values, plus BPM, subdivision, gate and swing. These are meaningful musical capabilities and must not be silently lost in a 960 conversion.

### Consequences for a 16-step pattern

A 16-step 960 chain uses row 1 for steps 1–8 and row 2 for steps 9–16. Because the stage-mode array has only eight entries and is indexed by column, its rest/skip/stop mask repeats in both halves. Therefore arbitrary 16-step rest patterns cannot be represented exactly by the current chain-2 implementation.

A 16-step pattern is a strict 960 fit only when:
1. the 16-step pitch sequence fits the two 8-stage pitch rows and supported CV ranges;
2. the rest/stage mask is compatible with the repeated eight-column stage modes;
3. the global gate is sufficient for all active steps;
4. no per-step accent/velocity distinction needs to be preserved; and
5. its timing does not require unsupported per-step timing changes or swing.

A 12-step phrase, such as one 6/4 bar on an eighth-note grid, is not a native 960 chain length. Padding or re-timing it to 16 or 24 stages changes the phrase and is not an acceptable silent conversion.

### External CV caution

The existing host renderer tests prove EXT1 -> VCO2 1V/oct and EXT2 -> VCO3 1V/oct. The inspected evidence does not establish a per-stage accent/velocity path from 960 CV to VCA amplitude. Do not claim that CV3 replaces the ordinary sequencer's accent field until that exact destination is implemented and renderer-tested.

## Six song-linked factory patterns carried by the PR #190 / #191 stack

The six fixtures are LUCKY MAN, TOMITA CHOIR, FRANKEN SWOOSH, POP CORN, KARN EVIL 9 SEQ and TD SCHULZE SEQ. All currently use the ordinary pattern sequencer at 1/16. Their exact owner-supplied note/gate/accent tuples are protected by `tests/patches.test.js`.

| Patch | 960 fit finding | Reason for current ordinary-sequencer fallback |
|---|---|---|
| LUCKY MAN | No exact fit | The first and second eight-step gate masks differ; the per-step accents also vary. |
| TOMITA CHOIR | Near-fit, but not exact | Its sparse gate mask repeats across the two halves, but the two active notes have different accents (0.85 and 0.80). Current 960 transport has fixed velocity. |
| FRANKEN SWOOSH | No exact fit | The eight-step gate masks differ and the pattern contains multiple accent levels. |
| POP CORN | No exact fit | The gate mask differs in the second half and the pattern has multiple accent levels. |
| KARN EVIL 9 SEQ | Near-fit, but not exact | All 16 gates are active and the pitches fit a chain-2 shape, but the final accent differs (0.70 versus the repeated 0.85 position). |
| TD SCHULZE SEQ | No exact fit | All gates are active, but several accents in the second half differ from the first eight-stage accent contour. |

These are not arbitrary decisions to prefer the ordinary sequencer. They preserve the supplied musical data. TOMITA CHOIR and KARN EVIL 9 are the strongest candidates for a future 960 adaptation if an explicitly approved, tested mapping for their small accent differences becomes available. Do not overwrite the source pattern data.

## All 33 shared song candidates

Every candidate record currently declares `seq.kind: "FM1"`. Every record contains a structurally valid but unprogrammed `s960` object: the three CV rows are zeroed, all stage modes are NORMAL, chain is 1 and clock/root/gate remain defaults. The records therefore do not yet contain actual per-patch 960 programs.

The current candidate set includes:

- RASPUTIN BASS
- BILLIE J BASS
- ASHES RIFF
- HEROES DRONE
- ANOTHER BASS
- BOHEMIAN RIFF
- BOHEMIAN OPERA
- SUPERST CLAV
- FAST CAR PLUCK
- WONDERWALL PAD
- FLASHLIGHT BASS
- FLASHLIGHT STAB
- CHAMELEON BASS
- FRIENDS ELEC
- BLINDED LEAD
- ROUNDABOUT LEAD
- PLANTASIA WARM
- SUN MOOG IIIP
- BABA ORILEY SEQ
- BLADE SWELL
- BLOCK ROCKIN
- CLOSER MOD BASS
- DA FUNK MS20
- DAFT MOTHER 32
- DONT GO RIFF
- FIRESTARTER GRT
- GLORY BOX PAD
- MAD WORLD SIX
- MIDNIGHT HOOK
- MOON TAURUS SUB
- SWEET DREAMS BS
- TAKE ON ME ARP
- WHIP IT LIB

Strict screening of the current active candidate patterns found one structurally suitable 960 phrase: SWEET DREAMS BS Pattern 2, added in PR #232. It is a 16-stage phrase, all 16 steps are active, and all accents are uniformly 0.85. It can be represented as a chain-2 960 pitch sequence without a repeated-rest-mask conflict. Its source does not specify per-step articulation, so there is no source-derived accent contour to lose. However, the current 960 emits velocity 100 while the ordinary sequencer maps accent 0.85 to velocity 121; exact level parity is not established and must be listening-tested or explicitly calibrated.

WHIP IT LIB Pattern 2 is a 12-step 6/4 interlude phrase with rests at steps 6, 7 and 9. It does not fit the 960's 8/16/24-stage chain lengths and must remain on the ordinary sequencer unless a musically faithful 960-compatible arrangement is independently authored. Do not pad it or force it into 16/24 stages.

The other active Pattern 1 records contain per-step accent variation and/or rest masks that do not meet the current strict chain-2 requirements. The empty pattern slots are not active musical material and must not be treated as 960 candidates.

## Architecture finding: PR #191's global sequencer selector

PR #191 intentionally makes the sequencer type an instrument-level state (`S.seqKind`), independent of patch metadata. The UI persists that selection globally. Loading a patch clones that patch's `s960` data, but does not choose a sequencer type from the patch.

This means the current design does not yet implement the owner's requested per-song-patch 960-first / ordinary-fallback policy automatically. A patch can carry a 960 program, but the instrument-level selector remains whatever the user last selected. If 960 mode is left active while loading a patch that requires the ordinary sequencer, the UI does not automatically fall back.

Do not reverse PR #191's global-state decision by silently making `seq.kind` authoritative again. The Tier P patch contract is schema v1 and the song-arrangement proposal explicitly prefers companion song documents over ad hoc extra fields in v1 patch records.

Recommended next design step:
- Keep the existing patch v1 data and global manual selector intact.
- Extend the companion song-arrangement contract with an explicit sequencer assignment per song/section (960 or FM-1 Pattern), plus a validated reference to the relevant 960 program where applicable.
- Add an automatic selection policy with an explicit user override, rather than silently changing the global selector on every patch load.
- Define and test the fallback when a song contains sections that cannot all use the same sequencer type.
- Keep the 960 program in the patch's existing `s960` field, and do not treat 960 as a multitrack song arranger.

## Recommended implementation order

1. Add a machine-readable 960-fit analysis to the patch framework. It should report chain-length fit, pitch range, stage-mask compatibility, gate compatibility, accent/velocity loss, swing/timing loss and target capability status. A green Tier P shape check alone must not mark a 960 conversion as musically equivalent.
2. Add the SWEET DREAMS BS Pattern 2 960 program as a separately reviewed candidate data change, with deterministic conversion tests and a clear velocity-parity qualification.
3. Keep the six PR #191 song-linked factory patterns on the ordinary sequencer for now. Revisit TOMITA CHOIR and KARN EVIL 9 only after an approved way to preserve their small accent differences is tested.
4. Keep WHIP IT Pattern 2 on the ordinary sequencer because its 12-step 6/4 phrase does not fit the current 960 chain lengths.
5. Define companion song-document sequencer assignment and fallback semantics before implementing automatic mode selection.
6. Run Tier P and exact-pattern regression tests on the exact new PR head. Any runtime or conversion implementation change must additionally run WebPlayer transport and relevant renderer tests.
7. Do not promote candidates, change the factory bank, merge PRs, build/flash firmware or claim physical FM-1 acceptance without separate owner approval.

## Audit conclusion

The 960 should become the preferred sequencer when its actual 8/16/24-stage architecture can preserve the song phrase. It should not be forced onto every song patch. The six factory song patterns from the PR #190/#191 stack are currently better preserved on the ordinary sequencer. Within the 33 shared song candidates, SWEET DREAMS BS Pattern 2 is the only current strong 960 fit; WHIP IT Pattern 2 is a clear ordinary-sequencer case because it is a 12-step 6/4 phrase.

The larger missing piece is not only 960 data. It is a patch/song-level assignment mechanism that reconciles the desired 960-first policy with PR #191's global manual sequencer selector. The companion song-arrangement contract is the correct place to design that without breaking schema v1.

## Boundaries

This is an audit/design record only. No patch data, runtime code, factory bank, firmware, persistent storage or generated bundle was changed. PRs #191, #230 and #232 remain Draft/open/unmerged. No firmware was built or flashed, and no physical FM-1 test is claimed.


### Proposed 960 program for SWEET DREAMS BS Pattern 2 (not committed)

The source-derived Pattern 2 note sequence is:

`60, 60, 60, 60, 63, 63, 60, 60 | 56, 56, 56, 60, 55, 55, 55, 60`

A direct chain-2 encoding is feasible:

- `root: 55` (G3).
- `chain: 2` (16 stages).
- `ranges: [2, 2, 2]`.
- `rows[0]`: `[5/12, 5/12, 5/12, 5/12, 8/12, 8/12, 5/12, 5/12]`.
- `rows[1]`: `[1/12, 1/12, 1/12, 5/12, 0, 0, 0, 5/12]`.
- `rows[2]`: eight zero values.
- `stage`: eight NORMAL stages (`0`).
- `clock: 4.1666667` Hz, derived from 125 BPM on a 1/8 grid.
- `gate: 0.6`; `r3t: false`.

This is a proposed conversion fixture for a later candidate-data PR, not a change made here. It preserves the 16 note pitches, step order and regular timing. It does not reproduce the ordinary sequencer's fixed accent-to-velocity mapping (accent 0.85 maps to velocity 121, whereas the current 960 transport emits velocity 100). That difference must remain visible in the compatibility report and be reviewed by listening before promotion.
