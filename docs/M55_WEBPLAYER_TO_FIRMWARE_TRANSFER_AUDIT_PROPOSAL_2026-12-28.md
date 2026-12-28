# Moog Modeler 55 — WebPlayer-to-firmware transfer audit proposal

**Date:** 2026-12-28  
**Status:** DESIGN PROPOSAL / project audit plan only. No implementation, target certification or hardware validation.  
**Scope:** Moog Modeler 55 only.

## 1. Finding

The M55 WebPlayer is a useful sound-design environment, feature inventory, visual/control prototype and behavioral reference. It is not a one-to-one firmware implementation plan.

The browser engine and native FM-1 have different execution, timing, memory, I/O and interaction contracts. Reusing the same source or DSP equations may be possible in selected areas, but every component must be reviewed and measured against the actual FM-1 target.

The native FM-1 firmware determines what the physical instrument can execute and expose. The WebPlayer should emulate accepted engine behavior and provide richer host-side editing/diagnostics where appropriate; it must not silently define firmware capabilities.

## 2. Project-specific architecture boundary

The current product direction is the System 55-oriented “spoor A”: parallel, independently shaped sound paths, moving toward a duophonic control model informed by the Moog 952 Two Note Keyboard. The existing eight-voice polyphony direction is on HOLD; do not treat WebPlayer voice count or an eight-voice host benchmark as the firmware acceptance target.

This audit must preserve the distinction between shared musical/engine behavior and parameter semantics; portable DSP algorithms and target-specific implementations; FM-1 firmware audio/control/display adapters; and WebPlayer-only visualization, editing and convenience features.

## 3. M55 transfer checks

### DSP and numerical implementation
- Inventory each oscillator, mixer, envelope, filter, modulation and effects path used by the current product direction.
- Separate mathematical behavior from WebAudio nodes, browser scheduling and JavaScript-specific state.
- For each candidate C implementation, verify floating-point precision, sample-rate assumptions, coefficient stability, saturation, denormals, libm calls and compiler-generated helpers.
- Run deterministic reference vectors against the host implementation, then against the native C engine. Matching a few audible presets is not sufficient.
- Measure the complete intended sound path, including parallel paths and modulation interactions, not only isolated oscillators or filters.

### Real-time target constraints
- Use the exact FM-1 platform/BSP/toolchain and actual audio callback/DMA block configuration.
- Measure worst-case render time and interrupt interaction at the physical sample rate and block size. WebAudio callback performance and desktop CPU percentages do not establish MCU deadline compliance.
- Account for voice/path state, delay lines, modulation buffers, lookup tables, stacks and DMA memory in the actual linker map.
- Keep allocation, preset/file access, UI rendering, logging and unbounded control work outside the audio ISR.
- Treat RAM-resident DSP code as a measured placement decision; inspect its full call graph and all XIP/data references.

### Musical model and control
- Derive the firmware acceptance target from the approved System 55/duophonic product architecture, not from an accidental WebPlayer implementation detail.
- Define note ownership, two-note/duophonic allocation, glide/legato, retrigger, release and panic semantics explicitly.
- Map the physical 27-key keyboard, buttons, encoders and 240×240 display to the intended instrument controls. Every control must have a meaningful, tested role; no dead or decorative controls.
- Preserve the accepted physical page-switch behavior: SELECT push activates module/page selection; do not assume the SELECT rotary encoder itself performs that action.
- Record which advanced editing/visualization functions remain host-side and how they affect shared instrument state.

## 4. Required transfer matrix

For every WebPlayer module/feature, record: feature and expected sound/control/state behavior; browser implementation and WebAudio/UI dependencies; disposition (portable algorithm, target-adapted, host-only, deferred or unresolved); native engine and target adapter; numerical parity fixtures/tolerances; WCET, RAM, stack and DMA; physical key/button/encoder/display route; tests; exact source SHA/evidence class; open product decisions and unverified assumptions.

## 5. Evidence sequence proposal

1. Freeze the exact WebPlayer feature and sound-path inventory.
2. Freeze the product-approved System 55/duophonic behavior contract and voice-model scope.
3. Classify every browser module and DSP block by portability and target dependencies.
4. Build deterministic host/native-C comparison fixtures.
5. Compile/link the exact native FM-1 candidate and inspect generated helpers, ELF, linker map and memory.
6. Measure the complete intended audio path on target hardware under worst-case control/modulation load.
7. Verify physical key, button, encoder and display access.
8. Update the WebPlayer to reproduce accepted native firmware behavior; keep explicitly host-only functions outside firmware parity claims.

## 6. Evidence limitations and governance

Older firmware feasibility notes contain useful platform/API observations, but their values and assumptions must be rechecked against the exact current platform/BSP/toolchain and product candidate. A browser/WASM build, host benchmark, SDK reading or emulator run is not proof of physical FM-1 performance.

This document does not approve a return to eight-voice polyphony, change the “spoor A” direction, authorize code or PR changes, merge, flash firmware, alter stock firmware or change licenses.
