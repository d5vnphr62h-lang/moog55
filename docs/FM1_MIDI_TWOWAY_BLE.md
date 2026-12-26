# Physical FM-1 ↔ M55 Pocket: USB-C and BLE-MIDI transport

**Status date:** 2026-12-19  
**Implementation status:** merged into `main` through PRs #42 and #38  
**Scope:** browser-side MIDI transport for the existing M55 Pocket player. No firmware flashing, no RemoteFM1 SysEx implementation and no hardware claims.

## 1. Findings: three separate firmware/protocol families

### A. M-VAVE stock firmware (owner reports V16)

M-VAVE's product page currently lists stock FM-1 firmware V16 (2026-10-21) and advertises USB Type-C, Bluetooth BLE-MIDI and 3.5 mm MIDI IN as simultaneously available interfaces. The retrieved manufacturer user manual describes USB as a standard USB-MIDI device, BLE-MIDI for iOS/Android/Mac/Windows devices, and lists the MIDI behavior as follows. The PDF copy does not identify a firmware version, so treat these as general FM-1 documentation rather than a V16-specific protocol guarantee:
- receives Note On/Off, Pitch Bend, Control Change and Yamaha DX7 voice-bank SysEx;
- sends Note On/Off with velocity from the physical keyboard, arpeggiator or sequencer, on the configured Note Channel.

The manual does **not** document stock-firmware transmission of encoder turns, MASTER movement or function-button presses as MIDI. This makes the current RemoteFM1 panel-event decoder unsuitable as a presumed stock-V16 map. It remains a hypothesis that stock V16 sends only notes for physical panel activity; confirm by capturing raw MIDI from a real V16 unit before enabling panel-control mappings by default.

The public M-VAVE source repository is a separate **FM1 Open V14** firmware line, not the proprietary stock V16 image. Its README and `app/midi_router.c` document standard MIDI input/output routing, but cannot prove the behavior of stock V16. The stock V16 binary is not treated as source code and has not been reverse-engineered in this task.

### B. RemoteFM1 firmware (separate custom firmware)

The RemoteFM1 protocol is a different, documented control protocol. Its `proto/rfm1.h` defines:
- 27 keys: MIDI channel 16, notes 53–79 (F3–G5);
- 14 buttons: MIDI channel 15, note IDs 0–13;
- seven encoders: channel 15, CC16–22, relative value 64 + detents;
- MASTER: CC7 / CC39, 14-bit;
- optional RemoteFM1 SysEx commands for sessions, LEDs and 240×240 screen tiles.

RemoteFM1 protocol documentation describes SysEx framing over USB-MIDI and BLE-MIDI, plus a vendor-specific USB bulk interface for higher-throughput screen transfers. RemoteFM1 0.2+ advertises Bluetooth MIDI support. These capabilities apply **only when the unit is running a compatible RemoteFM1 firmware build**; they must not be attributed to stock V16.

The repository's existing `FM1LINK.decode()` key/button/encoder map is the RemoteFM1 map and is now available only after explicitly selecting the RemoteFM1 profile. Stock MIDI is the default profile: it treats channel 15/16 notes as ordinary MIDI notes, not as RemoteFM1 buttons or keys. MIDI-learn can map other observed stock-firmware messages, but it cannot create messages the stock firmware does not transmit. Stock MIDI-learn uses a separate `learnMode` that defaults to absolute CC; the RemoteFM1 decoder retains its own `mode` (default rel64). This avoids interpreting a stock absolute encoder as relative merely because the RemoteFM1 profile uses relative detents.

### C. Other third-party firmware

The MIDIMON and MIDI-bridge projects demonstrate that custom FM-1 firmware can expose BLE peripheral and central roles, and in some builds can switch USB between device and host modes. These are third-party firmware capabilities, not proof that stock V16 supports USB-host mode or exposes the same port topology. No code or firmware from those projects is being copied into this repository.

## 2. Transport capability matrix

