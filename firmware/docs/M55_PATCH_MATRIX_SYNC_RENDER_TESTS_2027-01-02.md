# M55 Patch Matrix — dedicated VCO SYNC renderer tests

**Date:** 2027-01-02  
**Parent evidence:** PR #225, head `ea8fe1ad0325e2690a7ee3e1fc3b0bb347de6d1b`

## Scope

This change closes the three-route dedicated VCO hard-sync test gap identified in the Phase 2 renderer coverage inventory. It adds no production DSP, UI, patch schema, persistence, or firmware behavior changes.

## Test method

Each route is compared against an otherwise identical no-cable baseline:
- 48 kHz sample rate and mono voice;
- sine master and slave oscillators;
- 110 Hz master and 165 Hz slave (3:2 ratio);
- only the destination oscillator is mixed to the output;
- fixed note-on and 4096 rendered samples;
- assert that RMS difference between baseline and routed output exceeds the established deterministic threshold.

This isolates the destination oscillator's phase reset effect from the audible master oscillator and avoids treating compatibility as proof of effect.

## Exact tuples covered

| Source | Destination | Signal | Status |
|---|---|---|---|
| VCO1 OUT | VCO2 SYNC | TRIGGER | Existing regression retained; also exercised by shared route helper |
| VCO1 OUT | VCO3 SYNC | TRIGGER | New explicit baseline/route render test |
| VCO2 OUT | VCO3 SYNC | TRIGGER | New explicit baseline/route render test |

The test helper validates the compatibility predicate before testing render effect. All three routes are invoked by `test_all_three_vco_hard_sync_routes`.

## Evidence boundary

A passing host test establishes deterministic host-render effect for these three SYNC tuples. It does not establish:
- exhaustive effect-level coverage of the 99 AUDIO/CV candidates;
- physical FM-1 acceptance or timing on the target;
- Matrix editing safety, transactional rollback, persistence, or UI acceptance.

GATE and non-SYNC TRIGGER remain excluded from Matrix editing. Do not expose the compatibility predicate as a direct edit allowlist.

## Next gate

Continue the 99 AUDIO/CV inventory route-by-route. Each tuple needs a source-valid deterministic stimulus, destination-specific observation, unrelated-destination guard, and exact-head host/target validation before it can enter the firmware/WebPlayer edit allowlist.
