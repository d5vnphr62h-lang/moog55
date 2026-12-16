# Overdrachtsbrief aan een volgende AI / ontwikkelaar — M55 Pocket v0.5

Taal van de eigenaar: **Nederlands**. Lees eerst dit bestand, dan `feedback/README.md` (hoe je terugrapporteert).

## Doel
Een Moog System 55-geïnspireerde synth (a) als **weblayer** op iPhone en Android, met een interface die op een echte **M-VAVE FM-1** lijkt (telefoon gedraaid), en (b) als **firmware** op een FM-1, te installeren vanaf een telefoon (eerste scope iPhone, daarna Android).
De eigenaar wil: modulair-Moog-diagram op het FM-1-schermpje bij elke knop/bestemming; een **arpeggiator** (ook al is die geen 55-module) en een ingebouwde **sequencer**; een echte **patchbibliotheek** waarin elke preset een werkende signaalstructuur is.

## Harde grenzen (niet verruimen)
- 27 toetsen blijven **pianotoetsen** — nooit als menu. Scherm **240×240**. Geen SD. Interne opslag.
- **Geen hardwareclaims** zonder echte target-build + hardwaretest.
- Meld nooit dat een test draaide als dat niet zo is; onderscheid *uitgevoerd* (🟢) van *statisch gelezen* (🔵).
- **Eén bron van waarheid:** patchdata → engine én scherm. Maak nooit een tweede set instellingen voor de grafische weergave. Elke getekende kabel moet een werkende engine-verbinding zijn (`tests/patches.test.js` dwingt dat af).

## Nieuw in v0.7 (2026-12-16)
- D6: 4-punts BLEP + BLAMP voor de oscillatoren (JS én `engine-c/`). `engine-c/` = C-engine v2 stap 1: fixes uit `review/m55_dsp_fixes.patch` + D5 + D6, vlag `e->calibrated`, parity `tests/parity_v2.js`. `dsp-c/` blijft de ongewijzigde referentie v0.3.1.
- Startvlak uit de overdracht-zip overgenomen (ctx-controle, aria-busy). Zie `feedback/inbox/2026-12-16_overdracht-zip_vergelijking.md`.
- Nieuw: `ROADMAP.md`, `FEEDBACK_AAN_ALLE_AIS.md`.
- D5: gekalibreerd filter (JS) + zelfoscillatie; `Engine.cal=false` geeft de C-referentie terug (parity-test gebruikt dat). Patches klinken nu helderder; cutoffs niet herijkt.
- iOS-startvlak met `click`, synchrone audio-unlock. Meting: `tests/fidelity.js`, rapport `docs/SYSTEM55_FIDELITY.md`. Screenshots: `docs/screenshots/` (`tools/screenshots.py`).
- Extern testverslag verwerkt: `feedback/inbox/2026-12-16_testverslag-v0.7_andere-ai.md` (let op: hun dsp-c-wijzigingen staan niet in deze boom).

## Nieuw in v0.6 (lees ook `docs/SYSTEM55_GAP.md`)
- **Echte FM-1 als hardwarepaneel** via Web MIDI (USB-C/Bluetooth): `web/fm1link.js`, decodertests, MIDI-monitor met instelbare encodervolgorde en abs/rel. **Niet op hardware getest**; terugsturen naar de FM-1 (LED/scherm) ontbreekt.
- **Moog 960-modus** naast de FM-1-patroonsequencer; feedback van een andere AI (audit) is verwerkt of als open punt vastgelegd.
- iOS/Safari: geen Web MIDI; touch werkt. Android/desktop Chrome: alles incl. FM-1-koppeling.
- Engine: `EXT1/EXT2` externe CV-bronnen (alleen JS; nog niet in C).

## Strategie: adapteren, niet herschrijven
Er bestaat veel (zie `docs/REFERENCES.md`): de officiële SDK `m-vave/fm1_open` (zelfde C-code → WASM én firmware), emulator `fm1-emu`, RemoteFM1-protocol, Felucca-bouwvoorbeeld, firmware-hub. Zoek eerst of iets al bestaat. **GPL-3.0** (fm1_open, RemoteFM1, Felucca…) betekent: overgenomen code maakt het werk GPL. De fabrikant heet M-VAVE (de eigenaar schreef "M5").

