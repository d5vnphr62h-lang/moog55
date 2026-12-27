# M55 Pocket — technische functie-inventarisatie (voorlopig)

- Datum: 27 december 2026
- Repository: `d5vnphr62h-lang/moog55`
- Onderzoeksbranch: `audit/m55-ble-central-test`
- Onderzochte commit: `d1bb2bc6a24acdcf9887390d37d39e02627ee1b8`
- Status: broncode-inspectie; geen implementatiewijzigingen en geen nieuwe CI-run in deze inventarisatie
- Doel: overdraagbare nulmeting voor volledige native FM-1-port van de M55 WebPlayer

> **Bewijswaarschuwing:** deze inventarisatie is een broncode-audit op de genoemde commit. Aanwezigheid van code, een editorpagina of een testscript bewijst op zichzelf geen correcte end-to-end werking of fysieke hardwarepariteit. Waar integratie, mapping of testresultaat niet expliciet is vastgesteld, staat dit als UNVERIFIED of HARDWARE-PENDING.

## 1. Repository- en architectuurbevindingen

Er zijn twee C-engine-mappen:
- `engine-c/`: actuele, uitgebreidere native engine en modules.
- `dsp-c/`: oudere/referentie-engine.

Een audit die alleen `dsp-c` vergelijkt met de WebPlayer geeft dus geen betrouwbaar beeld van de actuele native implementatie. De firmware-buildconfiguratie in `firmware/app/fm1.toml` noemt de DSP-bronbestanden onder de firmwareboom (`dsp/`) en synchronisatie/buildstappen moeten worden meegenomen om exact vast te stellen welke engine op target wordt gebouwd.

Belangrijke WebPlayer-bestanden:
- `web/model.js`: parameterdefinities, formattering, normalisatie, modulepagina's, patch-validatie.
- `web/ui.js`: bediening en presentatie.
- `web/m55-worklet.js`: AudioWorklet synth-engine.
- `web/audio.js`: audio graph en FX-signaalpad.
- `web/patches.js`: patchdata.
- `web/transport.js`: transport.
- `web/fm1link.js`: MIDI-link.
- `web/lcd.js`: LCD-weergave.

Belangrijke native bestanden:
- `engine-c/m55_dsp.c/.h`
- `engine-c/modules/`
- `firmware/app/app.c`
- `firmware/app/patch_state.h`
- `firmware/app/factory_patches.c`
- `firmware/app/user_patches.c`
- `firmware/app/fm1.toml`

## 2. Parameter- en modulemodel

De broninspectie van `web/model.js` leverde 82 parameter-ID-definities op via de gebruikte definitiepatronen, plus dynamisch aangemaakte kabelparameter-ID's. De modulepagina-structuur groepeert parameters in 17 modulegroepen. Dit zijn broncode-extractietellingen, geen claim dat 82 fysieke controls bestaan.

Het model bevat:
- parameterdefinities met minimum, maximum, type, formattering en get/set-logica;
- lineaire en logaritmische normalisatie;
- afronding voor integer-, enum- en bool-waarden;
- modulepagina's met vier parameterposities per pagina;
- dynamische parameter-ID's voor kabels in de vorm `cable:FROM>TO`;
- patchvalidatie en module-/kabelcompatibiliteit.

### Functiematrix

