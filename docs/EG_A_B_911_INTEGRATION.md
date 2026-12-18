# Issue #46 — EG-A / EG-B architecture and 911 integration

Status: implementation contract and design checkpoint. This document does not claim that the C render path has already been changed.

## Functional roles

EG-A is the independent per-voice **filter contour**. Its primary route is to the 904A low-pass filter cutoff CV. EG-B is the independent per-voice **amplitude contour**. Its primary route is to the 902 VCA gain CV. The A/B names describe destination roles, not historical Moog 911 numbering.

For an adapted reconstruction of *Expressive Lead #1*, the historical 911 connected to the 902 VCA maps to EG-B; the historical 911 connected to 904A cutoff maps to EG-A. A third 911 delayed by a 911A for a separate modulation/vibrato path is a future EG-C concept and is not included in issue #46.

## 911 contour contract

Each contour exposes four independent controls:
- T1: rise/attack time.
- T2: initial decay time from peak.
- Esus: sustain level.
- T3: final decay/release time.

The engine adapter must express logical MIDI gate semantics explicitly: Note On starts T1 → T2 → Esus; Note Off enters T3 from the current contour level. Do not conflate logical gate polarity with the electrical S-trigger convention. The historical 911 documentation describes a switch-controlled contour and a four-parameter output; the exact polarity/edge handling must be validated against the original documentation before any claim of hardware-exact behavior.

The current `m55_911_process()` implementation includes a delay parameter and gate/trigger semantics that need review. The production renderer currently uses the legacy shared envelope, so integration is not complete merely because the standalone module and its unit test exist.

## Integration requirements

1. Review and test the standalone 911 primitive, including Note Off during T1, T2 and sustain.
2. Integrate the primitive into the C render path with backward-compatible defaults.
3. Add independent per-voice EG-A and EG-B states and parameter sets.
4. Route EG-A → 904A cutoff CV and EG-B → 902 gain CV independently.
5. Preserve legacy behavior for the existing 13 patches unless a patch explicitly opts into the new contour model.
6. Extend C regression and JS/C parity tests for simultaneous contours, retrigger, legato, voice stealing, release, and route disconnection.
7. Keep the real-time render callback allocation-free and bounded.

## Acceptance

- The production renderer calls the 911 module.
- EG-A affects filter response without altering EG-B amplitude behavior.
- EG-B affects VCA response without altering EG-A filter behavior.
- Both contours run simultaneously and independently per voice.
- Removing one route restores only that route's baseline behavior.
- Existing patches and regression/parity suites remain green.
- No exact-hardware or hardware-validation claim without measurement.

## Explicitly out of scope

904B, 914, 911A, EG-C, parallel audio buses, physical firmware flashing, and hardware validation.