## Wat er staat (alles hieronder 🟢 uitgevoerd tenzij anders vermeld; run `sh tests/run_all.sh`)
| Pad | Inhoud |
|---|---|
| `dsp-c/` | Originele C11-engine v0.3.1, **ongewijzigd** (referentie). Fixes: `review/m55_dsp_fixes.patch` (geverifieerd op een kopie, **niet toegepast**). |
| `web/m55-worklet.js` | JS-poort van de C-engine (+ glide, mix, noiseMix, LFO-golf/PMD/AMD, bend, getimede events). Parity met C ≤ 2,2e-4. Afwijkingen D1–D4 staan in de kop. |
| `patches/*.json` | **13 patches**, elk met modules, parameters, kabels (AUDIO/CV/GATE/TRIGGER, diepte+polariteit), herkomststatus, bron, `stated` vs `reconstructed`, speelgedrag, 4 macro's, seq- en arp-data. Gegenereerd door `tools/gen_patches.py`; daarna zijn de JSON-bestanden leidend. |
| `web/model.js` | Modules, parametertabel, `toEngine()`, `connections()` (afgeleid uit dezelfde data), `validate()`. |
| `web/fm1link.js` | FM-1-hardware via Web MIDI (decoder + monitor). |
| `web/transport.js` | Arp + patroonsequencer (16×16) + Moog 960-modus op de audioklok (lookahead 140 ms, sample-nauwkeurig via worklet-events). |
| `web/lcd.js` | Tekent het 240×240-scherm: modulair diagram, ADSR/filter/golf/seq/arp-grafieken, live modulatie. |
| `web/ui.js`, `audio.js`, `index.html`, `style.css` | FM-1-paneel (verbatim uit de aangeleverde speler, toetsnummers gecorrigeerd), FX-keten, bediening, MIDI. |
| `dist/m55-pocket.html` | Standalone build (`python3 tools/build_standalone.py`). |
| `docs/` | `PATCH_LIBRARY.md` (gegenereerd), `FM1_VS_M55_MAPPING.md`, `REFERENCES.md`, `FIRMWARE_ROADMAP.md`. |
| `review/` | `FINDINGS.md` (C-review), `ORIGINAL_PLAYER_AUDIT.md` (aangeleverde speler). |
| `feedback/` | Hier rapporteer jij terug (sjablonen, testmatrix, open vragen). |

## Architectuur in één alinea
`patches/*.json` → `tools/build_patches.js` valideert en bundelt naar `web/patches.js`. In de browser houdt `ui.js` één state-object `S.patch`. Knoppen wijzigen die state via `M55MODEL.PARAMS`; `commit()` stuurt `toEngine(S.patch)` naar de AudioWorklet en de FX-instellingen naar `audio.js`. `lcd.js` tekent hetzelfde `S.patch` (modules + `connections()`) plus live waarden uit de meter van de worklet. Sequencer/arp (`transport.js`) sturen `noteOn/noteOff` met een doeltijd; de worklet splitst zijn audioblokken op dat frame.

## Bewust nog niet gedaan / bekende beperkingen
- 🔵 **Niet op een echte iPhone of Android getest.** Alleen headless Chromium (desktop). iOS-stille-modus-workaround, WebAudio-latency, multi-touch en rotatie zijn onbevestigd.
- Eén envelope per stem (filter én VCA delen hem); max. 8 stemmen (FM-1: 12); geen 914/904B/S&H/961/962; chorus/phaser/FX-herordenen niet gebouwd; ALGORITHM-encoder = kabel kiezen (geen FM-algoritmes); SAVE = `localStorage`, geen reset-knop.
- Filterkromme op het scherm is **indicatief** (formule, niet gemeten uit de engine).
- Geen Web MIDI in iOS Safari (verwacht, caniuse).
- De JS-extra's (glide etc.) zijn **niet** in `dsp-c/` geport.
- Patchbron: de Polyphony-pagina noemt **geen synthmodel**; Jarre/Karn Evil-bronnen kregen we zonder URL en zijn niet gecontroleerd.

## Open feiten — niet gokken, eerst vragen
1. Welke FM-1-variant (flashchip) heeft de eigenaar? 2. RAM/flash-budget van de AC791N-firmware? 3. Werkt SysEx in de iOS-WebMIDI-apps? 4. Mag onze patchbibliotheek de FM-presets vervangen? 5. Licentiewens (GPL?).

## Aanbevolen volgende stappen
1. Eigenaar test `dist/m55-pocket.html` of de PWA (HTTPS) op echte iPhone + Android en vult `feedback/results/` in (testmatrix staat klaar).
2. Pas `review/m55_dsp_fixes.patch` toe op `dsp-c/` en port glide/mix/noiseMix/LFO-uitbreidingen naar C; breid `tests/parity.js` uit.
3. Bouw `fm1_open` lokaal (Windows-toolchain) of bestudeer Felucca's `BUILDING.md`; maak een WASM-build van `m55_dsp`; test in fm1-emu.
4. Test een onschuldig SysEx-bericht via een iOS-WebMIDI-app voordat je een native app bouwt.
5. Pas daarna hardware (opoffertoestel, flash-dump vooraf).

## Valkuilen
- CSS-selector `#b-pre+` crasht het script (`+` = combinator).
- `AudioWorklet.addModule` met blob-URL faalt vanaf `file://`; de standalone build valt terug op een data-URL (Chromium ✔, Safari onbekend).
- Playwright `evaluate("x=(s)=>…")` roept een teruggegeven functie aan: sluit af met `;0`.
- Het uitvoerniveau van de C-engine is laag; de weblaag heeft ×3 make-up + limiter.
- Beschrijf de status nooit als "bewezen": de tests bewijzen host-/browsergedrag.
