# RemoteFM1 Panel Adapter — Source and Licence Audit

**Status:** source-inspected; no physical-device test performed here.  
**Upstream RemoteFM1 commit:** 3c11686e7ec671e5f39c6c30eeddf458767f0705  
**Upstream RemoteFM1 iOS commit:** bb83b0aa9cee44ab6167ea6430046566e2a5a3aa  
**Upstream FM1VST commit:** b76c291adecb616d6e66bad3b4e080fc0e947db2  
**M55 main commit inspected:** 6599fbe2ca55b19b6f9aac30f1c9566a55d63430

## 1. Confirmed panel message map

The authoritative constants are in RemoteFM1's MPL-2.0 file proto/rfm1.h (blob 0f03523fdc08353df4eec010f5e1372b6d7cfcf9). The emitting implementation is firmware/src/rfm_app.c (blob 708ac93e14d399025dc96235f69e58aeec3b0caa). The portable host decoder is host/src/panel.c (blob b0ac16da2adc12574b94d8cb1b7a0d07c32bfd31) with API host/include/rfm/panel.h (blob 673b1ea93eeac0fee10f582052ce0168ebb97b20).

| Control | MIDI / protocol | Notes |
|---|---|---|
| 27 keys | Note On/Off, MIDI channel 16, notes 53–79 | F3–G5; velocity can be enabled by TOUCH |
| 14 buttons | Note On/Off, MIDI channel 15, note IDs 0–13 | Distinct from the 27-key note channel |
| 7 encoders | CC16–22, MIDI channel 15 | Relative detents: value = 64 + signed detent; emitted in chunks no larger than 63 |
| MASTER | CC7 then CC39, MIDI channel 15 | 14-bit pair representing a 10-bit panel ADC value |
| Key pressure | Polyphonic aftertouch, MIDI channel 16, notes 53–79 | Optional TOUCH capability; pressure 0–127 |
| Full panel snapshot | RemoteFM1 SysEx command PANEL_R (0x53) | Key/button bitmaps, absolute encoder counters, MASTER, battery, session flags and optional host owner |

Important correction: MIDI status bytes use zero-based channel numbers in C. RFM_MIDI_KEY_CH = 15 means MIDI channel 16; RFM_MIDI_BTN_CH = 14 means MIDI channel 15. Encoder and MASTER CCs are strictly on MIDI channel 15. The existing M55 decoder previously accepted those CCs on channels 1, 15 and 16 (and MASTER on any channel); draft PR #75 narrows this to upstream channel 15 and adds negative tests.

## 2. State reconciliation is more important than MIDI alone

RemoteFM1 sends panel events as ordinary MIDI on the session's MIDI port. It also provides PANEL_R snapshots. firmware/src/rfm_app.c emits a panel snapshot every 500 ms and in response to PANEL_REQ / TOUCH changes. The snapshot includes:
- held-key and held-button bitmaps;
- seven absolute encoder counters;
- MASTER ADC value 0..1023;
- battery and session/touch flags;
- optional host/session owner identity.

host/src/panel.c reconciles snapshots against recent MIDI events using a settle window. This handles transport reordering, missed events and the fact that MASTER MIDI messages intentionally use a dead band of two counts. A robust M55 adapter should reuse this state-convergence design rather than relying only on relative CC detents.

Recommended M55 event translation:
- key/button edges → KEY_DOWN/UP and BUTTON_DOWN/UP with source and timestamp;
- encoder CC → ENCODER_DELTA;
- PANEL_R encoder counters → ENCODER_RESYNC (difference from last counter; first snapshot establishes baseline);
- MASTER CC pair and PANEL_R → MASTER_ABSOLUTE with snapshot authority;
- poly aftertouch → KEY_PRESSURE when TOUCH is negotiated;
- PANEL_R ownership change → invalidate stale control session and release owned notes before accepting the new host.

PANEL_R feedback is not a musical MIDI event. Never feed it into the synth's note path.

## 3. Transport and display constraints

RemoteFM1 protocol v2 (docs/PROTOCOL.md, GPL-3.0-only) documents:
- SysEx framing over USB-MIDI and BLE-MIDI;
- a vendor-specific USB bulk transport for larger screen frames;
- BLE-MIDI as adequate for HELLO/session/panel events/LEDs and still or slowly changing screens, not fast animation;
- screen-frame pacing and ACK requirements over BLE;
- one active session/host at a time.

