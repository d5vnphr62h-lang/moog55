# OVERDRACHTSBRIEF — M55 POCKET
## Volledige hardwareport van de WebPlayer naar de M-VAVE FM-1

- Datum: 27 december 2026
- Project: Moog Modeler 55 / M55 Pocket
- Repository: `d5vnphr62h-lang/moog55`
- Onderzoeksbranch: `audit/m55-ble-central-test`
- Vastgestelde onderzoeks-HEAD bij publicatie: `d1bb2bc6a24acdcf9887390d37d39e02627ee1b8`
- Platformrepository: `charlesvestal/fm1-base`
- Vastgepinde platformbaseline: `aa9042691c1a51c9c0360a708e9f94196cbd4e8`
- Status: architectuuronderzoek en technische voorbereiding; geen implementatieautorisatie

## 1. Opdracht en einddoel

De bestaande M55 Pocket-firmware is niet voldoende. De fysieke FM-1 moet een volwaardig zelfstandig M55-instrument worden en daarnaast als fysieke controller voor de M55 WebPlayer kunnen functioneren.

Het doel is geen beperkte firmwareversie met enkele extra parameterpagina's, maar een volledige native hardwarevertaling van de WebPlayer: dezelfde bedoelde synthesizerfuncties, parameterbetekenissen, modulelogica en hoorbare parameterrespons, aangepast aan de fysieke bediening en het 240 × 240-display.

De WebPlayer is de functionele referentie. Een geslaagde build of hosttest bewijst geen hardwarepariteit.

## 2. Repositories en uitgangspositie

### Moog Modeler 55
- Repository: `d5vnphr62h-lang/moog55`
- Onderzoeksbranch: `audit/m55-ble-central-test`
- Vastgestelde HEAD bij overdracht: `d1bb2bc6a24acdcf9887390d37d39e02627ee1b8`
- Oorspronkelijke kandidaat PR #150: `373528928e3bdb6e2ca0eb0918e711fe61a0dc7f`
- PR #150 blijft Draft/HOLD en mag niet worden gewijzigd of gemerged.

### FM-1-platform
- Repository: `charlesvestal/fm1-base`
- Vastgepinde baseline: `aa9042691c1a51c9c0360a708e9f94196cbd4e8`
- Gebruik deze baseline voor reproduceerbaar onderzoek, tenzij een afzonderlijk goedgekeurde reden bestaat om hiervan af te wijken.

## 3. Bestaande technische bouwstenen

### WebPlayer
- `web/model.js` — centrale parameterbeschrijving, bereik/schaal, formattering, modulepagina's en patchvalidatie.
- `web/ui.js` — gebruikersinterface en bediening.
- `web/m55-worklet.js` — JavaScript AudioWorklet-engine.
- `web/patches.js` — presets en patchgegevens.
- `web/lcd.js` — LCD-weergave.
- `web/fm1link.js` — FM-1 MIDI-communicatie.
- `web/transport.js` — sequencer- en arpeggiatortransport.
- `web/audio.js` — audio-opbouw en FX-signaalpad.
- `web/style.css` — visuele vormgeving.

### Native DSP
- `engine-c/m55_dsp.c`
- `engine-c/m55_dsp.h`
- `engine-c/modules/` — moduleprimitieven en tests.
- `dsp-c/` — oudere/referentie-engine; niet verwarren met de actuele `engine-c/`.

### Firmware
- `firmware/app/app.c`
- `firmware/app/app.h`
- `firmware/app/factory_patches.c`
- `firmware/app/user_patches.c`
- `firmware/app/patch_state.h`
- `firmware/app/fm1.toml`

## 4. Gewenste gemeenschappelijke architectuur

Ontwikkel één gemeenschappelijke M55-specificatie voor:
- modules en module-identificaties;
- parameter-ID's, datatypes, grenzen, standaardwaarden en eenheden;
- lineaire/logaritmische schalen, enumwaarden en formattering;
- moduleverbindingen en patchkabels;
- patch-, FX-, sequencer- en arpeggiatorgegevens;
- bedieningsgebeurtenissen en eventsemantiek;
- presetstatus en opslagversies.

Daaruit volgen twee presentatielagen:
1. WebPlayer-interface in JavaScript.
2. Native FM-1-interface in C.

Beide interfaces gebruiken hetzelfde parameter- en eventcontract. Daaronder blijven de JavaScript AudioWorklet-engine en native C DSP-engine afzonderlijke implementaties die met gemeenschappelijke testvectors worden vergeleken.

Niet de HTML-interface kopiëren naar de FM-1. Het native ontwerp gebruikt de volledige 240 × 240 pixels en behoudt dezelfde informatiearchitectuur en herkenbare modulepresentatie.

## 5. Displayvereisten

Het volledige 240 × 240-display moet functioneel worden benut.

Gewenste schermen:
- HOME: modulaire signaalstructuur, herkenbare modules, actieve module en presetstatus.
- Modulepagina's: VCO 1–3, Noise, Mixer, VCF, EG/dual 911, LFO, VCA, FX/Reverb, Sequencer, Arpeggiator en Output.
- Parameterpagina: vier duidelijk herkenbare parameterposities met naam, actuele waarde, encoderfeedback en paginering.
- Patchweergave: bron-/bestemmingsmodules en patchverbindingen; wijzigen waar de fysieke bediening dat ondersteunt.

Gebruik uitsluitend werkelijk aanwezige FM-1-knoppen en encoders. Fysieke layout en toetsen zijn leidend.

## 6. Functionele pariteit

