# FM-1 firmware — audit and handover to ChatGPT
**Datum:** 2027-01-02  
**Doel:** één actuele overdracht voor vervolgwerk aan de firmware die op de fysieke M-VAVE FM-1 draait. Dit document voorkomt dat een volgende ChatGPT-sessie reeds uitgevoerde audits en tests opnieuw uitvoert.

> **Scope:** uitsluitend de native FM-1/M55 Pocket-firmware in `firmware/`, de bijbehorende C-engine/targetbuild, opslag, scherm, fysieke bediening, MIDI/BLE en installatie-/recovery-gates.  
> **Niet deze scope:** de browser-WebPlayer als product, FM Tune/FM1UNE, Interspecs als projectimplementatie, Roland S-760 of de RemoteFM1 AUv3-core. WebPlayer-resultaten gelden niet als firmwarebewijs.

## 1. Eerst lezen — actuele bronnen van waarheid

1. Dit document.
2. Werkissue [#168 — Roadmap naar werkbare M55-firmware](https://github.com/d5vnphr62h-lang/moog55/issues/168), inclusief de nieuwste comments; de comments bevatten de uitvoeringslog en eigenaarbeslissingen.
3. [PR #203 — M55 HOME controls, redraw and parameter feedback](https://github.com/d5vnphr62h-lang/moog55/pull/203), de actuele firmwarecandidate-lijn.
4. `firmware/README.md`, `firmware/docs/`, `ROADMAP.md` en `HANDOVER.md` alleen als achtergrond. De bestaande root-`HANDOVER.md` en `ROADMAP.md` bevatten oudere webplayer/firmware-status en zijn niet leidend voor de actuele PR #203-status.

**Exacte firmwarecodebasis voor deze overdracht:** PR #203 head `67bb45fe4e2d85ca822000c5d30805202ed9b603`, branch `work/m55-controls-redraw-2026-12-31`, base `claude/m55-integration-2026-12-31`. PR #203 is Draft/open; nog niet samengevoegd.

## 2. Wat is sinds de vorige audit uitgevoerd

### Live sequencer-/arp-edits
- PR #209 is gemerged in de PR #203-branch, niet naar `main`.
- PR #209 head: `361b0d8297b41787b78e7030c8f31e1497eddcee`.
- Merge commit in #203-lijn: `67bb45fe4e2d85ca822000c5d30805202ed9b603`.
- Wijziging: SEQ/960/ARP-edits worden tijdens playback naar de actieve playback-snapshot gesynchroniseerd zolang playback bij het getoonde preset hoort. Na presetwissel wordt de koppeling verbroken, zodat edits van het nieuwe zichtbare preset de oude lopende playback niet wijzigen.
- CI op PR #209: M55 FM-1 host validation run `53225182408` SUCCESS; user-patch persistence run `53225182413` SUCCESS.
- Dit is host/CI-bewijs. Geen fysieke audio-/hardwareacceptatie.

### Exact-head host- en targetbewijs op PR #203 head `67bb45fe`
- SUCCESS: FM-1 host validation, M55 host validation, C/JavaScript host tests, persistence en fm1-base storage.
- FM-1 target package workflow run: `53225921570`; targetbuild/packagegeneratie slaagden, maar de workflow als geheel stond bij de laatste controle nog op QUEUED omdat de afhankelijke FM1Kit static package/recovery audit nog liep.
- De FM1Kit-job `164827620017` was QUEUED. Behandel deze audit dus als **OPEN**, niet als PASS.
- HOME simulator-screenshots zijn gegenereerd en bekeken: overview, volgende modulecursor, K2-waarde bijgewerkt en SAVE-prompt. Dit zijn simulatorbeelden, geen foto's van fysieke hardware.

### Exact-head package-identiteit
Artifact `M55-Pocket-FM1-dev-package`, ID `18436805259`:
- ZIP: 836,646 bytes; SHA-256 `efea9bfdad29e9a7ebd211f8d4cbb9a8dbef4c9a0365b27387f9f789cffcbead`.
- `m55pocket.fwsc`: 617,092 bytes; SHA-256 `373b1a13813f70f2aabbe8b6d08d80d4b4233ee3a2edee5db547e7afb059996b`.
- `sizes.json`: flash 219,544; RAM 42,684; pool 273,860; ramtext 3,752; app_slot 581,564 bytes.
- Deze hashes identificeren het package van exact head `67bb45fe`. Ze zijn geen bewijs van fysieke installatie of runtime.

Screenshotartifact `M55-HOME-cursor-screenshots`, ID `18435019639`, ZIP SHA-256 `5108e99190cb4a8e6afc5b66b07c8d768d5ac82bc53e9006efc80ed92a63e4e7`.

De volledige uitvoering en artifactverwijzingen staan in [issue #168 comment 8295204222](https://github.com/d5vnphr62h-lang/moog55/issues/168#issuecomment-8295204222).

## 3. Huidige status — bewijsniveaus gescheiden

| Onderdeel | Status | Interpretatie |
|---|---|---|
| FM-1 hosttests op #203 exact head | **PASS** | Host/simulatorbewijs; geen hardwarebewijs |
| M55 hosttests op #203 exact head | **PASS** | Hostbewijs |
| C/JS hosttests en persistence/storage | **PASS** | Host-/opslagtests |
| PI32v2/FM-1 target package build | **PASS** | Exact-head pakket gebouwd |
| FM1Kit static package/recovery audit | **OPEN / QUEUED** | Laatste verplichte geautomatiseerde pakketgate |
| Package- en screenshot-hashes | **GECONTROLEERD** | Artifact-identiteit vastgelegd |
| Fysieke FM-1 boot/UI/knoppen/audio/SEQ | **NIET GETEST op exact head** | Eigenaarstest vereist |
| MIDI device enumeration/connectiviteit | **KNOWN REGRESSION / OPEN** | Eigenaar meldde dat de FM-1 na een recente firmwarebuild niet meer zichtbaar was als MIDI-device |
| BLE reconnect/stress en USB MIDI op hardware | **OPEN** | Aparte fysieke bewijsruns nodig |
| Controller-only modus | **NIET BESCHIKBAAR** | Firmware blijft lokaal reageren terwijl ze controllerberichten uitzendt; expliciete ontwerpbeslissing vereist |

Eerdere eigenaarshardwarefeedback: een V0.9-build vulde het FM-1-scherm niet volledig; V0.9 werd daarna gemeld als oplossing voor de zwarte band/ongebruikte schermruimte. Een latere candidate toonde alle 32 patches, maar de eigenaar meldde tegelijk dat de FM-1 niet meer als MIDI-device beschikbaar/zichtbaar was. Behandel dit als een afzonderlijke regressie die opnieuw op de huidige firmware moet worden gecontroleerd. De huidige exact-head #203 simulatorresultaten bewijzen niet dat deze hardwareproblemen opgelost zijn.

## 4. Eerstvolgende acties — volgorde verplicht

1. **Poll uitsluitend de bestaande exact-head FM1Kit-job `164827620017`** en workflow run `53225921570`. Start niet opnieuw een gelijkwaardige audit voordat de bestaande job een terminale status heeft.
2. Als die audit PASS is: controleer dat het rapport bij exact package/FWSC-hash `373b1a13813f70f2aabbe8b6d08d80d4b4233ee3a2edee5db547e7afb059996b` hoort. Bij FAIL: lees de concrete failure en maak alleen een gerichte fix.
3. Controleer vlak voor integratie opnieuw PR #203: head, base, Draft-status en alle checks. De roadmap in #168 autoriseert, zodra alle gates groen zijn, #203 uitsluitend te integreren in `claude/m55-integration-2026-12-31` — **niet** in `main`.
4. Na die integratie: **stop en vraag de eigenaar om fysieke FM-1-acceptatie**. Niet flashen namens de eigenaar.
5. Vraag de eigenaar om per test de firmwareversie, package SHA-256, datum, apparaat/flashvariant en ruwe observatie vast te leggen:
   - boot en versieweergave op HOME;
   - SELECT versus SEL en navigatie;
   - K1–K4 op HOME en modulepagina's;
   - SAVE, overwrite, reload en persistentie;
   - SEQ/960/ARP starten, live aanpassen, preset wisselen en STOP;
   - geen stuck notes of ongewenste MIDI-notes;
   - FM-1 verschijnt als MIDI-input en blijft verbonden; USB en BLE als aparte runs.
6. Repareer alleen afwijkingen die uit deze eigenaarstest blijken. Houd Patch Matrix/cable-editing apart en gefaseerd: ontwerp → read-only navigatie → kabel toevoegen/verwijderen → amount → save. Oscilloscope is later werk.

## 5. MIDI-controllerprotocol — niet opnieuw implementeren zonder ruwe log

De firmware/WebPlayer-codeaudit wees op deze verwachte mapping:
- Muzikale toetsen: MIDI channel 1, Note On/Off.
- Fysieke knoppen: channel 15, Note IDs 0–13.
- Encoders: channel 15, CC16–22, relative-64.

De WebPlayer moet expliciet het profiel `REMOTE FM1` gebruiken; `STOCK MIDI` negeert de panelberichten. Dit is een protocolmatch op basis van code, geen volledige fysieke interoperabiliteitstest. De eigenaar meldde eerder een BLE-MIDI-verbinding met toets-/presetwerking; die beperkte historische test bewijst niet de volledige encoder-/knopmapping of de huidige firmware. De concrete meetprocedure staat in [issue #168 comment 8295133825](https://github.com/d5vnphr62h-lang/moog55/issues/168#issuecomment-8295133825).

**Niet doen:** geen protocolwijziging voordat een actuele ruwe USB- of BLE-MIDI-log is vastgelegd. iOS Safari/Chrome hebben geen Web MIDI; gebruik voor de eerste volledige browsercontrole Android Chrome + USB-C. Houd USB en BLE als afzonderlijke bewijsruns.

## 6. Werkgrenzen — voorkom dubbel werk en scopevermenging

- PR #203 is de actuele native firmware/HOME/control-lijn. PR #209 is al in deze branch geïntegreerd; implementeer live SEQ/960/ARP-sync niet opnieuw.
- PR #207 is WebPlayer/UI. Groene checks daar bewijzen geen firmwarepariteit.
- PR #204 blijft uitgesloten van deze integratie; die raakt DSP en target `main`.
- De oude root-`HANDOVER.md` beschrijft grotendeels een oudere webplayer/firmware-architectuur. Gebruik die niet als actuele teststatus.
- De firmware is native PI32v2/FM-1; een `.fwsc` package is niet hetzelfde als een RemoteFM1 `.rfm1` AUv3-core.
- Interspecs levert generieke MIDI-contracten/fixtures; het is geen vervanging voor producttests in deze repo.
- FM Tune/FM1UNE en Roland S-760 blijven afzonderlijke producten en repositories.

## 7. Niet toegestaan zonder afzonderlijk akkoord

- Geen flashen, ook niet als de build- en static-recovery-gates groen zijn.
- Geen release/publicatie of merge naar `main`.
- Geen licentie- of copyrightwijziging.
- Geen branchverwijdering of PR sluiten als opruimactie.
- Geen claim “hardware getest”, “werkt op de FM-1” of “MIDI opgelost” zonder actuele fysieke testgegevens.

## 8. Werkwijze voor iedere volgende sessie

- Begin met dit document en de nieuwste commentaren op #168; controleer daarna live GitHub-status van de genoemde HEAD/PR/job. Deze tekst is een overdracht, geen vervanging voor een actuele statuspoll.
- Herhaal geen reeds geslaagde exacte-head tests zolang de commit en relevante inputs ongewijzigd zijn. Als de code/head wijzigt, voer de bijbehorende tests opnieuw uit en leg commit SHA + run-ID vast.
- Werk één blocker tegelijk af. Per stap: doel, exacte commit, bestanden gewijzigd, reden, testcommando's, run-ID's/resultaten, artifacts/hashes en resterende onzekerheid.
- Schrijf bevindingen en besluiten terug in issue #168 en/of een gerichte firmware-`docs/`-notitie. Alleen chatrapportage is onvoldoende.
- Bij onzekerheid: markeer OPEN en vraag om het ontbrekende bewijs; vul niets in op basis van WebPlayer-gedrag of simulatorbeelden.
