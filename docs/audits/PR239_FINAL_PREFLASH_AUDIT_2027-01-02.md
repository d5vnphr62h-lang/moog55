# PR #239 — Final pre-flash audit

**Date:** 2027-01-02  
**Repository:** `d5vnphr62h-lang/moog55`  
**Candidate PR:** #239 — Draft / HOLD  
**Candidate branch:** `firmware/m55-next-2027-01-02`  
**Audited HEAD:** `ec4b4410311b6116111e2fe37a8d87a6aa6dcc8d`  
**Audit branch:** `audit/pr239-final-preflash-2027-01-02` (documentation-only branch, based directly on the audited HEAD)

## Executive decision

**NOT APPROVED FOR FLASH. PR #239 remains Draft/HOLD.**

The four requested areas were reviewed against the exact candidate HEAD. Exact-HEAD CI confirms the automated host, persistence and target-package jobs succeeded. That evidence does not establish physical FM-1 acceptance.

Two material gaps prevent pre-flash sign-off:

1. The BLE screen does not visibly distinguish **advertising** from a generic pairing/idle state. It distinguishes starting, failed, connecting and connected. There is no explicit timeout state in the app UI.
2. BPM focus is not cleared on patch selection or HOME short action. In particular, changing preset while SEQ is open and BPM focus is active can leave K1 in BPM mode. The existing host acceptance script does not test this lifecycle.

The factory bank and source-specific ownership have useful host coverage, but the complete requested acceptance scope is not yet demonstrated. No firmware, patch content, bank index, MIDI semantics, PR state or release was changed by this audit.

## Exact-head CI evidence

All four workflow runs were fetched for the audited commit:

| Workflow run | Job(s) | Result |
|---|---|---|
| [53258819678](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53258819678) | C / JavaScript host tests | SUCCESS |
| [53258819706](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53258819706) | FM-1 host validation | SUCCESS |
| [53258819658](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53258819658) | Persistence harness; pinned fm1-base storage tests | SUCCESS |
| [53258819655](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53258819655) | PI32v2 target package; FM1Kit static package/recovery audit | SUCCESS |

The host workflow includes the complete repository test suite, factory-bank harness, settings migration harness, app-level ownership/panic tests, sequencer scheduler tests, FM-1 acceptance script and USB host-audio routing test. The FM-1 host workflow includes the BLE HOME gesture assertions and BPM-focus basic operation assertions described below.

**Evidence boundary:** CI ran on GitHub-hosted runners and a host simulator. No run above is a physical FM-1 test. No physical USB enumeration, BLE advertising/discovery/pairing, hardware disconnect/reconnect, audio timing or user-interface observation is established by these results.

## 1. BLE status display, disconnect, timeout and reconnect

**Result: PARTIAL — NOT APPROVED.**

### Source evidence

At `firmware/app/app.c`:

- Lines 139–143 define an 800 ms HOME long-press and pairing-screen state.
- Lines 2501–2522 implement the long-press and release behavior. Long press calls `plat_ble_enable(1)`.
- Lines 3289–3302 render the Bluetooth status:
  - `BT OFF`
  - `BT STARTING`
  - `BT FAILED`
  - `CONNECTED`
  - `BT CONNECTING`
  - fallback `BT PAIRING`

The last fallback is not a distinct, explicit **ADVERTISING** status. The screen therefore does not independently prove or show the advertising state requested by the acceptance criteria. There is also no explicit app-level timeout status in this rendering path. HOME returns from the pairing screen; the code inspected does not establish a timeout transition.

### Host evidence

The exact-head host acceptance script `firmware/app/tests/basic.txt` includes the HOME long/short gesture assertions at lines 1489–1490. The host workflow passed.

The same script includes BLE link connect/disconnect and a short link flap/reconnect sequence around lines 277–295. The complete host validation run succeeded. This is simulator evidence of the tested link-state path, not physical advertising or reconnect observation.

### Status

