# Physical FM-1 ↔ M55 Pocket: USB-C and BLE-MIDI transport

**Status date:** 2026-12-17  
**Implementation branch:** `feature/fm1-midi-port-select-led-2026-12-17`  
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

The repository's existing `FM1LINK.decode()` key/button/encoder map is the RemoteFM1 map and is now available only after explicitly selecting the RemoteFM1 profile. Stock MIDI is the default profile: it treats channel 15/16 notes as ordinary MIDI notes, not as RemoteFM1 buttons or keys. MIDI-learn can map other observed stock-firmware messages, but it cannot create messages the stock firmware does not transmit.

### C. Other third-party firmware

The MIDIMON and MIDI-bridge projects demonstrate that custom FM-1 firmware can expose BLE peripheral and central roles, and in some builds can switch USB between device and host modes. These are third-party firmware capabilities, not proof that stock V16 supports USB-host mode or exposes the same port topology. No code or firmware from those projects is being copied into this repository.

## 2. Transport capability matrix

| Host environment | USB-C class-compliant MIDI | BLE-MIDI | Status for this project |
|---|---|---|---|
| Desktop Chrome / Edge | Web MIDI can enumerate OS MIDI ports | Paired BLE-MIDI ports can be exposed through the OS MIDI stack | Expected route; still needs a real FM-1 test |
| Android Chrome | Web MIDI is supported by Chrome Android | Works only if Android exposes the paired BLE-MIDI device as a MIDI port | Expected route; OS/device test required |
| iPhone/iPad Safari | Web MIDI is not supported | Not available through Web MIDI | Unsupported in the current browser player |
| Chrome or another browser on iOS | Do not infer support from the browser brand; check the actual runtime | Same limitation unless that specific browser/runtime exposes MIDI | Unverified; runtime capability test required |
| Native iOS app | CoreMIDI can provide USB and BLE-MIDI access to the app | CoreMIDI can provide BLE-MIDI access | Plausible bridge route; not implemented |

The Web MIDI API is a secure-context API and requires user permission. Its port model exposes input and output ports, state changes and device metadata, but does not provide a reliable standardized `USB` versus `BLE` transport field. A name containing “USB” or “BLE” is therefore only a hint, not a transport fact.

### USB-C: host/device roles

The stock FM-1 is documented as appearing to a computer/DAW as a standard USB-MIDI device. In that normal arrangement, the FM-1 is the USB peripheral and the computer/phone is the USB host. USB-C describes the connector, not the host role. A phone additionally needs USB-host/OTG support, a suitable cable/adapter and adequate power. None of those phone/FM-1 combinations has been tested here.

For ordinary notes and CC, class-compliant USB-MIDI through Web MIDI is the correct first route; WebUSB is not required. WebUSB is relevant only if a future RemoteFM1 implementation needs its vendor-specific bulk endpoint. That path is distinct from stock USB-MIDI and must not be enabled without the RemoteFM1 firmware, descriptor checks and explicit permission.

### BLE-MIDI

M-VAVE advertises BLE-MIDI on the stock FM-1 and the manual describes it as a MIDI interface. The standard BLE-MIDI GATT service UUID is `03B80E5A-EDE8-4B33-A751-6CE34EC4C700`; the standard MIDI characteristic UUID is `7772E5DB-3868-4112-A1A9-F2669D106BF3`. These UUIDs identify the BLE-MIDI standard, not a device-specific confirmation that the owner's V16 unit is advertising the service. Pair the device through the operating system first, then verify that the browser's Web MIDI input/output maps actually list it.

### iOS

Safari on iOS does not expose `navigator.requestMIDIAccess()`. The current M55 Pocket page therefore cannot use its Web MIDI adapter in iPhone Safari, regardless of whether the FM-1 is paired. Do not equate audio arriving through the FM-1 speaker or USB audio with MIDI control.

A robust future iOS route is a small native host using CoreMIDI for USB/BLE-MIDI and a narrow, typed JavaScript bridge into the existing web player (for example, a WKWebView message handler). The web player should keep the same event/control API; the native bridge supplies input events and selected-output send operations. This is a separate app task, not a capability of the present web page.

## 3. Transport adapter now implemented in PR #38

