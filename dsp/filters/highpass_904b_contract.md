# 904B — Voltage Controlled Highpass Filter (draft, audited)

Four cascaded first-order high-pass stages, nominally +24 dB/oct below cutoff.
For each oversample substep, stage i computes y_i = tanh(x_i - s_i), then
s_i += omega_c * (x_i - s_i) * dt; x_1 is the input and x_i=y_(i-1).
This is an isolated explicit-Euler reference, not a transistor-level claim.

Reject non-finite/non-positive sample rate, cutoff outside (0, Nyquist),
oversample < 1, non-finite input, invalid/non-finite dt or omega_c, and any
non-finite intermediate, state, or output. Processing is transactional: on any
error, all four stored states and caller output remain unchanged.

Status: draft; implementation_status: not_released; allowed_in_production: false.
