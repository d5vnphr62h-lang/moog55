# M55 Patch Matrix Phase 2 — renderer coverage inventory

**Date:** 2027-01-02  
**Base:** Phase 1 read-only Matrix, `d486be09f8c4175ca8187901fc26bea29941cacf`  
**Related:** PR #216 (owner-approved control map), #218 (read-only Matrix), #220 (route-safety audit)

## Owner control-map decision

PR #216 comment `8295579467` records approval of the proposed physical control map:
- EDIT from HOME enters Matrix; HOME exits while retaining committed unsaved RAM edits.
- ALGO selects ADD / CHANGE SOURCE / CHANGE DESTINATION / SET ON / SET OFF / REMOVE.
- SELECT selects an existing cable row or NEW.
- K1 source, K2 destination, K3 amount, K4 compatible signal type.
- SEL uses preview then commit (two presses).
- SAVE uses existing user-slot persistence.

This resolves the control-map approval dependency. It does **not** resolve the route renderer coverage dependency.

## Compatibility inventory

The existing exhaustive typed compatibility oracle `engine-c/test_m55_cable_compat_matrix.c` checks all 11 × 14 × 4 = 616 possible source/destination/signal combinations and confirms 120 accepted tuples:
- AUDIO: 25
- CV: 74
- GATE: 9
- TRIGGER: 12

The test update in this branch additionally classifies:
- 99 AUDIO/CV tuples as candidates only; every exact tuple still requires a deterministic effect-level test.
- 3 TRIGGER tuples to dedicated VCO2/VCO3 SYNC destinations as candidates; these also require explicit effect-level coverage.
- 9 GATE tuples and 9 non-SYNC TRIGGER tuples remain excluded (18 total), because the current production path applies scalar modulation rather than explicit gate-hold or trigger-edge semantics.

The compatibility predicate is therefore not a Matrix editing allowlist. It only answers whether a tuple passes the current schema-level compatibility contract.

## Existing positive render-effect evidence found

Source review of `engine-c/test_m55_dsp_regression.c` found representative positive tests for:
1. VCO1 AUDIO → VCO3 linear FM.
2. LFO CV → VCO1 PWM.
3. EG1 CV → VCF cutoff.
4. EG2 CV → VCA gain.
5. EG1 CV and LFO CV → global LFO rate.
6. VCO1 TRIGGER → VCO2 SYNC.

These tests prove only those exact tested tuples. Compatibility assertions for other tuples are not render-effect evidence. In particular, VCO1 → VCO3 SYNC and VCO2 → VCO3 SYNC remain unproven at effect level. The other AUDIO/CV tuples remain unproven individually.

## Next implementation gate

Before adding or rerouting any cable in the UI:
1. Generate a tuple-by-tuple renderer-path inventory for all 102 candidate tuples.
2. Add paired baseline/route render tests for each tuple, proving the intended destination changes and unrelated destinations remain unaffected.
3. Test the three dedicated SYNC tuples separately, including VCO3 destinations.
4. Keep all GATE and non-SYNC TRIGGER tuples unavailable.
5. Retain candidate-copy atomicity, duplicate/full/bounds rejection, two-press confirmation and save/reload separation.
6. Run exact-head host, target, persistence, release-gate and FM1Kit checks before packaging.

This branch only makes the compatibility inventory's candidate/exclusion counts explicit. It does not claim exhaustive effect coverage and does not add cable-editing UI actions. PR #218 remains the Phase 1 read-only baseline; no firmware flash, merge or release is included.
