# Gemini — onafhankelijke technische auditbrief
**Project:** Moog System 55 / M-VAVE FM-1 Pocket emulator  
**Repository:** https://github.com/d5vnphr62h-lang/moog55  
**Auditbasis:** branch `claude/fm1link-autoselect-platform-2026-12-18`  
**Auditcommit:** `bb96b3f1ee237ecb6d50cf4c32fce225c74c8617`  
**Pull request:** #54 (Draft, niet gemerged)  
**Basisbranch:** `main` — laat deze ongemoeid.

## 1. Opdracht
Voer een onafhankelijke, kritische audit uit van de volledige repository en de huidige projectstatus. Behandel deze audit als een nieuwe second-opinion: verifieer claims rechtstreeks in broncode, tests, documentatie, buildconfiguratie en Git-geschiedenis. Neem eerdere beoordelingen niet als bewijs over.

Lever bevindingen met exacte bestandspaden, regelnummers, reproduceerbare testcommando's en ernst. Maak zelf geen commits, push geen code en merge geen PR's. Stel patches voor, maar voer ze niet door.

## 2. Projectcontract en harde ontwerpgrenzen
- Doel: eigen emulatie van Moog Synthesizer/System 55 op een M-VAVE FM-1-achtige Pocket interface; geen kopiëren van Roland-firmware, presets of beschermde bibliotheken.
- FM-1 UI: kleine landscape-interface, herkenbare fysieke bediening en feedbackdisplay.
- Klavier: exact 27 muzikale toetsen, F3–G5. Geen toetsen omzetten naar extra menu- of functietoetsen.
- Schermcontract: 240×240 LCD/canvas waar dit in de implementatie van toepassing is.
- Hardware heeft intern geheugen; geen SD-slot veronderstellen.
- Webplayer: standalone distributie; controleer dat `dist/m55-pocket.html` reproduceerbaar overeenkomt met de bron/build.
- Fysieke verbinding: USB-C en BLE-MIDI, met expliciete poortselectie en tweerichtingsbesturing waar de runtime/hardware dit ondersteunt.
- Firmwareprofielen zijn gescheiden: **stock V16**, **RemoteFM1 custom firmware**, en historische/aparte **FM1 Open V14**. Verwar deze profielen of hun protocolcaptures niet. V14 is geen actueel testdoel.
- Patchproductindeling: 12 vaste patches + 4 gebruikerspatches. Een bestaand 13-patch testpakket is testdata/regressie en mag niet als productindeling worden geïnterpreteerd.
- Signaaldomeinen moeten expliciet blijven: AUDIO, CV, GATE, TRIGGER.
- Geen claims over fysieke hardwarevalidatie op basis van alleen hosttests.

## 3. Huidige Git-status die je moet verifiëren
- PR #54 is Draft en niet gemerged.
- Laatste bekende head op moment van schrijven: `364317a0dd01d510ba4a171ffc3db83e0f87aaec`.
- Branch: `claude/fm1link-autoselect-platform-2026-12-18`.
- PR #54 wijzigt README, standalone dist, MIDI-docs, tests, FM1LINK-bron en UI. Controleer actuele branch en main zelf; archiveer ook eventuele onverwachte verschillen.
- GitHub Actions run #50240127928 op deze head was **success** (rebuild standalone bundle + volledige hosttestsuite). Verifieer dit opnieuw in GitHub, inclusief welke jobs/tests daadwerkelijk liepen.
- Geen wijziging aan `main` gevraagd of toegestaan. Geen merge uitvoeren.

## 4. Auditspoor A — MIDI inputselectie en platformdetectie (PR #54)
Controleer `web/fm1link.js`, `web/ui.js`, relevante tests en docs.

Verifieer:
1. Eerste gebruik met exact één verbonden FM-1-ingang: auto-selectie alleen die ingang.
2. Meerdere FM-1-ingangen bij eerste gebruik: geen willekeurige keuze.
3. Bewuste keuze van gebruiker, inclusief expliciet 'geen ingang': niet overschrijven door auto-selectie.
4. Later ontdekte tweede ingang: eerste selectie blijft staan; tweede krijgt geen handler.
5. Geselecteerde input disconnect: handler wordt verwijderd, callback ruimt input-owned noten op; geen stilzwijgende USB↔BLE failover.
6. Dezelfde poort-ID reconnect: alleen die poort wordt opnieuw gebonden.
7. Expliciete overschakeling: oude handler weg, nieuwe handler actief.
8. Geen dubbele event delivery, echo of cross-routing tussen USB en BLE.
9. Configvalidatie: `inputChosen` boolean, ontbrekende/ongeldige opslag, `inputId` type/lege waarde/stale ID. Een stale disconnected ID moet bewaard kunnen blijven; valideer niet door te eisen dat hij op dat moment in de actuele poortlijst staat.
10. User-agent mag browserfamilie/platform helpen herkennen, maar mag niet als bewijs van rendering engine gelden. Runtime capability detection (zoals `navigator.requestMIDIAccess`) is beslissend.
11. UI-meldingen mogen niet ten onrechte beweren dat alle iOS browsers dezelfde engine gebruiken of Web MIDI ondersteunen.

