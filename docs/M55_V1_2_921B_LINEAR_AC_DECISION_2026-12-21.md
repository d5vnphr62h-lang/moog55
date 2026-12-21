# M55 v1.2 — 921B AC linear-FM signal-domain decision

Date: 2026-12-21
Scope: registry/validator only. No DSP, firmware, ABI, hardware, or factory-preset change.

## Decision
`921B_VCO.ports.in_fm_lin_ac.signal` is `AUDIO`; retain `coupling: "LINEAR_AC"`.

## Evidence
- The 1974 Moog System 55 brochure describes AC Modulate as linear frequency modulation and states that the input signal is filtered below 5 Hz to eliminate DC offset.
- The 1974 921A/921B technical sheet gives the AC Modulate linear-FM equation and says the AC input removes components below 5 Hz.
- Current `m55_cable_compatible()` accepts `M55_SIG_AUDIO` from VCO/noise/VCF sources to VCO1/VCO2 linear-FM destinations, and rejects `M55_SIG_CV` for those destinations.

## Consequences
- `in_fm_lin_ac` changes from CV to AUDIO; LINEAR_AC coupling remains.
- `in_fm_lin_dc` remains planned; this does not claim DC linear FM is implemented.
- VCO3 linear-FM remains unsupported by the current C ABI.
- No DSP/firmware/ABI/hardware code changes.

## References
- Bob Moog Foundation, 1974 Synthesizer 55 brochure: https://moogfoundation.org/wp-content/uploads/1974-Synthesizer-55.pdf
- Bob Moog Foundation, 1974 921A / 921B technical sheet: https://moogfoundation.org/wp-content/uploads/1974-921A-1.pdf