- Advertising shown distinctly: **NOT-OBSERVED / NOT-SATISFIED**.
- Connecting state rendered: **SOURCE-OBSERVED**; host state path covered.
- Connected state rendered: **SOURCE-OBSERVED**; host state path covered.
- Disconnect cleanup debounce: **HOST-COVERED** by the scripted link-flap/disconnect scenario.
- Timeout behavior: **NOT-RUN / NOT-OBSERVED**; no explicit timeout UI path identified.
- Physical BLE advertising/discovery/pairing/disconnect/reconnect: **NOT-RUN**.

## 2. USB MIDI enumeration and source-specific note ownership

**Result: PARTIAL — ownership design has host evidence; physical enumeration is unproven.**

### Source evidence

At `firmware/app/app.c`:

- Lines 2188–2195 allocate independent source-token ranges: USB starts at 0, BLE-host at 16, BLE-device at 32, with TRS using its own base.
- Lines 2197–2210 release notes by source token/range.
- Lines 2213–2220 clear USB-owned input notes on a changed USB link generation.
- Lines 2223–2264 monitor USB and BLE link state. BLE-host and BLE-device source ranges are independently released after a 100 ms sustained-disconnect debounce. A BLE reconnect cancels the pending release.

The USB epoch monitor explicitly describes a new USB link generation as a reconnect boundary, not an immediate physical-detach signal. Stale USB-owned notes are cleared no later than the next observed generation change. Physical unplug timing is therefore not established by this source path alone.

### Host evidence

The exact-head host script `firmware/app/tests/basic.txt` covers:
- USB and BLE simultaneously owning the same pitch, with one source releasing while the other remains held (around lines 215–249).
- Source-scoped All Notes Off (around lines 253–261).
- BLE short link flap and sustained disconnect/reconnect (around lines 277–295).
- Injected USB epoch handling, including the case where BLE still owns the same pitch (around lines 300–326).

The app-level ownership harness also contains BLE source-range cleanup checks and back-to-back BLE/USB disconnect cleanup checks. The exact-head host validation workflow completed successfully.

These tests support the important invariant: **BLE source cleanup operates on BLE-owned tokens and does not clear a still-held USB-owned pitch.**

### Status

- Simulated simultaneous USB/BLE note ownership: **HOST-COVERED**.
- Simulated BLE-only disconnect cleanup while USB owns the same pitch: **HOST-COVERED**.
- Simulated USB epoch cleanup while BLE owns the same pitch: **HOST-COVERED**.
- USB physical detach/re-enumeration behavior: **NOT-RUN / NOT-OBSERVED**.
- Physical USB MIDI enumeration on FM-1: **NOT-RUN**.
- Physical simultaneous USB/BLE note test: **NOT-RUN**.
- Physical disconnect/reconnect cleanup: **NOT-RUN**.

No change to MIDI source mapping or semantics is proposed in this report.

## 3. Pattern BPM focus lifecycle

**Result: FAIL — code-level lifecycle gap.**

### Source evidence

At `firmware/app/app.c`:

- Line 94 declares `seq_bpm_focus`.
- Lines 1675–1680 route K1 to BPM while focus is active in Pattern mode.
- Lines 2592–2598 reset focus when entering or leaving SEQ.
- Line 2611 resets focus on SEL exit.
- Lines 2680–2684 toggle BPM focus using ENV.
- Line 2704 resets focus when changing Pattern/960 sequencer type.
- Lines 2481–2496 implement HOME short action. It clears `seq_ui_mode`, but does **not** clear `seq_bpm_focus`.
- Lines 1993–2040 implement preset selection. This path does **not** clear `seq_bpm_focus`.

### Consequence

A preset change while the sequencer editor is open and BPM focus is active can leave `seq_bpm_focus` set. Since `seq_input()` continues to route K1 to BPM while the focus flag remains set, K1 can remain in BPM mode after the patch change. This is a concrete source-level lifecycle gap against the requested reset-on-patch-change condition.

