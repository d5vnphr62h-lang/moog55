# FM-1 / M55 Pocket — non-destructive hardware validation plan

**Status:** NOT RUN. No physical FM-1, USB-C, BLE-MIDI, flash/recovery or target-SoC test is claimed by this document.
**Scope:** observation and reversible MIDI/audio tests only. No firmware flashing, erase, recovery-mode entry or destructive configuration changes.

## 1. Firmware profiles — keep separate

Run and record each profile independently; never infer one profile's protocol from another.

- STOCK V16: baseline profile. Do not assume encoder/button MIDI messages exist until raw captures prove them.
- REMOTEFM1 custom firmware: separate opt-in profile. Use only its documented custom protocol and only on a device already running it.
- FM1 OPEN V14: historical/alternate firmware, not the current stock V16 test target.

Record exact firmware label/version as shown by the device or official updater. A webplayer profile selection is not evidence of installed firmware.

## 2. Preconditions

- Use the existing device and current firmware; do not flash or change firmware.
- Record device model/revision, firmware profile/version, host OS/version, browser/version, connection mode and sample rate.
- Start with MIDI OUT disabled and one explicitly selected MIDI input.
- Keep a way to stop audio and release all notes immediately.
- Use low monitoring volume and a known test patch. Do not connect outputs to sensitive external equipment during initial checks.
- Capture only synthetic test notes and controller events; do not collect unrelated user MIDI data.

## 3. USB-C MIDI — non-destructive matrix

| Test | Procedure | Pass evidence |
|---|---|---|
| Device enumeration | Connect FM-1 by USB-C; inspect host MIDI input/output list | Correct endpoints enumerated; IDs recorded for session |
| Single input | Select exactly one input; send one known key event | Exactly one application event; no duplicate handler |
| Output note | Enable explicit FM-1 output; play one test note | Captured output ID/channel receives Note On and matching Note Off |
| Same-pitch overlap | Hold same pitch from local keyboard and transport; release only one | Other source remains sounding until its own release |
| Disconnect input | While a note is held, disconnect selected input | No silent failover; owned notes released; no stuck gate |
| Reconnect same input | Reconnect same endpoint | Explicit selection restored only if endpoint identity matches; no duplicate events |
| Output disconnect | Disconnect selected output while note held | No automatic output switch; stale route cleared without broad CC123 to unrelated endpoints |

Do not treat USB Audio enumeration as proof of USB MIDI support.

## 4. BLE-MIDI — non-destructive matrix

Repeat the relevant USB tests using BLE-MIDI, separately from USB. Confirm the selected input/output identity and record connection latency/jitter. Do not enable simultaneous USB+BLE input merging. Do not assume BLE output fan-out is supported.

## 5. Display and controls

- Confirm the display is rendered at 240×240 in the intended landscape orientation.
- Confirm exactly 27 piano keys, F3 through G5 inclusive.
- Check every physical encoder/button against its displayed feedback; do not repurpose piano keys as function keys.
- Confirm LED feedback is profile-specific. Do not send undocumented stock V16 LED messages.
- Confirm all controls remain usable when the browser viewport changes or the device rotates; current product target remains landscape.

## 6. Browser capability

- Feature-detect `navigator.requestMIDIAccess`; record the actual capability result and permission outcome.
- Do not infer Web MIDI support from user-agent text or browser branding.
- iOS Safari Web MIDI should be recorded as unsupported unless the specific runtime exposes the capability. A working browser audio engine is not proof of MIDI access.
- Keep desktop/Android Web MIDI tests separate from iOS audio/Web Audio tests.

## 7. Target DSP budget

Only after host regression and device connectivity are stable, measure on the actual target/emulator:

- 44.1 kHz and 48 kHz where supported;
- 128-frame and 256-frame block sizes;
- 1, 4 and 8 active voices;
- low/high cutoff and resonance extremes;
- dual 911 EG-A/EG-B active;
- worst-case patch cable count and modulation activity.

Record maximum render time, average render time, missed deadlines, underruns, CPU load and memory. Host x86 timings are not evidence for the JieLi AC791N target. Do not flash a target build as part of this test plan.

## 8. Required evidence record

For each test, record:

- date/time and operator;
- hardware model/revision and firmware profile/version;
- host OS/browser/runtime version;
- USB or BLE mode and endpoint IDs (redact identifiers if sharing publicly);
- exact test steps and expected result;
- raw MIDI event order/timestamps or sanitized capture;
- audio observation and measured latency/jitter where applicable;
- PASS / FAIL / NOT RUN, plus any limitation.

A test is PHYSICAL HARDWARE TESTED only when the actual FM-1 and the named host were used. A browser mock, host unit test, emulator or static code inspection must never be labelled hardware-tested.
