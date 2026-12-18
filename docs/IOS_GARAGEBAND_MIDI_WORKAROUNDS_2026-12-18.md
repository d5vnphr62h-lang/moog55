# iOS MIDI and GarageBand routing — research addendum

**Date:** 18 December 2026  
**Status:** owner-supplied research leads; independent primary-source verification pending.

## Executive finding

No firmware in the FM-1 community ecosystem has yet been shown to solve the complete GarageBand-for-iOS workflow. Firmware, firmware managers, MIDI routers, AUv3 instruments and DAW hosts solve different parts of the chain. A working two-way control/audio path must be demonstrated on the actual iPhone + FM-1 + GarageBand combination.

GarageBand for iOS is the mandatory primary DAW acceptance environment for M55 Pocket. AUM or another host may be used to isolate a routing issue, but success there is not GarageBand acceptance.

## Newly identified iOS tools

These descriptions are from the project owner's research notes on 18 Dec 2026. Verify current App Store/TestFlight listings, versions, publisher identity, source repositories, licences and actual feature claims before treating them as established facts.

| Tool | Reported role | M55 Pocket use | Boundary |
|---|---|---|---|
| RemoteFM1 | AUv3 + standalone iOS app; listing reportedly names GarageBand, Logic Pro, AUM and Koala | Reference for AUv3 host MIDI, sync, panel control and audio routing | Does not prove GarageBand MIDI-out to physical FM-1; GPL-3.0-only code boundary must be respected |
| FM-1 Hub | iOS firmware backup / restore / USB flash manager; source reportedly GPL-3.0 | Potential backup and recovery tool before any firmware experiment | Firmware manager, not an AUv3 or GarageBand bridge; no code integration |
| FM-SWITCH | TestFlight/macOS firmware switcher, reportedly supports a broad firmware catalog and recovery workarounds | Potentially useful to compare firmware builds and restore stock | Verify exact supported builds and recovery method; no code integration |
| FM-1 Manager | Unofficial iOS beta for USB firmware/modules | Possible alternative flashing workflow to evaluate | Verify provenance, licence and recovery; not a MIDI/audio bridge |
| AR MIDI Patchbox | External MIDI patchbay/monitor for USB, BLE-MIDI, virtual/network ports, filters and Panic | Isolated diagnostic/router layer for MIDI ownership, CC, channel mapping, echo and stuck-note tests | Not an AUv3 sound source; not a substitute for M55's own bridge contract or GarageBand acceptance |

## GarageBand routing hypotheses

Owner-supplied forum observations suggest GarageBand iOS can receive FM-1 MIDI but may not provide a configurable MIDI-output matrix for returning MIDI to external hardware. This remains a hypothesis until validated against current Apple documentation and a physical test on the target iPhone and GarageBand version.

Keep these questions separate:

1. Can the FM-1 send MIDI Note On/Off into GarageBand?
2. Can GarageBand send MIDI events to an external FM-1 MIDI endpoint?
3. Can an AUv3 instrument receive host MIDI events?
4. Can an AUv3 extension send MIDI back to physical hardware, or does that require a standalone app / CoreMIDI bridge?
5. Can GarageBand record the FM-1's USB audio input?
6. Can AUv3 audio be returned through USB audio to the FM-1 speaker?
7. Can USB-MIDI and USB audio run simultaneously on the iPhone with the required adapter/power arrangement?
8. Can BLE-MIDI remain connected while GarageBand owns audio, without duplicate events or stuck notes?

Do not infer one answer from another. USB-MIDI, BLE-MIDI, TRS-MIDI, USB audio in/out and BLE audio are separate transports.

## Least-invasive diagnostic sequence

1. Back up the current FM-1 state and verify a recovery route to stock V16 before flashing any firmware. Record the exact hardware revision and recovery tool.
2. With the existing firmware, test one MIDI transport at a time (USB-C, then BLE-MIDI). Confirm each played note enters GarageBand exactly once; record Note Off behaviour and any echo.
3. Separately test MIDI routing/monitoring outside GarageBand using AR MIDI Patchbox or another independent monitor. Verify channel/CC, Note Off, CC 123 / Panic and loop prevention. This isolates the physical MIDI transport from GarageBand's host limitations.
4. Test USB audio separately: FM-1 to iPhone recording, then iPhone/host audio back to FM-1 if supported. Do not combine this test with MIDI until each direction works alone.
5. Test the actual M55 firmware only after target package, backup and recovery gates. Capture logs for each transport and each direction.