HOME exits the sequencer UI, so K1 no longer routes through `seq_input()`; however, the focus flag itself remains set until the next SEQ entry resets it. The explicit reset-on-HOME contract is not met.

### Existing host evidence

`firmware/app/tests/basic.txt` around lines 869–914 tests:
- ENV enters BPM focus.
- K1 changes BPM while the step note remains unchanged.
- BPM is clamped to 30–300.
- SEL exits BPM focus.
- K1 resumes step-note editing.

The exact-head host validation run passed. This proves the basic focus toggle and SEL exit path, but it does not prove the full requested lifecycle.

### Status

- ENV enters focus and K1 edits BPM: **HOST-COVERED**.
- SEL exits focus and K1 resumes note editing: **HOST-COVERED**.
- SEQ exit resets focus: **SOURCE-OBSERVED**; basic host mode transitions are present.
- Sequencer type change resets focus: **SOURCE-OBSERVED**.
- Patch change while focus active: **NOT-RUN**; source audit identifies a gap.
- HOME while focus active: **NOT-RUN**; source audit identifies missing explicit reset.
- Reset/panic while focus active: **NOT-RUN**; no dedicated lifecycle assertion found.
- Other mode transitions: **NOT-RUN** as a complete lifecycle matrix.

**Required before sign-off:** add deterministic host regressions for patch change, HOME, reset/panic and mode changes, and ensure the focus flag is cleared at each specified exit. Do not change K1's ordinary editing semantics outside this focused fix.

## 4. Factory bank, INIT, user slots and settings migration

**Result: PARTIAL — bank layout and migration host-tested; complete all-35 sequencer-data audit not demonstrated.**

### Source and host evidence

At `firmware/app/factory_patches.h`:

- `M55_FACTORY_PATCH_COUNT = 35`
- `M55_INIT_PATCH_INDEX = 35`
- `M55_TOTAL_BUILTIN_PATCHES = 36`

The app preset-name table at `firmware/app/app.c` lines 145–147 has 35 factory names followed by M55 INIT and USER 1–8. `select_preset()` at lines 2007–2025 treats INIT separately from factory entries and user slots.

The exact-head factory-bank harness:
- Iterates all 35 factory indices.
- Checks each expected name and retrieval.
- Renders audio and requires finite, non-zero output.
- Explicitly checks ten song-pattern records for BPM, rate, gate percentage, swing percentage, 16-step length, notes, gates and accents.
- Checks that factory patch lookup rejects the INIT index, while INIT auxiliary lookup is separately available.

The exact-head persistence workflow passed. The settings migration harness covers:
- v1 current-size record to v3, including INIT and user-index shifts.
- v2 current-size record to v3, including INIT and USER 1–8.
- v3 current record acceptance and invalid indices/flags.
- Legacy 8-byte record migration.

The user-patch persistence workflow also passed; its test coverage documents eight independent slots and round-trip persistence.

### Limits

The factory harness checks all 35 patches for name, retrieval and non-zero rendering, but its explicit sequencer-content assertions enumerate ten patterns. The requested full audit of sequencer metadata/data for all 35 factory entries is therefore **not demonstrated by the inspected harness output**. The generated auxiliary source is build-generated; the checked-in source evidence inspected here does not replace an exhaustive per-entry assertion of the intended sequencer state.

### Status

- 35 factory entries named/retrievable/render non-zero: **HOST-COVERED**.
- Ten song sequencer patterns, full 16-step values and metadata: **HOST-COVERED**.
- Remaining factory entries' intended sequencer data exhaustively checked: **NOT-RUN / NOT-OBSERVED**.
- Persistent indices 1–35 / INIT at selectable index 35 / user slots 36–43: **SOURCE-OBSERVED**.
- INIT excluded from persistent factory patch lookup and separate auxiliary entry: **HOST-COVERED**.
- Eight user slots and persistence: **HOST-COVERED**.
- v1/v2 → v3 settings migration: **HOST-COVERED**.
- Physical settings persistence and bank load on FM-1: **NOT-RUN**.

