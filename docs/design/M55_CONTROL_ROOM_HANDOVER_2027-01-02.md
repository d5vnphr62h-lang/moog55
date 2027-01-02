# M55 Validator / SPSC — Control Room handover
**Date:** 2027-01-02, 07:42 CET  
**Repository:** `d5vnphr62h-lang/moog55`  
**Purpose:** Handover of validator/SPSC proposal, host evidence, remaining acceptance work, and owner decisions to the Moog Control Room.

## 1. Decision requested from Control Room
Please review the architecture, evidence and open acceptance conditions below and decide the next integration/review sequence. This handover is informational; it is **not** merge approval, release approval, checklist authorization, or permission to flash firmware.

## 2. Scope and architecture
- Base reference: main `d9aaad41b8e04cef414bef512988ea83ebb64688`.
- Preserve the existing `m55_engine_try_set_patch()` path and SPSC queue; no second queue.
- Run `m55_val_patch_validate()` on the control thread before sanitization and before enqueue.
- Keep `M55_PATCH_QUEUE_CAP = 8` (effective capacity 7), `M55_MAX_CABLES = 12`, and `char name[16]`.
- No SAVE, flash, or persistent-bank write path in validator/wrapper.
- `route_mask` contains only EXPERIMENTAL, FEEDBACK and GATE_TRIGGER summary bits. EXT1/EXT2 divergence is separate diagnostic metadata.
- `m55_cable_compatible(src,dst,sig_type)` remains the canonical compatibility check.
- Fail closed for missing/failed registry lookup, unknown states/flags, invalid evidence identifiers and report inconsistency.
- Fixed global error precedence: structural errors; registry lookup failure; invalid registry state/flags; BLOCKED; strict FEEDBACK; strict GATE/TRIGGER; experimental opt-in denial; evidence/verification failure. FEEDBACK wins over GATE/TRIGGER when both apply.

## 3. Transactional commit requirements
1. Validate candidate and base before any sanitizer can clamp/drop invalid input.
2. Complete registry and policy evaluation; check report consistency and commit eligibility on the same candidate/report.
3. Call the existing `m55_engine_try_set_patch()` only after all checks pass.
4. Update the UI snapshot only after successful enqueue.
5. On validation failure or queue-full, preserve UI snapshot, `patch_head` and `patch_tail`.
6. No additional queue, persistence, SAVE or flash side effects.

Reviewer should check the bounded evidence ID representation (64-byte fixed storage), including missing, empty and non-NUL-terminated values; all must fail closed.

## 4. Branches and implementation evidence
- Proposal: `proposal/m55-validator-spsc-2027-01-02`.
- Functional policy test: `test/m55-validator-policy-2027-01-02`.
- Isolated TSan test: `test/m55-validator-spsc-tsan-2027-01-02`.
- Current TSan branch head: `d88087e1b770c3ccadfaf74d8824dff6f7279975`.
- Functional corrective test commit: `6226fa59808d28896f220b7b29e7fb7f1f8672fd`.
- TSan warning fix: `09c5b8b078d9e67b3ac6cd0f4796bea6115dd908`.
- TSan workflow strict `-Werror`: `41f117aab2af020f77e8329f41d5972bc1e12768`.
- Latest successful TSan workflow source commit: `0b00704e6f06ad994671b632d2babff4d7cda917`.
- Evidence documentation update: `d88087e1b770c3ccadfaf74d8824dff6f7279975`.

## 5. Host evidence
### Policy Run 3
- Run: `53258471974`; artifact: `18449921638`.
- Artifact ZIP SHA-256: `b46f8654220749f7b4f7b0826b7f9e1ea8a303606790118f0d35a811064ec99f`.
- Strict O2 policy build/run: 0/0.
- ASan/UBSan policy build/run: 0/0.
- Both output: `ALL M55 VALIDATOR POLICY TESTS PASSED`.

### TSan Run 6
- Run: `53260622063`; artifact: `18451015757`.
- Artifact ZIP SHA-256: `13680f12efe12057abe2db560088f5c91525522cffb55497471be51a9e803c1b`.
- Both wrapper and baseline compiled with `-std=c11 -O1 -g -fsanitize=thread -fno-omit-frame-pointer -Wall -Wextra -Wpedantic -Werror`.
- Both build exit 0; both run exit 0; build logs empty (zero warnings); no TSan race report.
- Wrapper output: `TSAN SPSC OK accepted=50000 consumed=50000 retries=2039 head=0 tail=0`.
- Baseline output: `PASS: SPSC producer/renderer stress test (50000 events + 50000 patches)`.
- Both builds explicitly link `modules/m55_902.c` and `modules/m55_984.c`.

These are isolated host-test results, not full release evidence or FM-1 target evidence.

## 6. Offline GCC 14.2.0 bundle
- Run 6 source bundle SHA-256: `503194bbd5b4b521c19f800058392b861050f6db09ced8ee3de08f1b33081248`.
- Source commit recorded in manifest: `0b00704e6f06ad994671b632d2babff4d7cda917`.
- Nine source files checked: 9/9 Git blob SHA-1 and 9/9 SHA-256 matched; manifest branch/commit checked.
- Bundle integrity is verified, but **it has not yet been executed on the offline GCC 14.2.0 host**.
- Required separate evidence tracks: strict C11 `-Werror`; O2 policy; ASan/UBSan policy; TSan wrapper and baseline under external timeout. Preserve each build log, run log and exit code separately.
- A local runner script was generated in the conversation, but is not part of this repository branch. Do not treat it as executed evidence.

## 7. Remaining acceptance work
- Offline GCC 14.2.0 execution and raw logs.
- Main-gates G1–G3: central (src,dst,sig_type) allowlist, 87 renderer tuples, preflight script; PWM boundary, 13-patch engine-C validation and 44.1 kHz/256-frame render; EXT1/EXT2 diagnostic note, as applicable to the protected acceptance records.
- FM-1 target T1: target atomic lock-free properties and non-blocking audio callback / real-time suitability. Host TSan/ASan does not establish these.
- Full review of validator/commit transaction and proof that queue-full/failure leave UI snapshot and queue indices unchanged.

## 8. Protected state and gate status
- Protected checklists unchanged: `im_07cc0fa519881dba`, `im_60f61a26e958ae43`, `im_7598ba05f5484275`.
- Main remains at `d9aaad41b8e04cef414bef512988ea83ebb64688`.
- H3 remains **NOT VERIFIED**.
- G1/G2/G3/H1/H2/H3/T1 remain **NOT VERIFIED** pending their complete acceptance criteria.
- No PR merged, no firmware flashed, no persistent patch bank changed, and no protected checklist modified.

## 9. Reviewer checklist
- [ ] Validator runs before sanitizer and before enqueue.
- [ ] Missing/failed registry lookup, unknown state/flags and invalid evidence ID fail closed.
- [ ] Error precedence and three-bit route mask are enforced; EXT1/EXT2 remains separate.
- [ ] Report consistency and commit eligibility apply to the exact candidate being enqueued.
- [ ] Failure and queue-full preserve UI snapshot, `patch_head` and `patch_tail`.
- [ ] UI snapshot changes only after successful enqueue.
- [ ] No second queue, SAVE/flash/bank path or ABI change.
- [ ] Policy Run 3 and TSan Run 6 artifacts and raw logs reviewed.
- [ ] Offline GCC 14.2.0 logs reviewed.
- [ ] Main gates G1–G3 and target evidence T1 reviewed independently.
- [ ] Protected checklists remain untouched unless the owner explicitly authorizes a later update.

**Control Room owns the next decision.** This handover records evidence and open questions; it does not change gate status or authorize integration into main.
