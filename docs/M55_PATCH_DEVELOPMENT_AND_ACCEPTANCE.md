# M55 Patch Development, Preflight and Hardware Acceptance

**Status:** Engineering procedure and current source-boundary record  
**Last reviewed:** 2027-01-02  
**Scope:** Native M55 patch authoring, firmware integration and physical FM-1 validation

## 1. Purpose

This document defines a repeatable gate for creating, changing and accepting M55 patches. It applies to firmware work and to physical FM-1 testing. It is intended for all contributors.

Do not treat any of the following as interchangeable:

- **Schema compatibility:** a cable tuple is accepted by the validator.
- **Renderer evidence:** the exact cable tuple produces the intended signal-path effect.
- **Host regression:** the relevant native tests pass on a host machine.
- **Firmware validation:** the target firmware builds and behaves correctly on the intended MCU.
- **Hardware acceptance:** the physical FM-1 passes the manual checks in the companion checklist.

A pass at one level does not imply a pass at the next.

## 2. Repeatable host preflight

From the repository root, run:

```sh
sh tools/m55_patch_preflight.sh
```

To select Clang:

```sh
CC=clang sh tools/m55_patch_preflight.sh
```

The wrapper delegates to `engine-c/build_and_test.sh`, the canonical native C regression suite. It includes DSP regression, typed cable compatibility, patch editor bounds, module tests, sanitizer tests, filter stability and voice-steal tests.

The wrapper is host-only. It does not build or flash FM-1 firmware, access a device, edit patch JSON, regenerate the factory bank, or write flash. It removes the test executables produced by the delegated suite when it exits.

**Important:** this procedure has been added to the repository; no green test result is implied by the presence of the script. Record the actual command, compiler, commit and complete output for each run.

## 3. Patch-authoring gate

For every new or modified patch:

1. Start from a clean worktree and record the source commit.
2. Validate the canonical patch JSON with the repository's existing validator/build workflow. `tools/build_patches.js` validates `patches/*.json` and regenerates `web/patches.js` and `docs/PATCH_LIBRARY.md`; inspect all generated diffs and do not include unrelated regeneration changes.
3. Run `sh tools/m55_patch_preflight.sh` and preserve the complete output.
4. For each new cable, record the exact source enum, destination enum, signal type, amount and enabled state.
5. Require renderer-effect evidence for that exact `(src, dst, sig_type)` tuple. A successful `m55_cable_compatible()` result alone is not evidence that the renderer applies the modulation.
6. Compare the baseline patch with a candidate containing exactly the new route. Demonstrate that the intended destination changes and unrelated destinations remain within the expected tolerance.
7. Test cable removal and confirm that behaviour returns to the baseline.
8. Keep GATE and non-SYNC TRIGGER routes excluded unless their semantics are separately implemented, documented and tested.
9. Keep feedback routes disabled until their delay semantics, cycle safety and sustained stability have dedicated implementation and test evidence.
10. Complete the physical FM-1 checklist before describing the patch as hardware-accepted.

## 4. Audited native patch model — baseline and branch warning

**Baseline warning (2027-01-02):** the detailed enum and route inventory below was audited against the PR #225 route-coverage branch at commit `ea8fe1ad0325e2690a7ee3e1fc3b0bb347de6d1b`, not against the current `main` branch. A direct check of `main` found a different `engine-c/m55_dsp.h` enum surface (including eight destinations rather than the fourteen listed in the PR #225 audit). Therefore, treat the detailed enum catalogue and six-route evidence below as facts about that audited baseline only. Before implementing or validating a patch on another branch, re-run the inventory against that exact commit and reconcile the differences. Do not copy enum IDs or route assumptions across branches.

The native patch structure in the audited baseline is `m55_patch_t` in `engine-c/m55_dsp.h`. There is no generic `PatchNode` or `SongBlob` graph model in that inspected baseline.