The portable protocol constants and portable host panel/session/screen/codec library are MPL-2.0. The richer protocol document and several tools/host backends are GPL-3.0-only. Use actual SPDX headers and LICENSING.md for each file; do not treat the repository as one licence.

For M55:
- first implement the panel event and PANEL_R state path over USB-MIDI or BLE-MIDI;
- then add LED feedback;
- only then add screen tiles, with ACK/pacing and coalescing;
- prefer USB vendor bulk for high-throughput screen updates when platform and permissions allow it;
- on BLE, send the screen only when it changes and rate-limit it; do not try to stream a continuously animated M55 LCD.

RemoteFM1 0.3.6 also defines BLE audio mode: mono IMA ADPCM at 44.1 kHz divided by 2–4 (22.05, 14.7 or 11.025 kHz), with a 40–250 ms playback buffer. The protocol says this mode disables screen tiles while active. This is a possible experimental way to get host audio through the FM-1 speaker, but it is not equivalent to class-compliant USB audio and is unlikely to be the preferred low-latency synth path. Test separately; do not enable by default.

## 4. File-level licence findings

RemoteFM1's current LICENSING.md (blob 4b45457005f382f4c7bac5a11a7fb0ae9450de22) explicitly states:

| Component | Licence | Integration implication |
|---|---|---|
| proto/rfm1.h | MPL-2.0 | Protocol constants may be reused with notices and MPL file obligations |
| firmware/src/rfm_app.c and other current firmware files | MPL-2.0 | Firmware panel behavior is not automatically GPL |
| host/src/panel.c, host/include/rfm/panel.h | MPL-2.0 | Strong candidate for reuse or close adapter reference |
| Portable host/src/{codec,session,panel,screen,tiles_ref,fake}.c and host/include/rfm/* | MPL-2.0 | File-level notices and source obligations apply |
| docs/PROTOCOL.md, host/src/macos/, web/remote/, most tools/tests/docs | GPL-3.0-only | Avoid copying into a non-GPL component without a deliberate licence decision |
| RemoteFM1 iOS app / AUv3 source (RemoteFM1IOS LICENSE) | GPL-3.0 | The existing iOS app/extension is a GPL component |
| FM1VST core-api/fm1core.h | GPL-3.0-only | RFM1 core ABI implementation dependency |
| FM1VST core-glue/common/rfm1_shim.c | GPL-3.0-only | Compiled into .rfm1 module by FM1VST's RFM1 CMake glue |

RemoteFM1's tools/rfm1/README.md describes its FIZZ .rfm1 package licence expression as MPL-2.0 AND GPL-3.0-only AND MIT AND FTL AND OFL-1.1, because the package combines the MPL FIZZ core with FM1VST GPL core glue/API and other dependencies. This is a real warning for M55 distribution.

**Important distinction:** reusing the MPL-2.0 RemoteFM1 panel protocol/portable host decoder does not, by itself, require adopting the GPL RemoteFM1 iOS AUv3 app or FM1VST .rfm1 shim. Conversely, building an M55 .rfm1 for the existing RemoteFM1 AUv3 currently appears to involve the GPL FM1VST ABI/shim chain. That route needs a deliberate project licence decision and full dependency audit. Do not copy GPL files into the M55 source tree by assumption.

The M55 repository's distribution licence must be confirmed from its own source headers and release policy before selecting a packaging route; no root LICENSE file was present at the inspected main commit.

## 5. Existing M55 implementation gap

At M55 main commit 6599fbe2ca55b19b6f9aac30f1c9566a55d63430:
- web/fm1link.js decodes RemoteFM1 keys, buttons, encoder CCs and MASTER in an opt-in profile.
- MIDI learn supports observed stock-V16 CC/note messages.
- It does not implement RemoteFM1 HELLO/session SysEx, PANEL_R snapshots/reconciliation, TOUCH negotiation, LEDS SysEx or TILES screen updates.
- Therefore current RemoteFM1 support is a basic MIDI-message decoder, not a complete RemoteFM1 host.
- The current web transport does not establish a native iOS CoreMIDI bridge.
- No real-device test has confirmed the M55 decoder or RemoteFM1 screen/LED behavior on the owner's FM-1.

## 6. Recommended implementation order

1. **Conformance:** keep the MIDI map exact (PR #75), add tests for all seven encoders, MASTER channel and all 14 buttons.
2. **Portable panel adapter:** add a small adapter module for MIDI events + PANEL_R reconciliation, using only MPL-2.0 RemoteFM1 files if reuse is chosen. Keep USB/BLE I/O outside the DSP thread.
3. **Transport session:** implement HELLO → SESSION → PANEL_REQ, keepalive, ACK handling and disconnect cleanup.
4. **LED feedback:** send LEDS snapshots from accepted M55 state; never echo incoming panel events back as fresh events.
5. **Screen feedback:** implement TILES with ACK pacing, BLE rate limits and latest-frame coalescing.
6. **iOS/AUv3:** separately decide whether the GPL RemoteFM1 iOS host and FM1VST .rfm1 shim are acceptable for the intended distribution. Do not make this a prerequisite for native M55 firmware or desktop/Android webplayer control.

No DSP engine changes are needed for steps 1–5. The work belongs in the transport/control adapter.


## 7. RemoteFM1 iOS / AUv3: exact host boundary

RemoteFM1IOS README and PLAN at commit bb83b0aa9cee44ab6167ea6430046566e2a5a3aa describe a native Swift app plus AUv3 instrument. The AU already has:
- host MIDI input to the core;
- core MIDI output back to the AU host;
- firmware flash/state stored in AU fullState;
- per-instance settings for Keys from MIDI and Use learned knobs;
- MIDI learn for seven encoders, MASTER and fourteen buttons;
- host clock/transport conversion and sample-time-stamped MIDI output;
- one shared physical FM-1 session managed through a lease between app and AU instances.

This is more than a generic .rfm1 loader: the AU has its own MIDI-to-panel/parameter mapping and can expose core audio as an instrument. It is a credible host candidate for M55 if the core ABI and licensing are accepted.

However, the current plan explicitly marks the real GarageBand/AUM host path as untested. In PLAN.md section 5:
- CoreMIDI from inside an AUv3 extension is not confirmed by Apple's documentation;
- fallback A is the standalone RemoteFM1 app as a bridge through an App Group shared-memory ring;
- fallback B is host MIDI routing from AU MIDI out to FM-1 and FM-1 back to AU MIDI in; the plan says this works in AUM, not GarageBand;
- simulator MIDI endpoints are absent, so whether the extension can see the FM-1 and run a real panel session still needs device validation.

The plan's M2/M4 host MIDI/render tests are simulator or Mac tests. It explicitly leaves real host timing, MIDI output routing and project save/restore in GarageBand for device/host validation. Its top-level status reports iPhone tests for RemoteFM1 Bluetooth, imported .rfm1 cores and USB audio through the FM-1 after render-ahead, but not a real GarageBand/AUM host test. Do not merge these distinct test claims.

**Practical consequence for our design:** the most promising GarageBand route is:
1. FM-1 running RemoteFM1 firmware, connected to the RemoteFM1 iOS app/AU panel session;
2. M55 engine packaged as a compatible core for that host;
3. GarageBand hosts the RemoteFM1 AUv3 and supplies MIDI/transport, with audio returned to its instrument track;
4. if the AU extension cannot own the CoreMIDI panel link on device, the standalone RemoteFM1 app must act as the bridge, with its shared-state/lease mechanism;
5. validate this exact arrangement on the user's iPhone and GarageBand, including project restore and concurrent audio routing.

The AU's MIDI learn may provide an additional route for mapping incoming MIDI to the core's encoders/buttons, but it does not prove that GarageBand routes the physical FM-1's external MIDI into that AU instance. That needs a real host test.

## 8. Alternative if GPL AUv3 is not acceptable

The RemoteFM1 panel transport can be reused separately from its GPL iOS host. The MPL-2.0 portable panel/session/codec code is a candidate for:
- a native iOS CoreMIDI bridge for the existing M55 webplayer;
- a future M55-specific iOS app;
- a native M55 AUv3 wrapper, with RemoteFM1 panel session in an app/bridge process.

This avoids making the GPL RemoteFM1 AUv3 a mandatory part of the distributed M55 product, but requires building and validating our own iOS host/AUv3 and its inter-process bridge. It is a fallback architecture, not the fastest first milestone.
