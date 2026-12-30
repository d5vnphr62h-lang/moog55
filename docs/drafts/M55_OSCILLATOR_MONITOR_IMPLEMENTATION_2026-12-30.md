# M55 Oscillator Monitor — implementation note

**Status:** host CI, FM-1 target package build and FM1Kit static package/recovery audit passed; physical FM-1 validation pending.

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
- The spectrum view currently computes eight fixed-coefficient Goertzel magnitude bins from the captured window on the UI thread. It is an approximate visual aid, not calibrated spectral analysis or a full FFT.
- The waveform view clips display amplitude to ±1.0; the stored taps are bounded to ±4.0.
- RMS is a smoothed mean-square estimate; peak is a decaying peak-hold estimate.

## Validation still required

1. Extend deterministic host coverage to silence, VCF response, VCA envelope and post-FX output-tap behaviour. The current regression test covers a rendered VCO1 note, finite/nonnegative telemetry, non-zero VCO1/MIX/VCF/VCA/OUTPUT peaks, and equality of the OUTPUT tap with the final 64 rendered mono samples.
2. Verify the capture/copy critical section and UI frame cost on target.
3. Measure CPU and audio stability on a physical FM-1.
4. Confirm the button/encoder mapping is discoverable and does not interfere with existing HOME/EDIT navigation.

No firmware flash or merge is part of this change.

## Build and package evidence — 2026-12-30

- Host validation run #1527, commit `cbb94b794e4fe142b45ea229290784b859f5efd9`: **success**.
- FM-1 target package run #389, same commit: target build and package creation **success**.
- The initial target build exposed that the SDK toolchain did not provide the expected `sqrtf`/`cosf`/`sinf` declarations/runtime helpers in this app context. The Monitor was changed to fixed-coefficient Goertzel analysis and a small bounded Newton square-root helper. The target build then passed without those unresolved helper references.
- Artifact: `M55-Pocket-FM1-dev-package`, `m55pocket.fwsc`.
- SHA-256 from the workflow manifest, independently recomputed from the downloaded artifact:
  `d0b36508990107c24d3b5326a2af2890f13e2a70a4797e65984e552a12924025`.
- Reported target sizes: flash 193,468 bytes; RAM 40,956 bytes; pool 275,712 bytes; app slot 581,564 bytes.

## FM1Kit static package and recovery audit — 2026-12-30

The second job in target workflow run #389 completed successfully against the exact package above, using FM1Kit tag `0.8.0` (commit `80c27b9a53ca604917bc93eb23d53c7edc01c666`). The `fm1probe check` result reported `passes: true`, with SHA-256 matching the package manifest.

Passed checks:
- Package identity: `FM-1_1200`.
- Encryption/chip key: FM-1 key `0x980F`; app image 581,564 bytes and checksums pass.
- Dual flash-chip compatibility gate is present.
- VM, BTIF and USR saved-data regions are sector-aligned and clear of the app image.
- Install compatibility findings for Felucca's update loader and the named V15/V16/open-firmware paths.
- Recovery: image ends at or before `0x92FFF`, within the FM-1 Transporter recovery boundary.

One non-failing audit note remains: after installation, the package installs other firmwares with Felucca's fixed update check. This is an audit note, not a failed check.

Audit artifact: `M55-Pocket-FM1-package-audit`, workflow artifact ID `18243795972`.

This is static package/recovery evidence. It does not validate live hardware installation, runtime audio, controls, or the Monitor display. No package was flashed and no physical FM-1 behaviour has been validated.
