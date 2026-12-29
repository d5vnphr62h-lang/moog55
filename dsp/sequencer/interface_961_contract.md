# 961 — V-trigger / S-trigger logic interface (draft, audited)

Software logic only: `v_to_s(v_in)` is active when `v_in >= threshold_v`.
`s_to_v(s_active)` returns v_high for any nonzero logical integer/boolean and
v_low for zero. C's `int s_active` is intentionally non-binary: all nonzero
values mean active.

Configuration requires finite threshold_v, v_low and v_high, with v_high>v_low.
C initialization validates all candidate values before mutating the destination
struct. Conversion functions validate the stored configuration and input before
writing output arguments.

This does not define analog voltage thresholds, loading, isolation or historical
connector pinout.

Status: draft; implementation_status: not_released; allowed_in_production: false.
