# Gemini — onafhankelijke audit FM-1 USB/BLE MIDI en V16 LED-feedback

**Opdracht: feedback-only.** Geen codewijzigingen, branches, PR's, merges, firmwareflash of licentiewijzigingen.

## Exacte snapshots
- Repository: https://github.com/d5vnphr62h-lang/moog55
- Actuele kandidaat PR #42: https://github.com/d5vnphr62h-lang/moog55/pull/42
- PR #42 head bij aanmaak: 47bea90f7f110b755f36fbd30106ab803a63f2ed
- PR #42 base: main (eaf8782ca55ee2c6075707ea7a10fa766f019b44)
- Bron-PR met Claude/maintainer-transportverbeteringen: PR #38 https://github.com/d5vnphr62h-lang/moog55/pull/38
- PR #38 branch: claude/midi-twoway-fm1-2026-12-17; laatst gecontroleerde head 2b5039530ecd95bae3718b6784607908ef14151d. Deze branch is sterk achtergelopen op main en mag niet rechtstreeks gemerged worden omdat ze oudere UI-/DSP-bestanden bevat.
- PR #41 is al samengevoegd naar main: MIDI OUT voor virtuele toetsen/sequencer/arp, Note Channel en All Notes Off.
- PR #42 brengt nuttige PR #38-verbeteringen over op de actuele mainline en behoudt PR #41-functionaliteit.

## Alle gewijzigde bestanden van de oorspronkelijke PR #38
- dist/m55-pocket.html
- docs/FM1_MIDI_TWOWAY_BLE.md
- docs/FM1_VS_M55_MAPPING.md
- docs/REFERENCES.md
- feedback/inbox/2026-12-17_chatgpt-midi-safety-fixes.md
- feedback/inbox/2026-12-17_claude_midi-tweerichting.md
- feedback/inbox/2026-12-17_gemini_independent_audit_pr38.md
- feedback/inbox/2026-12-17_gemini_independent_audit_pr40.md
- feedback/inbox/2026-12-17_gemini_independent_audit_pr41.md
- tests/fm1link.integration.test.js
- tests/fm1link.test.js
- tests/run_all.sh
- web/fm1link.js
- web/style.css
- web/ui.js

Lees de volledige diff van PR #38, alle bovenstaande bestanden op de branch en de volledige diff van PR #42. PR #38 bevatte meer dan een korte notitie: de latere branch bevat expliciete MIDI-poortselectie, stock-vs-RemoteFM1 profielscheiding en V16-key-LED-mirroring. Gebruik PR #38 als bron/historie en PR #42 als actuele reviewtarget.

## Wat PR #38 toevoegde
1. Explicit input/output selection: precies één MIDI-input en één MIDI-output; geen USB+BLE input-merge; geen automatische failover; geselecteerde port-ID blijft bewaard en wordt alleen opnieuw gekoppeld wanneer dezelfde port terugkeert; output naar één gekozen port; broadcast alleen via expliciete API-call; USB/BLE-labels zijn hints op basis van portnaam, geen bewezen transportidentiteit.
2. Protocolprofielen: STOCK MIDI is standaard; REMOTE FM1 is opt-in met channel 16 notes 53–79, channel 15 buttons, CC16–22 encoders en MASTER CC7/39. Stock V16 panel encoder-/MASTER-/functieknop-output is niet gedocumenteerd; MIDI-learn kan alleen werkelijk ontvangen berichten mappen.
3. Stock V16 key LED mirror: opt-in toggle; Note On/Off nummers 0–26 op het ingestelde Effect Channel; geen SysEx; bij port-/channelwissel en reconnect worden LEDs opgeschoond.
4. TEST-NOOT: alleen beschikbaar bij geselecteerde uitgang die als FM-1 herkend wordt; Note Off wordt naar dezelfde captured output-ID gestuurd.
5. Safety/lifecycle: dynamic port names/logs escaped; input selection/disconnect detaches handler and releases held notes; selected output reconnect triggers stale note/LED cleanup; MIDI learn whitelist and stored encoder mode; integration tests for port selection, disconnect/reconnect, output targeting and no silent failover.

