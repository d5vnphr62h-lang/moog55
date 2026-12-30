# M55 Oscillator Monitor — implementation note

**Status:** host CI and FM-1 target package build passed; physical FM-1 validation pending.

## Purpose

The Monitor view exposes measured DSP signal samples so the player can see how patch parameters and routing affect the sound. It is a diagnostic/learning view, not a second synthesis engine.

## Access and controls

- From HOME, press the LFO control to open/close MONITOR.
- K1 selects the measured signal.
- K2 switches between waveform and spectrum.
- Press the LFO control again to close MONITOR and return to HOME/module navigation.

## Measured signal taps

The DSP renderer captures seven points:

1. VCO 1 output, summed across active voices and voice-normalized.
2. VCO 2 output, summed across active voices and voice-normalized.
3. VCO 3 output, summed across active voices and voice-normalized.
4. MIX output, after the oscillator/noise mixer.
5. VCF output, after the filter.
6. VCA output, after envelope and VCA gain, before shared master/FX processing.
7. OUTPUT, after drive, delay and reverb.

The last tap is the final mono engine output. Stereo panning is not separately plotted.

## Capture and real-time constraints

- Fixed storage: 7 channels × 64 float samples, plus per-channel RMS and peak.
- No allocation, FFT, trigonometric analysis, or display work is performed in the audio callback.
- The callback records the taps while rendering. The UI copies one 64-sample channel under the platform audio interrupt lock.
- The spectrum view currently computes eight simple DFT magnitude bins from the captured window on the UI thread. It is an approximate visual aid, not calibrated spectral analysis or a full FFT.
- The waveform view clips display amplitude to ±1.0; the stored taps are bounded to ±4.0.
- RMS is a smoothed mean-square estimate; peak is a decaying peak-hold estimate.

## Validation still required

1. Confirm target compiler compatibility and memory footprint.
2. Add/execute deterministic host tests for silence, single-VCO tone, VCF response, VCA envelope and post-FX output tap.
3. Verify the capture/copy critical section and UI frame cost on target.
4. Measure CPU and audio stability on a physical FM-1.
5. Confirm the button/encoder mapping is discoverable and does not interfere with existing HOME/EDIT navigation.

No firmware flash or merge is part of this change.

## Build evidence — 2026-12-30

- Host validation run #1527, commit `cbb94b794e4fe142b45ea229290784b859f5efd9`: **success**.
- FM-1 target package run #389, same commit: target build and package creation **success**.
- The initial target build exposed that the SDK toolchain did not provide the expected `sqrtf`/`cosf`/`sinf` declarations/runtime helpers in this app context. The Monitor was changed to a fixed-coefficient Goertzel implementation and a small bounded Newton square-root helper. The target build then passed without those unresolved helper references.
- Artifact: `M55-Pocket-FM1-dev-package`, `m55pocket.fwsc`.
- SHA-256 from the workflow manifest, independently recomputed from the downloaded artifact:
  `d0b36508990107c24d3b5326a2af2890f13e2a70a4797e65984e552a12924025`.
- Reported target sizes: flash 193,468 bytes; RAM 40,956 bytes; pool 275,712 bytes; app slot 581,564 bytes.

This is target build/package evidence only. No package was flashed and no physical FM-1 behaviour has been validated.
