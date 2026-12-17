# Gemini — onafhankelijke technische audit PR #41 (2026-12-17)

## Doel van deze opdracht
Voer een onafhankelijke, grondige code- en architectuuraudit uit van de tweerichtings-MIDI-implementatie voor de M-VAVE FM-1 in de M55 Pocket / Moog System 55-webplayer. Focus op veiligheid, MIDI-semantiek, USB-C/BLE-transport, browsercompatibiliteit, testdekking en publicatie-integriteit.

**Dit is een feedback-only review.** Wijzig geen repositorybestanden, maak geen branch of PR, merge niets, wijzig geen licenties en flash geen firmware. Lever bevindingen met exacte bestandsnamen, regelnummers, reproduceerbare scenario's en concrete oplossingsvoorstellen. Onderscheid bewezen feiten, broncode-inferenties en onbevestigde hardwareaannames.

## Repository en exacte PR-snapshot
- Repository: https://github.com/d5vnphr62h-lang/moog55
- PR #41 (current rebased implementation): https://github.com/d5vnphr62h-lang/moog55/pull/40
Historical source PR #38: https://github.com/d5vnphr62h-lang/moog55/pull/38
- Branch: `feature/midi-io-safety-final-2026-12-17`
- PR-aanmaak snapshot: `57766e57fb28500266a2071b1a419361ba012a3b`; actuele implementatie-head na MIDI OUT-integratie: `67b8f9fd9bc5ffc28c2c71220b45b117bf803b1b`; base bij aanmaak `90ab499532a33ee9582e0f8a77182418edf534a9`.
- Base: `main`
- PR-status: open, draft; GitHub rapporteert mergeable=true. `main` is sindsdien enkele niet-overlappende documentatiecommits vooruit.
- De volledige PR-diff en alle gewijzigde bestanden zijn via de PR-link beschikbaar. Beoordeel de volledige diff van PR #41 en vergelijk de eerdere PR #38 voor de geschiedenis; PR #41 is opnieuw op de actuele `main` toegepast om verouderde UI-/DSP-bestanden niet terug te zetten.

## Alle gewijzigde bestanden in PR #41
- `dist/m55-pocket.html`
- `docs/FM1_MIDI_TWOWAY_BLE.md`
- `feedback/inbox/2026-12-17_chatgpt-midi-safety-fixes.md`
- `feedback/inbox/2026-12-17_claude_midi-tweerichting.md`
- `tests/fm1link.integration.test.js`
- `tests/fm1link.test.js`
- `tests/run_all.sh`
- `web/fm1link.js`
- `web/ui.js`

### Wat er in de code zit
1. `web/fm1link.js`
   - Decoder voor FM-1 toetsen (kanaal 16, noten 53–79), functieknoppen (kanaal 15), encoders (CC16–22) en MASTER (CC7/39), volgens de RemoteFM1-mapping; die mapping is niet op stock V16-hardware bevestigd.
   - MIDI-learn voor CC/noot naar encoder- of knopdoel.
   - MIDI-uitgangsfuncties `send`, `noteOn`, `noteOff`, `cc`, `allNotesOff`; default route is one recognized FM-1 output.
   - Outputport scan en `statechange` refresh.
   - Validatie van learned targets, opgeslagen mappings en encoder-volgorde; escaping van dynamische monitorwaarden.
2. `web/ui.js`
   - FM-1 MIDI-monitor, portlijst, learnbediening, testnoot, optionele MIDI OUT-schakelaar voor virtuele toetsen plus sequencer/arp-noten, en bediening van de virtuele M55 via binnenkomende MIDI-events.
   - MIDI OUT staat standaard UIT; als AAN stuurt hij noten op kanaal 1 naar maximaal één als FM-1 herkende uitgang; uitschakelen stuurt CC123 All Notes Off.
3. `tests/fm1link.test.js`
   - Decoder- en unit-tests, inclusief veiligheidscontroles.
4. `tests/fm1link.integration.test.js`
   - Mocked Web MIDI toegang, input/output enumeration, statechange, permission denial, Uint8Array learn, port-name escaping en testnoot-routing.
5. `tests/run_all.sh`
   - Integreert de MIDI-tests in de repositorytests.
6. `dist/m55-pocket.html`
   - Gegenereerde standalone HTML-bundel. Deze is opnieuw gegenereerd uit de canonieke `web/`-bestanden; de UI-scriptinhoud is exact gesynchroniseerd met `web/ui.js`.
7. `docs/FM1_MIDI_TWOWAY_BLE.md`
   - Huidige transport-/firmwarebeperkingen, meetprotocol en keuzeroutes.
8. `feedback/inbox/2026-12-17_chatgpt-midi-safety-fixes.md`
   - Implementatie- en verificatienotitie.