| Host environment | USB-C class-compliant MIDI | BLE-MIDI | Status for this project |
|---|---|---|---|
| Desktop Chrome / Edge | Web MIDI can enumerate OS MIDI ports | Paired BLE-MIDI ports can be exposed through the OS MIDI stack | Expected route; still needs a real FM-1 test |
| Android Chrome | Web MIDI is supported by Chrome Android | Works only if Android exposes the paired BLE-MIDI device as a MIDI port | Expected route; OS/device test required |
| iPhone/iPad Safari | Web MIDI is not exposed by Safari | Not available through this page | Unsupported in Safari |
| MIDIWeb Browser on iPhone/iPad | Designed to provide WebMIDI access on Apple platforms; actual runtime must expose `navigator.requestMIDIAccess()` | Depends on the app/runtime and OS MIDI device visibility | Candidate host; M55 connection still requires owner test |
| Chrome or another browser on iOS | Do not infer support from the browser brand; check the actual runtime | Same limitation unless that specific browser/runtime exposes MIDI | Runtime capability test required |
| Native iOS app | CoreMIDI can provide USB and BLE-MIDI access to the app | CoreMIDI can provide BLE-MIDI access | Plausible bridge route; not implemented |

The Web MIDI API is a secure-context API and requires user permission. Its port model exposes input and output ports, state changes and device metadata, but does not provide a reliable standardized `USB` versus `BLE` transport field. A name containing “USB” or “BLE” is therefore only a hint, not a transport fact.

### USB-C: host/device roles

The stock FM-1 is documented as appearing to a computer/DAW as a standard USB-MIDI device. In that normal arrangement, the FM-1 is the USB peripheral and the computer/phone is the USB host. USB-C describes the connector, not the host role. A phone additionally needs USB-host/OTG support, a suitable cable/adapter and adequate power. None of those phone/FM-1 combinations has been tested here.

For ordinary notes and CC, class-compliant USB-MIDI through Web MIDI is the correct first route; WebUSB is not required. WebUSB is relevant only if a future RemoteFM1 implementation needs its vendor-specific bulk endpoint. That path is distinct from stock USB-MIDI and must not be enabled without the RemoteFM1 firmware, descriptor checks and explicit permission.

### BLE-MIDI

M-VAVE advertises BLE-MIDI on the stock FM-1 and the manual describes it as a MIDI interface. The standard BLE-MIDI GATT service UUID is `03B80E5A-EDE8-4B33-A751-6CE34EC4C700`; the standard MIDI characteristic UUID is `7772E5DB-3868-4112-A1A9-F2669D106BF3`. These UUIDs identify the BLE-MIDI standard, not a device-specific confirmation that the owner's V16 unit is advertising the service. Pair the device through the operating system first, then verify that the browser's Web MIDI input/output maps actually list it.

### iOS

Safari on iOS does not expose `navigator.requestMIDIAccess()`. The current M55 Pocket page therefore cannot use its Web MIDI adapter in iPhone Safari, regardless of whether the FM-1 is paired. Do not equate audio arriving through the FM-1 speaker or USB audio with MIDI control. MIDIWeb Browser is a separate Apple-platform browser project intended to make WebMIDI sites accessible on iPhone/iPad. M55 Pocket does not assume support from its app name or user-agent: the existing `FM1LINK.connect()` checks `navigator.requestMIDIAccess()` in the actual runtime and only then requests MIDI permission. If the API is present, the existing input/output selection and MIDI routing are reused; if absent, the page displays the MIDIWeb guidance and leaves touch/audio operation available. This integration is feature-detected but has not yet been validated on the owner's iPhone/FM-1 combination.

A robust future iOS route is a small native host using CoreMIDI for USB/BLE-MIDI and a narrow, typed JavaScript bridge into the existing web player (for example, a WKWebView message handler). The web player should keep the same event/control API; the native bridge supplies input events and selected-output send operations. This is a separate app task, not a capability of the present web page.

## 3. Browser-first MIDI adapter — Android and desktop priority

