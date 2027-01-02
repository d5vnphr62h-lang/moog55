# M55 Patch Matrix — external CV to VCO pitch/PWM route tests

**Date:** 2027-01-02  
**Parent:** PR #235, dedicated VCO SYNC renderer tests.

## Scope

Adds deterministic effect-level host regression tests for the 12 external-CV-to-VCO routes accepted by the current compatibility predicate. No production DSP, UI, patch schema, persistence, or firmware behavior is changed.

## Exact tuples

| Source | Destination | Signal | Observation |
|---|---|---|---|
| EXT1 | VCO1 1V/oct | CV | VCO1 phase increment differs from no-cable baseline |
| EXT1 | VCO2 1V/oct | CV | VCO2 phase increment differs from no-cable baseline |
| EXT1 | VCO3 1V/oct | CV | VCO3 phase increment differs from no-cable baseline |
| EXT1 | VCO1 PWM | CV | Rendered output differs from no-cable baseline |
| EXT1 | VCO2 PWM | CV | Rendered output differs from no-cable baseline |
| EXT1 | VCO3 PWM | CV | Rendered output differs from no-cable baseline |
| EXT2 | VCO1 1V/oct | CV | VCO1 phase increment differs from no-cable baseline |
| EXT2 | VCO2 1V/oct | CV | VCO2 phase increment differs from no-cable baseline |
| EXT2 | VCO3 1V/oct | CV | VCO3 phase increment differs from no-cable baseline |
| EXT2 | VCO1 PWM | CV | Rendered output differs from no-cable baseline |
| EXT2 | VCO2 PWM | CV | Rendered output differs from no-cable baseline |
| EXT2 | VCO3 PWM | CV | Rendered output differs from no-cable baseline |

## Test controls

- Each routed engine is compared with an otherwise identical no-cable engine.
- External input value is fixed at +0.8; both engines receive the same input event and note.
- Only the destination oscillator is mixed to the output.
- Non-destination oscillator phases are asserted unchanged.
- Pitch routes are observed through the destination oscillator's phase; PWM routes through a deterministic rendered-output RMS difference.
- The tests assert the compatibility predicate before effect validation.

## Initial red-run diagnosis and correction

The first exact-head run failed at EXT1 → VCO1 1V/oct. Source inspection found a test-fixture assignment error: the cable was written to the baseline patch object (`a.cables[0]`) while the routed engine was initialized from `b`, so the routed engine had no cable. The failure therefore did not establish a production DSP defect. The fixture now assigns the cable to `b.cables[0]` (the routed patch); the assertions remain unchanged and have not been weakened. The corrected exact-head CI run is required before claiming route coverage.

## Evidence boundary

These tests, when green on the exact commit, establish host-render effects for the 12 listed tuples. They do not prove the remaining AUDIO/CV routes, physical FM-1 target behavior, transactional Matrix editing, persistence, or UI acceptance. Compatibility is still not a complete Matrix edit allowlist.

## Next tranche

Continue with the remaining AUDIO/CV routes and destination-specific observations. Preserve the GATE and non-SYNC TRIGGER exclusions.
