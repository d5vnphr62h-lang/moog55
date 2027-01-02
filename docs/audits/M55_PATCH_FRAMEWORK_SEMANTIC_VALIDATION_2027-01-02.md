# M55 Patch Framework Semantic Validation — 2027-01-02

## Scope and safety boundary

This branch extends Tier P validation from shared song candidates to both:
- `shared/patches/candidates/*.json`
- canonical source records in `patches/*.json`

The validator is read-only. It does not repair or rewrite patch JSON, generate a bank, allocate slots, promote candidates, change DSP/runtime code, build or flash firmware, or claim firmware compatibility.

## Runtime facts checked

Inspection of `web/model.js` at the Tier P base commit established:
- The editor exposes two sequencer modes: `FM1 PAT` and `MOOG 960`.
- Its setter writes `FM1` for the ordinary pattern sequencer and `960` for the Moog 960.
- The model validator accepts only `FM1|960`.
- `SEQ` is the digital 16-step pattern sequencer; `S960` is the distinct Moog 960.
- S960 CV1 is generated automatically to each active oscillator VCOx.CV destination when 960 control is enabled.
- S960 CV2 maps to EXT1 and CV3 maps to EXT2. They need explicit patch cables to a legal destination.
- The runtime stage enum is NORMAL/SKIP/STOP = 0/1/2.

## Contract correction

`shared/contracts/moog-960.schema.json` previously allowed stage values 0..3, while the WebPlayer runtime and its `M55MODEL.validate()` check allow only 0..2. The schema maximum is now 2. This removes a concrete contract/runtime contradiction; no patch values were changed.

## New semantic diagnostics

The validator now emits structured INFO/WARNING diagnostics separately from hard validation errors:
- `M55-960-MODULE-IMPLICIT`: 960 selected but S960 omitted from the explicit module list. The current WebPlayer inserts S960 into its active-module display implicitly; this is a warning, not a hard failure.
- `M55-960-MODULE-INACTIVE`: S960 listed while FM1 mode is selected.
- `M55-960-ROW-UNROUTED`: non-zero 960 row 2/3 data has no corresponding non-zero CV2/CV3 cable, unless row 3 is explicitly configured as timing.
- `M55-LEGACY-PATTERN-DATA`: pattern data remains populated while 960 mode is selected. This is informational; the data is retained and is not assumed to be active.
- `M55-PATTERN-WITHOUT-SEQ`: active pattern data exists while the SEQ module is absent. This is a warning for review, not automatic repair.

The validator intentionally does not parse free-form `play` text into hard rules. Structured musical intent metadata remains a future contract enhancement.

## Factory findings at the inspected base

The canonical `patches/*.json` directory contains 13 records. The two 960-style records show:
- **KARN EVIL 9**: `seq.kind=960`, S960 explicitly listed, CV2 routed to VCF.CV. Row 3 contains non-zero values but has no CV3 cable and `r3t=false`; flagged as an un-routed row. Existing pattern data is retained as legacy/inactive data.
- **TD SCHULZE SEQ**: `seq.kind=960`, but S960 is omitted from `modules`; the WebPlayer inserts it implicitly. Rows 2 and 3 contain non-zero values but neither has an explicit CV2/CV3 cable, and row 3 timing is off. These are warnings. Its play text describes row 2 as pitch, but the JSON currently has no CV2-to-oscillator cable. This is a concrete routing/text discrepancy requiring owner review; no cable was invented.

The other canonical records use `seq.kind=FM1`. Their module and pattern relationships are now visible to the validator, but warnings remain advisory until the intended lifecycle of dormant pattern data is formally specified.

## CLI

- `node tools/m55-patch.js validate --all` — existing candidate-only behaviour retained.
- `node tools/m55-patch.js validate --factory` — canonical `patches/*.json`.
- `node tools/m55-patch.js validate --all-sources` — both sources.

Report counts distinguish valid/invalid records from semantic warnings and informational findings. Warnings do not fail validation.

## Tests and evidence boundary

The regression test now checks all 33 candidates and all 13 canonical factory source records, including the KARN and TD diagnostic expectations. The branch-specific workflow runs:
1. `validate --all-sources`
2. `tests/m55-patch-framework.test.js`
3. `tests/transport.test.js`
4. `tools/m55_patch_preflight.sh`

A passing run on this branch's exact head is required before reporting green status. The previous PR #230 run-85 result is not evidence for this branch.

## Open items

1. Confirm the intended TD Schulze row-2 pitch destination before adding any CV2 cable.
2. Determine whether KARN row 3 is intended as an unconnected modulation row, a timing row, or dormant legacy data.
3. Review whether canonical patch module lists should explicitly include S960 when `seq.kind=960`, even though the current WebPlayer inserts it.
4. Define structured sequencer intent/exception metadata rather than enforcing semantics by parsing `play` prose.
5. Establish firmware-side schema and runtime conformance; this branch remains WebPlayer/Tier P only.

No patch JSON was changed. No PR was merged. No firmware or persistent bank was changed.


## Follow-up correction — legacy sequencer mode normalization

The semantic validator now normalizes the legacy source value `seq.kind: "pattern"` to the canonical `FM1` mode before running mode-specific diagnostics. This matches the normalization already performed by `tools/build_patches.js` before WebPlayer model validation. Regression tests assert that the legacy alias cannot bypass either the dormant-S960-module warning or the active-pattern-without-SEQ warning. Patch pattern/row data is not rewritten.
