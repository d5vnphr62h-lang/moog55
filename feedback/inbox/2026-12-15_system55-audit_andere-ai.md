# M55 Pocket v0.5 — technische overdracht en System 55-audit

Datum audit: 15 december 2026  
Basis: `m55-project.zip` van Claude. De bronbestanden zijn ongewijzigd geïnspecteerd; tests zijn uitgevoerd op een tijdelijke extractie. Er is geen FM-1-hardware gebruikt.

## 1. Samenvatting

De ZIP is een duidelijke stap vooruit: de weblaag, patchdata, JS-worklet, C11-DSP, sequencer/arp, LCD-rendering en tests zijn gescheiden. De patchbibliotheek gebruikt één databron en de test controleert dat getekende verbindingen daadwerkelijk invloed hebben op het geluid.

Maar de huidige sequencer is **geen emulatie van de Moog 960**. Hij is een moderne 16-staps melodische sequencer met één nootrij, gate/rest, accent, tempo, rate, gate length en swing. Dat is bruikbaar als digitale/FM-1-uitbreiding, maar de historische 960 heeft een andere architectuur: drie onafhankelijke CV-rijen van acht stappen, een spanningsgestuurde klok, stapmodi Normal/Skip/Stop, triggers per stap en bediening via externe shift/trigger. In combinatie met de 962 kunnen de rijen tot een reeks van maximaal 24 stappen worden geschakeld.

**Advies:** behoud de huidige 16-step sequencer als `FM-1 Pattern Sequencer` (digitale uitbreiding) en bouw daarnaast een afzonderlijke `Moog 960 Mode`, met optionele 962-24-step chaining en 961 trigger-interface. Noem de huidige sequencer niet simpelweg “de 960”.

## 2. Wat zit er in Claude's project?

Belangrijke onderdelen:
- `web/model.js`: modules, parameters, pagina's, patch-validatie en verbindingen.
- `web/m55-worklet.js`: JavaScript audio-engine.
- `dsp-c/m55_dsp.c/.h`: C11-engine voor latere WASM/firmware-port.
- `web/transport.js`: audioklok-geplande sequencer en arpeggiator.
- `patches/*.json`: 13 presets met modules, parameters, kabels, herkomststatus, sequencer- en arp-instellingen.
- `web/lcd.js`, `ui.js`, `style.css`, `index.html`: FM-1-achtige UI.
- `review/`, `tests/`, `docs/`: audits, tests, mapping en firmware-roadmap.

De bestaande transport gebruikt een lookahead van 140 ms en stuurt noteOn/noteOff met expliciete audiotijden naar de worklet. De transporttests bewijzen step-grid, swing, gate, stop/restart, arp-modi en latch onder een vaste klok.

## 3. Sequencer: huidige implementatie tegenover echte Moog 960

| Functie | Huidige M55 Pocket | Originele Moog 960 | Oordeel |
|---|---|---|---|
| Stapstructuur | 1 rij, 16 stappen per patch | 3 onafhankelijke rijen × 8 stappen | Niet equivalent |
| Uitbreiding | Geen 962-keten | 962 kan de drie rijen tot max. 24 stappen schakelen | Ontbreekt |
| Per-step data | Noot, aan/rust, accent | CV-waarde per rij/per stap; staptrigger | Ander model |
| Stage mode | ON/REST | NORMAL / SKIP / STOP per stap; eindpositie heeft skip/stop gedrag | Ontbreekt |
| Clock | BPM + 1/8, 1/16, 1/32 | Interne VCO-clock, ca. 0,1 Hz–1 kHz, voltage control en manual start/stop | Niet equivalent |
| Swing | 50–75% | Geen swingparameter in de originele 960-specificatie | Digitale uitbreiding |
| Row 3 timing | Niet aanwezig | Derde rij kan de clockduur per stap beïnvloeden | Ontbreekt |
| Triggers | Interne note gate naar EG | Trigger input/output per stap; manual trigger; externe shift | Ontbreekt |
| CV-output | Eén pitch/noot-output in praktijk | Drie onafhankelijke programmeerbare CV-uitgangen; twee parallelle outputs per rij | Ontbreekt |
| Voltage range | MIDI-nootbereik 24–96 | Per rij omschakelbaar 2 V / 4 V / 8 V bereik (modulefiche) | Ontbreekt |
| Opname | REC schrijft toetsnoot in huidige stap | 960 heeft handmatige step triggers en CV-potmeters; MIDI-style step record is een digitale convenience | Extra |
| Patronen | 1 patroon per patch | 960 werkt met een actieve reeks; FM-1-handleiding/projectmapping vermeldt 16 pattern slots | Niet dezelfde feature |

