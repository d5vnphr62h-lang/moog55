# M55 Pocket — parameter trace audit

- Datum: 27 december 2026
- Repository: `d5vnphr62h-lang/moog55`
- Branch: `audit/m55-ble-central-test`
- Audit-HEAD: `fb9fa4e1853852ad8aff03d94a00ff4e80cb34a1`
- Status: source inspection only; no source-code changes; no tests executed in this audit
- Scope: WebPlayer parameter model → native patch state → firmware encoder/page integration → visible readout

> Bewijsregel: een parameter die in het model, de C-struct of de DSP bestaat, is niet automatisch fysiek bereikbaar. Deze audit maakt daarom onderscheid tussen DSP-aanwezigheid en bediening/presentatie op de FM-1.

## 1. Correctie op de voorlopige inventarisatie

De eerdere inventarisatiedoc noemde 82 parameter-ID-definities. Dat getal is niet reproduceerbaar met de huidige bronstructuur en wordt hierbij vervangen.

De vaste WebPlayer-parametercatalogus bevat **74 unieke IDs**:
- 53 expliciete `def(...)`-definities in `web/model.js`;
- 18 VCO-definities die in een lus worden gegenereerd (6 per oscillator);
- 1 alias `vca.lfo`, die dezelfde onderliggende `lfoAmp`-waarde gebruikt als `lfo.amd`;
- 2 globale UI-parameters in `web/ui.js`: `glo.bend` en `glo.ch`.

Dynamische kabel-ID's (`cable:FROM>TO`) worden per patch aangemaakt en zijn niet in die 74 vaste IDs inbegrepen. Het model bevat 17 modulegroepen.

## 2. Bronnen en relevante bronidentiteiten

| Bestand | Auditrol |
|---|---|
| `web/model.js` | vaste parameterdefinities, bereiken, schaal, formattering, getters/setters en modulepagina's |
| `web/ui.js` | globale parameters, WebPlayer-modus-/encoderindeling en bediening |
| `web/m55-worklet.js` | JS DSP patchvelden en renderverwerking |
| `web/audio.js` | Web Audio FX-keten buiten de AudioWorklet |
| `engine-c/m55_dsp.h` | native patch-, FX-, kabel- en eventstructuren |
| `engine-c/m55_dsp.c` | native sanitization en DSP-renderpad |
| `firmware/app/app.c` | fysieke encoder-/knophandlers, native pagina's en displaylabels |
| `firmware/app/patch_state.h` | opgeslagen sequencer-/arp-/960-/FX-auxdata |

De targetbuild gebruikt `firmware/build.sh`, dat `firmware/sync_engine.py` uitvoert. Die synchroniseert de canonieke bronnen uit `engine-c/` naar de builddirectory `firmware/app/dsp/`. De FM-1-targetbuild is dus gekoppeld aan `engine-c/` via deze expliciete synchronisatiestap; de gegenereerde `dsp/`-bestanden zijn geen afzonderlijke bron van waarheid.

## 3. WebPlayer-parametertrace naar de fysieke FM-1

