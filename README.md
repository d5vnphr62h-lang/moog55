# M55 Pocket v0.7

**The primary goal of the M55 project is to develop synthesizer firmware for the M-VAVE FM-1.** The webplayer in this repository is a test and development project: it provides a browser-based environment for experimenting with the synthesizer architecture, patching, controls, audio behaviour, and MIDI communication. It is not the primary product or the source of truth for the firmware.

The longer-term goals are to:
- Build a webplayer that emulates the behaviour and interface of the FM-1 firmware, using the firmware as its reference.
- Integrate the FM-1 firmware with DAWs and music applications, including GarageBand on iOS.

## Webplayer test environment

The current webplayer includes an **FM-1-style control panel** (27 piano keys, 240×240 display), 13 patches with patch-cable routing, an arpeggiator, and a sequencer. These features support development and testing; their presence in the webplayer does not by itself establish that the corresponding functionality is implemented or validated in FM-1 firmware.

- **Getting started:** Open `dist/m55-pocket.html` (or serve `web/` over HTTPS as a PWA), then tap to start audio. Rotate the phone: portrait orientation is rotated automatically.
- **Quick controls:** HOME = patch diagram + 4 macros · EDIT + SELECT = choose a module · ENV/LFO/FX/GLO = pages · ARP: button 4 on page 1 = on/off · SEQ: SELECT chooses a step, button 1 = note · PLAY/STOP = sequencer · REC = step recording from the keys · SEL = list of all cables · ALGORITHM = select a cable · PRESETS = patch · SAVE = save in this browser. Full table: `docs/FM1_VS_M55_MAPPING.md`.
- **Connect a physical FM-1:** Use the *FM-1 / MIDI* button (a browser runtime with Web MIDI, such as Chrome on Android or desktop; USB-C or paired Bluetooth MIDI). On iPhone/iPad, availability is determined by `navigator.requestMIDIAccess`; do not rely on the browser name or user-agent alone. See `docs/FM1_VS_M55_MAPPING.md` and `docs/FM1_MIDI_TWOWAY_BLE.md`.
- **Sequencers:** PATTERN SEQ (FM-1 style, 16 patterns) and Moog 960 mode (SEQ button; page 3 switches the type).

## Patch development and hardware acceptance

The repository includes a repeatable, host-only M55 patch preflight and a separate manual FM-1 acceptance procedure. Start with [M55 Patch Development, Preflight and Hardware Acceptance](docs/M55_PATCH_DEVELOPMENT_AND_ACCEPTANCE.md), run `sh tools/m55_patch_preflight.sh`, and complete the [FM-1 Hardware Acceptance Checklist](docs/M55_PATCH_HARDWARE_ACCEPTANCE_CHECKLIST.md) before claiming hardware acceptance. Host tests do not certify physical device behaviour.

## Development and validation

- **Tests:** `sh tests/run_all.sh` (C regression, JS↔C parity, all 27 MIDI keys, one-VCO/EG/VCF/VCA slice including CV cable insertion/removal, patch library, transport, headless UI).
- **Roadmap and guidelines for all AI contributors:** `ROADMAP.md`, `FEEDBACK_AAN_ALLE_AIS.md`.
- **Firmware-oriented C engine:** `engine-c/` contains the v2 engine work, including fixes, filter calibration, a band-limited VCO, and parity work with the JavaScript reference. `dsp-c/` remains the unchanged v0.3.1 reference.
- **Handover:** `HANDOVER.md` and `feedback/`.

**Validation status:** Host tests and headless Chromium run through CI. For manual FM-1 tests, the owner uses stock V16 or RemoteFM1 custom firmware, depending on the selected profile. FM1 Open V14 is not a test target. CI results do not prove physical USB/BLE or iOS browser compatibility. Webplayer test results must not be presented as proof of firmware functionality or hardware validation.


## Control Room communication

This repository is a **project** coordinated by the private [Moog Control Room](https://github.com/d5vnphr62h-lang/control-room). The workstreams within this project are treated as **workshops**.

All material workshop handoffs, status reports, audit results, blockers, and owner-decision requests must be posted directly to the [Control Room central intake and decision log — issue #2](https://github.com/d5vnphr62h-lang/control-room/issues/2). Include this project's PR/issue URL and exact evidence (branch, full HEAD SHA, tested SHA, CI run/job URLs, result, and remaining gaps). Do not send new reports to the archived [moog55 issue #245](https://github.com/d5vnphr62h-lang/moog55/issues/245).

Keep technical code discussion and review comments in this project's PRs/issues when needed, but mirror each material handoff to central issue #2. The Control Room will respond in the relevant project workshop when a technical reply is required and record the disposition centrally. See the [Project Communication Protocol](https://github.com/d5vnphr62h-lang/control-room/blob/main/docs/PROJECT_COMMUNICATION_PROTOCOL.md).