Beoordeel ook of de test assertions echt gedrag testen of alleen interne velden/handlers. Test ten minste het ontvangen van events en disconnect/reconnect-semantiek.

## 5. Auditspoor B — MIDI note ownership, transport en STOP/PANIC
Controleer `web/ui.js`, `web/fm1link.js`, sequencer/arp code, engine en tests.

- Note On en Note Off moeten dezelfde eigenaar, output, channel en route gebruiken, ook na wijzigingen van geselecteerde output/channel.
- Een Note Off van sequencer mag een identieke pitch van fysieke toetsen of een andere bron niet vroegtijdig beëindigen.
- Repeated same-pitch notes en overlap/FIFO-gedrag moeten expliciet zijn.
- Input disconnect moet hardware-input-owned noten vrijgeven; output disconnect moet output-owned noten opruimen zonder een ander apparaat of kanaal te raken.
- Geen broad CC123 naar niet-gerelateerde MIDI-apparaten/kanalen.
- STOP/PANIC moeten deterministisch zijn en kritieke Note Off/gate releases mogen niet verloren gaan.
- Controleer echo- en feedbacklussen: USB input niet automatisch naar dezelfde USB output; BLE idem; geen USB↔BLE bridge zonder expliciete configuratie.
- Maak onderscheid tussen muzikale noten, control/CC, transport/clock, host feedback en RESYNC.
- `RESYNC` komt voor in architectuurdocumentatie als toekomstig contract. Verifieer of er al concrete code bestaat; verzin geen implementatie of testcontract als dit nog niet bestaat.
- Controleer timing/queueing en dat host I/O, USB/BLE, logging en displaywerk niet in een realtime DSP callback terechtkomen.

## 6. Auditspoor C — DSP en module-integratie
Controleer broncode, headers, patch graph, tests en buildsystemen. Besteed bijzondere aandacht aan:
- 921 oscillator
- 904A filter
- 911 envelope generator
- 902 VCA
- 984 mixer
- polyBLEP/aliasing, oversampling, ladderfilter stabiliteit en clipping
- voice allocation en note stealing
- sample-rate/frame timing, event queue overflow en deterministic behavior
- signaaltypecompatibiliteit AUDIO/CV/GATE/TRIGGER
- poly/mono gedrag, envelope retrigger, gate ownership
- eventuele discrepantie tussen documentatie, mock/stub code en daadwerkelijk werkende DSP.

Maak per module duidelijk: geïmplementeerd, gedeeltelijk, stub, alleen gedocumenteerd, of getest. Noem niet “geïntegreerd” zonder concrete patch graph- en testbewijzen.

## 7. Auditspoor D — FM-1 UI en hardwarecontract
- Exact 27 toetsen F3–G5 (controleer zowel visuele UI als MIDI-note mapping).
- Geen verborgen functietoetsen die het 27-key contract schenden.
- 240×240 feedbackdisplay: werkelijke afmetingen, rendering en leesbaarheid.
- Knoppen/encoders en feedback: toets of UI-acties overeenkomen met de fysieke FM-1-controls.
- Landscape op iOS/Android Chrome; benoem browserbeperkingen feitelijk.
- USB-C/BLE-MIDI: onderscheid tussen mocks/hosttests en echte hardware.
- Geen SD-slot aannemen; interne geheugenbeperkingen en opslagcapaciteit controleren.
- Webplayer audio start/testgeluid en interacties: controleer werkelijke functionaliteit, niet alleen visuele knoppen.

