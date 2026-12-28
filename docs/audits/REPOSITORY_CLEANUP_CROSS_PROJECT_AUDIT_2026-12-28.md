# Moog Modeler 55 — repository cleanup and cross-project audit

**Date:** 2026-12-28  
**Scope:** Moog55 repository and linked FM-1 interoperability research  
**Status:** Documentation-only audit snapshot; no product code, DSP baseline, preset, license, firmware image or hardware state changed.

## 1. Audited baseline and execution boundaries

- Moog candidate PR: [#163](https://github.com/d5vnphr62h-lang/moog55/pull/163), exact head `2cac52e8f04b13afb2f4336f97abd450e0bdc771`.
- PR #163 base remains the PR #150 candidate line; PR #150 is Draft/HOLD.
- Pinned fm1-base: `e635cda7a27e30d6d20876a5ae2eefac511e4705`.
- Current target package SHA-256: `3639a2703831460f8e986587f7fdb9f142329aca0aebdbfcbc3020df0ef00391`.
- Approved v1 configuration remains monophonic: `poly_mode = false`; D1=A; D2=A.
- All 13 factory patches remain `M55_952_OFF`.
- `dsp-c/` v0.3.1 remains frozen and untouched.
- No merge, branch deletion, firmware flash or license change is authorized by this audit.

## 2. Current build evidence

On exact PR #163 head `2cac52e8f04b13afb2f4336f97abd450e0bdc771`:

- Host validation run [#52343193408](https://github.com/d5vnphr62h-lang/moog55/actions/runs/52343193408): completed successfully. The host job completed its validator, pinned simulator build, canonical C engine regression suite, queue/CC characterization, benchmark and acceptance-script steps.
- Target package run [#52343193467](https://github.com/d5vnphr62h-lang/moog55/actions/runs/52343193467): target job completed successfully and produced the package with the SHA-256 above.
- The separate FM1Kit static package/recovery audit job was cancelled on the initial attempt and was re-queued for rerun. Until that job completes, do not report the complete target workflow as fully green.
- These results are host and target-build evidence only. They are not PI32v2 WCET measurements, physical MIDI/audio validation or hardware acceptance.

## 3. P1-1 / 911 gate status

The exact PR #163 source has `engine-c/modules/test_m55_911.c`, which covers ordinary delay/attack/decay/sustain/release, retrigger edges, independent EG instances, invalid inputs and release during initial delay.

It does **not** contain the two specifically required P1-1 tests by name or equivalent explicit assertions:
- `test_911_mid_decay_note_off()`
- `test_911_decay_end_without_gate_state_injection()`

In `m55_911_process()`, the ordinary `gate_fall` path sets `release_start` from the current level and switches to RELEASE before the DECAY switch. The DECAY end branch does not set `release_start` on its normal positive-decay completion path. This makes the reachability distinction material: the normal gate-fall path appears to handle the expected Note Off transition, but a state-injected or otherwise non-edge path may expose stale `release_start`.

**Disposition:** Gate 1 is complete for the two normal transition cases. The source and header blobs were verified against PR #163; a temporary C11 harness passed with `-Wall -Wextra -Werror`, AddressSanitizer and UndefinedBehaviorSanitizer. No 911 production fix was indicated. The two explicit regression tests have since been added to the canonical `engine-c/modules/test_m55_911.c` suite on Draft PR #165 for durable CI coverage.

## 4. Moog PR inventory and cleanup decisions

| PR | Subject | Audit disposition |
|---|---|---|
| #150 | Native M55 firmware candidate | Keep Draft/HOLD; candidate line and frozen DSP baseline protected. |
| #163 | Bounded fm1-base BLE diagnostic formatting | Keep Draft; host and target jobs passed on exact head; FM1Kit audit rerun pending. |
| #156 | PR #150 evidence register plus shared DSP workspace/memory-lifetime review | Keep Draft; contains the broader source-level MIDI ownership/echo audit and additional memory-lifetime analysis. |
| #161 | Shared FM-1 verification method | Keep Draft; owner-approval language was corrected to preserve the monophonic baseline and duophony HOLD. |
| #158 | MIDI event identity / FullState / MASTER CC design review | Keep Draft; M55-specific design, not an implemented protocol. |
| #114 | FM-1 BLE platform observations | Keep as recorded downstream hardware observation with explicit limits; cross-indexed in Interspecs PR #20. |
| #135 | Roland audit applicability and FM-1 USB-audio capability lead | Keep as project-specific applicability note; cross-indexed in Interspecs PR #20. |
| #142 | M55 boundary to generic FM-1 interop proposal | Keep pending review; do not close by title alone. |
| #155 | Older PR #150 evidence-register draft | Closed as superseded by #156 after content comparison. Branch retained; no merge or deletion. |

The #155/#156 comparison showed that #156 preserves the candidate host/persistence/package evidence and physical acceptance boundaries, while adding a source-level MIDI ingress/ownership review and a separate shared DSP workspace/memory-lifetime document. #155 contained no production-code changes or unique test implementation.

No other old PRs were closed in this audit. Stacked or divergent branches require individual ancestry and unique-content review; age or similar titles are insufficient.

## 5. Cross-project findings routed to Interspecs

The following material is reusable across FM1UNE, Moog55 and Roland S-760 × FM-1 and has been indexed in [Interspecs PR #20](https://github.com/d5vnphr62h-lang/fm1-interop-specs/pull/20):

1. **FM-1 BLE-MIDI observation from Moog PR #114:** standard BLE-MIDI service/characteristic discovery and a recorded single-key Note On/Off capture. This is a downstream observation, not an independent Interspecs recapture. Timestamp framing, multi-key, reconnect, latency and host-to-device write behavior remain unverified.
2. **USB-audio capability lead from Moog PR #135:** STRANGER SYNTH's manifest declares USB audio directions, but that is evidence about that separate firmware only. An iPhone WhatsApp audio observation has no identified transport. USB Audio Class, USB-MIDI, BLE-MIDI and Bluetooth A2DP must remain distinct.
3. **MIDI event identity distinction from Moog PR #158:** source identity, logical event identity and transport-delivery identity are separate concepts. MIDI 1.0 does not provide general origin correlation; no pitch/time heuristic deduplication is justified.
4. **Roland PI32v2 `__divdi3` finding:** indexed as a portability review prompt only. It is not a Moog55 or FM1UNE defect unless reproduced against each project's exact target source, compiler and platform base.
5. **Reusable real-time principles:** bounded callback work, explicit buffer/queue ownership, target peak timing and exact build provenance. DSP, sampler, pitch-tracking, patch and product-specific transport behavior remain in their own repositories.

Interspecs PR #19 already contains the central test catalogue, inventory, evidence register and adapter lifecycle traceability. It should remain the shared index and methodology layer; project test suites and implementation files stay in their product repositories.

## 6. 952-inspired mono retrigger disposition

Gate 0 is owner-approved:
- priority: `M55_952_PRIO_LOW`;
- retrigger: `M55_952_RETRIG_ANY_NEW_KEY`;
- all 13 factory patches remain `M55_952_OFF`.

Gate 1 is complete for the two normal Note Off transition cases; no `m55_911.c` production fix was required. Draft PR [#165](https://github.com/d5vnphr62h-lang/moog55/pull/165) contains the standalone `m55_952_ctrl.[hc]` helper, seven controller host tests, and both permanent P1-1 911 regressions. Exact PR #165 head `cb5c1a568ba79fda11b37b8fd6b179dce8cd79ce` passed host validation #1163, user-patch persistence/fm1-base storage #79, and PI32v2 target package build #290. The canonical C suite, permanent P1-1 911 tests, seven 952 controller tests, pitch-only mono event regression and 911/952 ASan+UBSan runs passed. Target package SHA-256: `223e28a1ebc15cb37036327fa65396328fe0a94b20721b1543f4d6be4a8ace69`; 616,895 bytes. FM1Kit static package/recovery audit remains queued. No app/render-adapter integration is included yet. Level 2 remains optional research; full duophonic audio and eight-voice v1 operation remain on HOLD.

## 7. Recommended next actions

1. Complete the queued FM1Kit static package/recovery audit for PR #163's exact package.
2. Review the controller's pitch-only transition semantics before app integration; the current engine event API has Note On/Off but no explicit pitch-only update, so priority changes on Note Off must not be implemented by an unintended retrigger.
3. Decide and document the opt-in configuration surface for MONO_RETRIG; factory patches remain OFF.
4. Continue the PR inventory by dependency/unique-content analysis, prioritizing older Moog handoff/audit branches, without mass-closing stacked work.
5. Maintain Interspecs PR #20 as the shared research index; update downstream project documentation only where a finding affects that project's own design or acceptance contract.

**Evidence labels:** CI-PROVEN applies only to the exact host/target jobs above; FM1Kit audit is pending; P1-1 is not yet HOST-TEST-PROVEN; physical hardware remains HARDWARE-PENDING.
