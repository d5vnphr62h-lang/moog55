# M55 Pocket WebPlayer

A standalone, System 55-inspired modular synthesizer WebPlayer with an FM-1-style control surface, 27 musical keys, patch library, arpeggiator and two independent sequencer modes. The WebPlayer is an independent instrument and is not required to be an exact copy of the FM-1 firmware.

- **Launch:** open `dist/m55-pocket.html`, or host `web/` over HTTPS as an installable PWA. Tap to start audio. The interface adapts its orientation for phone screens.
- **Main controls:** HOME shows the patch diagram and four macros. EDIT cycles through modules and their parameter pages. ENV/LFO/FX/GLO open focused parameter pages. ARP opens the arpeggiator. SEQ selects PATTERN or Moog 960 mode. PLAY starts/stops the active sequencer. REC records pattern steps from the keyboard. SEL opens the connection list. ALGORITHM selects a cable in the list. PRESETS changes patches; SAVE stores a user patch in this browser.
- **Patch editing:** open **CABINET / PATCH** to connect DSP-mapped output and input jacks on the source-backed System 55 cabinet view. Use **MATRIX VIEW** for a source-by-destination overview. Only signal-compatible, DSP-supported routes can be added. The Cabinet View also provides **EDIT MODULE** shortcuts into the existing parameter pages for active modules. Existing default signal paths are preserved.
- **Preset bank:** 32 factory patches plus a separate RAM-only INIT patch. Eight local user slots are available in the browser. The 18 added patches retain their source provenance and follow the original 14 without renumbering them. WebPlayer-only patch JSON is stored under `patches/webplayer/` so it does not alter the firmware generator's source set.
- **Sequencers:** PATTERN SEQ provides 16 patterns. Moog 960 is an independent instrument-level mode with its own stage and row controls.
- **FM-1 / MIDI:** use the FM-1 / MIDI controls with a browser runtime that supports Web MIDI, such as Chrome on Android or desktop, via USB-C or paired Bluetooth MIDI. On iPhone/iPad, actual `navigator.requestMIDIAccess` availability determines support; do not infer it from the browser name or user-agent. See `docs/FM1_VS_M55_MAPPING.md` and `docs/FM1_MIDI_TWOWAY_BLE.md`.
- **Tests:** run `sh tests/run_all.sh` for C regressions, JS/C parity, MIDI key coverage, patch-library validation, patch-cable effects, transport and editor tests.
- **Project direction:** `ROADMAP.md`, `FEEDBACK_AAN_ALLE_AIS.md`. The C engine in `engine-c/` is the firmware direction; `dsp-c/` remains the unchanged v0.3.1 reference.
- **Handover:** see `HANDOVER.md` and `feedback/`.

## Patch editor notes

See [WebPlayer Patch Editor](docs/WEBPLAYER_PATCH_EDITOR.md) for Cabinet View and Matrix View operation, compatibility rules and current limitations.

**Validation status:** CI host tests do not establish physical FM-1, USB/BLE, iOS Safari or Android-device compatibility. Those require separate manual tests on the target hardware and browsers.


## FM-1 / RemoteFM1 interoperability audit

See [M55 RemoteFM1 / FM-1 Controller Interoperability Audit](docs/REMOTEFM1_M55_CONTROLLER_INTEROP_AUDIT_2026-12-31.md) for the existing controller work, RemoteFM1 integration boundaries, AUv3 implications and outstanding acceptance gates. This is a documentation record; it does not change firmware or authorize a merge or flash.