## Architecture decisions for M55 Pocket

- Keep a firmware-independent normalized MIDI event model. Do not hard-code Felucca, Fune, CTL-1, RemoteFM1 or community-firmware message assumptions into the M55 DSP core.
- Keep transport adapters separate: USB-MIDI, BLE-MIDI, TRS-MIDI and any app bridge.
- Keep MIDI event transport separate from panel state synchronization. A panel lease, PANEL_R reconciliation and RESYNC generation counter are not substitutes for MIDI Note On/Off.
- Keep AUv3 host MIDI, CoreMIDI physical-device access, App Group IPC and USB audio as separate interfaces with explicit ownership and failure handling.
- An external patchbay may be used as a test tool, never as a required runtime dependency of M55 Pocket.
- Prevent MIDI feedback loops by explicit route direction, source-port identity and channel filtering. Never route a port back to itself.
- Prioritize Note Off, STOP and PANIC over lower-priority panel telemetry if a bounded queue fills.

## Felucca / Fune terminology and licence notes

Correct names: **Felucca** and **Fune**. “Fenucci” and “Fader” are unverified names in the supplied search record.

Owner-supplied file-level licence summary to verify before any implementation reuse:

- Felucca full firmware: GPL-3.0-only.
- Felucca-Engines: MIT.
- felucca-bsp: MPL-2.0.
- Sample pack / wave generator: CC0 1.0.
- Selected ported DSP files: MIT or Apache-2.0.

Owner-supplied transport finding: Felucca's GPL firmware reportedly supports USB audio and USB/TRS MIDI input but no BLE-MIDI due to closed vendor-library concerns. Fune's current MIDI stack and iOS/GarageBand behaviour remain unconfirmed. CTL-1 and other fm1-base builds may illustrate modular separation, but do not prove Fune or M55 compatibility.

No GPL-3.0-only implementation code from Felucca, FM-1 Hub, RemoteFM1IOS, FM1VST or FM1 Open is to be copied into the M55 core without an explicit project licensing decision. Check actual SPDX headers and LICENSING.md per file; this document is a technical provenance note, not legal advice.

## Acceptance matrix

| Path | Current status | Evidence required |
|---|---|---|
| FM-1 USB-MIDI → GarageBand MIDI input | Not yet physically verified for M55 firmware | iPhone + FM-1 + GarageBand log; one event per key press/release |
| FM-1 BLE-MIDI → GarageBand MIDI input | Not yet physically verified for M55 firmware | Same, BLE only |
| GarageBand MIDI output → FM-1 | Unknown / likely host-routing limitation | Current GarageBand version test and physical endpoint log |
| AUv3 host MIDI → M55 AUv3 instrument | Architecture planned; no physical acceptance evidence | GarageBand AUv3 test and MIDI event log |
| M55 AUv3 / bridge → FM-1 panel or MIDI output | Not verified | Real iPhone CoreMIDI / App Group / endpoint test |
| FM-1 USB audio → GarageBand recording | Not yet physically verified | Audio device enumeration and recorded audio |
| GarageBand/AUv3 audio → FM-1 speaker | Not yet physically verified | Actual USB audio return and audible FM-1 output |
| Simultaneous USB-MIDI + USB audio | Unknown | Physical iPhone test with exact adapter and power arrangement |

## Next best physical test

Before flashing, use the existing FM-1 firmware and one USB-C transport to test: (a) FM-1 keys into a GarageBand MIDI track, and (b) FM-1 USB audio into a GarageBand audio recording path. Keep MIDI and audio tests separate, record iOS/GarageBand versions, adapter/power topology and whether MIDI feedback to the FM-1 is available. This determines whether the immediate blocker is host MIDI routing, audio enumeration or hardware transport.