| Functiegroep | WebPlayer/model | C-engine | Firmware/bediening | Voorlopige status |
|---|---|---|---|---|
| VCO 1–3 | Wave, range, fine, level, PW, FM | Oscillatorvelden en DSP aanwezig | Editorpagina's/encoders aanwezig; exacte semantische mapping nog per parameter vergelijken | UNVERIFIED |
| Waveformselectie | Ja | Ja | Ja, mapping en enumvolgorde vergelijken | UNVERIFIED |
| Range/fine tuning | Ja | Frequentie en fine-centsvelden aanwezig | Geen volledige gelijkwaardige fine/range mapping aangetoond | UNVERIFIED |
| PWM/FM/sync | Ja | PW/FM en oscillatorverwerking aanwezig | Encoder-naar-DSP-keten per parameter testen | UNVERIFIED |
| Noise | Level en kleur | White/pink noise en mix aanwezig | Noise-bediening en kleurselectie niet volledig aangetoond | UNVERIFIED |
| Mixer | Per oscillator en noise | Mixer-module aanwezig | Native mix-bediening bestaat; exacte koppeling controleren | UNVERIFIED |
| VCF | Cutoff, resonance, EG/LFO-modulatie | 904A en modulatievelden aanwezig | Cutoff/resonance editor; modulatiebesturing controleren | UNVERIFIED |
| Legacy EG | ADSR | Legacy envelope aanwezig | Native envelopepagina | UNVERIFIED |
| Dual 911 | EG-A/EG-B met delay/ADSR | 911-primitief en twee onafhankelijke envelope-states in actuele renderpad aangetroffen | EG-A/EG-B pagina's; alle velden en triggers testen | CI-PROVEN alleen waar bestaande exacte tests dit aantonen; verder UNVERIFIED |
| LFO | Wave, rate, PMD, AMD | LFO en bijbehorende velden aanwezig | Native LFO-pagina | UNVERIFIED |
| VCA | Gain, curve, LFO | 902/VCA-verwerking aanwezig | Native GLO/VCA-pagina | UNVERIFIED |
| FX | Drive, delay, reverb | FX-parameters en verwerking aanwezig | FX- en Reverb-pagina's | UNVERIFIED |
| Modulatie/patchkabels | Dynamische kabel-ID's en patchgraph | Kabelstructuur en compatibiliteitsvalidatie aanwezig; volledige graph-pariteit nog niet aangetoond | Geen volledige kabel-editor aangetoond | UNVERIFIED |
| Presets | Web patchschema en validatie | Native patchstructuur | Factory- en user-patchbeheer | UNVERIFIED |
| Pattern sequencer | UI en transport | Geen volledige sequencertransport in C-engine README; firmware heeft eigen scheduler | Native seq-editor en scheduler | UNVERIFIED |
| Moog 960 | WebPlayer-bediening | Geen volledige 960-transportimplementatie in C DSP aangetoond | Native 960-configuratie/editor en scheduler aanwezig | UNVERIFIED |
| Arpeggiator | WebPlayer-bediening/transport | Geen volledige ARP-transportimplementatie in C DSP aangetoond | Native ARP scheduler/editor aanwezig | UNVERIFIED |
| Keyboard/global | Poly, octave, glide, bend | Engine ondersteunt meerdere voices, bend en glide | Firmware forceert mono bij presetselectie in de onderzochte code; octave/keyboardbediening aanwezig | Functioneel verschil vastgesteld |
| MIDI | Note, panel, bend, EXT en FM-1-link | Eventtypen en queue aanwezig | USB/BLE, note ownership, panel MIDI subset | UNVERIFIED; RemoteFM1 hardware-pending |

## 3. Native firmwarebediening: concrete observaties

De onderzochte `firmware/app/app.c` bevat:
- vier edit-encoders `EN_K1` t/m `EN_K4`;
- PRESET-encoder voor presetselectie;
- SELECT-encoder voor pagina-/cursorselectie in contextafhankelijke modi;
- ALGORITHM-encoder voor sequencer-/arpeggiator-/960-selectie;
- EDIT-lock;
- ENV, LFO, GLO en FX-paginatoetsen;
- afzonderlijke SEQ-, ARP-, PLAY- en REC-logica;
- octave down/up;
- note ownership en MIDI-doorsturing.

De vier edit-encoders passen de vier parameters van de actuele firmwarepagina aan. Dit is niet automatisch dezelfde pagina- of parameterindeling als `web/model.js`.

De firmware bevat aparte inputfuncties voor `seq_input()`, `s960_input()` en `arp_input()`. Deze hebben eigen contextafhankelijke encoderrollen. Daarom moet de toekomstige gedeelde bedieningsspecificatie onderscheid maken tussen parameter-edit-events, navigatie-events en transport-/step-events.