The existing `FM1LINK` decoder and MIDI-learn are retained. Stock MIDI is the default decoder profile; RemoteFM1 decoding is explicit opt-in. The optional key-LED mirror uses the V16 release-note behavior documented in the source list. The transport layer now:
- requests Web MIDI after the user presses the MIDI button; it does not request SysEx permission;
- enumerates MIDI input and output ports and refreshes on `MIDIAccess.statechange`;
- lets the user explicitly select one input port and one output port;
- attaches the decoder only to the selected input; selecting another input detaches the previous one;
- retains selected port IDs across a disconnect and rebinds only if that same port returns; it does not silently switch to another transport;
- uses the selected output as the default destination; broadcast to all MIDI outputs requires the explicit `send(bytes, 'all')` call;
- includes a MIDI OUT toggle (off by default) that routes virtual keyboard and sequencer/arpeggiator Note On/Off to the selected output on the configurable Note Channel; disabling it sends CC123 All Notes Off;
- includes an independent Note Ch selector matching the FM-1 GLO Note Channel setting;
- restricts TEST-NOOT to the selected output only when it is classified as an FM-1, and sends Note Off to the same captured output ID;
- labels USB/BLE inferred from a port name with a question mark (for example `USB?` / `BLE?`), because Web MIDI itself does not reliably identify the transport;
- optionally mirrors the virtual 27-key keybed to stock V16 keyboard LEDs using documented Note On/Off messages 0–26 on the configured Effect Ch. The mirror is off by default and is disabled unless an FM-1 output is selected.

Selecting only one input prevents duplicate panel events if the same FM-1 is visible over USB and BLE at the same time. Selecting one output prevents accidental double playback and avoids broadcasting test notes to unrelated MIDI instruments. The UI intentionally does not merge USB and BLE input streams. A future failover policy can be added only after the hardware's port identity and reconnect behavior are measured.

## 4. Two-way behavior and current limits

**Stock V16 (manufacturer-documented):**
- FM-1 → M55 Pocket: the manufacturer manual describes physical keyboard, arpeggiator and sequencer Note On/Off output on the configured Note Channel (1–16). The browser input selector must point to the chosen USB or BLE port; the stock profile treats these as ordinary MIDI notes and does not assume RemoteFM1 channel 16.
- M55 Pocket → FM-1: the MIDI OUT toggle sends virtual keyboard and sequencer/arpeggiator Note On/Off on the selected Note Channel. The user must set this to match the FM-1 GLO Note Channel. V16 also documents receiving CC70–93 for external FX control (four CCs per effect: Filter 70–73, Reverb 74–77, Delay 78–81, Distortion 82–85, Chorus 86–89, Phaser 90–93); CC7 controls master volume and CC11 expression. Those FX/volume/expression CC mappings are not yet implemented by this webplayer.
- **Keyboard LED feedback is implemented without SysEx:** V16 release notes specify notes 0–26 on the configured Effect Ch. Note On with nonzero velocity lights one of the 27 key LEDs; Note Off or Note On with zero velocity clears it. The release notes explicitly say these messages do not trigger the synth. M55 Pocket exposes an opt-in KEY LED MIRROR toggle and independent Effect Ch selector only in STOCK MIDI profile; the mirror is disabled in REMOTE FM1 profile; the user must set it to match the FM-1's GLO Effect Channel.
- Stock V16 panel encoder/button/MASTER event output is not established by the published manual. MIDI-learn is available for observed messages only.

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

For the iPhone, test Safari and the exact browser app/runtime separately. A native CoreMIDI bridge is the fallback if the runtime lacks Web MIDI.

No firmware flash is part of this test. No recovery procedure is assumed. Do not install RemoteFM1 or another custom firmware as a shortcut to obtain panel events.

## 6. Sources

- M-VAVE FM-1 product page (stock V16 listing and USB-C / BLE-MIDI features): https://www.m-vave.com/product?id=fm-1
- M-VAVE official V16 release notes (CC70–93 FX control, CC7/CC11/CC121 and external key-LED notes 0–26): https://forum.m-vave.com/topic/23
- M-VAVE FM-1 user manual, section 09 “MIDI Connectivity” (standard USB-MIDI, BLE-MIDI, MIDI input/output behavior): https://manuals.plus/m/fed77eccf0549da2237168c69eb42e9a00fb34239d9440cbeae1bbc9143dd9ea.pdf
- M-VAVE official FM1 Open repository (separate V14 line): https://github.com/m-vave/fm1_open
- RemoteFM1 protocol source: https://github.com/Quixotic7/RemoteFM1/blob/main/proto/rfm1.h
- RemoteFM1 protocol document: https://github.com/Quixotic7/RemoteFM1/blob/main/docs/PROTOCOL.md
- MIDI Association BLE-MIDI specification page: https://midi.org/midi-over-bluetooth-low-energy-ble-midi
- MDN Web MIDI API (secure context, MIDI input/output API): https://developer.mozilla.org/en-US/docs/Web/API/Web_MIDI_API
- Web MIDI browser support data: https://caniuse.com/midi
- Android Bluetooth MIDI service implementation and UUIDs: https://android.googlesource.com/platform/frameworks/base/+/master/media/packages/BluetoothMidiService/src/com/android/bluetoothmidiservice/BluetoothMidiDevice.java

