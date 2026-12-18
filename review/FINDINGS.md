# Review M55 DSP v0.3.1 (host-C11)

Datum: 2026-12-13 · Reviewer: Claude (Sonnet 5.5) · Scope: alleen host-DSP, geen FM-1-firmware.

**Legenda.** 🟢 *Opnieuw uitgevoerd* = door mij in deze sessie gedraaid (`tests/run_all.sh` reproduceert alles). 🔵 *Statisch* = alleen uit de code gelezen, niet gemeten.
Omgeving: GCC 13.3 (Ubuntu), x86_64. Het testverslag van de auteur noemt GCC 14.2; dat is dus een onafhankelijke compiler-run.

## 0. Wat ik opnieuw heb uitgevoerd

| Check | Resultaat |
|---|---|
| `build_and_test.sh` (-std=c11 -O2 -Wall -Wextra -Wpedantic -Werror) | 🟢 PASS |
| `run_sanitizers.sh`: ASan+UBSan, daarna TSan SPSC-stress (50 000 + 50 000) | 🟢 PASS, geen diagnostiek |
| Header onder `g++ -std=c++17` | 🟢 **FAIL** (zie H1) |
| Filter-sweep 5 samplerates × 4 resonanties × 3 cutoffs | 🟢 **4 saturerende combinaties** (zie H2) |
| Stemallocatie met 8 vastgehouden + 1 releasende stem | 🟢 **verkeerde stem gestolen** (zie M1) |
| JS-poort vs. C-referentie, 3 scenario's × 12 000 samples | 🟢 max verschil 2,2e-4 (PolyBLEP, lin-FM, roze ruis, VCO→LFO-rate) |
| CPU-kost C-engine, 8 stemmen, 48 kHz, -O2 | 🟢 14,6 % van één host-core (6,8× realtime) |

De door de auteur gemelde PASS-resultaten kloppen dus (GCC 13 i.p.v. 14). Het probleem zit in wat de tests **niet** zien.

## 1. Bevindingen

### H1 · Header is niet bruikbaar vanuit C++ (hoog) — 🟢
`m55_dsp.h:7, 45–46`. `<stdatomic.h>` + `atomic_uint` bestaat in C++ pas vanaf C++23; onder C++17 geeft `g++` `error: 'atomic_uint' does not name a type`. Het `extern "C"`-blok helpt niet, want de fout zit in de struct-definitie. De review-aanvraag vroeg hier expliciet om; de tests compileren alleen als C.
**Fix:** `m55_atomic_uint` typedef (C: `atomic_uint`, C++: `std::atomic<unsigned>`), of beter: `m55_engine_t` ondoorzichtig maken. Zie `m55_dsp_fixes.patch`, C++17-syntaxcheck slaagt daarna.

### H2 · Ladderfilter is onstabiel bij hoge cutoff en lage samplerate; clamps verbergen dit (hoog) — 🟢
`m55_dsp.c:208–229`. Het filter is een expliciete (voorwaartse-Euler) integrator: `s += g·(u − tanh s)` met `g = tan(π·fc/(2·fs))`. Zonder bovengrens op `g` is dat niet stabiel.
Gemeten: bij **fs = 22 050 Hz, cutoff 18 kHz** raken alle vier filtertoestanden de ±2-clamp (`m55_dsp.c:218/221`), 800/800 metingen, **zelfs bij resonantie 0**. 22 050 staat in de test als "goede" samplerate (`test_m55_dsp_regression.c:52`). Bij 32 kHz en hoger: geen saturatie.
Waarom de tests dit niet zien: `render()` (testbestand r. 12) asserteert `|x| ≤ 1`, maar de engine clampt de uitvoer onvoorwaardelijk (`m55_dsp.c:375`). Die assert kan dus nooit falen; hij bewijst niets over stabiliteit.
**Fix:** `fc` begrenzen zodat `g ≤ 0,7` (`fc_max = (2fs/π)·atan 0,7`) — patch bevat dit; na de fix 0 saturerende combinaties. Beter op termijn: TPT/zero-delay-feedback of impliciete oplossing. **Test-fix:** controleer interne toestand op saturatie, niet de geclampte uitvoer.