## Wat PR #41 op main heeft toegevoegd en PR #42 moet behouden
- Optionele MIDI OUT-schakelaar, standaard UIT.
- Virtuele keyboard-noten en sequencer-/arpeggiator-noten worden naar de expliciet gekozen output gestuurd.
- Configureerbare Note Channel die overeen moet komen met FM-1 GLO → Note Channel.
- CC123 All Notes Off bij uitschakelen of wisselen van geselecteerde output.
- Veilige MIDI-learn, whitelist, HTML escaping, Uint8Array Web MIDI support.
- CI-check die standalone HTML herbouwt en git diff --exit-code -- dist/m55-pocket.html uitvoert.

## Gewijzigde bestanden in PR #42
- dist/m55-pocket.html
- docs/FM1_MIDI_TWOWAY_BLE.md
- docs/FM1_VS_M55_MAPPING.md
- tests/fm1link.integration.test.js
- tests/fm1link.test.js
- web/fm1link.js
- web/style.css
- web/ui.js

## Gelinkte code die verplicht mee te lezen is
- web/fm1link.js — Web MIDI permission, input/output enumeration, explicit port IDs, stock/RemoteFM1 profile, MIDI learn, safe output, LED messages, reconnect cleanup.
- web/ui.js — FM-1 MIDI monitor, explicit input/output selectors, Note Channel, Effect Channel, STOCK/REMOTE profile, MIDI OUT toggle, key LED mirror, virtual keyboard and transport callsites.
- web/style.css — selector and monitor styling.
- web/index.html, web/audio.js, web/m55-worklet.js, web/model.js, web/patches.js, web/transport.js, web/lcd.js — surrounding application and audio/transport context.
- tests/fm1link.test.js, tests/fm1link.integration.test.js, tests/run_all.sh — behavior and regressions.
- tools/build_standalone.py, dist/m55-pocket.html — generated player correctness.
- .github/workflows/ci.yml, .github/workflows/pages.yml — host validation and publication.
- docs/FM1_MIDI_TWOWAY_BLE.md, docs/FM1_VS_M55_MAPPING.md, docs/FIRMWARE_READINESS_2026-12-17.md, docs/REFERENCES.md — claims, constraints and evidence.
- feedback/inbox/2026-12-17_claude_midi-tweerichting.md — Claude's original USB/BLE scope note.

## Evidence base: separate facts from assumptions

### Stock FM-1 V16
- M-VAVE's manual describes USB as standard USB-MIDI, BLE-MIDI, MIDI IN, MIDI receive Note On/Off/Pitch Bend/CC and physical keyboard/ARP/SEQ note output on configured Note Channel 1–16.
- Official V16 release notes document external FX CC controls and key-LED control using note numbers 0–26 on configured Effect Channel. The notes state that LED messages do not trigger the synth.
- Neither manual nor release notes document stock V16 encoder-turn, MASTER-pot or function-button MIDI output. Do not infer this from RemoteFM1.
- Manufacturer manual does not prove a specific Android phone's OTG power/cable support or Web MIDI behavior in a particular browser build.

### RemoteFM1 (different custom firmware)
- Its own source documents the channel 15/16 panel-event map and SysEx/LED/screen transport.
- Do not attribute RemoteFM1 capabilities to stock V16. No RemoteFM1 code may be copied into the MPL-2.0 M55 core.

### Browser platforms
- Web MIDI is a secure-context API and requires permission.
- Desktop Chrome/Edge and Android Chrome are plausible routes; confirm actual runtime behavior.
- iOS Safari does not expose Web MIDI. Do not claim Chrome on iOS provides it.
- Web MIDI does not expose a reliable standardized USB-vs-BLE transport field. Port-name hints are not proof.
- USB-C describes the connector, not USB host/device role. FM-1 is documented as a USB-MIDI peripheral for a host; phone requires host/OTG and suitable cable/power.

## Required audit questions