## 7. Host verification (2026-12-17)

GitHub Actions run #39 (`50177207416`) on an earlier transport slice completed successfully. The profile split and optional key-LED mirror were added afterwards; their latest validation is recorded in the PR and must pass a new Actions run before merge:
- standalone bundle rebuilt from the source files and matched the committed `dist/m55-pocket.html` exactly;
- complete `sh tests/run_all.sh` completed with exit 0;
- FM1LINK unit and integration tests passed on run #39 for explicit input/output selection, disconnect handling, and USB/BLE duplicate prevention. Additional tests cover stock-profile decoding, explicit port selection, disconnect/reconnect, and V16 key-LED messages;
- C-engine regression tests, 911 contour tests, sanitizers, C++17 header check and C/JS parity checks passed.
- the optional headless Chromium UI smoke test was skipped because Playwright is not installed on the runner.

**Evidence boundary:** CI validates host-side code and mocks. It does not prove the owner's stock V16 panel output, BLE advertisement, iOS browser support, USB host compatibility, or physical FM-1 behavior.


## MIDI OUT note channel and key LED channel

The **NOTE CH** selector controls the channel used by the virtual keyboard, sequencer and arpeggiator when MIDI OUT is enabled. STOCK MIDI learn defaults to ABS; REMOTE FM1 uses the separate configured relative mode. Set it to the FM-1's GLO → Note Channel. The separate **EFFECT CH** selector is used only for the V16 key LED mirror. MIDI OUT is off by default and is enabled only when the selected output is recognized as an FM-1. Changing the selected output while MIDI OUT is active sends All Notes Off to the previous output before switching. Each held key/test note captures its output ID and channel so Note Off is sent to the same route as Note On. USB and BLE are never merged into one input stream.


## 8. Android tester checklist (10–15 minutes)

Use the existing published M55 Pocket URL in current Android Chrome. Do not flash or change FM-1 firmware.

1. **USB-C first:** power on the FM-1, connect it to the Android phone using a known data-capable USB-C/OTG cable. Open the page, tap FM-1 / MIDI, grant MIDI permission, and record the exact input/output port names shown.
2. **Select ports explicitly:** choose the FM-1 USB input and output. Confirm STOCK MIDI profile. Set NOTE CH to the FM-1 GLO → Note Channel; set EFFECT CH to the FM-1 GLO → Effect Channel.
3. **Input test:** with MIDI OUT off, press/release several physical FM-1 keys. Confirm the virtual M55 responds once per press/release and no duplicate notes occur. Also test the FM-1 arpeggiator or sequencer if practical.
4. **Output test:** switch MIDI OUT on. Tap several virtual M55 keys, then play the virtual sequencer/arpeggiator. Confirm the FM-1 internal synth receives the notes and releases them. Switch MIDI OUT off; confirm no notes remain stuck (CC123 All Notes Off).
5. **LED test:** enable KEY LED MIRROR. Press and release virtual keys; confirm the corresponding FM-1 key LEDs light and clear. Disable mirror and confirm all 27 LEDs clear.
6. **BLE separately:** disconnect USB, pair the FM-1 through Android Bluetooth settings, reconnect in the MIDI monitor and explicitly select the BLE input/output. Repeat the input and output tests.
7. **Reconnect/dual-port check:** if both USB and BLE are visible, leave only one selected input and output. Disconnect the selected route and reconnect it. Confirm the page does not silently switch to the other route and that held notes/LEDs are cleared.
8. **Return data:** send a screenshot of the MIDI monitor, exact port names, which tests passed/failed, and the last 20 raw MIDI log lines. Include Android version and Chrome version.

Do not assume that a missing USB or BLE port means the FM-1 is defective: Android OTG power, cable data support, pairing state and the browser's Web MIDI permission can all affect enumeration. Test USB and BLE separately before simultaneous visibility.
