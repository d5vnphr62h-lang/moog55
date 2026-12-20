# M55 MIDI CC Audit — StateSync v1/v2

**Audit date:** 2026-12-20  
**Scope:** current Moog55 feature branch firmware application and FM1LINK decoder. This is a source-level audit, not a physical-controller capture.

## 1. Confirmed assignments in the inspected application

| Direction | Channel | CC / message | Meaning |
|---|---:|---|---|
| Host → firmware | 16 | CC40–54 | Legacy parameter deltas and v1 staged parameter values |
| Host → firmware | 16 | CC55 | v1 snapshot BEGIN |
| Host → firmware | 16 | CC56–57 | v1 14-bit generation |
| Host → firmware | 16 | CC58 | v1 COMMIT |
| Host → firmware | 16 | CC59 | v1 current-state request |
| Host → firmware | 16 | CC123 | All Notes Off / ownership release |
| Firmware → host | 15 | CC55–58 | v1 full snapshot framing and generation ACK |
| Firmware → host | 15 | CC16–22 | RemoteFM1 encoder feedback |
| Firmware → host | 15 | CC7 and CC39 | 14-bit master pair |
| Firmware → host | 15 | Note messages | 27 musical keys on channel 16 inbound; panel buttons on channel 15 feedback |

Firmware StateSync parameter mapping is CC40 cutoff, CC41 resonance, CC42 VCA gain, CC43 LFO rate, CC44–46 VCO base frequencies, CC47 master gain, CC48–50 pulse widths, CC51 noise mix and CC52–54 oscillator mix levels.

## 2. Confirmed FM1LINK decoder behavior

- RemoteFM1 encoder CC16–22 are interpreted on channels 15, 16 and 1.
- RemoteFM1 master CC7/39 is decoded as a 14-bit pair.
- CC1 is decoded as modulation wheel.
- Pitch bend is decoded separately.
- Note messages on channel 16 represent the 27-key musical input; channel-15 note messages represent panel buttons.
- StateSync v1 intercepts channel-15 CC55–58 and, while a snapshot is active, CC40–54. The protocol handler runs before learned-control decoding so snapshot traffic cannot be captured as a learned knob.
- No explicit CC60–122 consumer or emitter was found in the inspected firmware app or FM1LINK decoder.

### Source files checked

The source-level scan covered `firmware/app/app.c`, `firmware/app/app.h`, `firmware/app/fm1.toml`, `firmware/app/patch_state.h`, `web/fm1link.js`, `web/m55-state-sync.js`, `web/transport.js`, `web/model.js`, `web/ui.js` and `web/lcd.js`. No CC60–122 consumer/emitter was found in those paths. The DSP engine modules do not implement MIDI transport or CC dispatch.

This still cannot prove external DAW templates, user-learned mappings or physical FM-1 firmware behavior are collision-free. The custom-profile gate and explicit channel scope remain mandatory.

## 3. Provisional v2 reservation

CC60–122 are only **provisionally available** for chunk framing on the explicit RemoteFM1/M55 custom profile:

- Host → firmware: channel 16.
- Firmware → host: channel 15.
- CC123 remains reserved for All Notes Off.
- StateSync protocol parsing must run before learned mappings and normal controller decoding.
- The generic STOCK profile must not reserve or reinterpret these CCs.

This does **not** establish that CC60–122 are globally unused. User-learned mappings, other firmware modules, DAW templates, external MIDI controllers and future FM1 firmware may use them. Do not ship a v2 allocation until the full repository and controller-map audit is complete.

## 4. Remaining audit work

1. Search every firmware source file, not only app.c, for CC consumers, emitters, NRPN/RPN, program change and channel-mode messages.
2. Review all built-in and user-learned FM1LINK mappings, especially mappings on channels 15 and 16.
3. Review DAW templates and any external controller profiles intended to coexist with the RemoteFM1/M55 profile.
4. Confirm the physical FM1 button/encoder MIDI capture and USB/BLE output capture before reserving v2 numbers.
5. Keep v2 parsing gated by explicit profile/version negotiation. Unknown v2 messages must not fall through as ordinary parameter edits.

## 5. Conclusion

The current v1 assignments are internally consistent in the inspected application/adapter code. CC60–122 are a plausible private range for a future chunk protocol only when scoped to the custom RemoteFM1/M55 profile and channels 15/16. The range is not yet a globally safe reservation and remains blocked on the wider source/controller audit and physical capture.
