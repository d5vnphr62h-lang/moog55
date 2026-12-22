# Ontwerp: vrij patchbare geluidsweg (mixer → VCF → VCA)
Status: **voorstel**, niets geïmplementeerd · 2026-12-23 · Claude · Basis: `main` `1d26a9d`

## 1. Huidige situatie (gelezen uit `engine-c/m55_dsp.c` en `web/m55-worklet.js`)
- Per stem ligt vast: VCO1–3 + ruis → `984` (som, /3) → ladderfilter → `902` → stemmensom.
- Kabels sturen alleen parameters. VCF en VCA hebben geen audio-ingang.
- Kabelbronnen van audio gebruiken de vorige sample (`prev_osc_sample`, `vcf_out_prev`).
- Maximaal 12 kabels.

## 2. Voorstel
### Nieuwe aansluitpunten (achteraan in de enums, bestaande ID's blijven)
| Soort | Naam |
|---|---|
| Ingang | `MIX_IN1..4`, `VCF_IN`, `VCA_IN`, `OUT_IN` |
| Uitgang | `MIX_OUT`, `VCA_OUT` |

### Genormaliseerde verbindingen
Zonder kabel in een audio-ingang geldt de huidige weg: VCO1/2/3/ruis → MIX_IN1..4, MIX_OUT → VCF_IN, VCF_OUT → VCA_IN, VCA_OUT → OUT_IN. Een eigen kabel in die ingang vervangt de standaard.

Gevolg: bestaande patches klinken identiek. Dit is **geen** gedrag van de historische System 55; het is een softwarekeuze. Het scherm moet de standaardverbinding tonen (bijvoorbeeld gestippeld), uit dezelfde databron als de engine, zodat er geen sierkabels ontstaan.

### Signaalregels
- Nieuwe audio-ingangen accepteren in de eerste versie alleen `AUDIO`.
- Meer kabels op één ingang worden opgeteld; `amount` is het niveau. `mix[]` en `noise_mix` gelden voor de standaardverbindingen.
- De som per ingang wordt begrensd op ±4 en niet-eindige waarden worden 0.

### Rekenvolgorde en terugkoppeling
Vast: bronnen → MIX → VCF → VCA → OUT. Een kabel die tegen die volgorde in loopt (bijvoorbeeld VCA_OUT → VCF_IN) krijgt precies één sample vertraging. Geen sortering tijdens het renderen.

### Per stem
Filter en VCA blijven per stem, zoals nu. Een echte kast heeft één signaalpad; wie dat wil, gebruikt mono.

### Kabellimiet en geheugen
12 → 24 kabels. Dit verandert de ABI van `m55_patch_t`, dat 9 keer in de engine zit (huidige patch + wachtrij van 8). Meerverbruik is naar schatting onder 2 KB; meten met `sizeof`. Het RAM-budget van de FM-1 is niet bekend.

### CPU
Het werk per stem per sample groeit. Bij een patchwissel de kabels per bestemming voorsorteren, zodat de audiolus niet alle kabels per ingang doorloopt.

## 3. Volgorde van bouwen
| Fase | Inhoud | Klaar als |
|---|---|---|
| 0 | PR #125 (PWM-bestemmingen in C) eerst afhandelen; web heeft die ID's al | C en web hebben dezelfde `DST`-lijst |
| 1 | Referentie-uitvoer van alle 13 patches vastleggen | Bestanden en hashes in de testmap |
| 2 | C: nieuwe ID's en standaardverbindingen | Uitvoer van de 13 patches bit-identiek aan fase 1 |
| 3 | C: eigen audiokabels, begrenzing, terugkoppeling | Tests hieronder, ASan/UBSan schoon |
| 4 | Web: zelfde gedrag | Parity C/JS per nieuw scenario |
| 5 | Kabinet en 240×240-scherm | Standaard- en eigen kabels zichtbaar |
| 6 | CPU-meting in fm1-emu | Cijfers vastgelegd vóór hardware |

## 4. Verplichte tests
1. Lege audiokabellijst = huidige geluid.
2. Kabel in `VCF_IN` vervangt de mixer; kabel verwijderen herstelt hem.
3. VCF → VCF en VCA → VCF met maximaal niveau en resonantie: 10 s zonder NaN of oneindig, uitvoer binnen ±1.
4. Ruis rechtstreeks naar `VCA_IN` omzeilt het filter.
5. Ongeldige types en ID's worden geweigerd in C en web.

## 5. Buiten dit ontwerp
904B, 914, 911A, 961, 962, meerdere VCA's en envelopes, tweede oscillatorbank.

## 6. Keuzes voor de eigenaar
1. **Standaardverbindingen (voorstel)** of alles los patchen zoals op een echte kast? Bij alles los moeten de 13 patches worden omgezet, en dat raakt de fabriekspresets.
2. Kabellimiet 24, of eerst het RAM-budget meten?