The existing `FM1LINK` decoder and MIDI-learn are retained. Stock MIDI is the default decoder profile; RemoteFM1 decoding is explicit opt-in. The optional key-LED mirror uses the V16 release-note behavior documented in the source list. The browser target order for this release is **Android Chrome first, then desktop Chrome/Edge on Windows and Linux**. Apple compatibility remains in place, but iOS Web MIDI is a later bridge/firmware phase. The adapter now:
- requests Web MIDI only after a user gesture and never requests SysEx permission;
- checks `window.isSecureContext`, runtime `navigator.requestMIDIAccess()` and the document's MIDI Permissions Policy before requesting access; HTTP and `file://` pages receive an explicit HTTPS/secure-context explanation;
- distinguishes denied permission, blocked policy, unsupported API, busy request and other access errors in the diagnostics panel;
- enumerates MIDI input and output ports and refreshes on `MIDIAccess.statechange`;
- auto-selects a single FM-1 port when it is unambiguous, otherwise auto-selects only when exactly one device exists; multiple-device setups remain explicit;
- attaches the decoder only to the selected input; selecting another input detaches the previous one;
- retains selected port IDs across a disconnect and rebinds only if that same port returns; it does not silently switch to another transport;
- routes virtual keyboard and sequencer/arpeggiator Note On/Off to the one selected output when MIDI OUT is enabled (off by default), including generic MIDI outputs and non-FM-1 instruments; disabling it sends CC123 to that selected output;
- includes an independent Note Ch selector matching the FM-1 GLO Note Channel setting;
- allows TEST-NOOT on the selected MIDI output, not just a device whose name contains “FM-1”; Note Off is paired with the same captured output ID;
- keeps key-LED mirroring restricted to a selected FM-1 output and the stock profile;
- labels USB/BLE inferred from a port name as a hint only (for example `USB?` / `BLE?`), because Web MIDI itself does not reliably identify the transport;
- shows browser family, secure-context status, Web MIDI API availability, policy state and port counts in a collapsible diagnostics panel so the virtual keyboard can remain visible.

Selecting only one input prevents duplicate panel events if the same FM-1 is visible over USB and BLE at the same time. Selecting one output prevents accidental double playback and avoids broadcasting test notes to unrelated MIDI instruments. The UI intentionally does not merge USB and BLE input streams. A future failover policy can be added only after the hardware's port identity and reconnect behavior are measured.

### Mainline MIDI route hardening — PR #45 draft

The follow-up implementation is being carried onto a fresh branch based on current `main`; the older PR #44 branch is not being merged as-is because it is stale and its standalone bundle failed the source-rebuild check. The new implementation captures the selected FM-1 output ID and Note Channel for each successful virtual-key Note On and pairs Note Off with that captured route. Sequencer/arpeggiator output keeps a per-pitch queue of successful route captures so a later configuration change cannot redirect a release to a different output. Output changes, Note Channel changes, MIDI OUT disable, selected-output disconnect and reconnect perform scoped cleanup.

The MIDI OUT route and CC123 cleanup now target the one explicitly selected MIDI output, including generic non-FM-1 instruments. FM-1-specific LED mirroring remains restricted to a selected FM-1 output and stock profile. The stock V16 key-LED mirror remains profile-gated and separate from musical note routing. See [FM-1 / M55 event routing contract](FM1_EVENT_ROUTING.md) for the next-stage ownership, echo-prevention, real-time and RESYNC design.

This is host-side browser routing code. The central cross-platform event router, simultaneous USB/BLE output, AUv3 adapter, firmware adapter and physical hardware validation are not implemented by this follow-up.

### Browser deployment and test checklist