Inventariseer en port systematisch:
- VCO 1–3, waveform, range, fine tuning, pulse width, FM en sync;
- Noise en mixer;
- VCF cutoff, resonance en modulatie;
- ADSR en dual 911-envelopes;
- LFO en VCA;
- FX, delay, drive en reverb;
- modulatiebronnen, bestemmingen en patchkabels;
- presets en opslag;
- pattern-sequencer en Roland 960-achtige sequencer;
- arpeggiator;
- globale keyboardinstellingen;
- MIDI-routing.

Een functienaam in de interface is geen bewijs dat de parameter de bedoelde DSP-functie aanstuurt.

## 7. Hoorbare DSP-pariteit

Voor elke parameter moet een traceerbare keten worden aangetoond:

Standalone:
`fysieke encoder → parameter-event → patch state → C DSP → hoorbaar resultaat`

WebPlayer:
`WebPlayer-control → parameter-event → patch state → JavaScript DSP → hoorbaar resultaat`

Gebruik dezelfde patches, parameterwaarden, noten en testcondities. Rapporteer verschillen in schalen, normalisatie, timing, filtering, modulatie en output.

Geen claims over volledige klankpariteit zonder meetbare testresultaten.

## 8. FM-1-controller voor de WebPlayer

Twee expliciete werkmodi zijn vereist.

### Standalone Synth
- FM-1 produceert zelfstandig M55-geluid.
- Alle fysieke bediening werkt lokaal.

### WebPlayer Controller
- FM-1 bestuurt de WebPlayer via MIDI.
- Knoppen en encoders hebben dezelfde bedoelde functies als de native interface.
- Note On/Off, MIDI-output, reconnect en echo-preventie zijn correct.
- Geen dubbele noten of MIDI-echo.

RemoteFM1-berichten mogen niet zonder bewijs worden toegeschreven aan standaard M-VAVE V16-firmware. Gebruik het compatibele RemoteFM1-profiel expliciet en houd stock MIDI gescheiden. Exacte RemoteFM1-interoperabiliteit is nog hardware-pending.

## 9. Acceptatieplan

### UI
- Alle pagina's benutten het display.
- Alle modules zijn bereikbaar.
- Alle waarden, geselecteerde module en parameter zijn zichtbaar.
- Bedieningsmapping volgt de echte FM-1-layout.

### Parameters en DSP
- Iedere encoder heeft een aantoonbare parameterkoppeling.
- Schalen, grenzen en eenheden komen overeen met het gemeenschappelijke model.
- Iedere relevante parameter heeft een aantoonbaar effect.
- C/JS-testvectors en modulatie-/patchverbindingstests slagen.

### MIDI
- Note On/Off, encoders, knoppen, MIDI-echo, outputselectie en reconnect.
- Sequencer- en arpeggiatorrouting.

### Hardware
Fysieke FM-1-tests voor display, alle encoders en toetsen, FX, filter, oscillatoren, envelopes, LFO, sequencer, arpeggiator, presets, MIDI in/out en audio-uitgang.

### Bewijsklassen
- **CI-PROVEN** — test geslaagd op exacte commit.
- **NUMERIEK ONDERBOUWD** — berekeningen en C/JS-pariteit aangetoond.
- **UNVERIFIED** — nog niet afdoende onderzocht.
- **HARDWARE-PENDING** — fysieke FM-1-test ontbreekt.

## 10. Governance

1. PR #150 niet wijzigen of mergen.
2. Verdere ontwikkeling uitsluitend op de geïsoleerde onderzoeksbranch, tenzij expliciet anders goedgekeurd.
3. Geen firmware flashen zonder expliciete toestemming.
4. Geen licenties wijzigen.
5. Geen bestaande bestanden overschrijven zonder voorafgaande controle.
6. Geen wijzigingen aan de FM-1-platformrepository zonder expliciete noodzaak en goedkeuring.
7. Hostsimulatorresultaten nooit als hardwarebewijs presenteren.
8. Belangrijke wijzigingen voorzien van tests en reproduceerbare CI-resultaten.
9. Moog M55, FM Tune/FM1UNE en Roland S-760 strikt gescheiden houden.

Gebruikerstestapparatuur: fysieke M-VAVE FM-1, USB-C-kabel, iPhone en Nubia Android-toestel met Android 16. Geen zelfstandige computer beschikbaar; ontwerp de testprocedure daarom zo dat fysieke validatie met deze apparaten uitvoerbaar is.

## 11. Eerste werkzaamheden

Begin niet met firmwarewijzigingen.

1. Volledige functie-inventarisatie van `web/model.js`, `web/ui.js`, `web/m55-worklet.js` en native firmware.
2. Per functie vastleggen: WebPlayer-implementatie, C-engine, firmware-integratie, fysieke bediening, displaypresentatie, testbewijs en ontbrekende onderdelen.
3. Volledige C/JS DSP-pariteitsaudit.
4. Gemeenschappelijke parameterspecificatie ontwerpen, inclusief gevolgen voor bestaande patches en opgeslagen instellingen.
5. Displayontwerp opstellen na controle van de werkelijke fysieke FM-1-layout.
6. Gefaseerd implementatieplan met afzonderlijke test- en acceptatiecriteria.
7. Pas daarna implementeren op de geïsoleerde testbranch.

## 12. Definitieve acceptatievoorwaarde

De kandidaat slaagt pas wanneer het volledige display bruikbaar is, alle relevante WebPlayer-functies fysiek bereikbaar zijn, bediening en parameterbetekenissen kloppen, DSP-respons aantoonbaar is, C/JS-pariteit de afgesproken criteria haalt, standalone gebruik werkt, controllergebruik werkt en de hardwareacceptatietests daadwerkelijk zijn uitgevoerd.

**Eindprincipe:** we bouwen geen beperkte firmware die toevallig M55-geluid produceert. We bouwen de fysieke M-VAVE FM-1 om tot een volwaardige hardwarebediening van dezelfde M55-synthesizer die in de WebPlayer bestaat.
