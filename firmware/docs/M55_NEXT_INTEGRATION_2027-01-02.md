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