### Aanbevolen sequencer-architectuur

**A. Moog 960 Mode — authentieke module-logica**
- 8 kolommen × 3 CV-rijen.
- Iedere rij heeft eigen CV-waarden en range-keuze (2/4/8 V).
- Per stap een status: `NORMAL`, `SKIP` of `STOP`.
- Rij 3 kan als timing-CV voor de interne clock dienen.
- Clock: intern, handmatig start/stop, externe clock/shift.
- Per stap een trigger out en trigger input, plus manual trigger.
- Twee parallelle CV-uitgangen per rij in het patchmodel.
- 962-modus: rijen na elkaar schakelen tot 24 stappen; apart te kiezen welke rij naar welke CV-bestemming wordt gestuurd.
- 961-interface als trigger-conversiemodule: audio-threshold → V-trigger; S-trigger ↔ V-trigger-conversie en instelbare pulseduur.

**B. FM-1 Pattern Mode — digitale convenience**
- Behoud de huidige 16 stappen, noot/rest/accent, BPM, rate, gate, swing en toetsopname.
- Voeg 16 pattern slots toe als de FM-1-handleiding dit voor de gekozen firmwaremodus bevestigt.
- Label dit expliciet als `FM-1 Pattern` of `Digital Sequencer`, niet als historische Moog 960.
- Maak conversie mogelijk: 16-step patroon kan worden verdeeld/ingekort naar de 960-structuur, maar vermeld dat dit een mapping is.

**C. Arpeggiator**
- Behouden als aparte digitale uitbreiding. De ARP is geen module in het standaard System 55-modulecomplement.
- De modi UP/DOWN/INCL/EXCL/RAND/ORDER/REPEAT zijn op dit moment projectmatig overgenomen uit FM-1-bediening; REPEAT = elke noot twee keer is nog niet op fysieke FM-1-hardware bevestigd.

## 4. System 55: wat klopt en wat ontbreekt?

De officiële Moog Synthesizer 55-brochure uit 1974 beschrijft een systeem met 36 individuele instrumenten en een 951 vijf-octaafs keyboard controller. De oscillatorcomplement is zeven oscillatoren: één 921 en twee 921A-drivers met elk drie 921B-VCO's (dus zes 921B plus één 921). De brochure noemt daarnaast vijf 911-envelope generators, vijf 902-VCA's, 903A-noise, 904A low-pass, 904B high-pass, 914 fixed filter bank, 911A dual trigger delay, 960, 961, 962 en routing/control panels 992/993 plus console panels.

| System 55-onderdeel | Projectstatus | Wat moet gebeuren |
|---|---|---|
| 921 / 921A / 921B oscillatorfamilie | 3 generieke VCO's met sine/tri/saw/pulse | Uitbreiden naar 921-driver/bank-model. Voeg fase-lock/sync, afzonderlijke lineaire en exponentiële FM-ingangen, PWM en waveform clamping toe. Huidige drie VCO's zijn een vereenvoudiging, niet het volledige oscillatorcomplement. |
| 903A Random Signal Generator | White/pink noise | Basis aanwezig. Vergelijk spectrum/level en voeg eventueel random CV-output toe; ruisbron is meer dan alleen een noise audio-node. |
| 984 / console mixers | Per-VCO mixwaarden | Audio-mix aanwezig als softwarefunctie. Voor historische routing ook control-signal mixing, inverted outputs en attenuators modelleren. De precieze mixerpanelen moeten volgens de 1974 instrument complement worden benoemd. |
| 904A low-pass | Benaderde 4-pole ladder met tanh | Nog geen bewezen 904A-circuitreproductie. Voeg correcte 1 V/oct cutoff-scaling, frequentierange-switch en echte resonantie tot zelfoscillatie toe. |
| 904B high-pass | Ontbreekt | Toevoegen als aparte module met 24 dB/oct en 1 V/oct cutoff-control. |
| 914 fixed filter bank | Ontbreekt | Toevoegen: 14 band controls (high-pass, low-pass en 12 center-frequency bands volgens modulebeschrijving). Geen CV-cutoff alsof het een 904 is; het is fixed/non-voltage-controlled. |
| 911 EG | Eén ADSR per stem, gedeeld door VCF/VCA | De originele 911 heeft vier contourparameters (initial rise, initial decay, sustain, final decay) en S-trigger. De System 55 bevat vijf 911's. Meerdere onafhankelijke EG's per patch moeten mogelijk worden. |
| 911A dual trigger delay | Ontbreekt | Toevoegen met OFF/PARALLEL/SERIES modes en twee delay stages; bereik ca. 2 ms–10 s. |
| 902 VCA | Eén VCA per stem, linear/exp | De originele System 55 heeft vijf 902's. Maak meerdere onafhankelijk patchbare VCA-nodes en laat ook control signals door een VCA lopen. |
| 960 / 961 / 962 | Huidige digitale sequencer | Zie sequencerhoofdstuk: 960 3×8, 961 trigger-conversie, 962 rij-/signaalselectie tot 24-step chain. |
| 992 / 993 | Niet als aparte modules | Toevoegen als normalled routing/control panels: 992 schakelt CV-routes naar 904A/oscillatorbanks; 993 routeert triggers naar EG's en EG-uitgangen naar VCA-control inputs. |
| 994 / 995 | Niet als aparte modules | Multiples en attenuator-panelen als echte utility modules. |
| LFO | Software LFO met golfvormen | Niet als een standaard aparte System 55-module presenteren. De 921 oscillator kan tot 0,01 Hz werken en als control oscillator dienen; label dit als 921 in LF-range of als software utility. |
| FX | Drive, delay, reverb | Drive/delay zijn digitale uitbreidingen, niet de kern van het 1974 System 55-complement. Reverb moet als optioneel/afzonderlijk 905-achtig pad worden benoemd, niet als standaard ingebouwde 55-module. |