| WebPlayer-ID(s) | Web-bereik / betekenis | Native FM-1-bediening | Auditstatus |
|---|---|---|---|
| `vco1/2/3.wave` | SIN/TRI/SAW/PUL | VCO-pagina, K1; native enumvolgorde is SINE/TRI/SAW/SQUARE | **Gedeeltelijk gemapt**; indexsemantiek komt overeen |
| `vco1/2/3.range` | -2..+2 octaven; zet baseHz op 440×2^range | VCO-pagina, K2 wijzigt rechtstreeks base-Hz (20..2000) | **Niet equivalent**; ander parameterconcept en andere stap-/schaalsemantiek |
| `vco1/2/3.fine` | -100..+100 cent | Geen afzonderlijke native encoderparameter | **Ontbreekt in UI**; C-engineveld bestaat wel |
| `vco1/2/3.level` | 0..2 | MIX-pagina K1/K2/K3 | **Bereikbaar op andere pagina** |
| `vco1/2/3.pw` | 0.05..0.95 | VCO-pagina K3 | **Gedeeltelijk gemapt**; controlpositie wijkt af van WebPlayer |
| `vco1/2/3.fm` | 0..8 | VCO-pagina K4 | **Gedeeltelijk gemapt**; native C-sanitizer accepteert tot 16, Web-model toont tot 8 |
| `noise.level` | 0..2 | MIX-pagina K4 | **Bereikbaar** |
| `noise.color` | WHITE/PINK | Geen native noise-editor of kleurselectie aangetroffen | **Ontbreekt in UI**; C-DSP ondersteunt beide modi |
| `vcf.cutoff` | log, 20..18000 Hz | VCF-pagina K1 | **Bereikbaar** |
| `vcf.res` | 0..0.96 | VCF-pagina K2 | **Bereikbaar met grensfout**: firmware-edit-handler laat 0.98 toe, terwijl C-sanitization 0.96 afdwingt; UI-mirror kan dus meer tonen dan DSP gebruikt |
| `vcf.env`, `vcf.lfo` | EG→VCF en LFO→VCF kabeldiepte, -1..+1 | Geen native patchkabel-/modulatiediepte-editor aangetroffen | **Ontbreekt in UI** |
| `vca.gain`, `vca.curve` | gain 0..2; LIN/EXP | VCA/OUT-pagina K2 en K1 | **Bereikbaar** |
| `vca.lfo` / `lfo.amd` | alias voor dezelfde AMD/LFO→VCA-waarde, 0..2 | LFO-pagina K4 | **Bereikbaar als één gedeelde waarde**, niet als twee onafhankelijke parameters |
| `eg.model` | ADSR of dual 911 A/B | Geen expliciete model-selector; openen van EG-A/EG-B schakelt de native patch naar dual 911; bewerken van legacy EG zet terug naar ADSR | **Gedrag niet equivalent**; impliciete moduswissel |
| `eg.a`, `eg.d`, `eg.s`, `eg.r` | legacy ADSR | ADSR LEGACY-pagina K1..K4 | **Bereikbaar** |
| `ega.delay`, `egb.delay` | 0.001..10 s | Native EG-A/B-pagina heeft geen delay-control | **Ontbreekt in UI**; C-struct en 911-primitief hebben delay |
| `ega.attack/decay/sustain/release`, `egb.attack/decay/sustain/release` | Dual 911-contour | EG-A/B-pagina K1..K4 | **Gedeeltelijk gemapt**; delay ontbreekt en native bediening gebruikt andere parameterindeling |
| `lfo.wave`, `lfo.rate`, `lfo.pmd`, `lfo.amd` | waveform, 0.01..30 Hz, PMD/AMD 0..2 | LFO-pagina K1..K4 | **Bereikbaar**; enum-indexen zijn overeenkomstig |
| `kbd.glide` | 0..5 s | VCA/OUT-pagina K3 | **Bereikbaar op andere pagina** |
| `kbd.mode` | MONO/POLY | Geen bediening; presetselectie forceert `p.poly_mode = false` | **Ontbreekt en functioneel beperkt**; polyfone patches worden bij laden mono |
| `kbd.octave` | patchwaarde -3..+3 | OCT−/OCT+ knoppen wijzigen een afzonderlijke runtime-octave-offset, begrensd op -2..+2 | **Niet equivalent**; geen directe editor voor de patchparameter |
| `glo.bend` | pitch-bendbereik 1..24 semitonen | Geen native GLO-parametereditor aangetroffen | **Ontbreekt in UI** |
| `glo.ch` | MIDI-kanaal 0=OMNI, 1..16 | Geen native MIDI-kanaalinstelling aangetroffen; firmware reserveert kanaalindex 15 voor M55-control-CC | **Ontbreekt / ander protocolcontract** |
| `out.master` | patch-master 0..1.5 | VCA/OUT-pagina K4 | **Bereikbaar** |
| `fx.drive`, `fx.dly.mix`, `fx.dly.time`, `fx.dly.fb` | drive, delay mix/time/feedback | FX-pagina K1..K4 | **Bereikbaar, maar delay-timebereik wijkt af**: Web 0.05..1.0 s; native edit-handler tot 1.2 s |
| `fx.rev.mix`, `fx.rev.decay` | reverb mix 0..1, decay 0.3..6 s | REVERB-pagina K1/K2 | **Bereikbaar** |
| `seq.bpm/rate/gate/swing` | tempo-/timinginstellingen | SEQ-instellingenpagina K1..K4 | **Bereikbaar** |
| `seq.len/pat/note/on/acc/kind` | patroon-, step- en typegegevens | SEQ-editor; ALGORITHM kiest patroon, SELECT kiest step, K1..K4 bewerken step/settings | **Grotendeels bereikbaar**; exacte semantische pariteit per veld moet nog met fixtures worden getest |
| `s960.val/stage/range/chain/clock/gate/root/r3t` | 3×8 CV-rijen, stage, range, chaining en timing | Aparte 960-modus; row/step-selectie en K1..K4 | **Grotendeels bereikbaar**; per rij-/stage-index en CV-kwantisatie nog testen |
| `arp.on/mode/oct/rate/gate/swing/bpm/latch` | arpeggiatorinstellingen | ARP-knop, ALGORITHM/SELECT, settingspagina K1..K4 en REC latch | **Grotendeels bereikbaar**; timing-/note-order-pariteit nog testen |
| `cable:FROM>TO` | dynamische kabelbediening, -1..+1 | Geen native kabelselectie-/bewerkpagina aangetroffen | **Ontbreekt in UI**; engine en patchstructuur ondersteunen kabels |

