# Report: FM-1 Meta-Analysis (V16, Manual, Community) Checked Against Moog 55
Date: 2026-12-22 · Author: Claude · Repository compared: `main` (shallow fetch from that day)

Evidence: 🔵 = read (repository or webpage search snippet, not the complete page). Nothing was built or tested on hardware.

## Adopt
| Item | Note |
|---|---|
| Fixed routing matrix, no heap allocation in the audio callback, static structs | Fits `engine-c/` |
| One C core, host-first with -Werror/ASan/UBSan | Already underway |
| One parameter table (ID, CC, range, curve) for firmware and web | Still to be created |
| V16: effects on CC70–93, CC7 = master volume, holding PLAY/STOP = panic | 🔵 confirmed by multiple sources and `docs/REFERENCES.md`. Applies to **stock** firmware, not automatically to our own M55 firmware |

## Correct or supplement
1. **The web player is not WebAssembly.** `web/m55-worklet.js` is a JavaScript port running in an AudioWorklet. Building WASM from the same C source is a proposal (roadmap P2), not the current implementation.
2. **Two-way MIDI with stock V16 has not been demonstrated.** `docs/FM1_MIDI_TWOWAY_BLE.md`: the manual does not document encoder/button transmission. The owner received no useful return traffic over Bluetooth. SRC_HW tagging helps only with our own firmware.
3. **Flash safety is described too weakly.** A voice backup is not a firmware backup. 🔵 The m-bootloader README says the stock bootloader starts firmware without validation. 🔵 The MvaveFM1Unbricker README says newer devices use another flash chip (0xB36014) and can become stuck; V16 extends to 0xA8FFF, beyond the range written by ordinary restore (0x4000–0x92FFF). Therefore, before any flash: identify the flash chip, make a complete flash dump and prepare a recovery route using a USB cable.
4. **No license has been added.** `fm1_open` is GPL-3.0 and the SDK engine has separate terms (`docs/FIRMWARE_FEASIBILITY.md`).
5. **Audio format is missing.** SDK: 44.1 kHz, blocks of 128 frames, float is allowed.
6. **CPU is the real risk.** Host: 14.6–18.7% of one x86 core at 8 voices (repository measurement). This says nothing reliable about the AC791N. Measure in fm1-emu before making polyphony design decisions.
7. **Not verified:** V15 CC1 = filter type, ratchets 1–4, GarageBand behavior, 15–30 ms throttling (a design choice, not a measurement).

## Outdated information in our repository
`docs/FIRMWARE_ROADMAP.md` still lists 12 voices for the stock engine (V16: 8 parts, 20 voices) and does not include the newer recovery tools or flash-chip variant.

## Sequence
1. Make the parameter table the single source of truth (web + C).
2. Run `engine-c` at 44.1 kHz / 128 frames, replace libm, preserve parity.
3. Build WASM and run it in fm1-emu with CPU measurement.
4. Only then proceed to hardware, on a device with a known flash chip and a working recovery route.

## Sources
- https://thesynthsource.com/fm-1-midi-guide/
- https://synthanatomy.com/2026/10/m-vave-fm-1-a-budget-friendly-dx-7-style-desktop-fm-polysynth.html
- https://github.com/jvitkauskas/m-bootloader
- https://github.com/Quixotic7/MvaveFM1Unbricker