### M1 · Voice stealing steelt een vastgehouden noot terwijl er een releasende stem is (midden) — 🟢
`m55_dsp.c:144–147`. Zodra alle 8 stemmen bezet zijn, wordt de oudste stem genomen, ook als een andere stem al in RELEASE staat. Gemeten: 8 noten (50–57), noot 57 los, nieuwe noot 90 → noot **50 (vastgehouden) wordt gestolen**, stem 7 (releasend) blijft.
**Fix:** eerst oudste `!gate`-stem, anders oudste overall (in patch). Test ontbreekt; toevoegen.

### M2 · Klik bij stelen/retriggeren (midden) — 🔵 (C), 🟢 (gedrag in JS-poort)
`m55_dsp.c:158–160`. `env_level = 0` bij elke `note_on`, ook op een klinkende stem → abrupte sprong naar 0 → hoorbare klik (en filter/fasen lopen door). **Fix:** niveau laten doorlopen (patch); JS-test `D3` bewijst het gedrag in de poort.

### M3 · NOTE_OFF kan verloren gaan; geen panic; PARAM-events onbruikbaar (midden) — 🔵
`m55_dsp.c:263–273`, `m55_dsp.h:26`. Bij volle queue wordt ook NOTE_OFF weggegooid → **hangende noot** (geen all-notes-off, geen herstelpad). `M55_EVT_PARAM` staat in de enum maar `push_event` weigert het (`:264`). Wisselen poly→mono laat stemmen 1–7 open gate houden (`:319` slaat ze over) → ze klinken weer na terug-wisselen. **Fix:** reserveer capaciteit voor NOTE_OFF of coalesceer; voeg `m55_engine_panic()` toe; bij modewissel alle gates sluiten (staat in de JS-engine als D4).

### M4 · Patchwissel is abrupt (midden) — 🔵
`m55_dsp.c:282–287`. De volledige patch (320 B) wordt in één sample vervangen: geen smoothing → zipper-ruis bij elke knopbeweging, en bij 50 000 patchupdates/s-achtige UI-stromen duur. **Fix:** parameter-smoothing (1-pole, ~5 ms) of per-parameter events (PARAM is al gepland).

### M5 · Rekenbudget ongeschikt voor een pocket-MCU (midden, architectuur) — 🟢 meting / 🔵 conclusie
Op de host 14,6 % van één core voor 8 stemmen (18× `tanhf`, `tanf`, 4× `exp2f`, `sinf`, `fmodf` per stem per sample). Dat is veel te zwaar voor een kleine MCU zonder (snelle) float-libm. De kloktijd en FPU-aanwezigheid van de FM-1-chip heb ik niet kunnen verifiëren → **onbekend, eerst meten op doelhardware**. Verwachte route: LUT/polynoom-tanh, fixed-point, vaste samples-per-stem-budgetten.

### L1 · Grenswaarde-inconsistentie (laag) — 🔵
`m55_dsp.c:115` eist `base_hz > 1.0f`, `sanitize_patch` (`:98`) staat `≥ 1.0f` toe → exact 1 Hz valt terug op 440 Hz.

### L2 · Testdekking (laag/midden) — 🔵 tenzij anders vermeld
- `render()`-assert is tautologisch (zie H2).
- LFO-test `lfo_phase > baseline.lfo_phase` (testbestand r. 125) vergelijkt een gewrapte fase; werkt nu toevallig (0,04 cyclus), niet robuust.
- Geen test voor: stelen met releasende stem (M1), klik bij retrigger (M2), poly↔mono-gates (M3), samplerate × cutoff-stabiliteit (H2), C++-compilatie (H1).
- 🟢 In mijn JS-tests is de route-dekking wél gemeten: **elke** toegestane bron→bestemming-combinatie heeft een meetbaar effect (`tests/engine.test.js`). Voor `LFO_RATE`-bestemmingen is "effect" de LFO-fase; die is pas hoorbaar via een LFO-gevoede kabel.