The patch stores oscillator configuration, LFO/noise, envelope settings, VCF/VCA configuration, mixer levels and a bounded cable array. A cable is represented by:

```c
typedef struct {
    uint8_t src;
    uint8_t dst;
    m55_sig_type_t sig_type;
    float amount;
    bool enabled;
} m55_cable_t;
```

The current constants include `M55_MAX_VOICES = 8` and `M55_MAX_CABLES = 12`. The current model does not distinguish a protected base-cable region from four separately reserved extra cable slots.

### 4.1 Cable source and destination enums

Sources (`m55_src_t`):

| ID | Source |
|---:|---|
| 0 | VCO1_OUT |
| 1 | VCO2_OUT |
| 2 | VCO3_OUT |
| 3 | LFO_OUT |
| 4 | EG1_OUT |
| 5 | NOISE |
| 6 | VCF_OUT |
| 7 | TRIG1 |
| 8 | EXT1 |
| 9 | EXT2 |
| 10 | EG2_OUT |

Destinations (`m55_dst_t`):

| ID | Destination |
|---:|---|
| 0 | VCO1_1V_OCT |
| 1 | VCO1_LIN_FM |
| 2 | VCO2_1V_OCT |
| 3 | VCO2_LIN_FM |
| 4 | VCO3_1V_OCT |
| 5 | VCF_CUTOFF |
| 6 | VCA_GAIN |
| 7 | LFO_RATE |
| 8 | VCO1_PWM |
| 9 | VCO2_PWM |
| 10 | VCO3_PWM |
| 11 | VCO3_LIN_FM |
| 12 | VCO2_SYNC |
| 13 | VCO3_SYNC |

Signal types (`m55_sig_type_t`): `AUDIO=0`, `CV=1`, `GATE=2`, `TRIGGER=3`.

These IDs are native enum values, not a promise that every combination is implemented by the renderer.

### 4.2 Signal behaviour and limits

- VCO outputs are bipolar, approximately -1 to +1.
- LFO supports sine, triangle, saw and square; its rate is clamped to 0.01–30 Hz.
- EG outputs are 0–1 and have stateful delay/attack/decay/sustain/release behaviour.
- White noise is approximately -1 to +1; pink noise can reach approximately ±1.25.
- EXT1/EXT2 event values are clamped to -1..+1. Their existence does not prove that physical analogue CV sockets are present.
- VCO linear FM adds a modulation term scaled by the configured FM index; PWM modulation is clamped to the supported pulse-width range.
- VCF cutoff is constrained to 20–18,000 Hz; resonance is constrained by patch sanitization.
- VCA gain is clamped after envelope, velocity and modulation contributions.

Use the implementation and tests at the current commit as the authority for exact semantics. Re-check these facts when the engine changes.

### 4.3 Fixed audio path versus modulation matrix

The native audio path is fixed: VCO1/2/3 and noise feed the mixer, then the VCF, VCA and output/effects path. Stored cables provide modulation to defined destinations; this is not a fully arbitrary audio-node graph.

The existing INIT patch has one stored route: `EG1_OUT -> VCF_CUTOFF`, CV, amount 0.45, enabled.

The inspected renderer has positive effect evidence for only a subset of schema-compatible combinations. The route-coverage audit recorded six exact routes with positive render-effect evidence:

- VCO1 AUDIO → VCO3 LIN_FM
- LFO CV → VCO1 PWM
- EG1 CV → VCF cutoff
- EG2 CV → VCA gain
- EG1/LFO CV → LFO rate
- VCO1 TRIGGER → VCO2 SYNC

Do not infer that other compatible tuples work. Re-run or extend exact-tuple renderer tests whenever a route is added or its implementation changes.

## 5. Four additional cables: unresolved capacity decision

The requirement is at most four additional patchable cables above the existing/base patch. The current `M55_MAX_CABLES=12` does not guarantee four free slots: actual base-patch cable usage must be measured and enforced.

Two possible designs remain distinct and require an explicit owner decision:

- **Bounded total capacity:** retain 12 total slots and allow up to `min(4, 12 - base_count)` additional cables.
- **Guaranteed four extras:** expand capacity to 16 or add a separately represented overlay. This affects native structure layout, serialization/storage, patch tables, compatibility and memory review.

Do not silently change the ABI, factory bank or persistent format to satisfy the requirement.

## 6. Threading, runtime and target constraints

The inspected firmware path uses a single-core PI32v2 target (`cpu2=false`), 44.1 kHz sample rate and 256-frame application blocks. The DSP uses float internally; the output boundary uses `int32_t`. A general fixed-point/Q-format DSP contract was not found.

The main loop is the event/patch-queue producer and the audio callback is the consumer. The patch queue is a bounded single-producer/single-consumer snapshot handoff (`M55_PATCH_QUEUE_CAP=8`); the event queue capacity is 128. PI32v2 uses aligned 32-bit volatile indices and compiler barriers where C11 atomic helpers are unavailable.

Do not enable a second core or move graph compilation/topological sorting into the audio callback without a separately designed and tested concurrency model. Any future compiled graph should be prepared off the audio thread and handed over as a bounded immutable snapshot.

Sequencer/ARP/960 timing uses the 24 MHz platform tick source. An external MIDI Clock/PPQN synchronization pipeline was not verified in the inspected code. Do not claim external MIDI clock sync without implementation and test evidence.

## 7. Persistence and safety boundary

Normal patch editing operates on RAM/UI state and commits patch snapshots to the engine queue. Explicit SAVE is a separate persistent action. The inspected storage map contains user-patch A/B object windows; no dedicated song/arrangement flash object or matrix-specific persistent object was identified.

A patch-only test must not flash firmware or write persistent storage. Use RAM/volatile patch testing unless a separate owner-approved test plan explicitly requires persistence. Firmware flashing, persistent SAVE, release and PR merging remain separate actions requiring explicit authorization.

## 8. Known gaps — do not present as implemented

At the inspected baseline, the following were not verified as implemented:

- Generic `PatchNode`, `SongBlob`, `exec_order` or freely routed audio graph.
- Generic one-block feedback-delay node/path.
- Four additional cable slots represented as a separate capacity from base cables.
- External MIDI Clock/PPQN sync.
- `QUEUE_SECTION`, `HOLD`, bus-mute registry or verified LiveTrim assignments.
- Dedicated persistent song/arrangement flash object.
- Exact-head PI32v2 timing and physical FM-1 acceptance results.

Treat these as open implementation/audit items, not as completed functionality.

## 9. Evidence to attach to every acceptance claim

Record at minimum:

- Repository commit SHA and patch filename/SHA-256.
- Firmware version and firmware SHA-256 when a firmware image is involved.
- Compiler/toolchain and complete host-test output.
- Exact cable tuples and renderer-effect evidence.
- FM-1 hardware identity, test date, sample rate/block size and MIDI host details.
- Observed audio/timing behaviour, failures and reproduction steps.
- Separate host, firmware-build and physical-hardware outcomes.

Use the companion [FM-1 Hardware Acceptance Checklist](M55_PATCH_HARDWARE_ACCEPTANCE_CHECKLIST.md) for the manual device procedure.

## 10. Source of truth and maintenance

This is a living engineering procedure, not a substitute for source code or tests. The PR #225 inventory is a historical, branch-specific audit baseline; it is not automatically the current `main` contract. The exact branch and commit under test are authoritative. Reconcile this document's enum catalogue, route evidence and target details with that source before relying on them. When enums, structures, renderer behaviour, storage, threading or target configuration change, update this document and the companion checklist in the same change. Re-verify all source facts against the exact commit being tested.

Related implementation entry points include `engine-c/m55_dsp.h`, `engine-c/build_and_test.sh`, `engine-c/m55_patch_editor.h`, `firmware/app/patch_state.h`, `firmware/app/app.c` and `firmware/app/app.h`.
