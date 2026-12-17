# Gemini — onafhankelijke technische audit PR #38 (2026-12-17)

## Opdracht
Voer een onafhankelijke, feedback-only audit uit van de tweerichtings-MIDI-implementatie voor de M-VAVE FM-1 in de M55 Pocket / Moog System 55-webplayer.

Wijzig geen repositorybestanden, maak geen branch of PR, merge niets, wijzig geen licenties en flash geen firmware. Lever bevindingen met exacte bestanden/regelnummers, reproduceerbare scenario's en concrete oplossingsvoorstellen. Onderscheid bewezen feiten, broncode-inferenties en onbevestigde hardwareaannames.

## Repository
- Repository: https://github.com/d5vnphr62h-lang/moog55
- PR: https://github.com/d5vnphr62h-lang/moog55/pull/38
- De PR-branch wordt door de maintainer opnieuw gebaseerd op de actuele `main`; beoordeel de nieuwste PR-head, niet een oudere commit.
- Scopebestanden: `web/fm1link.js`, `web/ui.js`, `web/style.css`, `tests/fm1link.test.js`, `tests/fm1link.integration.test.js`, `tests/run_all.sh`, `dist/m55-pocket.html`, `docs/FM1_MIDI_TWOWAY_BLE.md`, `docs/FM1_VS_M55_MAPPING.md`, `docs/REFERENCES.md`.

## Functionele scope
1. STOCK MIDI is standaard; REMOTE FM1 is een apart, expliciet profiel. RemoteFM1 protocoldata mag niet als bewijs voor stock V16 worden behandeld.
2. Er wordt maximaal één MIDI-input en één MIDI-output tegelijk geselecteerd. Geen automatische USB/BLE failover en geen gecombineerde inputstreams.
3. TEST-NOOT is beperkt tot de expliciet geselecteerde FM-1-output; Note On en Note Off moeten naar exact dezelfde poort worden gestuurd.
4. Optionele MIDI NOTE OUT is standaard uit. Als de gebruiker het inschakelt en een als FM-1 herkende uitgang selecteert, worden virtuele toetsen en sequencer/arpeggiator-noten op de afzonderlijk ingestelde Note Channel uitgestuurd. Binnenkomende fysieke noten worden niet terugge-echo'd.
5. Optionele key-LED-mirroring gebruikt stock V16 Note On/Off-noten 0–26 op Effect Ch; niet verwarren met RemoteFM1 SysEx.
6. Input switch/disconnect moet alle extern aangehouden noten vrijgeven. Output reconnect moet All Notes Off op Note Channel sturen en de gespiegeld key-LEDs wissen.
7. MIDI-learn gebruikt aparte `learnMode` voor STOCK en RemoteFM1's `mode` voor REMOTE FM1. Geleerde encoder-mappings moeten de gekozen modus opslaan.
8. HTML-escaping moet alle dynamische monitorvelden omvatten, inclusief poortnamen en logs.
9. De standalone HTML moet exact reproduceerbaar zijn met `python3 tools/build_standalone.py`.

## Auditvragen
- Zoek MIDI echo/feedback loops, stuck-note risico's, note-off verlies, dubbele USB/BLE input, foutieve outputpoortselectie en kanaalverwarring tussen Note Channel en Effect Ch.
- Controleer statechange, disconnect/reconnect, permission-denied, no-Web-MIDI en page-visibility scenario's.
- Controleer dat TEST-NOOT en virtuele MIDI OUT nooit onbedoeld naar andere instrumenten broadcasten.
- Controleer stock V16 claims tegen `docs/REFERENCES.md` en officiële M-VAVE bronnen; markeer ongeteste hardwareclaims expliciet.
- Controleer dat iOS Safari niet als Web MIDI-compatibel wordt voorgesteld en dat Chrome op iOS niet zonder bewijs als ondersteund wordt bestempeld.
- Controleer dat de UI op de herkenbare FM-1 landscape-layout blijft en dat de 27 toetsen behouden zijn.
- Controleer CI: standalone rebuild/diff, volledige host tests en de bestaande 911/902/984-enginevalidatie.

## Grenzen
- Geen fysieke FM-1, USB-C, BLE of Android/iOS-hardwaretest is door deze opdracht bewezen.
- Stock V16 encoder-/knop-/MASTER-uitvoer is niet aangetoond.
- Geen WebUSB, RemoteFM1 SysEx-displaybesturing, firmwareflash of licentiewijziging binnen deze PR.
- Geef geen algemene goedkeuring op basis van alleen een groene unit-test; rapporteer afzonderlijk host-CI en hardwarestatus.
