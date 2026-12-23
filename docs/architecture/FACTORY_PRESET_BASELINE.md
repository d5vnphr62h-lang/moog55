# Baseline-inventaris fabrieks-presets — M55 Pocket

**Baselinebron:** `main` op commit `1d26a9df839d86fc3f7d576098d504b62ca99c76`  
**Inventarisdatum:** 2026-12-23  
**Status:** broninventaris vastgelegd; CI-renderfingerprints gegenereerd in artifact `m55-protected-preset-baseline` op host validation run `51197764376` (PR-head `44280aa23c28d41c4e1d13273c0e5dc60b77ddd8`); artifact-inhoud nog niet als golden baseline goedgekeurd of gepind  
**Bescherming:** alle 13 slots blijven behouden en onveranderlijk tijdens analyse en migratie.

## 1. Besluit over de bibliotheek

Alle 13 bestaande fabriekspatches blijven in de bibliotheek. Een latere keuze om zes patches als favorieten of snelkeuze te tonen is uitsluitend presentatie/selectie in de UI. De overige zeven blijven toegankelijk, behouden hun slotnummer en worden niet verwijderd, hernoemd of overschreven.

## 2. Broninventaris

De SHA hieronder is de Git blob-SHA van het ongewijzigde JSON-bestand op de genoemde baselinecommit. Daarmee is de exacte broninhoud identificeerbaar.

| Slot | Preset | Herkomststatus | Modules | Opgeslagen kabels | AUDIO-type |
|---:|---|---|---:|---:|---:|
| 1 | LUCKY MAN | HISTORICAL | 9 | 0 | 0 |
| 2 | TOMITA CHOIR | HISTORICAL | 10 | 1 | 0 |
| 3 | FRANKEN SWOOSH | HISTORICAL | 9 | 1 | 0 |
| 4 | POP CORN | RECONSTRUCTION | 9 | 1 | 0 |
| 5 | ALIEN DRONE | INSPIRED | 12 | 2 | 1 |
| 6 | MONO GLIDE | INSPIRED | 10 | 1 | 0 |
| 7 | MODULAR FX | INSPIRED | 12 | 3 | 1 |
| 8 | ENGINE IN G | INSPIRED | 11 | 0 | 0 |
| 9 | LEAD SEQ | INSPIRED | 11 | 1 | 0 |
| 10 | EPIC BRASS | INSPIRED | 10 | 1 | 0 |
| 11 | KARN EVIL 9 SEQ | RECONSTRUCTION | 9 | 2 | 0 |
| 12 | TD SCHULZE SEQ | RECONSTRUCTION | 12 | 2 | 0 |
| 13 | M55 INIT | INSPIRED | 9 | 1 | 0 |

**Totaal:** 13 presets, 16 opgeslagen kabels, waarvan 2 AUDIO-type oscillator-FM-kabels en 14 CV-kabels.

## 3. Kritieke bevinding: dit is nog geen vrij patchbare audioweg

De twee kabels met signaaltype AUDIO zijn:
- slot 5: `VCO2.OUT -> VCO1.FM`;
- slot 7: `VCO3.OUT -> VCO2.FM`.

Dit zijn oscillator-FM/modulatieverbindingen, geen routes door de 984-mixer, 904A-filter, 902-VCA en OUT. De huidige patchdata heeft geen expliciete AUDIO-route tussen die hoofdmodules. De hoorbare signaalweg wordt nog grotendeels door de bestaande interne enginevolgorde en parameterarrays (`mix[]`, `noiseMix`) bepaald.

Dat is de nulmeting die de nieuwe architectuur moet veranderen. De migratie zal expliciete audiokabels toevoegen; de originele schema-1-bestanden blijven als historische bronfixtures beschikbaar.

## 4. Exacte bronidentiteiten