9. `feedback/inbox/2026-12-17_claude_midi-tweerichting.md`
   - Korte notitie van Claude; geen nieuwe transportimplementatie.
10. `.github/workflows/ci.yml`
    - Hosttests en controle dat `dist/m55-pocket.html` reproduceerbaar overeenkomt met de bronbestanden.

## Gelinkte code en context die mee beoordeeld moeten worden
Lees de huidige branch-snapshot van deze bestanden waar aanwezig, en vergelijk zo nodig met `main`:
- `web/index.html`, `web/style.css`, `web/fm1link.js`, `web/ui.js`
- `web/transport.js` — bestaande sequencer-/arp-transport; onderscheid dit van de MIDI-hardwaretransportlaag.
- `web/audio.js`, `web/m55-worklet.js`, `web/model.js`, `web/patches.js`, `web/lcd.js`
- `web/sw.js`, `web/manifest.webmanifest`
- `tests/fm1link.test.js`, `tests/fm1link.integration.test.js`, `tests/run_all.sh`
- `tools/build_standalone.py`
- `.github/workflows/ci.yml`, `.github/workflows/pages.yml`
- `docs/REFERENCES.md`, `docs/FM1_VS_M55_MAPPING.md`, `docs/FIRMWARE_READINESS_2026-12-17.md`
- Relevante upstream-protocolinformatie die in `docs/REFERENCES.md` wordt genoemd: M-VAVE `fm1_open`, RemoteFM1 `proto/rfm1.h`. Behandel RemoteFM1 en stock FM-1 firmware V16 als twee verschillende firmwarepaden.

`docs/PROTOCOL.md` en `docs/BUTTON-LABELS.md` zijn in de huidige branch niet aanwezig; neem niet aan dat die bestaan.

## Verificatiestatus die je moet respecteren
- De GitHub Actions-run voor de oorspronkelijke PR #38 op commit `308659d3ec8e4e1eae1c79d00096294f5cc0a97a` slaagde voor de volledige `sh tests/run_all.sh`-job. Voor PR #41 is de volledige run nog niet bevestigd; controleer de meest recente workflow-run en met name de stap `Rebuild standalone player and verify committed bundle`.
- Een eerdere geïsoleerde harness van ChatGPT meldde 8/8 FM1LINK unit-tests en de integratietest geslaagd. Dat is niet hetzelfde als browser- of hardwarevalidatie.
- Er is geen fysieke FM-1, USB-C, BLE-MIDI, Android of iPhone test uitgevoerd.
- Er is geen bewijs dat stock firmware V16 encoderbewegingen of MASTER als MIDI uitstuurt.
- Er is geen bewijs dat stock V16 de MIDI-outputberichten gebruikt om zijn eigen synth of UI/LED's aan te sturen.
- iOS Safari heeft geen Web MIDI. Maak geen claim dat Chrome op iOS Web MIDI biedt; iOS-browserenginebeperkingen verschillen van Android Chrome.
- De huidige `FM1LINK.connect()` vraagt `requestMIDIAccess({sysex:false})`; SysEx-LED/schermfeedback is niet geïmplementeerd.

## Auditvragen — graag concreet beantwoorden

### A. Correctheid en veiligheid
1. Zijn alle waarden die via MIDI-poortnamen, logregels, promptvelden en localStorage in `innerHTML` terechtkomen veilig gevalideerd/ge-escaped? Zoek alle sinks, niet alleen de reeds aangepakte monitor.
2. Zijn de whitelist, learned mappings, encoder-volgorde en modes volledig gevalideerd bij zowel laden als muteren?
3. Is de MIDI-learn-semantiek correct voor Note On/Off, CC momentary buttons, absolute encoders, relative 2's complement en relative-64? Wat gebeurt er bij wrap-around, initial value, herhaalde events en twee controls die dezelfde CC delen?
4. Is er een mogelijkheid tot stuck notes bij disconnect, browser visibilitychange, portstatechange, lost Note Off of dubbele input? Wat moet PANIC/all-notes-off doen?
5. Kan de FM-1-detectie op basis van alleen poortnaam fout-positieven of fout-negatieven geven? Is een expliciete gebruikerskeuze noodzakelijk?
6. Is TEST-NOOT werkelijk beperkt tot het bedoelde apparaat, en wordt Note Off gegarandeerd verstuurd als er een fout optreedt of de pagina wordt verborgen?

