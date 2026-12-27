# M55 Pocket — C/JavaScript DSP parity audit

- Datum: 27 december 2026
- Repository: `d5vnphr62h-lang/moog55`
- Branch: `audit/m55-ble-central-test`
- Code-baseline audited: `fb9fa4e1853852ad8aff03d94a00ff4e80cb34a1`
- Status: source and test-harness review; no tests executed in this audit
- Firmware target baseline: `charlesvestal/fm1-base@aa9042691c1a51c9c0360a708e9f94196cbd4e8b`

> This is not a new CI result. Test files and workflow definitions were inspected, but no host suite, target build, benchmark or physical FM-1 test was run during this audit.

## 1. Engine topology and build provenance

The active DSP implementation is `engine-c/`, not the older `dsp-c/` reference implementation.

The firmware build chain is explicit:
1. `firmware/build.sh` checks out the pinned `fm1-base` revision.
2. It executes `firmware/sync_engine.py`.
3. `sync_engine.py` copies the canonical `engine-c/m55_dsp.c/.h` and required module sources/headers into `firmware/app/dsp/`.
4. The app manifest `firmware/app/fm1.toml` compiles `dsp/m55_dsp.c`, the 902/984/911/904A/921 module translation units, factory patches and user-patch persistence.

This resolves the source-of-truth question: `engine-c/` is the canonical renderer and `firmware/app/dsp/` is a generated target staging directory. The sync/build step must remain in every target validation path.

## 2. Production-render integration found in source

The current `engine-c/m55_dsp.c` render path calls:
- `m55_921_process()` — oscillator waveform kernel;
- `m55_984_process_sample()` — four-input mixer;
- `m55_904a_process()` — filter;
- `m55_902_gain()` — VCA/gain law;
- `m55_911_process()` — independent EG-A and EG-B contours when `env_model == M55_ENV_MODEL_911_DUAL`.

The dual-911 path is not merely an isolated module in this source baseline: each active voice owns separate EG-A/EG-B state, both contours are processed in the production render loop, EG-A can feed modulation, and EG-B is used in the VCA gain path. The JS AudioWorklet has corresponding `process911` calls and per-voice EG-A/EG-B state.

**Documentation inconsistency:** `engine-c/README.md` still contains older text saying the 911 production render path and EG-A/EG-B routing are future work. That statement conflicts with the current source implementation and should be corrected in a future documentation-only maintenance change. The existence of this source path does not by itself prove full parameter, trigger, target-timing or hardware parity.

## 3. Existing C/JS numerical test design

The repository contains a layered test suite:

| Test path | Intended coverage | Current source-level observation |
|---|---|---|
| `tests/parity.js` + `parity_dump.c` | Baseline scenarios 0–2 against C reference output | Max absolute error threshold <5e-3 |
| `tests/parity_v2.js` + `parity_dump_v2.c` | Calibrated filter off/on and baseline/cable cases | Run for calibration modes 0 and 1; threshold <5e-3 |
| `tests/parity_v3.js` + `parity_dump_v3.c` | Glide, pink noise/mix/LFO, EXT CV, EG→VCF, 921 hard sync, integrated dual 911 | Six scenarios (3–8); threshold <5e-3 with a documented exception for at most two square-LFO edge samples when RMS error <1e-4 |
| `tests/911_parity.js` + `911_parity_dump.c` | Standalone dual-911 contour trace | 10 seconds at 48 kHz; two independent envelopes; sample-by-sample comparison |
| `engine-c/build_and_test.sh` | C regression, module tests and sanitizers | C-only; does not execute the JS parity comparisons |
| `tests/run_all.sh` | Orchestrates legacy reference tests, engine-c tests, C/JS trace comparisons, transport/MIDI/patch tests and optional UI smoke test | Contains steps 1–14, including parity v3 and standalone 911 trace |

The v3 scenarios explicitly exercise:
- glide and pitch bend;
- pink noise, per-VCO mix, noise mix, LFO waveform, PMD and AMD;
- EXT1/EXT2 CV, LFO-rate modulation;
- EG-to-filter modulation;
- VCO hard sync;
- dual 911 with different EG-A/EG-B timing and separate EG-A→VCF / EG-B→VCA cables.

This is meaningful numerical coverage of the renderer core. It is not a full parameter sweep: many model parameters, all legal cable combinations, all event-order boundaries, and all target-specific conditions are not covered by these six traces.

## 4. Important parity boundaries and uncovered areas

### 4.1 FX is outside the AudioWorklet parity traces

The WebPlayer FX chain is constructed in `web/audio.js` using Web Audio nodes:
- makeup gain;
- WaveShaper drive with 2× oversampling;
- delay, feedback and 3.8 kHz low-pass feedback path;
- Convolver reverb with a generated impulse response;
- DynamicsCompressor limiter;
- master gain.

The native C engine has its own drive, delay and Schroeder-style reverb implementation inside `engine-c/m55_dsp.c`. The JS AudioWorklet itself is the synth core; the Web Audio FX graph is a separate layer.