### Vastgesteld verschil
In de onderzochte presetselectiecode wordt `p.poly_mode = false` gezet. De firmware forceert dus mono bij presetselectie, ook al ondersteunt de engine meerdere voices. Dit is een expliciet native/WebPlayer-gedragsverschil dat in het gemeenschappelijke contract moet worden opgelost of als bewuste, gedocumenteerde targetbeperking moet worden geaccepteerd.

## 4. DSP-integratie en correctie op eerste lezing

De actuele `engine-c/m55_dsp.c` bevat calls naar modulefuncties voor onder andere:
- 921 oscillator;
- 984 mixer;
- 904A filter;
- 902/VCA;
- 911 envelope.

In de rendercode is een `dual_911`-pad aangetroffen met afzonderlijke EG-A/EG-B voice-state. Dit betekent dat de actuele broncode verder is dan de oudere README-tekst die zegt dat de 911-primitief nog niet in de productie-renderketen is geschakeld.

**Correctie:** een eerdere voorlopige lezing classificeerde 911-integratie als niet aangetoond. Die classificatie is voor de actuele `engine-c` ingetrokken. De productie-integratie is in broncode aangetroffen; volledige parameter-, trigger-, C/JS- en hardwarepariteit blijft nog te bewijzen.

De C-engine bevat ook:
- white/pink noise;
- drie oscillatorvelden voor base frequency, fine cents, pulse width en FM index;
- kabelvalidatie en begrenzing;
- externe CV-events;
- pitch bend;
- glide;
- LFO-modulatievelden;
- FX-parameters.

De JavaScript AudioWorklet bevat overeenkomstige velden en eventtypen. Dit is een basis voor parity testing, niet het bewijs dat alle waarden en sample-uitkomsten gelijk zijn.

## 5. FX en audio

`web/audio.js` bouwt een afzonderlijk Web Audio FX-signaalpad op. De onderzochte code stuurt onder andere drive, delaytijd, feedback, wet/dry-mix en reverb-mix aan.

De native engine bevat FX-parameters en verwerking. De volledige topologie, modulatie, stereogedrag, gain staging, feedbacklimieten en numerieke respons moeten nog worden vergeleken met de Web Audio graph.

## 6. Presets en opslag

WebPlayer en firmware hebben verschillende datastructuren:
- WebPlayer patchschema met parameters, kabels, FX en aanvullende transportgegevens.
- Native `m55_patch_t` voor DSP.
- Native `m55_patch_aux_t` voor aanvullende sequencer-/arp-/960-data.
- `m55_saved_patch_t` voor user-patchopslag.
- Factory-patches en factory-auxdata worden afzonderlijk beheerd.

`user_patches.c` controleert schema, recordgrootte en validiteit bij laden. Elke wijziging aan het gemeenschappelijke model moet daarom migratie en achterwaartse compatibiliteit expliciet behandelen. Geen bestaande patchdata overschrijven tijdens de audit.

## 7. MIDI- en controllerarchitectuur

Aangetroffen bouwstenen:
- WebPlayer MIDI-link in `web/fm1link.js`;
- native USB/BLE MIDI;
- note ownership;
- encoder- en knopberichten;
- custom M55 panel MIDI subset;
- reconnect-/BLE-menu- en statuslogica.

De firmwarecommentaartekst stelt expliciet dat de panel-MIDI-subset op RemoteFM1-berichtvormen is gemodelleerd en dat exacte RemoteFM1-interoperabiliteit nog niet hardware-geverifieerd is. Standaard M-VAVE V16-berichten en RemoteFM1-berichten mogen daarom niet als uitwisselbaar worden beschouwd.

De gewenste expliciete modi Standalone Synth en WebPlayer Controller zijn nog niet als volledig bewezen end-to-end modi vastgesteld.

## 8. Testinventaris

Aanwezige relevante testbestanden:
- `tests/engine.test.js`
- `tests/parity.js`
- `tests/parity_v2.js`
- `tests/parity_v3.js`
- `tests/911_parity.js`
- `tests/transport.test.js`
- `tests/patches.test.js`
- `tests/fm1link.test.js`
- `tests/fm1link.integration.test.js`
- `tests/ui_smoke.py`
- `engine-c/build_and_test.sh`
- `engine-c/test_m55_dsp_regression.c`
- `engine-c/modules/test_m55_911.c`
- `engine-c/modules/test_m55_904a.c`
- `engine-c/modules/test_m55_921.c`
- `engine-c/modules/test_m55_902_984.c`
- firmware harnesses onder `firmware/app/tests/`.

