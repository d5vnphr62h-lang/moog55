# M55 firmware parity, MIDI state sync and preset-contract lineage: PRs #101–#120
Date: 2027-01-02
Repository: d5vnphr62h-lang/moog55
Control Room branch: audit/control-room-baseline-2027-01-02

## Scope
This range covers the first confirmed mainline WebPlayer release after the #93 line, dual-envelope parity follow-ups, 921 hard sync, native panel MIDI, preset-bank constraints, inbound MIDI CC/state synchronization, USB host audio routing, SDK fetch reliability and v1.2 simulator/validator proposals.

## PR inventory

| PR | State / base | Scope and evidence |
|---|---|---|
| #101 | Merged to main | First PR in the #94–#101 release-candidate sequence actually merged to main. Publishes the #93-derived standalone player with diagnostics, generic selected MIDI OUT, browser capability reporting and PWM cable UI. Does not merge the stacked native firmware/DSP chain. |
| #102 | Open Draft; base #93 line | Web AudioWorklet dual-911 parity: independent EG-A/EG-B, EG2-to-VCA-only, legacy ADSR default and model/editor tests. |
| #103 | Open Draft; base #102 | Ordered 921B hard sync across C and JS. Adds VCO2/VCO3 sync destinations, permits only forward routes and resets slave phase on master's phase wrap. |
| #104 | Open; base #103 | Native M55 custom firmware panel MIDI output: buttons channel 15, encoder CC16–22 channel 15, MASTER CC7/39, musical keys channel 1. Distinct from stock V16 behavior. |
| #105 | Open Draft; base #104 | Reasserts 16 persistent preset positions: 12 factory + four user; INIT is a separate RAM buffer. Later user-slot constraint changed in #115 for a 16-position firmware limit. |
| #106 | Open Draft; base #105 | Inbound M55 absolute MIDI parameter map CC40–54 on channel 16, source/channel-scoped CC123 and bounded patch snapshot queue. Panel channel 15 is ignored on input to prevent echo. |
| #107 | Open Draft; main | One-time diagnostic hint when channel-15 custom panel traffic is seen while WebPlayer remains in STOCK profile. Does not auto-switch or remap. |
| #108 | Open Draft; main | Documents owner observation that stock V16 test was one-way (FM-1 speaker played WebPlayer audio, physical controls did not control WebPlayer). Explicitly records hypotheses as untested and prohibits flashing custom firmware as a shortcut. |
| #109 | Open Draft; base #106 | P1 fixes for panic queue publication race and supported patch range truncation. Serializes producer publication against audio ISR and preserves ranges through DSP. |
| #110 | Open Draft; base #109 | Transport-neutral StateSync v1 codec for 15 CC40–54 parameters, transactional BEGIN/generation/payload/COMMIT and per-port snapshot assembler. Explicitly not full patch state. |
| #111 | Open Draft; base #110 | Firmware half of StateSync v1; stages transactions independently per USB/BLE/TRS source and rejects incomplete/stale/ambiguous generations. Limited 15-parameter sync, not full FullState/RESYNC. |
| #112 | Open Draft; base #111 | Web MIDI integration and reconnect flow for StateSync v1, requests authoritative state on connect/reconnect and manual SYNC NU. Software E2E for the 15-parameter map, not full patch-state sync. |
| #113 | Open Draft; main | Records Android real-time audio lessons from Harbor/Felucca 1.8.5; transferable diagnostics/buffering principles only, no M55 hardware claim. |
| #114 | Open Draft; main | FM-1 BLE platform findings; documents pending packet decode, host-to-device writes, latency/PHY, USB identity and recovery. |
| #115 | Open Draft; base #111 | Corrects firmware preset positions to 16 total: 13 built-in positions including INIT + USER 1–3; fourth historical storage object remains reserved. Target/simulator validation pending in body. |
| #116 | Open Draft; base #115 | Prevents double audio when FM-1 key sends MIDI to host WebPlayer and host returns USB audio: mute local M55 render while USB host playback active. Simulator tests described; hardware acceptance remains separate. |
| #117 | Open Draft; base #116 | Makes AC79 SDK retrieval use stable mirror at exact pinned commit; preserves SDK and binary SHA-256 pins. Also aligns wheel and USB audio regression coverage. |
| #118 | Open Draft; main | Isolated M55 v1.2 A+C simulator prototype: registry, structural validator, three fixtures and 240×240 HOME/PATCH renderer. No production entrypoint or firmware changes. |
| #119 | Merged to main | Keeps WebPlayer MIDI monitor compact/collapsed by default so it does not cover virtual keyboard; updates source, standalone bundle and PWA cache key. |
| #120 | Open Draft; base #118 | Strict JSON validator reconciliation for v1.2 simulator; hardens prototypes, accessors, symbols, sparse arrays, cycles, UTF-8 byte counting and deep-freezes registry metadata. Not production integration. |

