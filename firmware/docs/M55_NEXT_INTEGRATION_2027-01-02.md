# M55 next firmware integration — 2027-01-02

## Purpose and branch ancestry
- Integration branch: `firmware/m55-next-integration-2027-01-02`.
- Base: PR #229 factory-bank branch, starting at documentation head `e24b5e55c6b057d8528dfe5b5b6d16b139fd7f0e` (firmware code head before that docs-only commit: `90f213c2be31434c4c985792b1a4289a3b6e8ce5`).
- PR #229 descends directly from PR #196 head `0999e0b237d13ad830b0a8010e521c76c5210896` (82 commits ahead, 0 behind).
- PR #223 and PR #231 are separate descendants of #196 through the BLE branch; neither is already contained in #229.
- This branch selectively ports the peripheral-side HOME long-press BLE pairing implementation from PR #223 onto the 35-factory-patch bank. It does not merge PR #223 or change PR #229.

## Ported changes
- Added an 800 ms HOME long-press state machine with wrap-safe elapsed-time arithmetic and one-shot dispatch.
- Short HOME action is deferred until release; release after a recognized long press cannot also fire the short action.
- Long press calls `plat_ble_enable(1)` and opens a dedicated 240×240 Bluetooth MIDI status screen.
- Screen distinguishes BLE OFF, STARTING, FAILED, PAIRING, CONNECTING and CONNECTED using the pinned platform APIs.
- `APP_BLE_AT_BOOT 1` is enabled in `firmware/app/app.h`.
- Added host expectations for long-press and short-press behavior in `firmware/app/tests/basic.txt`.
- Preserved PR #229's 35-patch `PRESET_NAMES` table and bank/persistence layout. No factory patch data or user-slot addresses were changed.

## Source-level integration review
- PR #223's original `app.c` was based on PR #196's 32-patch integration. Its old preset-name table must not be copied wholesale: doing so would drop SHINE ON, AUTOBAHN and CARS and misalign INIT/user display slots. The port therefore applies only the HOME/BLE gesture, screen and host-expectation changes to the current #229 app.c.
- PR #223 uses the FM-1 BLE MIDI peripheral path for phone/computer pairing. It does not enable BLE central scanning and does not change `fm1.toml` BLE roles.
- PR #231's Pattern-only ENV BPM focus is intentionally not ported in this change. It is a separate UX feature based on the #223 branch; it needs its own review of state interactions and exact-head test evidence before being added to this candidate.
- Potential interaction points to verify in host tests: HOME press/release state, HOME short action during save mode, pairing-screen exit, BLE state rendering, USB MIDI enumeration and existing note ownership.

## Validation status
- Changes are committed but exact-head CI for this integration branch has not yet been triggered/confirmed.
- PR #223's previous head `a1cec6a5f23fd774b2dc05acdf769a632f12ed42` had successful host, FM-1 host, persistence and target-package workflows (runs 53239191218, 53239191239, 53239191233 and 53239191236). Those runs validate the source branch, not this selective port.
- The exact #229 code head `90f213c2be31434c4c985792b1a4289a3b6e8ce5` passed host, FM-1 host, persistence, target package and FM1Kit static package/recovery checks. The integration port requires fresh validation.
- No physical FM-1 test has been performed for this port. BLE discovery/pairing, MIDI traffic, reconnect, USB MIDI enumeration, patch bank display/persistence and audio stability remain physical acceptance checks.

## Governance
- Draft integration only. No PR merge, firmware flash, deployment or release was performed.
- Do not call this v1.05 until source version metadata and the final integrated package identity have been explicitly audited.


## Exact-head validation update — 2027-01-02 06:20 UTC

The integration branch was opened as Draft PR #241, then the PR base was set to `feature/m55-patch-matrix-phase1-2027-01-02` so the full stacked candidate (PR #229 bank plus the selective BLE port) receives the repository's configured validation workflows. The branch itself was created from PR #229's head; this is not a merge into #229 or main.

At code head `8e824cb1ca428d3bc75f4f89fe27a28cba458e71`:
- M55 full host validation [#53259070985](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53259070985): **SUCCESS**.
- FM-1 host validation [#53259070986](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53259070986): **SUCCESS**.
- User-patch persistence [#53259070980](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53259070980): **SUCCESS**.
- FM-1 target build [#53259070989](https://github.com/d5vnphr62h-lang/moog55/actions/runs/53259070989): target build **SUCCESS** after one environmental retry. First attempt failed before compilation because the external Gitee AC79 SDK tag did not resolve to the pinned commit; retry succeeded without source changes.
- FWSC SHA-256 from the successful target run: `4fb4a700067c2d5a291f0be2851482d2dd7403476e484ac5d2a047ea9382b8c7`.
- Dev-package artifact ID `18450091838`, size 843,692 bytes; artifact archive SHA-256 `aa68f9cf967db1f85fcc2fce7fb7a43ddfba61c219eb6a465f3413fb45ba8923`.
- FM1Kit static package/recovery audit was still running at the time of this note; do not mark the target-package gate fully complete until its job conclusion is checked.

The full host, FM-1 host and persistence tests cover this integration code head. No physical FM-1 BLE pairing, MIDI traffic or USB enumeration test has been performed. The source still declares `APP_VERSION_CODE 103u` / `APP_VERSION_LABEL "v1.03"`; the candidate must not be described as v1.05 until an explicit versioning decision and final package rebuild are completed.