## 4. Native bedieningsstructuur

De firmware bevat 12 vaste editpagina's:
1. VCO 1
2. VCO 2
3. VCO 3
4. MIX
5. VCF
6. ADSR LEGACY
7. EG-A 911
8. EG-B 911
9. LFO
10. VCA / OUT
11. FX
12. REVERB

De vier edit-encoders K1..K4 bewerken de vier posities van de actieve pagina. SELECT klikt door de native pagina's. ENV wisselt tussen EG-A en EG-B; LFO, GLO en FX roepen hun native pagina's op. SEQ en ARP hebben afzonderlijke editor-/transportpaden.

De WebPlayer heeft daarentegen 17 modulegroepen, modulepagina's met vier posities en dynamische patchkabelpagina's. De firmware toont momenteel op HOME geen modulaire signaalgrafiek: het scherm toont presetnaam, status, geselecteerde native pagina, vier parameterwaarden, USB/BLE-status en CPU/XRUN-telemetrie. Het 240×240-display wordt gebruikt, maar de volledige WebPlayer-informatiearchitectuur is nog niet geporteerd.

## 5. Vastgestelde functionele verschillen met prioriteit

### P0 — blokkeert volledige functionele pariteit
- Polyphony wordt bij iedere presetselectie expliciet uitgeschakeld (`p.poly_mode = false`), ook als de opgeslagen/factory-patch polyfoon is.
- Er is geen native patchkabel-editor; WebPlayer-modulatie-/patchgraph-bediening is dus niet volledig fysiek beschikbaar.
- VCO-fine tuning en noisekleur zijn niet bereikbaar via native editpagina's.
- Native HOME is geen equivalent van de WebPlayer-modulaire HOME/patchgraph-weergave.

### P1 — parametercontract en zichtbare waarden
- VCO-range/fine zijn vervangen door een directe Hz-control; dit is niet dezelfde parameterindeling.
- EG-modelkeuze is impliciet gekoppeld aan het openen/bewerken van EG-A/B versus legacy ADSR.
- Dual 911-delay ontbreekt in native editpagina's.
- VCF-resonance: native handler 0.98 versus engine clamp 0.96.
- Delay-time: Web-model max 1.0 s versus native editor max 1.2 s.
- KBD octave en WebPlayer patch-octave zijn verschillende toestanden.
- GLO bend-range en MIDI-channel hebben geen native instellingen.

### P2 — nog te valideren
- SEQ/960/ARP: volledige eventtiming, index-/rowsemantiek, swing, gate, latch en note ownership vergelijken.
- RemoteFM1-panelberichten en standaard M-VAVE MIDI-profiel blijven gescheiden totdat end-to-end hardwaretest dit bevestigt.
- Parameterfeedback en displaywaarde moeten bij elke native wijziging exact overeenkomen met de daadwerkelijk gesanitiseerde DSP-waarde.

## 6. Aanbevolen gemeenschappelijk contract

Voordat code wordt aangepast, moet één machineleesbaar parameterschema ten minste bevatten:
- stabiele parameter-ID;
- module-ID en paginagroep;
- datatype, min/max, default, step;
- lineaire/logaritmische schaal;
- enumwaarden en vaste enumvolgorde;
- eenheid en formatter;
- patchveld of auxiliary-state-veld;
- native DSP-field en sanitizer-range;
- WebPlayer getter/setter;
- native encoder-/knopmapping;
- displaylabel en pagina-index;
- MIDI-control mapping, indien van toepassing;
- testvector-ID en bewijsklasse.

Een mapping mag pas als equivalent gelden als waarde, schaal, stapgrootte, opslag, zichtbare feedback én hoorbaar DSP-effect overeenkomen.

## 7. Bewijsstatus

- **Broncode aangetroffen:** 74 vaste WebPlayer-parameter-ID's, 17 modulegroepen, 12 native editpagina's, de genoemde native encoderhandlers en de expliciete verschillen hierboven.
- **NUMERIEK ONDERBOUWD:** nog niet toegekend; geen nieuwe numerieke tests uitgevoerd.
- **CI-PROVEN:** niet toegekend aan deze audit; geen workflowresultaat voor de exacte audit-HEAD aangetroffen.
- **HARDWARE-PENDING:** alle fysieke bediening, displayfeedback, hoorbare respons, MIDI en targettiming.

## 8. Scope

Geen code, firmware, patchbestanden, licenties of FM-1-platformbestanden gewijzigd. PR #150 blijft Draft/HOLD. Geen merge en geen flash.