## 8. Auditspoor E — patches, data, assets en licenties
- Controleer de 12+4 productpatchindeling en het afzonderlijke 13-patch regressiepakket.
- Verifieer herkomst en licentie van alle presets, samples, tabellen, iconen, afbeeldingen en code.
- Controleer dat geen Roland S-700/S-760 ROM, firmware, preset of sampledata zonder toestemming is opgenomen.
- Controleer eventuele Moog trademark/copyright claims; beschrijf project als onafhankelijke emulatie waar nodig.
- Identificeer ongebruikte assets, dubbele bestanden, oude build artifacts, verlaten branches en stale docs.
- Stel veilige cleanup voor, maar verwijder niets en wijzig geen bestanden.

## 9. Auditspoor F — build, CI, distributie en repositoryhygiëne
- Voer volledige hosttests uit volgens `tests/run_all.sh` en relevante C-tests.
- Controleer CI-workflows en of failures echt blocking zijn.
- Verifieer standalone bundle rebuild en reproduceerbaarheid.
- Controleer build op schone checkout en benoem niet-gecommitte of ontbrekende gegenereerde bestanden.
- Controleer scripts op platformafhankelijkheden, onveilige shellconstructies en verborgen externe afhankelijkheden.
- Controleer README/documentatie op verouderde instructies en tegenstrijdige firmwareversies.
- Maak onderscheid tussen codekwaliteit, testdekking, CI en hardware-validatie.

## 10. Verplichte testmatrix
Rapporteer PASS / FAIL / NOT TESTED met bewijs:
- 0→1 FM-1 input auto-select.
- 2 inputs bij eerste start: geen auto-select.
- 1→2 na selectie: bestaande input blijft.
- Disconnect actieve auto-selected input: geen failover.
- Reconnect dezelfde ID: correcte rebind.
- Expliciete keuze andere input: één handler, één event.
- Geen dubbele input delivery/echo.
- Note ownership bij gelijke pitches van verschillende bronnen.
- Output disconnect/reconnect en route capture.
- STOP/PANIC en kritieke releases.
- 13-patch regression suite.
- AUDIO/CV/GATE/TRIGGER compatibility.
- 27 toetsen F3–G5.
- 240×240 display.
- Standalone rebuild.
- iOS runtime capability versus UA detection.
- USB-C/BLE fysieke tests apart als NOT TESTED tenzij daadwerkelijk uitgevoerd.

## 11. Gewenste deliverables
Lever één auditrapport met:
1. Executive summary: projectstatus en grootste risico's.
2. Findings gerangschikt Critical / High / Medium / Low / Informational.
3. Per finding: bestand + regel, concreet scenario, impact, reproduceerstappen, bewijs en voorgestelde fix.
4. Testmatrix PASS/FAIL/NOT TESTED.
5. Architectuur-/integratiekaart: wat werkt echt, wat is stub/proposal, wat ontbreekt.
6. Licentie- en provenance-overzicht met onzekerheden expliciet.
7. Repository cleanup-voorstellen (geen verwijderingen uitvoeren).
8. Geprioriteerde roadmap: P0 blockers, P1 correctness, P2 quality, P3 future architecture.
9. Review van PR #54 specifiek: wat behouden, aanpassen, splitsen of terugdraaien.
10. Een korte lijst met vragen die alleen de eigenaar kan beantwoorden.

## 12. Auditregels
- Wees onafhankelijk en kritisch; bevestig geen claims zonder bewijs.
- Geen code pushen, geen commits, geen PR merge, geen wijziging aan main.
- Geen firmware/protocol aannames op basis van browser mocks.
- Geen RESYNC, AUv3, simultaneous USB+BLE of firmware flashing claimen als geïmplementeerd tenzij code en tests dit aantonen.
- Geen geheime sleutels, tokens of persoonlijke gegevens opnemen in rapport.
- Citeer precieze paden, regels, commit SHA's en testresultaten.
- Als iets niet reproduceerbaar is, label het NOT VERIFIED en beschrijf waarom.

**Doel:** een bruikbare, onafhankelijke technische second opinion die de eigenaar kan gebruiken om de volgende ontwikkelstappen te prioriteren.


## Addendum — audit baseline and follow-up

The pinned baseline for the independent audit was PR #54 head `bb96b3f1ee237ecb6d50cf4c32fce225c74c8617`. The earlier SHA in this brief was a stale intermediate branch commit and must not be used as the audit baseline. A subsequent integrator follow-up moves MIDI port-name escaping to the UI rendering boundary: `web/fm1link.js` retains raw port names; `web/ui.js` escapes dynamic labels at HTML sinks; `tests/fm1link.integration.test.js` asserts the raw-data contract and log escaping; `dist/m55-pocket.html` is synchronized. Please audit the follow-up commit separately from the pinned baseline and check for other dynamic HTML sinks.
