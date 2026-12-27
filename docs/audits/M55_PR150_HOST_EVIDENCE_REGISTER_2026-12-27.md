# M55 PR #150 — host evidence register and bench handoff

**Recorded:** 2026-12-27  
**Purpose:** Separate reproducible host evidence from package-audit evidence and physical FM-1 acceptance still outstanding.  
**Status:** Audit record only. This document does not change the PR #150 candidate, the integrated bench JSON, firmware, or release decision.

## 1. Scope and provenance

- Candidate PR: [#150](https://github.com/d5vnphr62h-lang/moog55/pull/150)
- Candidate branch: `claude/m55-fw-candidate-2026-12-27`
- Candidate source SHA: `373528928e3bdb6e2ca0eb0918e711fe61a0dc7f`
- Candidate base used by this evidence register: the exact candidate SHA above.
- Separate test-only PR: [#154](https://github.com/d5vnphr62h-lang/moog55/pull/154)
- PR #154 head SHA: `002e0420177926449637f0432f0e8f42c3e7e190`
- PR #154 base: the PR #150 candidate branch at `3735289`.

This register deliberately separates results by exact tested source identity. Evidence from PR #154 is additional regression evidence on its own head; it must not be described as a test that ran on PR #150's exact SHA.

## 2. CI provenance — PR #150 candidate SHA

| Workflow | Run | Conclusion | What the run establishes |
|---|---:|---|---|
| M55 FM-1 host validation (push) | [#1002 / 52026448826](https://github.com/d5vnphr62h-lang/moog55/actions/runs/52026448826) | PASS | Host suite on candidate SHA. |
| M55 FM-1 host validation (pull request) | [#1003 / 52026453905](https://github.com/d5vnphr62h-lang/moog55/actions/runs/52026453905) | PASS | Exact candidate checkout; validator regression, V16 template-profile validation, pinned fm1-base simulator build, canonical C DSP regressions, panic ownership harness, CC handoff harness, host benchmark, and M55 acceptance script. |
| M55 user-patch persistence harness (pull request) | [#43 / 52026453978](https://github.com/d5vnphr62h-lang/moog55/actions/runs/52026453978) | PASS | Strict host persistence/migration harness and pinned fm1-base NOR storage/pool regression tests. |
| M55 FM-1 target package (push) | [#212 / 52026448833](https://github.com/d5vnphr62h-lang/moog55/actions/runs/52026448833) | PARTIAL — workflow conclusion failure | Target build and package artifact upload succeeded. The separate FM1Kit static-audit job was cancelled because no runner was allocated. This is not a target compiler failure and is not a successful full workflow. |

Candidate run #212 produced artifact `M55-Pocket-FM1-dev-package` (artifact ID `17942496901`), associated with candidate SHA `3735289`. Its target job passed; its FM1Kit audit job was cancelled. Do not label run #212 itself PASS.

## 3. FM1Kit package audit — exact binary evidence

The runner workaround was exercised in [PR #153](https://github.com/d5vnphr62h-lang/moog55/pull/153), on branch `fix/fm1kit-audit-intel-runner-2026-12-27`, head `bd52f6f64c5604485295b7f980fc5f5052cb32bd`.

- Workflow [#214 / 52032461281](https://github.com/d5vnphr62h-lang/moog55/actions/runs/52032461281): target job PASS and FM1Kit static package/recovery audit job PASS.
- Actual audit runner: `macos-15-intel`.
- The audit used the unchanged FM1Kit command:
  `swift run --package-path FM1Kit fm1probe check moog55/firmware/app/build/m55pocket.fwsc --json`.
- The inspected report returned `passes: true`, product `FM-1_1200`, and the target package SHA-256:
  `a9fad1149838d81b1d14a9e0f40fc93690bd1685371899603f11ad0e60ebb5d9`.
- Reported findings: identity, chip key/checksums, both flash chips, saved-data sector safety, install paths and recovery path all PASS. The report contained an informational note about the post-install update-check behavior; it was not a failing finding.

**Evidence boundary:** run #214 was executed from PR #153's CI-fix branch, not from candidate source SHA `3735289`. It validates the package payload identified by the SHA-256 above. It is not a substitute for a green all-jobs workflow on PR #150's own head, and it does not validate physical installation or runtime behavior.

## 4. Host-test traceability on the candidate SHA

The following source files are present at candidate SHA `3735289` and were exercised by candidate host validation run #1003:

| Area / acceptance behavior | Source evidence | What is proven | What is not proven |
|---|---|---|---|
| CC40–54 mappings | `firmware/app/tests/basic.txt` | Host simulator checks each mapping at upper endpoints and selected parameter results. | Physical MIDI channel behavior or DAW integration. |
| Channel isolation | `firmware/app/tests/basic.txt` | Musical-channel CC and unknown CC are ignored; incoming channel-15 panel note is not admitted as a synth note. | General echo-token filtering. |
| No MIDI-thru for the tested CC | `firmware/app/tests/basic.txt` | Same incoming channel-16 CC is checked not to return to its USB input transport. | Universal same-source echo suppression or USB/BLE deduplication. |
| Source-owned Note Off and CC123 | `firmware/app/tests/basic.txt` | USB, BLE and local-key note ownership cases are separated in the host simulator. | Actual cable/link detach timing on the FM-1. |
| BLE link flap / sustained loss | `firmware/app/tests/basic.txt` | Host simulator covers debounce behavior and release after sustained BLE loss. | Physical BLE-host/BLE-device platform callback behavior. |
| USB reconnect epoch handler | `firmware/app/tests/basic.txt` | Injected epoch tests the app's epoch handler, including preservation of a simultaneous BLE owner. | The pinned platform's real USB generation counter or immediate physical unplug; USB-host mode is not enabled for this firmware. |
| Queue-exhaustion panic ownership | `firmware/app/tests/panic_ownership_harness.c` | Both deterministic main-loop/audio-panic completion orderings clear stale ownership, send external Note Off, block new Note Ons during the barrier, and recover. | True ISR/main-loop concurrency, interrupt latency, target timing or physical MIDI/audio behavior. |
| CC handoff, INIT isolation and app storage boundary | `firmware/app/tests/cc_handoff_harness.c` | The production app path is included; INIT mirror isolation is checked; mocked `plat_store_save()` remains at zero for inbound CC; a 128-message CC burst publishes one final patch snapshot. | Physical flash-controller writes, ISR timing or target-side concurrency. |
| Engine queue reserve and C DSP regressions | Canonical engine C regression suite | Host tests exercise critical Note Off reserve/overflow and C DSP regression cases. | Worst-case target timing and physical FM-1 behavior. |
| User patch storage and migration | Persistence harness | Strict host persistence/migration and pinned fm1-base NOR/pool regression tests pass. | Physical power-cut recovery or real NOR instrumentation. |

### Specific limitation on the CC no-flash assertion

The CC handoff harness instruments a mock `plat_store_save()` implementation and asserts that the application ingress path does not call it. This is a useful app-layer contract test. It is not an observation of the target flash controller and must not be reported as proof that no physical flash operation can occur under every target condition.

## 5. Additional regression evidence — PR #154 only

PR #154 is a separate test-only branch based on candidate SHA `3735289`. It adds no production-code changes.

| Added regression | Test source | CI evidence | Result |
|---|---|---|---|
| Reject schema-2 legacy S960 record whose clock is 25 Hz | `firmware/app/tests/user_patches_harness.c` | [PR host run #1006 / 52092764347](https://github.com/d5vnphr62h-lang/moog55/actions/runs/52092764347) and [persistence run #44 / 52092764322](https://github.com/d5vnphr62h-lang/moog55/actions/runs/52092764322) | PASS; log includes `M55-S960-LEGACY-25HZ-REJECT`. |
| High-polyphony stereo clipping render preserves mono fold-down | `engine-c/test_m55_dsp_regression.c` | Same PR #154 host run #1006 | PASS; eight-note high-gain render, clipping exercised, outputs finite/bounded, per-sample fold-down tolerance `2.0e-5f`. |

PR #154's push host run [#1005 / 52092738285](https://github.com/d5vnphr62h-lang/moog55/actions/runs/52092738285) also passed. These runs are evidence on PR #154 SHA `002e042`, not candidate SHA `3735289`.

## 6. Bench template and gate semantics

The file `docs/test-logs/PR106_INTEGRATED_BENCH_TEMPLATE.json` remains an unpopulated template with its recorded null values. It has not been edited by this register.

The integrated validator's null/unproven criteria remain HOLD. Do not turn this prose traceability register into a false physical PASS, and do not change the template's verdict merely because host CI passed. When a formal bench log is eventually completed, every result must cite the exact firmware/source/build identity and its evidence artifact.

Tri-state interpretation remains:
- `null`: untested/unproven; HOLD, but not a proven failure.
- Positive requirement `false`: tested failure; blocking.
- Defect-observation/veto `true`: defect observed; blocking.
- `CONDITIONAL_PASS`: only after all in-scope required checks and provenance are complete. It does not authorize merge or flash.

## 7. Physical bench handoff — stock V16 first

The stock-V16 baseline and the M55 implementation test are separate test subjects. Capture the stock baseline before any future firmware-change decision. No flash is authorized by this document.

For every physical run, record: FM-1 firmware/version identity, phone/device and OS, DAW/MIDI monitor and version, USB-C adapter/cable, BLE state, transport under test, date/time, raw MIDI capture or audio recording, and any recovery action.

### 7.1 Stock V16 baseline (do not apply M55 channel assumptions)

| ID | Setup / action | Record and evaluate |
|---|---|---|
| V16-USB-01 | BLE off; connect USB-C MIDI; play/release keys repeatedly. | Raw Note On/Off bytes and channels; duplicate triggers; stuck notes. |
| V16-BLE-01 | Physically disconnect USB-C; connect BLE MIDI; play/release keys. | Raw channels, duplicate audio/echo and stuck notes. |
| V16-PANEL-01 | Observe panel controls, encoders and MASTER output using a MIDI monitor. | Actual key channel, panel channel, encoder CCs and MASTER message sequence; do not assume the M55 mapping. |
| V16-AUDIO-35-01 | Local 3.5 mm audio path, where applicable; test plug/unplug and a clean sustained signal. | Speaker mute behavior and clean signal/noise/distortion. |
| V16-IOS-RET-01 | iOS audio-return path with Bluetooth audio disabled. | Interface/path identity, feedback, echo and repeated audio. |
| V16-DUAL-01 | USB-C and BLE coexistence only after each isolated transport is characterized. | Duplicate notes, repeated triggers and whether recovery/panic is required. |

### 7.2 M55 implementation bench (only after a separately approved M55 installation)

Do not run these as stock-V16 tests. Once an M55 firmware image is explicitly approved and installed, identify its exact source SHA and package SHA before testing.

| ID | Setup / action | Acceptance focus |
|---|---|---|
| M55-CC-01 | Send mapped CC40–54 on channel 16; then send the same CCs on channel 1, plus unknown CCs. | Mapping, channel isolation, unknown-CC rejection and no unintended MIDI-thru. |
| M55-OWN-01 | Hold one pitch from USB and BLE; release one source with Note Off, then CC123. Repeat with a local key. | A source cannot release another source's ownership; final owner release closes the gate. |
| M55-PANIC-01 | Sustain local/USB/BLE notes and exercise the documented panic path. | All internal and external note ownership cleared; matching MIDI Note Off emitted; no new Note On admitted during reset barrier. |
| M55-DISC-01 | Sustain notes during BLE link loss and USB reconnect. | Debounced BLE cleanup; USB epoch cleanup only where the actual target platform event is observed. Do not infer immediate USB release from the host-injected epoch test. |
| M55-QUEUE-01 | Sustain a chord while flooding noncritical CC/control traffic. | Note Off reserve and panic fallback recover without stuck notes or starvation. |
| M55-BANK-01 | Edit INIT and each user slot; save/reload User 1–4, especially User 4. | 16 persistent patches (12 factory + four user); INIT is RAM-only; UI positions 13 and 17 select INIT and User 4 respectively where that UI contract is active. |
| M55-AUDIO-01 | Test local output and the intended iOS audio-return/DAW route. | No feedback loop, doubled sound or repeated MIDI/audio admission. |
| M55-DUAL-01 | USB-C + BLE concurrently, only after isolated paths pass. | Record whether duplicate delivery occurs. No deduplication PASS until a defined identity/correlation mechanism exists. |

## 8. Explicitly blocked / not implemented

These requirements remain blocked until a defined mechanism and corresponding test exist:

1. General same-source echo token/cache or equivalent duplicate-event suppression.
2. Cross-transport USB/BLE deduplication of one physical event.
3. FullState generation/revision authority and stale-snapshot rejection.
4. RESYNC protocol and reconnect reconciliation.
5. Input-side atomicity/expiry/invalidation for partial 14-bit MASTER CC7/CC39 pairs.

Do not infer any of these from channel-15 filtering, a tested no-MIDI-thru case, source-owned Note Off, or an architectural note.

## 9. Current disposition

- PR #150: Draft/HOLD; candidate source SHA unchanged.
- PR #152 and PR #153: Draft CI-runner fixes; keep separate.
- PR #154: Draft test-only regression PR; keep separate.
- Host evidence above: recorded with source SHA and run IDs.
- Package static audit: PASS for the identified package SHA, via PR #153's successful run #214.
- Integrated physical acceptance: still incomplete.
- No PR merge, firmware flash, license change, candidate-branch update or persistent template rewrite is authorized by this register.