## Key integration and contract findings

### #94–#101 release line: one merge, not seven
#94–#100 are closed-unmerged candidate PRs. #101 is the first actual merge to main in that sequence. The merged release is a standalone WebPlayer snapshot derived from #93; it does not include the full native firmware/DSP chain. This resolves the historical ambiguity between a candidate release branch and mainline deployment.

### Dual 911 and 921 hard sync
#102 is a WebWorklet dual-911 parity branch; #103 adds ordered oscillator hard sync in C and JS. Both are stacked and should be checked against the later module extraction and current #196/#229 firmware source. The sync destination IDs are append-only to preserve existing patch destination indices. #225 later distinguishes 3 dedicated VCO-SYNC trigger routes from generic AUDIO/CV routes; this is the correct kind of typed separation, but renderer effect proof remains necessary.

### Native panel MIDI versus stock V16
#104 defines a custom native M55 firmware panel output. It does not describe stock V16. #107 provides a diagnostic hint rather than automatic profile switching. #108 records an owner-observed one-way V16 session and appropriately avoids turning that observation into a universal claim that V16 cannot transmit MIDI. The user's later physical MIDI enumeration requirement must be retained as a hardware regression gate.

### Preset bank: 16 persistent positions and INIT
#105 clarifies the difference between stored presets and a RAM-only INIT working buffer. #115 later enforces the physical 16-position constraint with 13 built-in positions (12 factory + INIT) and three user slots, retaining a fourth historical storage object ID/offset as reserved. This is a material change from earlier 12+4 persistent bank descriptions and must be included in any later migration analysis.

### MIDI parameter control versus complete state sync
#106 adds a bounded 15-field CC40–54 control map. #110–#112 add a versioned transactional snapshot exchange for those 15 fields. The PR descriptions explicitly state that this is not complete patch FullState/RESYNC. Do not treat successful StateSync v1 as synchronization of cables, sequencer patterns, macros, FX, bank metadata or complete patch identity.

### USB host audio double-render prevention
#116 addresses a concrete routing issue: local M55 rendering duplicates host-returned USB audio while the host is playing. The candidate mutes local M55 output only while USB host audio OUT alternate setting is active, then restores it. This should be verified against current firmware and physical routing; simulator tests alone do not prove all real host/device configurations.

### v1.2 registry prototype
#118/#120 are simulator-only registry/validator work. They must not be conflated with the production M55 patch model, runtime renderer or firmware bank. A strict JSON validator can prove input safety and schema conformance, not that every module/cable is implemented in DSP.

## Follow-up verification
1. Compare #102 dual-911 WebWorklet code with #87 and current WebPlayer. Determine which line is authoritative and verify the full release/panic/retrigger tests are present.
2. Verify #103 hard-sync C/JS implementation is still present in the selected current engine and that #225's typed sync routes correspond to actual renderer behavior.
3. Verify #104 channel-15 panel output and #106 channel-16 parameter input remain separate in #213/#217 and current firmware; preserve the physical stock V16 vs native M55 distinction.
4. Trace #105/#115 bank position and storage-offset decisions into #169/#178/#196/#229 migration logic. Specifically test all legacy saved indices, reserved slot behavior and INIT separation.
5. Verify #109 panic publication race and range preservation fixes in current source; do not assume because the branch is an ancestor that the exact code survived later refactors.
6. Keep #110–#112 StateSync v1 clearly labelled as a 15-parameter partial snapshot. Define a separate complete patch-state protocol only if owner-approved and required.
7. Verify #116 USB host audio exclusive route against current firmware and actual USB audio host use. Check MIDI remains available when audio is muted.
8. Confirm #117 SDK mirror workflow still preserves pinned source and binary hashes, and that package SHA-256 manifests remain mandatory.
9. Keep #118/#120 simulator registry separate from production runtime until an explicit schema adoption and migration decision.

## Governance
Read-only historical audit. No PR was merged, no product source was changed, no firmware was flashed, and no licence was changed by this Control Room action.