# M55 stereo feasibility and implementation gates

**Audit baseline:** 2026-12-27  
**Repository:** `d5vnphr62h-lang/moog55`  
**Branch:** `claude/m55-fw-candidate-2026-12-27`  
**Exact HEAD reviewed:** `373528928e3bdb6e2ca0eb0918e711fe61a0dc7f`  
**Status:** Feasibility analysis. No stereo activation or firmware change is approved by this document.

## Executive finding

**Stereo output is supported by FM-1 hardware, and the M55 firmware already contains a stereo DSP-to-I2S output path.** The current candidate is not yet a fully stereo instrument in normal preset use: the firmware preset loader forces mono, while the effects return remains mono/centred. Therefore, stereo is technically feasible, but full stereo operation and its CPU budget are not yet demonstrated on physical FM-1 hardware.

## Hardware path

The FM-1 Developers' Wiki documents stereo audio output through ALNK0/I2S using DMA. The M55 app's audio callback calls `m55_engine_render_stereo_f32()` and writes independent left/right samples to the output buffer. This establishes a source-level stereo route; it does not prove a physical stereo recording or listening test.

References:
- FM-1 hardware: https://fm1-dev.github.io/wiki/Hardware-Overview.html
- FM-1 audio output: https://fm1-dev.github.io/wiki/Audio-Output.html

## Current DSP behaviour at reviewed HEAD

1. **Stereo renderer:** `engine-c/m55_dsp.c` has a stereo render API and separate left/right outputs.
2. **Voice spread:** polyphonic voices receive pitch-based pan positions. The code uses a conservative pan range, producing a left/right difference when multiple notes are active.
3. **Mono preset lock:** `firmware/app/app.c` sets `p.poly_mode = false` in the preset loading path. The current stock preset route therefore remains centred mono, despite the DSP's polyphonic capability.
4. **Centre/side output:** the renderer derives a bounded side component from the pre-FX left/right dry mix, then adds/subtracts it around a shared centre signal. The side is bounded against the centre level to avoid independent L/R clipping.
5. **Drive:** one shared mono drive stage.
6. **Delay:** one mono delay ring and one feedback/tone state.
7. **Reverb:** one mono Schroeder-style network (four comb lines and two all-pass diffusers).
8. **Output:** the shared mono effects return forms the centre; the bounded dry side is retained around that centre.

Consequently, this implementation can carry a stereo side signal, but it is not equivalent to independent stereo drive, stereo delay and stereo reverb. Mono effects do not inherently prevent stereo output; they do constrain the spatial character of the wet signal.

## What this means in practice

- With the current mono preset setting, ordinary firmware presets do not activate the polyphonic pitch-spread stereo image.
- If polyphony is enabled after timing validation, simultaneous notes can create a pitch-dependent stereo spread through the existing renderer.
- The effects remain centred. The dry side can still provide stereo width, but the wet return is shared/mono.
- A mono source or single centred voice should remain effectively centred; this must be verified with channel-correlation and null/phase tests.
- Stereo output must be tested through the physical FM-1 output and a DAW/recorder that captures both channels independently.

## Recommended staged path

### Stage 0 — preserve the existing architecture

No change to the DSP or firmware is required to complete the audit. Keep the current mono preset safety lock until target timing evidence exists.

### Stage 1 — measure the existing stereo path

On the exact candidate build:
- Confirm left/right channel order and independent physical output.
- Test silence, mono oscillator, one note, two-note intervals, chords and voice stealing.
- Measure L/R RMS, peak, correlation and side-to-mid ratio.
- Verify no DC offset, polarity inversion, unexpected phase cancellation or clipping.
- Run sustained worst-case DSP load while counting DMA underruns.
- Save raw stereo captures and record device/build identity.

### Stage 2 — enable stereo/polyphony only after target timing gate

If target measurements show sufficient worst-case margin, evaluate polyphonic presets and the existing pitch-spread algorithm. Do not equate the host eight-voice benchmark with target capacity. Validate all factory patches, note ownership, voice stealing, release tails, panic and rapid MIDI input.

### Stage 3 — evaluate true stereo effects

Only after Stage 1/2 results, estimate and prototype:
- Stereo delay: separate L/R buffers or a deliberate cross-feedback design; quantify SRAM and CPU costs.
- Stereo reverb: separate or decorrelated L/R networks; quantify state memory, multiply/add cost and tail behaviour.
- Stereo drive: decide whether linked dual-channel processing is required; preserve image and avoid L/R gain mismatch.
- Mix topology: define whether wet effects are stereo, mono-centred, or configurable.

The design must explicitly state whether stereo effects are independent, cross-coupled, or mono-compatible. Do not double effect buffers or processing without a measured SRAM and CPU budget.

## Test matrix

| Test | Expected/required evidence |
|---|---|
| Physical left/right output | Both channels captured independently; channel order verified |
| Mono compatibility | Centred mono signal; no unexplained channel imbalance |
| Poly note spread | Repeatable, bounded pitch-dependent stereo image |
| Voice stealing/release | No stuck, swapped or discontinuous pan state |
| FX enabled | Stable centre image; no unexpected level jump |
| Peak DSP stress | Worst-case block time below actual DMA deadline with margin |
| Long run | Zero counted underruns/dropouts |
| DAW recording | Two discrete channels present in recorded file |

## Evidence status

- **Source-confirmed:** stereo render API, per-voice pan calculation, bounded side/centre reconstruction, stereo callback output and mono effects state.
- **Platform-reported:** FM-1 ALNK0/I2S stereo capability.
- **Not established:** physical stereo output capture, current candidate's stereo image quality, PI32v2 timing with polyphony, true stereo effects performance, DAW round-trip.
- **Owner decision required:** enabling polyphonic presets, changing effects architecture, or accepting a stereo feature as production-ready.

## Conclusion

There is no hardware-level reason to rule stereo out. The existing implementation provides a credible starting point. The correct next step is not a rewrite: first measure the current stereo path, then validate polyphonic activation against real PI32v2 worst-case timing, and only then consider independent stereo effects.