### B. Functionele MIDI-richting
1. Wat is werkelijk al aangesloten van virtuele FM-1/M55 → fysieke FM-1? Controleer dat MIDI OUT alleen bij expliciete AAN-status virtuele toetsen en sequencer/arp-noten stuurt; encoder-/knop-CC-thru is nog niet aangesloten. Controleer callsites in de volledige code.
2. Worden uitgaande noten op een kanaal/poort gestuurd dat stock FM-1 V16 accepteert? Maak onderscheid tussen FM-1 als MIDI-controller en FM-1 als MIDI-soundmodule.
3. Worden incoming events op de juiste manier naar 27 toetsen F3–G5, functietoetsen, encoders en MASTER vertaald?
4. Is er een echte expliciete poortselectie nodig in de UI, in plaats van broadcast naar alle outputs?
5. Ontstaat dubbele input wanneer USB en BLE tegelijk verbonden zijn? Ontwerp een deduplicatie-/primary transport-regel.

### C. USB-C, BLE-MIDI en platformcompatibiliteit
1. Scheid USB MIDI, Web MIDI, WebUSB en BLE-MIDI. Geef geen generieke uitspraak dat "USB-C werkt".
2. Verifieer de host/device-rollen en USB descriptors waar broninformatie beschikbaar is. Is de FM-1 een USB-MIDI device voor Android/desktop-hosts?
3. Beoordeel Android Chrome: permission flow, USB OTG/host, BLE-MIDI pairing, reconnect, poortidentiteit en mogelijke beperkingen.
4. Beoordeel desktop Chrome/Edge en iOS Safari apart. Onderzoek iOS alleen als platformbeperking; presenteer geen niet-geteste third-party browser als bewezen.
5. Is een aparte native bridge/app nodig voor iOS, en hoe kan die later dezelfde event-API aanbieden?
6. Verifieer of stock V16 BLE-MIDI werkelijk bidirectioneel is. RemoteFM1-protocol is geen bewijs voor stock V16.

### D. Architectuur en teststrategie
1. Stel één transport-API voor boven USB/BLE, zonder de bestaande sequencer-/audio-transportklasse `web/transport.js` te verwarren met hardware-MIDI.
2. Definieer input/output port lifecycle, explicit selection, reconnect, errors, duplicate filtering, note state, panic en teardown.
3. Geef aan welke events en feedback echt ondersteund worden; implementeer geen LED/scherm-SysEx zonder betrouwbare protocolbron en expliciete test.
4. Stel tests voor: connect/disconnect, portstatechange, dual USB+BLE, permission denial, stale port, lost note-off, duplicate note, relative encoder wrap, malicious port names, MIDI learn invalid targets, output-only FM-1 routing.
5. Review of de gegenereerde `dist/m55-pocket.html` exact uit `web/` komt; de CI moet dit met `tools/build_standalone.py` en `git diff --exit-code` bewaken.

### E. Publicatie en testbaarheid voor externe tester
1. `.github/workflows/pages.yml` deployt uitsluitend op push naar `main` (of handmatige workflow_dispatch). Het bouwt `dist/m55-pocket.html` vanuit `web/` en publiceert als `_site/index.html`.
2. Bevestig dat wijzigingen in PR #41 de bestaande GitHub Pages-site-URL niet veranderen. De gebruiker heeft die URL al aan een Android-/computergebruiker gestuurd; de URL moet identiek blijven na merge en volgende releases.
3. Controleer of de PWA/service-worker en standalone build geen cache- of stale-version-problemen introduceren.
4. Maak een minimale externe testchecklist voor Android Chrome + USB-C en Android BLE-MIDI, met exacte stappen en ruwe MIDI-data die de tester moet terugrapporteren.

## Gewenste output
Lever één auditrapport met:
- **P0/P1/P2/P3** bevindingen, bestandsnaam + regelnummer + impact + concrete fix.
- Een tabel met bewezen / afgeleid / hardware-onbevestigd voor USB, BLE, MIDI input/output, V16, RemoteFM1 en iOS.
- Callsite-inventaris: welke virtuele handelingen sturen nu werkelijk MIDI naar hardware?
- Een transport-API-voorstel en minimale regressietestmatrix.
- Een 10–15 minuten Android-testprotocol voor de externe tester.
- Een expliciete merge-aanbeveling: blokkeren / klaar na fixes / veilig te mergen.
- Geen codewijzigingen, geen firmwareflash en geen licentieadvies als juridisch feit.

## Belangrijke projectgrenzen
- Behoud de FM-1 herkenbare landscape UI, mini-display en 27 toetsen.
- De webplayer is een test-/ontwikkelhost voor de uiteindelijke FM-1-firmware, geen generieke synth UI.
- Geen firmwareflash zonder afzonderlijke expliciete toestemming en herstelplan.
- Geen licentiewijzigingen. MPL-2.0 koers voor eigen M55-code; GPL-3.0 RemoteFM1-code niet kopiëren naar MPL-core.
- Geen Roland S760- of andere derde-partijpresets/code kopiëren.