No bank index, patch JSON or patch content was changed.

## PR #241 historical comparison

PR #241 was not integrated or modified. The prior source comparison found that #241 carried the HOME long-press BLE pairing path but did not contain the Pattern BPM focus implementation present in #239. PR #239 remains the sole candidate under audit. This historical comparison does not change the acceptance findings above.

## Required closure evidence before Control Room review

1. BLE UI must visibly distinguish advertising, connecting and connected; add/verify timeout and reconnect behavior. Provide simulator tests and physical observations.
2. Demonstrate physical USB MIDI enumeration and USB/BLE concurrent notes. Verify USB-owned notes survive BLE disconnect and BLE-owned notes survive USB-specific cleanup as appropriate.
3. Fix and test BPM-focus reset on patch change, HOME, reset/panic and every relevant mode exit. Verify K1's normal function after each transition.
4. Add exhaustive assertions for intended sequencer state across all 35 factory patches, including expected empty/default states where applicable. Keep all existing indices and patch content unchanged. Re-run migration and eight-slot persistence tests.

For each physical test, record FM-1 hardware identity, firmware build SHA-256, test setup, steps, observed result and date. Do not treat simulator results as physical acceptance.

## Non-actions / governance

- No merge.
- No firmware flash.
- No release or deployment.
- No automatic bank generation or bank mutation.
- No patch index or patch content change.
- No MIDI semantic change.
- PR #239 remains Draft/HOLD pending independent Control Room review.

---

**Control Room handback:** this report records the source audit, exact-head CI evidence, explicit gaps and remaining physical acceptance. The audit branch is documentation-only and is separate from the candidate PR branch.


## Supplemental source audit (same candidate HEAD)

A second pass inspected the factory auxiliary generator and exact host harness more closely.

### Factory auxiliary generation

The generated file `firmware/app/factory_aux.c` is intentionally not tracked at this HEAD; it is generated by `firmware/generate_factory_patches.py`. The generator's `factory_paths()` enumerates all numbered JSON inputs except the separate `13-init.json`. Its auxiliary generation path adds `13-init.json` last and requires exactly 35 factory JSON records plus INIT.

For every one of those 36 records, the generator requires a sequencer object, validates exactly 16 pattern slots, and validates every pattern's step count and field ranges before writing the generated auxiliary C table. This is stronger source evidence than the first pass captured: it establishes generator-time structural validation over all 35 factory entries and INIT. It does **not** by itself prove semantic correctness of each factory pattern's intended notes, gates, accents, or musical content.

The checked-in factory-bank harness explicitly asserts full 16-step note/gate/accent arrays and metadata for ten song-pattern entries (factory indices 4, 5, 7, 12, 19, 30–34). For the other 25 entries it checks retrieval and audio rendering, but does not compare the complete expected sequencer payload against an independent fixture. Therefore the accurate status is:
- Structural 16-pattern / step validation across 35 factory records: **SOURCE-OBSERVED** in generator; exact-head CI run **SUCCESS**.
- Exact semantic sequencer payload comparison for ten song-pattern entries: **HOST-COVERED**.
- Exact semantic comparison for all other factory entries, including expected default/empty patterns: **NOT-RUN / NOT-OBSERVED**.

This narrows but does not remove the requested exhaustive factory sequencer-data acceptance gap.

### BLE status display refinement

The app's status renderer explicitly shows `BT STARTING`, `CONNECTED`, and `BT CONNECTING`, then falls through to `BT PAIRING`. No separate `ADVERTISING` label or explicit timeout state is present in the inspected rendering path. Thus the original BLE finding remains unchanged.

### Scope reminder

This supplemental pass is source inspection only. It did not execute new tests or hardware actions and did not alter candidate source, factory data, indices or MIDI behavior.
