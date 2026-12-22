# Rapport: meta-analyse FM-1 (V16, handleiding, community) getoetst voor Moog 55
Datum: 2026-12-22 · Door: Claude · Repo vergeleken: `main` (ondiepe fetch van vandaag)

Bewijs: 🔵 = gelezen (repo of zoekfragment van een webpagina, niet de volledige pagina). Niets gebouwd of op hardware getest.

## Overnemen
| Punt | Opmerking |
|---|---|
| Vaste routingmatrix, geen heap in de audiocallback, statische structs | Past bij `engine-c/` |
| Eén C-kern, eerst op de host met -Werror/ASan/UBSan | Gebeurt al |
| Eén parametertabel (ID, CC, bereik, curve) voor firmware en web | Nog te maken |
| V16: effecten op CC70–93, CC7 = master volume, PLAY/STOP vasthouden = panic | 🔵 bevestigd door meerdere bronnen en `docs/REFERENCES.md`. Geldt voor de **stock** firmware, niet vanzelf voor onze eigen M55-firmware |

## Corrigeren of aanvullen
1. **Web player is geen WebAssembly.** `web/m55-worklet.js` is een JS-port in een AudioWorklet. WASM uit dezelfde C-bron is een voorstel (roadmap P2), geen bestaande situatie.
2. **Tweerichtings-MIDI met stock V16 is niet aangetoond.** `docs/FM1_MIDI_TWOWAY_BLE.md`: de handleiding documenteert geen verzending van encoders/knoppen. De eigenaar ontving via Bluetooth niets bruikbaars terug. SRC_HW-tagging helpt pas bij eigen firmware.
3. **Flash-veiligheid is te zwak beschreven.** Een backup van voices is geen firmwarebackup. 🔵 m-bootloader-README: de stock bootloader start firmware ongecontroleerd. 🔵 MvaveFM1Unbricker-README: nieuwere toestellen hebben een andere flashchip (0xB36014) en kunnen vastlopen; V16 loopt tot 0xA8FFF, voorbij het bereik dat de gewone restore schrijft (0x4000–0x92FFF). Dus vóór elke flash: flashchip-ID vaststellen, volledige flashdump, herstelroute via USB-kabel klaar.
4. **Licentie ontbreekt.** `fm1_open` is GPL-3.0 en de SDK-engine heeft aparte voorwaarden (`docs/FIRMWARE_FEASIBILITY.md`).
5. **Audioformaat ontbreekt.** SDK: 44,1 kHz, blokken van 128 frames, float toegestaan.
6. **CPU is het echte risico.** Host: 14,6–18,7 % van één x86-kern bij 8 stemmen (repo). Dat zegt niets betrouwbaars over de AC791N. Meten in fm1-emu vóór ontwerpkeuzes over polyfonie.
7. **Niet geverifieerd:** V15 CC1 = filtertype, ratchets 1–4, GarageBand-gedrag, throttling van 15–30 ms (ontwerpkeuze, geen meting).

## Verouderd in onze eigen repo
`docs/FIRMWARE_ROADMAP.md` noemt de stock-engine nog 12 stemmen (V16: 8 parts, 20 stemmen) en kent de nieuwere herstelmiddelen en de flashchip-variant niet.

## Volgorde
1. Parametertabel als één bron (web + C).
2. `engine-c` op 44,1 kHz / 128 frames, libm vervangen, parity houden.
3. WASM-build en fm1-emu met CPU-meting.
4. Pas daarna hardware, op een toestel met bekende flashchip en werkende herstelroute.

## Bronnen
- https://thesynthsource.com/fm-1-midi-guide/
- https://synthanatomy.com/2026/10/m-vave-fm-1-a-budget-friendly-dx-7-style-desktop-fm-polysynth.html
- https://github.com/jvitkauskas/m-bootloader
- https://github.com/Quixotic7/MvaveFM1Unbricker