Deze bestanden zijn in de repository aangetroffen. In deze inventarisatiefase zijn de tests niet opnieuw uitgevoerd. Er wordt dus geen nieuwe CI-PROVEN-status geclaimd.

## 9. Belangrijkste technische hiaten

1. Geen aangetoond gemeenschappelijk parametercontract tussen `web/model.js` en firmware.
2. Native UI is opgebouwd uit afzonderlijke pagina-/contextlogica; geen volledige equivalentie met WebPlayer module-navigatie.
3. Niet alle WebPlayer-parameters zijn aantoonbaar fysiek bereikbaar.
4. Parameterbereiken, eenheden, normalisatie en enumvolgorde moeten per parameter worden vergeleken.
5. Volledige patchgraph-/kabelbewerking is niet aangetoond in de native UI/renderketen.
6. Transportfunctionaliteit is verdeeld over WebPlayer-transport en firmware-schedulers; C DSP README vermeldt dat ARP/SEQ/960-transport niet in de C-engine zit.
7. Mono-forcing in firmware wijkt af van de polyfone engine/WebPlayer-capaciteit.
8. FX-topologie en hoorbare respons moeten worden vergeleken.
9. RemoteFM1-panelcompatibiliteit is hardware-pending.
10. Fysieke display-, encoder-, audio- en MIDI-acceptatie ontbreekt nog.

## 10. Aanbevolen vervolgstappen

1. Haal alle definities uit `web/model.js` automatisch op: ID, label, type, min/max, default, schaal, formattering, getter/setter en modulepagina.
2. Bouw per parameter een trace naar JS patchveld, C-veld, C sanitization, rendergebruik, firmware edit-handler en encoderrol.
3. Inventariseer patchschema's, FX, cable endpoints, transportdata en opslagversies.
4. Vergelijk C/JS op deterministische testvectors, inclusief floatprecisie, sample rate, block size, eventtiming en RNG/noise.
5. Ontwerp pas daarna het gemeenschappelijke parameter- en eventcontract.
6. Ontwerp native HOME/module/parameter/patch-weergave op basis van de werkelijke fysieke FM-1-layout.
7. Maak afzonderlijke host-, target-build-, numerieke en hardware-acceptatiecriteria.
8. Begin pas na review en expliciete goedkeuring met implementatie.

## 11. Bewijsklassen

Gebruik in alle vervolgdocumentatie:
- **CI-PROVEN** — test geslaagd op exact vermelde commit en workflow/run.
- **NUMERIEK ONDERBOUWD** — reproduceerbare berekeningen en C/JS-pariteit aangetoond.
- **UNVERIFIED** — niet voldoende onderzocht of bewijs ontbreekt.
- **HARDWARE-PENDING** — fysieke FM-1-test ontbreekt.

## 12. Scopebeperkingen

- PR #150 blijft Draft/HOLD.
- Geen merge.
- Geen firmwareflash.
- Geen licentiewijzigingen.
- Geen wijziging aan `fm1-base` zonder expliciete noodzaak en toestemming.
- Geen overschrijving van bestaande bestanden.
- M55, FM Tune/FM1UNE en Roland S-760 blijven afzonderlijke projecten.

## 13. Bronnen op de onderzochte commit

- `web/model.js`
- `web/ui.js`
- `web/m55-worklet.js`
- `web/audio.js`
- `web/transport.js`
- `web/fm1link.js`
- `engine-c/m55_dsp.c`
- `engine-c/README.md`
- `engine-c/modules/`
- `firmware/app/app.c`
- `firmware/app/patch_state.h`
- `firmware/app/factory_patches.c`
- `firmware/app/user_patches.c`
- `firmware/app/fm1.toml`
- `docs/WEBPLAYER_TO_FIRMWARE_PARITY_PLAN_2026-12-18.md`