- Serve the player from GitHub Pages or another HTTPS origin; opening the standalone HTML as `file://` is suitable for local audio/UI checks but not Web MIDI permission testing.
- On Android, pair BLE-MIDI in Android's Bluetooth settings or connect the FM-1 over USB-C OTG first. Then open the HTTPS player in Chrome, press **FM-1 / MIDI**, grant permission, and select the intended IN and OUT ports. Whether a BLE device appears depends on Android's MIDI stack and the device/browser combination.
- On Windows/Linux desktop, install/pair the MIDI device in the OS first, open the HTTPS player in Chrome or Edge, grant access, and select the desired OS MIDI ports. A virtual loopback port can be used to test generic MIDI OUT without the FM-1.
- Verify incoming notes with the MIDI log and outgoing notes with TEST-NOOT before enabling MIDI OUT. MIDI OUT remains opt-in to avoid feedback loops.
- The player does not claim that a port is USB or BLE based on its name. Verify the actual transport in the operating system and by testing the physical connection.
- No Android phone, Windows/Linux computer or physical FM-1 has been exercised by this CI run. These remain required acceptance tests before calling the platform support verified.

## 4. Two-way behavior and current limits

**Stock V16 (manufacturer-documented):**
- FM-1 → M55 Pocket: the manufacturer manual describes physical keyboard, arpeggiator and sequencer Note On/Off output on the configured Note Channel (1–16). The browser input selector must point to the chosen USB or BLE port; the stock profile treats these as ordinary MIDI notes and does not assume RemoteFM1 channel 16.
- M55 Pocket → FM-1: the MIDI OUT toggle sends virtual keyboard and sequencer/arpeggiator Note On/Off on the selected Note Channel. The user must set this to match the FM-1 GLO Note Channel. V16 also documents receiving CC70–93 for external FX control (four CCs per effect: Filter 70–73, Reverb 74–77, Delay 78–81, Distortion 82–85, Chorus 86–89, Phaser 90–93); CC7 controls master volume and CC11 expression. Those FX/volume/expression CC mappings are not yet implemented by this webplayer.
- **Keyboard LED feedback is implemented without SysEx:** V16 release notes specify notes 0–26 on the configured Effect Ch. Note On with nonzero velocity lights one of the 27 key LEDs; Note Off or Note On with zero velocity clears it. The release notes explicitly say these messages do not trigger the synth. M55 Pocket exposes an opt-in KEY LED MIRROR toggle and independent Effect Ch selector; the user must set it to match the FM-1's GLO Effect Channel.
- Stock V16 panel encoder/button/MASTER event output is not established by the published manual. MIDI-learn is available for observed messages only. In the stock profile, MIDI-learn encoder mode defaults to absolute CC; a separate `learnMode` stores the chosen ABS/REL/REL64 behavior. The RemoteFM1 profile keeps its own relative/absolute `mode` (default rel64). Switching to RemoteFM1 disables the stock V16 key-LED mirror.

**RemoteFM1 firmware:**
- physical keys, buttons, encoders and MASTER can be represented by its documented MIDI panel map;
- RemoteFM1 session SysEx can provide LED and screen feedback;
- none of that feedback has been implemented in M55 Pocket. No SysEx is requested and no screen/LED packets are sent.

## 5. Verification still required on the physical FM-1

For stock V16, connect by USB first and then BLE. In the monitor, record the exact input/output port names and raw MIDI bytes for:
1. one physical key Note On and Note Off;
2. each of the seven encoders, one detent in each direction;
3. MASTER movement;
4. every function button;
5. the same actions over BLE, noting duplicates, latency and disconnect/reconnect behavior.

Also test the selected output with a harmless note and verify that the FM-1's own sound engine behaves as expected. Test USB and BLE separately before testing both simultaneously. The test should establish whether V16 emits panel controls at all, its actual channel/CC/note mapping, and whether the same physical device appears as two MIDI ports.

For the iPhone, test Safari and the exact browser app/runtime separately. Browser family and user-agent do not prove the rendering engine or Web MIDI availability; check `navigator.requestMIDIAccess` in the actual runtime. A native CoreMIDI bridge is the fallback if the runtime lacks Web MIDI.

No firmware flash is part of this test. No recovery procedure is assumed. Do not install RemoteFM1 or another custom firmware as a shortcut to obtain panel events.

### Owner test configuration

The owner tests the web player on an FM-1 running either **stock firmware V16** or **RemoteFM1 custom firmware**, depending on the profile under test. These are separate protocol targets and must be recorded separately in test notes. **FM1 Open V14 is not the owner's current test firmware**; it is a separate historical/open-firmware line and must not be used as a proxy for stock V16 behavior.

