# WP1 — FM-1 app as a WASM browser emulator

**Date:** 2026-12-27  
**Branch:** `experiment/m55-wp1-wasm-emulator-2026-12-27`  
**Baseline:** `d6c66756e63133505a45dc9b60c69d10efd5dcc3`  
**Verified candidate HEAD:** `60f39ee6b386afc2fd96f53111cfce7d35bd2124`  
**Status:** WASM build and browser smoke test passed; not hardware-validated.

## Scope

WP1 compiles the existing FM-1 application, including its canonical `engine-c/` C DSP source, against the pinned fm1-base host platform shim and runs the resulting `app.wasm` in the fm1-base browser emulator.

This is not a second JavaScript DSP implementation. The emulator executes the same M55 C engine and application code that are synchronized into the native FM-1 build. The host platform shim supplies simulated screen, panel, audio, clock and storage services.

## Exact dependencies used

The M55 candidate's actual `firmware/build.sh` pin is:

- fm1-base: `aa9042691c1a51c9c0360a708e9f94196cbd4e8b`
- felucca-bsp submodule: `e8258822aea502324422b74e9984f8bfce76ac35`
- Emscripten SDK: `3.1.74`

**Pin discrepancy:** the separate verification-method draft in PR #161 names fm1-base `ef33f45...`; the M55 candidate's build script and successful build log resolve to `aa904269...`. WP1 used the actual M55 build pin, not the differing SHA in that draft. Reconcile the documentation before adopting the draft as a project-wide dependency record.

The pinned fm1-base `tools/build.py --web` at this M55 dependency revision invokes `emcc`. It does not use the newer Zig/WASI path described by current upstream documentation. The build workflow therefore installs a pinned Emscripten SDK explicitly.

## Changes on this experiment branch

1. `firmware/build.sh`
   - Adds an explicit `--web` path.
   - Requires `emcc` on PATH for that path.
   - Does not download the JieLi target compiler/SDK for a browser-only build.
   - Leaves the existing `--host` and native target-build paths intact.

2. `firmware/app/include/string.h` and `math.h`
   - Treat `__EMSCRIPTEN__` as a hosted build, alongside Linux/macOS.
   - Use the Emscripten system headers for the browser emulator.
   - Preserve the freestanding PI32v2 declarations and mappings for native target builds.

3. `.github/workflows/m55-fm1-wasm.yml`
   - Builds the exact FM-1 app with the pinned fm1-base dependency.
   - Uses Emscripten 3.1.74.
   - Verifies `app.wasm` and the emulator page.
   - Executes a WASM runtime smoke test.
   - Starts the browser emulator in headless Chromium and exercises a physical key and a panel button.
   - Uploads the generated emulator directory as an Actions artifact.

4. `tests/m55_fm1_wasm_smoke.mjs`
   - Instantiates the built `app.wasm` with the fm1-base WASI/host imports.
   - Calls the FM-1 app boot/render path.
   - Verifies a nonblank 240×240 framebuffer.
   - Sends a physical key input and verifies finite, nonzero audio samples.

5. `tests/m55_fm1_browser_smoke.py`
   - Loads the generated fm1-base emulator page.
   - Switches the app on and verifies the LCD frame.
   - Presses/releases White key 1 and OCT+.
   - Fails on page-level JavaScript errors or an emulator alert.

## Evidence

### Native host validation

- Workflow run: **#1055**, run ID `52179639607`
- Tested commit: `05190f8edbcbabe55dbedc64a6687fb9a3f87dd6`
- Result: **success**

All steps passed, including the pinned fm1-base host simulator, canonical C regression suite, queue-exhaustion/panic ownership characterization, CC patch handoff and INIT isolation characterization, host-only eight-voice benchmark, and the M55 firmware acceptance script.

This is host evidence, not PI32v2 runtime timing or physical hardware evidence.

### WASM build and browser emulator

- Workflow run: **#9**, run ID `52180277163`
- Exact tested HEAD: `60f39ee6b386afc2fd96f53111cfce7d35bd2124`
- Result: **success**
- Artifact: `M55-FM1-WASM-emulator`
- Artifact ID: `18004591567`
- ZIP size: 90,673 bytes
- ZIP SHA-256: `c0da410d9e5ac8b0aa2ff6b5bd5cd5d3fd73ea8e81f9048f692fe4ac785aaeeb`
- Artifact retention expiry: 2027-01-10

The generated `app.wasm` was 151,087 bytes. The browser build contains `index.html`, `app.js`, `app.wasm`, the AudioWorklet files and generated M55 C object files.

The browser smoke test reported:

- Status: `On.`
- LCD: 240×240, 2,437 nonblack pixels.
- White key 1: pressed and released.
- OCT+: pressed and released.
- Page errors: none.

The Node WASM runtime smoke test also confirmed audio after physical key input. In the local reproduction of that exact artifact, the held-key window measured RMS 0.013986 and peak 0.043638; the framebuffer had 2,437 nonzero pixels.

## Evidence limits

This proves that the M55 C application can be built and executed as WASM against fm1-base's simulated host platform, and that its browser emulator page starts and accepts panel/key input.

It does **not** prove:

- native PI32v2 target compilation on this exact WP1 HEAD;
- FM-1 interrupt timing, stack headroom, real-time CPU budget or audio underruns;
- physical display, encoder, key, MIDI, USB audio or BLE behaviour;
- equivalence of browser and physical audio output on actual hardware;
- complete WebPlayer feature parity;
- execution of a native `.fwsc` package in a chip-level emulator.

No firmware was flashed. No merge or change to the original candidate branch was made.

## Next WP1 work

1. Add repeatable behavioural scenarios for preset selection, encoder edits, sequencer, arpeggiator, MIDI ingress and persistent user-patch storage in the browser emulator.
2. Reuse matching host-simulator scenario inputs where possible, so native-host and WASM-emulator behaviour can be compared from the same fixtures.
3. Add explicit screen and audio golden/contract checks for those scenarios.
4. Keep target-build and physical FM-1 acceptance as separate evidence gates; neither is implied by this WASM pass.