### 1. Code correctness and safety
- Inspect every innerHTML sink and verify that port names, log text, learned targets, profile/mode values, option values and IDs are safely validated/escaped.
- Verify selected input/output lifecycle, statechange behavior, reconnect under same ID, no silent failover and no duplicate USB/BLE input.
- Check whether onDisconnect releases all held notes and whether output reconnect sends appropriate cleanup without cutting unrelated channels.
- Review MIDI OUT Note On/Off pairing, captured output ID/channel per held note, output switching while keys are held, visibility/background behavior, lost Note Off and CC123 behavior.
- Verify that changing Note Channel clears notes on the old channel before switching.
- Verify key LED mirror sends only notes 0–26 on Effect Channel, only to selected FM-1 output, and never enables automatically.
- Verify LED cleanup when mirror is disabled, output/channel changes, input/output disconnects, reconnects and page teardown.
- Review MIDI-learn relative modes, especially relative-64 wrap-around and ABS/REL/REL64 captured at learn time.

### 2. Functional two-way behavior
- Inventory all callsites that send output: virtual key press/release, sequencer, arpeggiator, TEST-NOOT, key LED mirror.
- Confirm physical input notes from stock V16 control M55 without echo loops.
- Confirm that physical V16 panel encoders/buttons/MASTER are not falsely claimed as supported; only actual captured messages can be learned.
- Confirm Note Channel selector is separate from Effect Channel selector.
- Identify missing functions: CC70–93 external FX control, CC7 master, CC11 expression, pitch bend, encoder/knob output. State explicitly which are not implemented.

### 3. USB-C / BLE / Android / iOS
- Distinguish Web MIDI from WebUSB; class-compliant USB-MIDI is the first route.
- Verify Android Chrome permission, USB OTG, BLE-MIDI pairing, input/output enumeration, port IDs, reconnect and simultaneous USB/BLE behavior.
- Test desktop Chrome/Edge separately.
- State clearly that current iOS Safari path is unsupported; propose CoreMIDI native bridge only as future architecture.
- Do not infer actual stock V16 BLE service advertisement without hardware capture.

### 4. Key LED protocol evidence
- Independently verify V16 release note's notes 0–26 / Effect Channel / no synth trigger claim.
- Check key index mapping against physical key order: virtual note F3–G5 mapped to LED indices 0–26.
- Verify whether velocity 127 and Note Off are accepted, and whether Note On velocity 0 should be used instead.
- Assess if Effect Channel may overlap Note Channel and whether that causes unexpected behavior.

### 5. Testing and publication
- Review all unit and integration tests; identify missing cases.
- Verify the full GitHub Actions run for PR #42: standalone rebuild consistency and complete sh tests/run_all.sh.
- Check that existing Pages workflow still publishes only from main, uses the same repository Pages target, and PR #42 does not alter the published URL.
- Provide an external tester protocol for Android Chrome, first USB-C then BLE, with exact steps and raw MIDI bytes to record.

## Required output
- P0/P1/P2/P3 findings, file/line, impact, fix.
- Proven / inferred / hardware-unverified matrix for stock V16, RemoteFM1, USB, BLE, Android Chrome and iOS.
- Callsite inventory for all MIDI output routes.
- Transport and key LED protocol assessment.
- Android 10–15 minute test protocol.
- Merge recommendation (block / merge after fixes / safe to merge).
- No repository edits or firmware flash.

## Sources
- M-VAVE FM-1 manual, MIDI Connectivity (standard USB-MIDI, BLE-MIDI, Note Channel 1–16): https://manuals.plus/m/fed77eccf0549da2237168c69eb42e9a00fb34239d9440cbeae1bbc9143dd9ea.pdf
- M-VAVE official V16 firmware release notes (FX CCs and key LED note 0–26 on Effect Ch): https://forum.m-vave.com/topic/23
- M-VAVE FM-1 product page: https://www.m-vave.com/product?id=fm-1
- M-VAVE FM1 Open (separate V14 line): https://github.com/m-vave/fm1_open
- RemoteFM1 protocol: https://github.com/Quixotic7/RemoteFM1/blob/main/proto/rfm1.h
- MDN Web MIDI API: https://developer.mozilla.org/en-US/docs/Web/API/Web_MIDI_API
- MIDI Association BLE-MIDI: https://midi.org/midi-over-bluetooth-low-energy-ble-midi

**Project boundaries:** preserve recognizable FM-1 landscape UI and 27 keys; no firmware flashing without explicit owner approval and recovery plan; no license changes; no third-party firmware/preset copying; no claim of hardware verification until tester supplies measurements.