Do not infer the active firmware from the device name. Record the selected firmware/profile before interpreting MIDI captures. Stock V16 and RemoteFM1 results must never be merged into one protocol claim.

For iOS, do not infer the browser engine from the user-agent either. Mainstream iOS browser apps commonly use WebKit, but sideloaded alternative-engine projects such as [Reynard](https://github.com/minh-ton/reynard-browser) exist. The FM1LINK platform helper therefore reports the engine as unknown and relies on runtime feature detection for Web MIDI.

## 6. iOS native CoreMIDI bridge contract (planned; not implemented)

The webplayer must remain one shared UI/audio application across Android and iOS. The transport adapter is the only platform-specific layer. Android Chrome and compatible desktop browsers use the existing Web MIDI adapter. An iPhone browser without `navigator.requestMIDIAccess()` cannot reach USB-MIDI or BLE-MIDI merely because the FM-1 is paired; Safari/Chrome iOS remain audio/touch-only until a host supplies MIDI.

A future small iOS host can use CoreMIDI for USB class-compliant MIDI and BLE-MIDI, with a WKWebView message bridge. This is a separate native deliverable; this document specifies the interface only and does not claim that a native bridge exists.

### JavaScript-to-native messages

The page sends only through the named WKWebView handler `window.webkit.messageHandlers.m55Midi.postMessage(message)`:

```json
{"v":1,"type":"connect"}
{"v":1,"type":"disconnect"}
{"v":1,"type":"send","portId":"native-output-id","bytes":[144,60,100]}
```

- `connect` and `disconnect` are issued only from an explicit user action; the native host owns CoreMIDI permission and endpoint discovery.
- `send.bytes` is a single MIDI 1.0 message with 1–3 bytes for the initial scope. Validate status/data-byte ranges and reject SysEx; the browser path currently requests `sysex:false`.
- The native host must not infer USB versus BLE from endpoint names. Transport metadata is optional and is only reported when CoreMIDI/OS APIs identify it authoritatively.

### Native-to-JavaScript messages

After the page has loaded, the native host calls the exported `window.M55NativeMIDI.receive(message)` function:

```json
{"v":1,"type":"ports","inputs":[{"id":"native-input-id","name":"FM-1 BLE","state":"connected"}],"outputs":[{"id":"native-output-id","name":"FM-1 BLE","state":"connected"}]}
{"v":1,"type":"midi","portId":"native-input-id","portName":"FM-1 BLE","bytes":[144,60,100],"timestampMs":123456}
{"v":1,"type":"state","portId":"native-output-id","state":"disconnected"}
```

- `ports` replaces the native endpoint snapshot and drives the same IN/OUT selectors and status HUD used by Web MIDI.
- `midi` forwards validated bytes through the existing FM1LINK decode/dispatch path; timestamps are diagnostic initially and must not be presented as sample-accurate scheduling.
- A disconnect must flow through the same cleanup contract as browser port loss: release source-owned notes, clear pending output ownership and prevent stuck notes. Reconnect must not replay stale Note Ons.
- The native host must validate the webview origin and message schema, cap message sizes, and expose no generic arbitrary-JavaScript or arbitrary-URL bridge.

### Acceptance gates

1. iPhone physical USB-C and BLE-MIDI are tested separately against stock V16, recording actual CoreMIDI endpoint names/IDs and firmware identity.
2. Test Note On/Off, overlapping same-pitch sources, CC, reconnect, app background/foreground and forced disconnect; verify no stuck notes or duplicate echoes.
3. Compare the same webplayer build and patch behavior in Android Chrome Web MIDI and iOS WKWebView CoreMIDI bridge.
4. Test USB audio separately from USB MIDI and only claim GarageBand behavior after owner-supplied physical iPhone evidence.

The bridge must reuse the existing event normalization, ownership, routing and diagnostic contracts; it must not fork the webplayer UI or repurpose any of the 27 musical keys.

### M55 Pocket panel profile interoperability

The custom M55 firmware panel-output implementation is a deliberate hybrid for this webplayer: musical keys remain ordinary channel-1 Note On/Off; buttons use channel 15 note IDs 0–13; encoders use channel 15 CC16–22; MASTER uses CC7/39. With the webplayer's `REMOTEFM1` profile selected, channel-15 button/encoder traffic is decoded while channel-1 keys continue to pass through as ordinary musical notes. The profile's channel-16 key special-case remains for the upstream RemoteFM1 protocol; it does not prevent channel-1 notes from being treated as notes.

The webplayer now emits a one-time diagnostic hint if channel-15 button/encoder-shaped traffic arrives while the profile is still `STOCK`. It does not auto-switch profiles and does not send any custom M55 CC messages to the device. Keep `STOCK` selected for stock V16; select `REMOTEFM1` only after a compatible custom M55 firmware is actually running.

## 7. Sources

- M-VAVE FM-1 product page (stock V16 listing and USB-C / BLE-MIDI features): https://www.m-vave.com/product?id=fm-1
- M-VAVE official V16 release notes (CC70–93 FX control, CC7/CC11/CC121 and external key-LED notes 0–26): https://forum.m-vave.com/topic/23
- M-VAVE FM-1 user manual, section 09 “MIDI Connectivity” (standard USB-MIDI, BLE-MIDI, MIDI input/output behavior): https://manuals.plus/m/fed77eccf0549da2237168c69eb42e9a00fb34239d9440cbeae1bbc9143dd9ea.pdf
- M-VAVE official FM1 Open repository (separate V14 line): https://github.com/m-vave/fm1_open
- RemoteFM1 protocol source: https://github.com/Quixotic7/RemoteFM1/blob/main/proto/rfm1.h
- RemoteFM1 protocol document: https://github.com/Quixotic7/RemoteFM1/blob/main/docs/PROTOCOL.md
- MIDI Association BLE-MIDI specification page: https://midi.org/midi-over-bluetooth-low-energy-ble-midi
- MIDIWeb Browser (Apple-platform WebMIDI browser; App Store listing): https://apps.apple.com/gb/app/midiweb-browser/id6757226617
- MIDIWeb Browser / MIDIWeb platform information: https://midiweb.app
- MIDIWeb Hub (community directory; not the browser app itself): https://github.com/5of12/MIDIWeb-Hub
- MDN Web MIDI API (secure context, MIDI input/output API): https://developer.mozilla.org/en-US/docs/Web/API/Web_MIDI_API
- Web MIDI browser support data: https://caniuse.com/midi
- Android Bluetooth MIDI service implementation and UUIDs: https://android.googlesource.com/platform/frameworks/base/+/master/media/packages/BluetoothMidiService/src/com/android/bluetoothmidiservice/BluetoothMidiDevice.java

## 7. Host and deployment verification (2026-12-17)

- PR #38 follow-up run #113 (`50181836277`) **passed**: standalone bundle rebuilt and matched the committed file; complete `sh tests/run_all.sh` passed, including C/JS parity, 911 tests, sanitizers, C++17 header and FM1LINK unit/integration tests.
- Main push run #114 (`50182021823`) **passed** the same standalone rebuild and full host suite after merge.
- GitHub Pages deployment run #33 (`50182021777`) **succeeded**. The Pages workflow was not changed: it still deploys `dist/m55-pocket.html` as `_site/index.html` on pushes to `main`. Therefore the existing Pages address remains the deployment target; no new site or URL was created.
- The optional Playwright UI smoke test was skipped because Playwright is not installed on the runner.

**Evidence boundary:** CI validates host-side code and mocked Web MIDI behavior. It does not prove the owner's stock V16 panel output, BLE advertisement, iOS browser support, USB host compatibility, or physical FM-1 behavior. Physical Android/USB/BLE testing remains outstanding.


## 8. Native M55 firmware panel MIDI output (added 2026-12-19)

The M55 firmware emits a **custom panel-control subset modeled on RemoteFM1 message shapes** over USB-MIDI and BLE-MIDI. Exact interoperability has not been validated on physical hardware. This is output generated by the custom M55 firmware itself; it does not describe stock M-VAVE V16 behavior.

- Buttons: MIDI channel 15, Note On on press and Note Off on release, IDs 0–13 in this order: OCT−, OCT+, FX, SEL, ENV, LFO, EDIT, GLO, HOME, SAVE, ARP, SEQ, PLAY, REC.
- Encoders: MIDI channel 15, CC16–22 in role order SELECT, ALGORITHM, PRESETS, KNOB1–4. Relative-64 values encode clockwise/counter-clockwise detents around 64.
- MASTER: MIDI channel 15, 14-bit value split across CC7 (MSB) and CC39 (LSB); unchanged values are not retransmitted except on a USB/BLE reconnect, when the current value is synchronized, except that the current value is resent when a USB or BLE MIDI host connects/reconnects.
- Musical keys: unchanged ordinary channel-1 Note On/Off with the current octave transposition. The 27 keys are not repurposed as control buttons. This intentionally differs from RemoteFM1's channel-16 fixed-range key mapping, while keeping normal DAW keyboard use straightforward.
- All panel messages are sent to the same USB/BLE destinations as the existing physical-key MIDI output. The implementation does not add MIDI thru, SysEx LED mirroring or screen-tile transport.

Host acceptance tests now assert button press/release bytes, a relative PRESETS encoder detent, the 14-bit MASTER pair and an unchanged channel-1 musical key note. These tests are simulator-level only; USB/BLE delivery and GarageBand behavior still require a physical FM-1 test.




The native M55 firmware input contract is documented separately below. It does not imply a full bidirectional RemoteFM1 session: LED/tile SysEx, screen mirroring and the RemoteFM1 host session handshake are not implemented.
## 9. Native M55 firmware MIDI input (initial contract)

The custom M55 firmware's initial incoming control map is intentionally separate from stock V16 and from the panel-output subset:

| MIDI channel | Message | Meaning |
|---|---|---|
| 1–14 | Note On/Off | Musical note input, with per-transport/channel ownership |
| 15 | Any | Reserved for outgoing M55 panel events; ignored on firmware input to block panel-message echo |
| 16 | CC40–54 | Absolute M55 patch parameters |

Channel 16 CC40–54 map (7-bit value 0–127, normalized to 0–1). This range avoids the RemoteFM1 panel encoder CC16–22 and MASTER CC7/39 message shapes:

| CC | Parameter | Range / scaling |
|---:|---|---|
| 40 | VCF cutoff | 20–18,000 Hz, quadratic response |
| 41 | VCF resonance | 0–0.96, linear |
| 42 | VCA base gain | 0–2, linear |
| 43 | LFO rate | 0.05–30 Hz, quadratic response |
| 44–46 | VCO 1–3 base frequency | 20–2,000 Hz, quadratic response |
| 47 | Patch master gain | 0–1.5, linear |
| 48–50 | VCO 1–3 pulse width | 0.05–0.95, linear |
| 51 | Noise mix | 0–2, linear |
| 52–54 | VCO 1–3 mixer level | 0–2, linear |

CC123 (All Notes Off) is accepted on non-reserved channels and releases only the notes owned by that input transport and MIDI channel. Other owners of the same pitch are preserved. Unknown CCs and CCs on channels other than 16 are ignored, except CC123. The current firmware has no MIDI-thru path: incoming messages are not echoed to USB or BLE.

The parser runs in the main input loop. Changed parameter snapshots are coalesced and submitted through the existing bounded SPSC patch queue; the audio thread applies them at a render boundary. This is a bounded patch-snapshot handoff, not a new dynamically allocated CC queue. Queue overflow is reported by the existing dropped-patch counter and the newest pending snapshot remains eligible for a later retry. Note-release overflow raises the existing audio panic flag.

Host tests cover channel filtering, parameter handoff into the engine, panel-channel echo rejection, and source-scoped CC123 across USB/BLE owners. This is simulator evidence only. USB/BLE timing, actual host automation and iPhone DAW behavior remain hardware tests.
