# M55 984 four-input mixer prototype

A small, standalone C11 four-input summing stage inspired by the Moog 984.
It is deliberately a digital functional model, not a claim of transistor-level
or measured historical circuit fidelity.

## Contract

- Four independent input channels.
- Per-channel linear level (clamped to 0..2), polarity inversion and enable.
- Unity gain and enabled state on initialization.
- Linear summation: no hidden normalization, clipping, limiter or saturation.
- Non-finite input samples are ignored; non-finite gains become zero.
- No allocation, I/O, locks, mutable global state or unbounded loops.
- The caller owns headroom management and downstream gain staging.

The API is intentionally standalone and does not yet alter `m55_dsp.h`,
`m55_patch_t`, the existing engine ABI or the 13 saved patches. Integration
should wait until the engine-module API contract is agreed with the parallel
Gemini implementation.

## Test

Run `sh run_test_984.sh` from this directory. The test uses strict C11 warnings
as errors and checks summing, inversion, channel disable, gain bounds and
invalid arguments.