| Slot | Bestand | Git blob SHA |
|---:|---|---|
| 1 | `patches/01-lucky-man.json` | `3dd1e1ada47c1fb8f388411f96636279381df538` |
| 2 | `patches/02-tomita-choir.json` | `f4314d158c022475e3dd9bc907602a0b3350b611` |
| 3 | `patches/03-frankenstein.json` | `0d22b3ef24ba6fca4d09f0e3932306af3ea485b3` |
| 4 | `patches/04-pop-corn.json` | `a94d03aa939ebba274d0f6e7ed755e0783c102e5` |
| 5 | `patches/05-jarre-alien-drone.json` | `b182c0c80880fda8f4669c11b7ee2ce5939351ba` |
| 6 | `patches/06-jarre-mono-glide.json` | `9a57557ea9061638dcc7a11667dea0c9c763b179` |
| 7 | `patches/07-jarre-modular-fx.json` | `2595f26387dfe3890d0a7f06246d065eded4be7a` |
| 8 | `patches/08-jarre-engine-g.json` | `087e44f4d705f7941eed18446fbac33a842eec8c` |
| 9 | `patches/09-jarre-lead-seq.json` | `3c98392191499c2157cef5768555ec12edf60390` |
| 10 | `patches/10-jarre-epic-brass.json` | `015d83f22f38b07074f23c9daab09cf3b1edb9d6` |
| 11 | `patches/11-karn-evil-9.json` | `f00fcd3a37a62c973e91e6213b324bec8c8daf04` |
| 12 | `patches/12-tangerine-schulze.json` | `44e9c5fe4db98bf87989638a2ff44bbabaf31517` |
| 13 | `patches/13-init.json` | `9cc05f8bc2fae7c09d126fd1aa444db3326251a8` |

## 5. Renderfingerprint — reproduceerbaar protocol

`tests/preset_baseline.js` rendert elke patch met de JS DSP-engine en schrijft `tests/build/preset_baseline.json` als CI-artifact.

- 48 kHz, 3 seconden, blokken van 128 samples.
- Poly patches: gelijktijdige noten 48, 55 en 64; mono patches: noot 55; velocity 100.
- Note-off op frame 96.000 (2 seconden).
- Externe CV-ingangen vast op 0,7 en 0,5.
- SHA-256 over de volledige output als IEEE-754 float32 little-endian.
- RMS, piek, eerste 500 ms RMS, laatste 500 ms RMS, non-finite en samples boven absolute waarde 1.
- De fingerprint is de droge engine-uitvoer vóór de afzonderlijke FX/outputketen. FX-instellingen worden wel in het rapport opgenomen.
- Dit is een software-referentie, geen opname van een fysieke FM-1.

De eerste geslaagde CI-run heeft het artifact gegenereerd. De renderhashes en bronhashes moeten nog worden beoordeeld en expliciet als goedgekeurde golden baseline worden vastgelegd; tot die review is het artifact alleen een reproduceerbare momentopname. Een hash alleen is geen bewijs van subjectieve klankgelijkheid; voor de migratie vergelijken we ook sampletraces/metrics en luisteren we waar mogelijk naar de referentie.

## 6. Acceptatie en bescherming

1. Exact 13 JSON-bestanden en unieke preset-ID's.
2. Alle 13 schema-1-patches valideren.
3. Alle renders zijn eindig; geen NaN/Inf.
4. De originele presetbestanden blijven byte-identiek aan de baselineblob-SHA's.
5. Nieuwe schema-/migratiefixtures worden apart opgeslagen; geen in-place wijziging.
6. Oude en gemigreerde renders worden later met identieke engine, eventreeks en sample rate vergeleken.
7. Geen merge, geen wijziging aan `main`, geen firmwareflash/deployment zonder expliciete toestemming.

## 7. Automatische bronintegriteitscontrole

De bronidentiteiten uit sectie 4 zijn vastgelegd in `tests/reference/factory_preset_source_sha1.json`. De test `tests/factory_preset_integrity.test.js` controleert:

- exact dezelfde 13 JSON-bestandsnamen; toevoeging, verwijdering of hernoeming faalt;
- de Git blob-SHA-1 van de exacte ruwe bestandsbytes, berekend volgens Git's `blob <length>\\0<content>`-formaat;
- per bestand de verwachte `id`, `index` (slotnummer) en `name`.

De test draait als stap 8a in `tests/run_all.sh`, vóór de renderfingerprinttest. De bronmanifestreferentie is vastgepind op baselinecommit `1d26a9df839d86fc3f7d576098d504b62ca99c76`; de test werkt die manifestgegevens nooit automatisch bij.

Een bedoelde wijziging aan een fabriekspreset moet dus eerst expliciet worden beoordeeld. Alleen na afzonderlijke toestemming mag de bronmanifestreferentie worden aangepast. Deze controle staat los van de SHA-256-renderfingerprints: bronidentiteit en hoorbare engine-uitvoer zijn twee verschillende regressiecontracten.
