# FM-1 interop specification boundary — Moog Modeler 55

**Status: informational cross-reference only — no adoption or implementation.**  
**Reviewed:** 2026-12-26

## Canonical external proposal

The separate [fm1-interop-specs repository](https://github.com/d5vnphr62h-lang/fm1-interop-specs) owns a generic, transport-independent SysEx framing proposal and reusable fixtures.

- Current proposal: [SPEC.md, v0.3](https://github.com/d5vnphr62h-lang/fm1-interop-specs/blob/bab2aa2cd9e2d96e60b7646f365846cc4baa2e08/SPEC.md)
- Status: proposal only; not implemented or hardware-validated.
- v0.2 is an incompatible historical version.
- v0.3 uses experimental/non-commercial placeholder manufacturer ID 0x7D; it is not a production identity or a product-specific protocol decision.

## Relationship to M55 MIDI and state synchronization

M55's [FM-1 USB-C and BLE-MIDI transport documentation](FM1_MIDI_TWOWAY_BLE.md) and the StateSync work in Draft PRs [#110](https://github.com/d5vnphr62h-lang/moog55/pull/110), [#111](https://github.com/d5vnphr62h-lang/moog55/pull/111), and [#112](https://github.com/d5vnphr62h-lang/moog55/pull/112) remain project-specific.

Keep these boundaries distinct:

- M55 StateSync v1 uses its project-specific CC55–59 transaction mapping for a 15-parameter snapshot. The web integration does not add SysEx.
- RemoteFM1 SysEx is a separate custom-firmware profile and must not be attributed to stock FM-1 V16.
- Generic interop v0.3 is a proposed DATA/ACK/NACK SysEx envelope with its own version, message ID, sequence, checksum, reassembly and completion-cache rules. It is not StateSync v1 and does not replace RemoteFM1.

No current M55 code or workflow depends on fm1-interop-specs. Do not adopt its 0x7D placeholder, cache sizes, timeouts, retry rules, or framing as M55 contracts without a separate architecture decision and validation. In particular, the generic proposal's 8-entry/30-second completion cache and one-active-transfer rule are design choices, not measured M55 limits.

## Measurement profiles — not M55 hardware evidence

The generic proposal lists P1 Android Chrome/USB-MIDI, P2 Android Chrome/BLE-MIDI and P3 iOS Bluefy/BLE-MIDI as measurement targets. Its Phase A sender and Android peer are in Draft PRs [#13](https://github.com/d5vnphr62h-lang/fm1-interop-specs/pull/13) and [#14](https://github.com/d5vnphr62h-lang/fm1-interop-specs/pull/14).

**PR #13 software status (26 Dec 2026):** exact HEAD `1b9caac8e11e0ae92bcc13aae79ee121ac358b63`; measurement-tool tests run [51871861566](https://github.com/d5vnphr62h-lang/fm1-interop-specs/actions/runs/51871861566) and Pages deployment run [51871857012](https://github.com/d5vnphr62h-lang/fm1-interop-specs/actions/runs/51871857012) both succeeded. The published page is https://d5vnphr62h-lang.github.io/fm1-interop-specs/. PR #13 remains open/Draft and unmerged. No physical USB/BLE or FM-1 validation has been performed.

**Android peer build milestone (26 Dec 2026):** interop PR #14 has an Android debug APK built from exact HEAD `f5d770e3bff474a159881298e3e3278e58b7ad58`. The PR CI run [51874703149](https://github.com/d5vnphr62h-lang/fm1-interop-specs/actions/runs/51874703149) and push run 51874698358 succeeded, including Android tests, debug APK assembly and artifact upload. Artifact `fm1-ble-midi-peer-debug-apk` (846,092 bytes; SHA-256 `562d18bebb08753e6206cc83df11cb457f5cc2090ee5bf961ee3f57a8fada64e`) expires 2027-01-09. PR #14 remains open/Draft and unmerged. This establishes a CI-built installable test peer, not a verified Android device session, BLE delivery, FM-1 connection or M55 compatibility.

**M55 project impact:** this makes a concrete Android BLE-MIDI peer available for a future, separately scoped transport/interoperability experiment if M55 needs one. It does not advance M55 StateSync implementation, RemoteFM1 firmware, M55 parser behavior or product acceptance. No M55-specific integration has been performed or claimed.

Any measurements must retain device, OS, browser, peer, transport and firmware context. Phase A software tests and a Pages deployment do not establish stock V16, RemoteFM1, M55 firmware or physical FM-1 performance.

## Adoption gate

This note adds documentation only. It does not change M55 code, StateSync, RemoteFM1, MIDI mappings, firmware, licenses or deployment. Any future adoption requires a separate M55 proposal, exact spec-version pin, M55-specific parser/adapter tests, independent review and hardware acceptance where applicable. No merge or hardware validation is implied.