### Belangrijke technische details uit de Moog-documentatie

- 921: 0,01 Hz–40 kHz; sine, saw, triangle, rectangular; waveform outputs gelijktijdig; drie exponential frequency-control inputs; PWM en waveform clamping.
- 921A: master control voor gekoppelde 921B's; frequentie en pulse-width-control naar oscillatorbank.
- 921B: 1 Hz–40 kHz; AC/DC-coupled linear frequency-control inputs; phase-lock sync.
- 904A: 24 dB/oct; cutoff verdubbelt per +1 V (1 V/oct); resonance/regeneration kan tot oscillatie gaan.
- 904B: 24 dB/oct high-pass; 1 V/oct.
- 911: S-trigger, initial rise/decay, sustain, final decay; geen standaard ADSR met aparte release in moderne betekenis. Het triggergedrag gaat bij trigger-release naar de final-decay-fase.
- 911A: OFF/PARALLEL/SERIES delay modes, 2 ms–10 s.
- 960: drie rijen van acht stappen; voltage ranges 2/4/8 V; Normal/Skip/Stop; per-stage trigger in/out; clock 0,1 Hz–1 kHz; external shift; row 3 timing control.
- 961: audio-to-V-trigger, S-trigger-to-V-trigger en V-trigger-to-S-trigger conversie; instelbare switch-on time.
- 962: sequential switching tussen maximaal drie signalen/rijen; externe triggersturing.

## 5. Implementaties die niet als historisch System 55 mogen worden voorgesteld

1. **16-step single-row note sequencer** — moderne/FM-1 digitale sequencer; niet de Moog 960.
2. **Swing control** — nuttige digitale extra, maar niet genoemd als 960 frontpanel-functie in de modulebeschrijving.
3. **Arpeggiator** — aparte softwarefunctie, niet standaard System 55 module.
4. **Drive en delay FX** — digitale uitbreiding. Niet als standaard 55-module modelleren.
5. **Polyphony 8 voices** — softwarekeuze; het standaard System 55 is een patchbaar modulair systeem, geen geïntegreerde 8-voice poly-synth. De huidige C-engine heeft 8 stemmen; dat is geen historische specificatie.
6. **3 VCO's / 1 EG / 1 VCA** — afgeslankte software-architectuur, niet de standaard System 55 complement.
7. **LFO als aparte module** — beter presenteren als 921 op lage frequentie of als expliciete software utility.
8. **ADSR** — de 911-contour mag niet zonder toelichting als conventionele ADSR worden voorgesteld.

## 6. Uitgevoerde tests op deze ZIP

Ik heb de tests opnieuw uitgevoerd in een tijdelijke extractie. Resultaten:

| Test | Resultaat |
|---|---|
| C11 DSP regressietests (`-Wall -Wextra -Wpedantic -Werror`) | PASS |
| ASan/UBSan + SPSC thread stress | PASS |
| JS-worklet vs C parity, 3 scenario's × 12.000 samples | PASS; max absolute verschil ca. 2,2e-4 |
| JS engine tests | 10/10 PASS |
| Patch validation/audio-route tests | 6/6 PASS; 13 patches |
| Transport tests | 5/5 PASS |
| Host C-engine performance | 9× realtime in deze container; ca. 11,1% van één host-core |
| C++17 header compatibility | FAIL: `atomic_uint` ontbreekt in C++17 |
| C filter stability sweep | FAIL: 4 combinaties satureren bij 22.050 Hz / 18 kHz cutoff |
| Headless Chromium UI smoke | Niet uitgevoerd: Playwright aanwezig maar Chromium binary ontbreekt |

Let op: de ZIP bevat `review/FINDINGS.md` die oudere hostmetingen beschrijft. Mijn run gaf andere hostperformancecijfers (9× realtime i.p.v. eerder 6,8×), maar bevestigde de twee relevante defecten: C++17-header en filter-saturatie. De C voice-steal test liet nu de releasende stem gebruiken, dus die fix lijkt al in deze aangeleverde versie te zitten.

`tests/run_all.sh` was niet direct uitvoerbaar omdat `dsp-c/build_and_test.sh` geen executable-permissie had. Na het uitvoeren via `bash`/tijdelijke permissiecorrectie konden de componenttests worden uitgevoerd. De UI-smoketest stopte omdat de Chromium executable ontbreekt.

## 7. Aanbevolen volgorde van vervolgwerk

### P0 — documentatie/modelcorrectheid
- Hernoem de huidige sequencer in de UI naar `FM-1 Pattern` of `Digital Sequencer`.
- Voeg een aparte `Moog 960` modulepagina en data-structuur toe.
- Scheid historisch Moog-modulegedrag van software-extra's in de UI en patchmetadata.
- Corrigeer polyphony-claims en noem 8 voices een softwarematige voice pool.

### P1 — 960 sequencer
- 3 × 8 CV-waarden, drie outputs, range-switch 2/4/8 V.
- Per stap NORMAL/SKIP/STOP en stage trigger.
- Internal clock + manual shift/start/stop + external clock/trigger.
- Row 3 timing CV.
- 962 chaining naar 24 steps.
- 961 trigger-conversion model.
- Unit tests voor skip/stop, row independence, row3 timing, 24-step rollover, external clock jitter, trigger pulse duration.

### P2 — echte System 55-modulelaag
- 921/921A/921B-familie (sync, linear/exponential FM, PWM, waveform clamp).
- Meerdere onafhankelijke 911 envelopes en 902 VCAs.
- 904B, 914, 911A, 992, 993, 994, 995.
- 1 V/oct scaling en Moog trigger semantics.

### P3 — embedded readiness
- Fix C++17 header.
- Fix filter integrator stability en voeg interne-state test toe.
- NOTE_OFF queue overflow/panic recovery, poly↔mono gate cleanup, parameter smoothing.
- Port JS extra's naar C met parity.
- Target WASM / fm1-emu; pas daarna hardware.

## 8. Bronnen

- Bob Moog Foundation, *Moog Synthesizer 55* (1974 brochure; module complement, functions, specifications): https://moogfoundation.org/wp-content/uploads/1974-Synthesizer-55.pdf
- *Moog System 55: Modules and Their Original Functional Descriptions* (modulebeschrijvingen 902, 903A, 904A/B, 911, 911A, 914, 921/921A/921B, 960, 961): https://r2.gear4music.com/media/12/121415/download_121415.pdf
- Sound On Sound, *Dr Robert & His Modular Moogs* (historische System 55 modulelijst): https://www.soundonsound.com/people/dr-robert-his-modular-moogs
- Behringer 960 Sequential Controller product/spec page (moderne reproductie, handig ter bevestiging van rij-/stapbediening): https://www.behringer.com/en/products/0720-ABH
- Claude project eigen bronindex: `docs/REFERENCES.md`, plus sequencer/engine tests.

## 9. Conclusie

De projectbasis is technisch bruikbaar en de JS-audio/patch/transport-tests zijn goed gestructureerd. Maar de huidige synthesizer is nog een compacte System 55-geïnspireerde subset. De belangrijkste inhoudelijke uitbreiding is niet nóg een willekeurige sequencer-optie: het is het toevoegen van de **echte 960-architectuur**, met 3×8 CV-rijen, stage modes, trigger-routing en 962-24-step chaining. Daarnaast moet de 921/911/902-modulelaag worden uitgebreid voordat we het resultaat als een nauwkeurige System 55-emulatie kunnen aanduiden.
