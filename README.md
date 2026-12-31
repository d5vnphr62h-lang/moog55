# M55 Pocket WebPlayer

The primary product goal of this repository is the M55 firmware for the FM-1. The WebPlayer is a browser-based test and emulation environment for exercising the patch model, DSP behavior, controls and sequencer workflows before and alongside firmware validation. It is not the product source of truth; firmware contracts and canonical patch data take precedence.

- **Launch:** open `dist/m55-pocket.html`, or host `web/` over HTTPS as an installable PWA. Tap to start audio. The interface adapts its orientation for phone screens.
- **Main controls:** HOME shows the patch diagram and four macros. EDIT cycles through modules and their parameter pages. ENV/LFO/FX/GLO open focused parameter pages. ARP opens the arpeggiator. SEQ selects PATTERN or Moog 960 mode. PLAY starts/stops the active sequencer. REC records pattern steps from the keyboard. SEL opens the connection list. ALGORITHM selects a cable in the list. PRESETS changes patches; SAVE stores a user patch in this browser.
- **Patch editing:** open **CABINET / PATCH** to connect DSP-mapped output and input jacks on the source-backed System 55 cabinet view. Use **MATRIX VIEW** for a source-by-destination overview. Only signal-compatible, DSP-supported routes can be added. The Cabinet View also provides **EDIT MODULE** shortcuts into the existing parameter pages for active modules. Existing default signal paths are preserved.
- **Preset bank:** 32 factory patches plus a separate RAM-only INIT patch. Eight local user slots are available in the browser. The 18 added patches retain their source provenance and follow the original 14 without renumbering them. The generator reads the canonical `patches/*.json` bank. The WebPlayer may show the approved long display aliases `RAINGLASS GUITAR` and `SOLAR BRASS`; engine-facing names remain `RAINGLASS GTR` and `CHARIOTS FIRE`. These are presentation aliases only and do not create a second patch bank.
- **Sequencers:** PATTERN SEQ provides 16 patterns. Moog 960 is an independent instrument-level mode with its own stage and row controls.
- **FM-1 / MIDI:** use the FM-1 / MIDI controls with a browser runtime that supports Web MIDI, such as Chrome on Android or desktop, via USB-C or paired Bluetooth MIDI. On iPhone/iPad, actual `navigator.requestMIDIAccess` availability determines support; do not infer it from the browser name or user-agent. See `docs/FM1_VS_M55_MAPPING.md` and `docs/FM1_MIDI_TWOWAY_BLE.md`.
- **Tests:** run `sh tests/run_all.sh` for C regressions, JS/C parity, MIDI key coverage, patch-library validation, patch-cable effects, transport and editor tests.
- **Project direction:** FM-1 firmware is the primary product and source of truth. The WebPlayer is a test/emulation layer; it must not define or silently diverge from firmware contracts. See `ROADMAP.md` and `FEEDBACK_AAN_ALLE_AIS.md`.
- **Handover:** see `HANDOVER.md` and `feedback/`.

## Patch editor notes

See [WebPlayer Patch Editor](docs/WEBPLAYER_PATCH_EDITOR.md) for Cabinet View and Matrix View operation, compatibility rules and current limitations.

**Validation status:** CI host tests do not establish physical FM-1, USB/BLE, iOS Safari or Android-device compatibility. Those require separate manual tests on the target hardware and browsers.
