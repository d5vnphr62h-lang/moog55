# HOME long-press Bluetooth connection mode — implementation investigation

**Date:** 2027-01-02  
**Tracking:** [Issue #219](https://github.com/d5vnphr62h-lang/moog55/issues/219)  
**Firmware branch:** `firmware/home-ble-pairing-2027-01-02`  
**Pinned platform:** `tidelands/fm1-base` `e635cda7a27e30d6d20876a5ae2eefac511e4705`

## Owner requirement

A deliberate long press of physical HOME (initial threshold 800 ms) must make Bluetooth connection mode explicit and easy to reach in every future firmware. Short HOME retains its existing HOME/INIT behavior. The release after a recognized long press must not also trigger the short action. Display must distinguish pairing/advertising, connecting and connected states. USB MIDI enumeration and existing note ownership must remain unaffected.

## Source findings

### Firmware build configuration

The current `firmware/app/fm1.toml` enables:

- `ble = true`
- `ble_stack = "own"`
- USB MIDI and USB audio IN/OUT

Thus the BLE stack is included in the target build. This is not a no-BLE build.

### Pinned fm1-base API

At the exact pinned fm1-base commit above, `include/plat.h` distinguishes two separate BLE roles:

1. **FM-1 as BLE MIDI peripheral / host-facing link** — the primary `plat_ble_state()`, `plat_ble_radio()`, `plat_ble_linked()` and `plat_ble_connected()` APIs. The platform documentation says the stack starts at boot unless the last Bluetooth run crashed; after such a crash, `plat_ble_start()` is the manual restart entry point.
2. **FM-1 as BLE MIDI central / device-facing link** — only when `FM1B_BLE_CENTRAL` is enabled. It exposes `plat_ble_scan()`, `plat_ble_found()`, `plat_ble_connect()`, `plat_ble_disconnect()` and `plat_ble_device()`. This scans for another MIDI peripheral such as a keyboard/controller. It is not the same as making the FM-1 discoverable to a phone or computer.

The current `firmware/app/fm1.toml` does not enable `ble_central`. Therefore the previous branch's scan-and-select BLE menu is not directly portable to this integration: it used the central APIs and would target the opposite connection direction.

The full pinned `include/plat.h` also declares `plat_ble_enable(int on)`: off ends every link and stops advertising/scanning; on starts Bluetooth or advertises again. `APP_BLE_AT_BOOT` controls whether the stack starts at power-on and defaults to 1. This is the correct peripheral-side API for a user-requested re-enable; it is not the central scan API.

### Current M55 application

The current integration `firmware/app/app.c` has the normal panel-button edge reporting and MIDI link monitoring, but no HOME long-press state machine or BLE pairing screen. The current HOME/patch UI work in #186 is already integrated. A long-press implementation must be layered into the global input path without consuming the HOME short-press or disrupting the normal patch overview.

### Previous experimental implementation

The older branch `audit/m55-ble-central-test` contains an 800 ms HOME gesture, a scan/device-select page and state labels. That is useful evidence for debouncing and gesture tests only. Its scan/connect implementation is not the right implementation for the current peripheral-facing user requirement unless the owner explicitly asks FM-1 to connect to another BLE MIDI device.

## Correct implementation direction

1. Keep the FM-1's existing BLE MIDI peripheral role as the normal phone/computer connection path.
2. HOME long-press calls `plat_ble_enable(1)` to ensure the peripheral is enabled and advertising again, then opens a clear connection/status screen. `APP_BLE_AT_BOOT 1` keeps it available on normal boot.
3. The screen derives OFF / STARTING / FAILED / PAIRING / CONNECTED from platform state; `plat_ble_linked()` distinguishes an established link from an active MIDI subscription.
4. Do not use the optional central scan APIs for the phone/computer pairing flow.
5. Preserve HOME short press and ensure no short action fires on release after a long press. Use wrap-safe elapsed-time arithmetic and one-shot long-press dispatch.
6. Add host tests for short press, 800 ms long press and release suppression; extend state-transition coverage for OFF/STARTING/READY/FAILED and linked/connected states.
7. Add target-build evidence. Physical discovery, pairing and MIDI traffic remain a separate owner hardware acceptance test.

## WebPlayer integration boundary

WebPlayer PR #213 already has an explicit native M55 controller profile and selects actual MIDI input/output ports through Web MIDI. It should not attempt to control FM-1 BLE advertising from the browser. The WebPlayer should make the FM-1's BLE-MIDI port discoverable/selectable when the operating system exposes it, and show the selected port and connection state. The physical FM-1 HOME long-press is a firmware-side entry point and the OS Bluetooth pairing step remains outside Web MIDI.

The WebPlayer must preserve USB and BLE port selection as explicit user choices. Do not infer the transport from a port name, silently switch ports, or merge USB/BLE input streams. Keep the exact protocol mapping and note ownership from PR #213 unchanged.

## Acceptance and governance

- Initial implementation is now present on this branch: HOME long-press calls `plat_ble_enable(1)`, shows a BLE status screen, and keeps HOME short-press behavior on release. Host test expectations were added. Exact-head CI is pending; no passing result is claimed yet.
- No changes to `fm1.toml` BLE roles or stack configuration.
- No firmware flash, release or merge to `main`.
- Candidate package must pass host, target and recovery gates, retain exact SHA-256, and be physically checked for BLE discovery/pairing, MIDI traffic, reconnect and USB MIDI enumeration.
