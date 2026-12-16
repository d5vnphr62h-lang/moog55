# M55 Pocket v0.7 — hoe dicht zit de engine bij een echte Moog System 55?

Datum 2026-12-16. Alle getallen komen uit `node tests/fidelity.js` (🟢 = zelf gemeten, ruwe data in `docs/fidelity_measurements.json`). Er is **niets** beluisterd of naast een echte Moog gelegd; "gelijk" betekent hier: gelijk aan het gedrag dat de bouwer van de module-specificatie verwacht, niet aan het geluid van het origineel. Modulefeiten over het origineel zijn uit de eerdere audit (🔵, niet door mij geverifieerd).

## 1. Gemeten

| Onderdeel | Gemeten (🟢) | Verwacht bij echte module | Oordeel |
|---|---|---|---|
| VCO 1 V/oct | 110 / 220 / 440 / 880 / 1760 Hz, afwijking 0 cent | 1 V/oct exponentieel | ✅ ideaal; echte VCO's driften, dat is niet gemodelleerd |
| VCO golfvormen | zaag: harmonischen 1/n (0,497 / 0,328 / 0,243); driehoek 3e = 0,109 (=1/9); blok oneven 1/n | idem | ✅ vorm klopt |
| VCO aliasing (niet-harmonische energie t.o.v. totaal, priemfrequenties) | v0.6 (2-punts polyBLEP, driehoek naïef) bij 1999 Hz: zaag −45, blok −47, driehoek −49 dB; **v0.7 (D6)**: zaag −57, blok −56, driehoek −86 dB; bij 4999 Hz: −48 / −45 / −68 dB | analoog: geen aliasing | 🟡 verbeterd, niet nul; sinus 0 |
| Filter (was) | nominaal 1000 Hz → −12 dB-hoek feitelijk bij ≈ 500 Hz (exact één octaaf te laag); resonantiepiek op ≈ 400 Hz; geen zelfoscillatie | 904A: −24 dB/oct, hoek op de ingestelde frequentie, zelfoscillatie bij maximale emphasis | ❌ fout in de C-referentie (voorwaartse Euler met `tan`-coëfficiënt → hoek ongeveer een octaaf te laag) |
| Filter (nu, D5 in JS) | −3,9 dB bij fc/2, **−12,2 dB bij fc** (4 polen: −12,0), helling 2000→4000 Hz −21 dB, 4000→8000 −24 dB; res 0,96 zelfoscillatie op 1000 Hz (rms 0,035) na een ruisstoot, res 0 niet | idem | ✅ |
| Resonantie, passband | passband zakt met res (−10 … −14 dB bij res 0,5–0,96) | echte ladder zakt ook, 904A compenseert niet | ✅ gedrag van een ladder |
| 1 V/oct filterbesturing | cutoff-modulatie = `2^(amount×VCF_MOD_OCTAVES)` | 904A: 1 V/oct op de CV-ingang | ⚠️ exponentieel, maar de schaal per volt is een gekozen constante, geen echte spanning |
| Envelope aanval | instelling 0,01/0,1/0,5/2 s → 90 % na 0,009/0,09/0,45/1,8 s | 911: exponentieel/contour | ⚠️ lineaire aanval, ADSR i.p.v. 911-contour (`911*`) |
| Envelope release | −60 dB na 0,050 / 0,499 / 1,998 s voor 0,05/0,5/2 | idem | ✅ tijden kloppen met de instelling |
| LFO | 0,05–40 Hz, sinus/driehoek/zaag/blok | 921 als LFO | ✅ functioneel, `921LF` |
| Stemmen | 8, softwarematige pool | 55: een module per stem | ⚠️ geen modulair-analoog gedrag per stem |
| Sequencer | 960-modus: 3×8 stages, 2/4/8 V, NORMAL/SKIP/STOP, keten tot 24, rij 3 tijd (tests groen) | 960/962 | 🟡 kern gedekt, geen externe clock, geen 961 |

## 2. Wat nog ontbreekt voor een geloofwaardige 55
1. **Zaag/blok verder bandbeperken** (nu 4-punts BLEP; −56 dB bij 2 kHz) en een driftmodel.
2. **921-oscillatorbank**: sync, lineaire én exponentiële FM, PWM-ingang, 7 oscillatoren, driftmodel.
3. **911-envelope** met echte contour (initial/attack/decay/sustain/final decay); meerdere 911's, 902's.
4. **904B/904C, 914, 911A**; mixer 1 V/oct-schaal van filter-CV echt in volt.
5. **960 uitbreiden**: externe clock, handmatige shift, 961.
6. **C-versie (firmware-kant)** naar JS-niveau tillen: D1–D5, glide, mix, noiseMix, EXT, LFO-vorm. Nu zijn dat JS-only afwijkingen (zie `HANDOVER.md`).

## 3. Wat deze ronde veranderde
- **D5 (JS):** gekalibreerd filter + zelfoscillatie (`this.cal`, `kMax=4.5`). De C-referentie blijft ongewijzigd; de parity-test draait met `cal=false` en blijft 2,2e-4 afwijken. Zie het punt over herijkte patch-cutoffs hieronder.
- **D6 (JS):** 4-punts band-limiting (kubische B-spline) voor zaag/blok en BLAMP voor driehoek, ook achter `cal`. Meting: `tests/fidelity.js`, rapport boven.
- **Patch-cutoffs herijkt** met `tools/recalibrate_v07.js` (originelen in `review/patches_v0.6/`): HISTORICAL met 'frequentie/Q maximaal' (Lucky Man, Tomita Choir) blijven staan, nu echt open resp. zelfoscillerend zoals de bron zegt; alle andere kregen de échte filterhoek van v0.6 (dus cutoff ≈ de helft) en dezelfde terugkoppeling, zodat ze toonbehoudend zijn. Niet beluisterd.
- Filtercurve op het scherm is nu het lineaire 4-polige model, niet meer "indicatief".
- **iOS-startvlak:** `click` + toetsenbord i.p.v. `pointerdown`; AudioContext, `resume()` en de stille unlock-audio gebeuren synchroon in het gebaar; zichtbare status "Tik ontvangen"; bij fout kun je opnieuw tikken. Naar aanleiding van het testverslag van een andere AI (zie `feedback/inbox/`). 🔵 Niet op een echte iPhone getest.