### L3 · Uitvoerniveau laag (laag, ontwerp) — 🟢
RMS 0,02–0,05 (≈ −26…−34 dBFS) bij velocity 100: drie oscillatoren gemiddeld (÷3), VCA kwadratisch (`:371`), master 0,75. De weblayer compenseert met ×3 make-up + limiter.

### L4 · Mono zonder note-stack (laag) — 🔵
Geen terugval naar de vorige ingedrukte toets na loslaten (legato). Functioneel acceptabel, maar niet "System 55"-gebruik.

### Gecontroleerd en in orde — 🔵
- **SPSC-ordering:** producer schrijft slot[head] pas als `next ≠ tail` (acquire op tail) en publiceert met release op head; consumer leest slot[tail] pas na acquire op head en geeft vrij met release op tail. Dat is correct. Patch-copy-eigenaarschap klopt (nooit tegelijk beide kanten op hetzelfde slot). De TSan-run bevestigt dat voor het geteste patroon (🟢). Dropped-tellers met `relaxed` zijn prima.
- **Wrap-veilige age:** `age_is_older` is correct binnen 2³¹ events.
- **Release-continuïteit** (`release_start_level`) is correct; geen sprong bij noot-uit tijdens ATTACK/DECAY.
- **Oscillator-aliasing:** PolyBLEP op SAW/RECT is correct toegepast (RECT: twee flanken); TRIANGLE is niet bandbegrensd (gedocumenteerd). Geen spectrale meting gedaan.
- **2× "oversampling"** is alleen lineaire interpolatie + middeling rond het filter, geen echte decimator (gedocumenteerd). Oscillatoren draaien op 1× → aliasing van de oscillatoren zelf wordt er niet door verminderd.

## 2. Wat deze review niet bewijst
Geen FM-1-hardware, geen target-build, geen gehoortest, geen spectrale aliasingmeting, geen akoestische vergelijking met een echte Moog.

## 3. Bijgeleverde artefacten
`review/m55_dsp_fixes.patch` (H1, H2, M1, M2) — past op `dsp-c/` (`patch -p1`); daarna slagen de bestaande regressietests, `g++ -std=c++17 -fsyntax-only` en de filter-/steal-checks. M3–M5 zijn niet gepatcht.

---
**Aanvulling 2026-12-15:** de audit van de aangeleverde webspeler staat in `review/ORIGINAL_PLAYER_AUDIT.md`. Nieuwe JS-engine-features (glide, mix, noiseMix) zijn getest in `tests/engine.test.js`; ze bestaan nog niet in `dsp-c/`.


## Maintainer follow-up status — 2026-12-18

- **H1 C++17 header syntax:** addressed on the current candidate branch by introducing a C/C++ conditional atomic typedef in `dsp-c/m55_dsp.h`. The current `tests/run_all.sh` now treats the C++17 syntax compile as a gating check. This proves header parse/compile compatibility only; it does not prove that C `atomic_uint` and C++ `std::atomic<unsigned>` have a portable, identical object layout or that mixed-language struct ABI is portable across toolchains. Keep this ABI caveat open until tested with the actual supported compiler/toolchain or replace the exposed engine struct with an opaque API.
- **Filter stability false-green:** the legacy and engine-c stability sweeps now run the compiled binary into a file and count `SATURATED` markers with `awk`. Compiler and executable failures are no longer hidden by a trailing `|| true`.
- The historical findings above remain as the original review snapshot; these bullets describe later branch follow-up, not a claim that the original review was incorrect at the time.