The inspected C/JS parity dump programs configure the synth patch and events but do not configure a matching external Web Audio FX graph and compare its output with the native FX path. Consequently:
- oscillator/filter/envelope/mixer parity has selected trace evidence in the repository;
- **Web Audio FX versus native C FX parity is not demonstrated by the inspected parity tests**;
- stereo image, wet/dry gain staging, limiter behavior, delay feedback and reverb decay/texture require a dedicated matched test contract.

### 4.2 Sample-rate and target integration boundary

- C/JS parity dump scenarios use 48 kHz.
- `firmware/app/app.c` initializes the native engine at 44.1 kHz.
- The firmware app renders through the platform callback and chunks defensively against `APP_BLOCK`; source comments identify the current platform block as 256 frames.
- The target build is a separate pinned FM-1 toolchain/package path.

Therefore 48 kHz host parity cannot be promoted to proof of 44.1 kHz FM-1 target timing, interrupt safety, audio continuity, memory headroom or physical sound quality.

### 4.3 Transport is a separate implementation

Web sequencer/ARP/960 scheduling lives in `web/transport.js`. Native sequencer/ARP/960 scheduling lives in `firmware/app/app.c` and auxiliary state structures. It is not a C DSP kernel parity problem alone. It needs event-level cross-runtime fixtures for:
- note ordering and note ownership;
- gate-off timing and repeated pitches;
- swing and rate calculations;
- latch and held-note transitions;
- 960 skip/stop/chaining and row-3 timing;
- EXT CV timing and values.

### 4.4 Patch cable graph

The JS model exposes patchable endpoints and dynamic cable parameter IDs; C has cable compatibility/sanitization and render routing. The WebPlayer graph also draws some implicit signal paths. Numerical tests cover selected cable combinations only. A complete contract must enumerate legal source/destination/type combinations and prove that every displayed/editable cable is actually consumed by the C and JS renderers.

## 5. Source-level algorithm observations

- The 921 C module preserves the engine oscillator kernel, including waveform generation and high-quality BLEP/BLAMP paths. The worklet uses the corresponding JS oscillator implementation.
- The 904A module has calibrated and legacy coefficient paths. The parity harness explicitly runs both calibration modes in v2.
- The 902 and 984 primitives are extracted modules used by the production renderer.
- The 911 contour primitive is integrated into the production render path as described above.
- C patch sanitization clamps fields before the patch enters the render queue. Native UI readouts currently read the app's edit mirror, so any mismatch between UI edit bounds and C sanitizer bounds can produce a displayed value different from the active DSP value (the parameter audit records the VCF resonance case).
- The C engine supports up to 8 voices and 12 patch cables, but current firmware preset selection explicitly forces mono. This is a firmware policy/performance restriction, not a limitation of the C engine's voice data structures.

## 6. CI wiring and evidence status

The workflow definitions show:
- `.github/workflows/ci.yml` runs `sh tests/run_all.sh`, including C/JS parity, but its configured branch filters do not include `audit/m55-ble-central-test`.
- `.github/workflows/m55-fm1-host.yml` runs host simulator/app checks and `engine-c/build_and_test.sh`; it does not call `tests/run_all.sh` or the JS trace parity scripts.
- `.github/workflows/m55-fm1-target-build.yml` includes `audit/m55-ble-central-test` in its push branch list and builds/packages the pinned FM-1 target when one of its configured source paths changes. A docs-only commit does not match those source path filters.

A query for workflow runs attached to the exact audit-HEAD `fb9fa4e1853852ad8aff03d94a00ff4e80cb34a1` returned no push runs. This audit therefore assigns **no new CI-PROVEN status**. Existing test scripts are evidence of test design, not proof that they passed on this branch HEAD.

## 7. Required next validation sequence

1. Correct the stale 911 statements in `engine-c/README.md` in a separate documentation-only change after owner review.
2. Add a machine-readable parameter-to-patch-field-to-C-field trace table and compare all 74 fixed IDs plus dynamic cable IDs.
3. Add a matched FX test harness: identical input trace, sample rate, parameter values and output capture for Web Audio and C; measure max/RMS error and frequency/decay characteristics.
4. Extend deterministic parity across 44.1 kHz and 48 kHz, and record block-size assumptions separately.
5. Add cross-runtime transport fixtures for SEQ, ARP and 960.
6. Make the parity suite run on the isolated audit branch (or a dedicated workflow_dispatch-capable validation branch) and attach results to exact HEAD SHAs.
7. Run the pinned FM-1 target build and package audit on the same candidate SHA.
8. Keep physical FM-1 listening, encoder/display checks, MIDI and worst-case timing as separate HARDWARE-PENDING acceptance gates.

## 8. Evidence classes

- **CI-PROVEN:** none newly assigned by this audit.
- **NUMERIEK ONDERBOUWD:** existing parity harnesses define measurable tolerances and scenarios; no fresh run was performed here, so no new result is claimed.
- **UNVERIFIED:** full parameter sweep, FX parity, transport parity, all cable combinations and target timing.
- **HARDWARE-PENDING:** physical FM-1 audio, panel, display, MIDI and performance acceptance.

## 9. Scope and governance

No source code, firmware, patch data, licenses or FM-1 platform files changed. No tests or target build were run. PR #150 remains Draft/HOLD. No merge and no firmware flash.
