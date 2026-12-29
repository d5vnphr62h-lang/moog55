# M55 17-preset bundle — validation follow-up

**Status:** SOURCE REVIEW / STATIC VALIDATION — repository validator not executed  
**Date:** 2026-12-29  
**Bundle:** owner-supplied `m55_17_presets_bundle.md`  
**Target source reference:** `claude/m55-base-2026-12-28`  
**Related draft:** `docs/drafts/17-preset-bundle-audit-2026-12-29.md`

## 1. What was actually run

The uploaded Markdown bundle was read from the supplied file and parsed locally. A static validation script checked all 17 JSON objects against the constraints visible in the exact `web/model.js` source and the C engine compatibility/sanitization rules visible in `engine-c/m55_dsp.h` and `engine-c/m55_dsp.c`.

Results:
- 17 JSON blocks parsed successfully.
- 0 static-validator-equivalent errors across all 17 objects.
- All module identifiers resolve against the model's module registry.
- All cable source and destination strings resolve against `SRC_MAP` and `DST_MAP`.
- All current cables are CV cables; the EG/LFO-to-VCF routes pass the inspected C cable-compatibility rule.
- All 68 macro targets resolve against the model parameter registry; exactly four per preset.
- Every preset has 16 patterns, each with 16 step objects; pattern lengths are 4, 8 or 16; note values are within 24–96; gate/accent values are boolean-like 0/1.
- S960 rows are 3×8, ranges are 2/4/8, stage values are 0/1/2, and clock/gate/root/chain values are within the model's declared limits.
- All checked engine-sanitized numeric parameters are within the inspected clamp ranges. Highest values include resonance 0.92, LFO rate 14.5 Hz, noise mix 1.4, and oscillator mix values no higher than the engine's 2.0 clamp.

## 2. Important limitation

This was **not** a direct execution of `tools/build_patches.js` or `M55MODEL.validate()`. The repository checkout is not available in the local execution environment, and the repository's existing `ci.yml` workflow only triggers for a fixed branch allowlist or pull requests targeting its configured branches. The temporary documentation branch is not in that allowlist. No test-only PR was opened merely to force CI.

Therefore the result must be labelled **STATIC VALIDATION — 0 issues**, not CI-PROVEN and not “17/17 repository validator passed”. The actual repository validator still needs to run on a branch/PR whose workflow is configured to execute it, or in a local checkout at the exact source SHA.

## 3. Source-level mapping observations

- `web/model.js` maps each patch's `params` object directly into the engine patch in `toEngine()`; the JSON uses the expected legacy field names (e.g. `wave`, `baseHz`, `fine`, `cutoff`, `res`, `attack`, `decay`, `sustain`, `release`, `lfoHz`, `lfoPitch`, `lfoAmp`, `noiseMix`, `vcaGain`, `master`).
- The macros are strings resolved against `PARAMS`; all 68 targets exist in the parameter registry. This proves target-key validity, not that a physical FM-1 knob/encoder is bound to the macro or that the macro UI is implemented on firmware.
- All 17 presets have `seq.kind = "FM1"`; their S960 records are present but are not selected as the active sequencer mode.
- Every S960 record has exactly the same all-zero row/stage arrays. The fields are valid default-shaped data, not preset-specific 960 programming.
- The two-patch cable cases (SEQ NOISE and AIRY ARP) each use EG.OUT→VCF.CV and LFO.OUT→VCF.CV. They do not establish two independent sequencer/ARP cable routes.

## 4. Next gate

Do not import or map the bundle into persistent storage. The next software validation gate is to run the actual repository command `node tools/build_patches.js` (or its documented wrapper) on a controlled validation branch with the 17 files staged as temporary fixtures, record the exact commit SHA and logs, and remove/keep those fixtures only according to a separate owner-approved destination decision. After that, test browser-model rendering and C/firmware field parity separately.

No production patch files, generated library, code, test runner, storage objects, license or hardware state were modified by this follow-up.
