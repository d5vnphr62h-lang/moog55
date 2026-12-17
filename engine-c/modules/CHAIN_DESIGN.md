# First voice signal-chain prototype

This host-side integration test composes three independent modules:

1. 911-inspired contour generator produces an amplitude envelope.
2. 902-inspired VCA applies that contour to an oscillator/source sample.
3. 984-inspired four-channel mixer sums the controlled audio sources.

A second, independent 911 instance represents a filter contour. This verifies
that amplitude and filter modulation can evolve separately for one voice.

This is deliberately a small composition test, not yet a production voice or
a complete System 55 patch graph. It does not modify the main engine, patch
format, ABI, or stored patches. No FM-1 target build or physical audio test is
claimed. The 902 response curves are digital functional approximations, not
measured historical transfer functions.
