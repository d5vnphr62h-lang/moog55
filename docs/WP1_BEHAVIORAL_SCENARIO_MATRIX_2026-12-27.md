# WP1 behavioral scenario matrix — 2026-12-27

Status: test-plan / evidence mapping. No product behavior changed.

## Purpose

Extend the initial WASM boot/render/audio smoke into repeatable app-level behavior checks while preserving the M55 firmware-first architecture. The same `firmware/app/app.c` and canonical `engine-c` DSP source are compiled for the native fm1-base host simulator and the fm1-base browser emulator.

## Existing native scenario source

The pinned fm1-base host acceptance fixture is `firmware/app/tests/basic.txt`. It already exercises the production app through simulated panel, key, MIDI, encoder, and storage operations. Reuse its inputs and expected state as the reference fixture; do not create a second set of product semantics.

| Scenario | Existing host fixture coverage | Observable contract | WASM browser evidence |
|---|---|---|---|
| Preset navigation | PRESET encoder, HOME, factory/user slots | selected preset index and patch load | Not yet exercised |
| Parameter editing | EDIT, SEL, ENV, LFO, GLO, FX, K1–K4 | page and parameter values; queued DSP state | Not yet exercised |
| Sequencer | SEQ, SEL, REC, PLAY, encoder edits | UI mode, BPM, step state, gate/play state | Not yet exercised |
| Arpeggiator | ARP, REC/latch, keyboard and MIDI notes | held-note ordering, gate and step progression | Not yet exercised |
| MIDI ingress/ownership | USB/BLE Note On/Off, CC, All Notes Off, reconnect | source-scoped ownership and parameter updates | Not yet exercised |
| User patch persistence | USER slots, SAVE, reload | complete DSP + seq/arp/960/FX round trip | Not yet exercised |
| Basic audio | local key press/release | finite, non-zero output and release tail | Passed in WASM Node smoke |
| Display/input | app boot, key and OCT+ | nonblank 240×240 LCD and control events | Passed in browser smoke |

## Important distinction

The current WASM smoke tests prove that the WASM app boots, renders and produces audio, and that the browser emulator accepts the tested key/button events. They do **not** yet prove that the browser test can inject all host-fixture operations (encoder detents, MIDI source/port events, BLE link transitions, and persistent-store faults).

Do not report host-fixture coverage as WASM coverage. The host simulator's `basic.txt` remains native-host evidence until an equivalent browser-emulator injection path is demonstrated and the same scenario assertions pass there.

## Next implementation gate

1. Inspect the exact pinned fm1-base browser emulator's supported input/test interface and record its API/DOM contract.
2. Add a browser scenario adapter only for operations the emulator genuinely exposes. Avoid synthetic direct writes to M55 internal state; inputs must traverse the same platform boundary used by the app.
3. Start with deterministic scenarios shared by host and browser: preset encoder step, EDIT + K1 parameter change, and SEQ/PLAY state transition.
4. Add MIDI ingress and persistence only if the browser platform shim exposes faithful MIDI and storage injection. Otherwise retain those as host-only gates and state the limitation.
5. For each shared scenario, compare discrete state and framebuffer output; compare audio using deterministic render windows and explicit tolerances, not exact byte equality unless the runtime is deterministic.

## Evidence classification

- **WASM-proven:** only the existing WASM build, Node runtime smoke, and browser key/button smoke on code HEAD `60f39ee6b386afc2fd96f53111cfce7d35bd2124`.
- **Native-host-proven:** scenarios in `firmware/app/tests/basic.txt` when run by the pinned host simulator; this is a separate platform result.
- **Not yet proven:** cross-runtime scenario parity, PI32v2 timing/RAM, physical FM-1 behavior, physical MIDI/BLE, and audio parity.

No firmware was flashed. No product branch or PR #150 was changed. No merge was performed.
