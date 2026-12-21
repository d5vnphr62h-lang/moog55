# M55 v1.2 registry: klopt `capability` met de echte engine? (2026-12-21)

Door: Claude. Gelezen (🔵 statisch, niets op hardware): `engine-c/m55_dsp.h`, `engine-c/m55_dsp.c` (`m55_cable_compatible`, `sanitize_patch`, render-lus), `engine-c/modules/m55_{902,911,984}.h` op `origin/main`, en `docs/MODULE_CHAIN_AND_EXPANSION_AUDIT_2026-12-18.md`. Registry: #118 `web/m55-v1-2/m55_v1_2_schema.mjs`. Open PR's #80, #81, #103 zijn voor deze audit **niet** opnieuw gelezen; ze kunnen 911 en hard sync wijzigen. Dit rapport beoordeelt `main`.

## 1. Kernbevinding: twee verschillende modellen
- **Engine (main):** vaste keten `3 x VCO + noise -> 984 -> 904A-ladder -> 902 -> uit`, plus maximaal `M55_MAX_CABLES = 12` kabels tussen een vaste lijst bronnen (VCO1-3, LFO, EG1, noise, VCF-uit, TRIG1, EXT1, EXT2) en bestemmingen (VCO1/2/3 1V/oct, VCO1/2 lineaire FM, VCF-cutoff, VCA-gain, LFO-rate). Geen vrije graaf.
- **Registry/validator (#118):** vrije graaf, tot 24 modules en 64 routes.
- Gevolg: een patch die de validator accepteert is daarmee **niet** speelbaar op de engine. Er bestaat (voor zover ik zag) geen vertaling van registry-patch naar `m55_patch_t`. `capability: "implemented"` betekent in de registry dus op dit moment "er is DSP-code", niet "bereikbaar via een patch".

## 2. Per registry-item (🔵)
| Registry | Label | Engine op main | Oordeel |
|---|---|---|---|
| 951_KBD | implemented | noot-aan/uit en bend als events; `M55_SRC_TRIG1` als bron | grotendeels; gate/trigger-bronnen niet 1-op-1 (❓) |
| 921B `out_saw/pulse/triangle` | implemented | per VCO **één** golfvorm tegelijk (`vco_wave[i]`: sine/triangle/saw/rect), geen drie gelijktijdige uitgangen | afwijking; `out_sine` ontbreekt in registry |
| 921B `in_pitch_cv` | implemented | `M55_DST_VCO{1,2,3}_1V_OCT` | klopt |
| 921B `in_fm_lin_ac` | implemented | `M55_DST_VCO{1,2}_LIN_FM` alleen; VCO3 heeft geen lineaire-FM-bestemming; diepte `vco_fm_index` 0..1 x 240 Hz | gedeeltelijk |
| 921B `in_fm_exp` | implemented | geen aparte bestemming; 1V/oct is al exponentieel | ❓ twee registrypoorten, één enginebestemming |
| 921B `in_fm_lin_dc`, `in_sync`, `in_pwm_cv` | planned | niet aanwezig; PWM is statisch (`vco_pw` 0.05..0.95); hard sync zit in open #103 | klopt voor main |
| 903A | implemented | white/pink, vierde 984-ingang | klopt |
| 984_MIXER | implemented | vaste som van VCO1-3 + noise (`m55_984_process_sample`), niveaus `mix[]`/`noise_mix` ervoor; niet patchbaar | gedeeltelijk: DSP bestaat, de 4 ingangen zijn niet vrij te patchen |
| 911_EG | implemented | **niet geïntegreerd**: render gebruikt de oudere `envelope_step()`; `m55_911` heeft alleen unit tests (bevestigd door code en door `MODULE_CHAIN...AUDIT`) | te stellig; "geïsoleerde primitive" |
| 904A_VCF | implemented | ladder-LPF geïntegreerd; cutoff-CV 4 octaven/eenheid; resonance 0..0.96 | klopt |
| 902_VCA | implemented | geïntegreerd (`m55_902_gain`) | klopt |
| OUT_BUS | implemented | `master_gain` 0..1 | klopt |
| 960_SEQ, 921A, 904B, 914, 911A, 961, 962, 992, 993 | planned | afwezig | klopt |
| **LFO** | ontbreekt | engine heeft een **globale LFO** (`M55_SRC_LFO_OUT`, 4 golfvormen, 0.05..40 Hz, ook als bestemming `LFO_RATE`) | registry mist iets wat de engine heeft; historische status ❓, behandel als softwareuitbreiding |
| EG1_OUT, EXT1/EXT2 als bronnen | ontbreken | aanwezig in engine | registry mist die |

## 3. Relevant voor het 921B-besluit (feiten, geen conclusie)
- De engine typeert de **kabel** (`sig_type` AUDIO/CV/GATE/TRIGGER), de registry typeert de **poort**.
- `m55_cable_compatible`: een kabel van type AUDIO met bron VCO1-3, noise of VCF-uit is toegestaan naar `LIN_FM`, `VCF_CUTOFF` en `VCA_GAIN` (audio-snelheid modulatie). Een CV-kabel met bron VCO1-3 of VCF-uit is toegestaan naar 1V/oct, cutoff en gain (VCO als modulatiebron).
- De engine laat dus al toe wat de validator nu verbiedt (audio naar CV). Of de engine historisch juist is, is ❓; het is een ontwerpkeuze van de engine, geen bron. De 921B-uitgangen moeten uit handleidingen of technische fiches komen, zoals de eigenaar vroeg.

## 4. Parameterbereiken uit de engine (invoer voor V2: parameterschema)
`sanitize_patch` **klemt**, het weigert niet. Bereiken: master 0..1; LFO-rate 0.05..40 Hz; LFO-golf 0..3; `lfo_pitch`/`lfo_amp` 0..1; glide 0..2 s; `noise_mix` 0..2; `mix[i]` 0..1; env attack 0.0005..10 s, decay 0.001..10 s, sustain 0..1, release 0.001..10 s; cutoff 20..18000 Hz; resonance 0..0.96; `vca_base_gain` 0..1; VCO-basisfrequentie 1..10000 Hz; fine -100..100 cent; `vco_pw` 0.05..0.95; `vco_fm_index` 0..1; octaafverschuiving -4..4; kabel-amount -1..1. 911-module: duur 0..10 s (delay/attack/decay/release).
De registry-validator accepteert `attack: -5` en `decay: 1e9`; de engine zou ze klemmen. De registry-fixtures gebruiken de 911-namen (attack/decay/sustain/release); de 911-module kent ook `delay`.

## 5. Aanbevelingen (aan de eigenaar; niets aangepast)
1. Definieer `capability` expliciet: bijvoorbeeld `integrated` (bereikbaar via `m55_patch_t`), `isolated` (code + test, niet in de renderroute), `planned`. 911 wordt dan `isolated`, 984 "geïntegreerd, niet vrij patchbaar".
2. Voeg per registrypoort een veld `engineTarget` toe (bijv. `M55_DST_VCO1_LIN_FM`, `none`). Dan is "registry-patch speelbaar op de engine?" een testbare vraag, en kan een toekomstige compilatiestap (registry -> `m55_patch_t`) zijn rejects uit de tabel halen.
3. Neem LFO/EG1/EXT op als expliciete **softwareuitbreidingen** (zoals de eigenaar voor het hybride simulatormodel besloot), apart van historische modules.
4. Parameterschema per module uit sectie 4, met beslissing weigeren of klemmen (de engine klemt).

## 6. Niet gedaan
Geen hardware, geen CI, geen engine-run. #80/#81/#103 niet herlezen. Geen historische bronnen voor 921B-uitgangen of 984 geraadpleegd.

## 7. Uitgevoerd na akkoord van de eigenaar (2026-12-21)
Aanbevelingen 1 en 2 zijn doorgevoerd in `web/m55-v1-2/m55_v1_2_schema.mjs` (alleen daar; engine, firmware, fabriekspresets en `main` ongewijzigd):
- `capability` heeft nu de waarden `integrated` / `isolated` / `planned` (`M55_CAPABILITIES`). `911_EG` is `isolated`. Strict-modus eist `integrated`; de foutmeldingen zijn ongewijzigd.
- Elke poort heeft `engineTarget`: `{src}` of `{dst}` (met `instances` voor `{n}`), `{fixed}` voor wat de vaste keten impliciet doet, of `null`. 984-ingangen en de 921B-uitgangen dragen een `note` over de beperking.
- Test `a2/a2_5_engine_target.test.mjs` (8/8, exit 0) leest `engine-c/m55_dsp.h` en controleert dat elke `src`/`dst`-naam bestaat in `m55_src_t`/`m55_dst_t`, dat de richting klopt en dat `integrated` een target heeft en `isolated`/`planned` `null`. Een bewust vervalste naam laat de test falen.
Nog niet gedaan (aanbeveling 3 en 4): LFO/EG1/EXT als softwareuitbreidingen opnemen en een parameterschema. `engineTarget` controleert niet of een combinatie van kabels door `m55_cable_compatible` wordt geaccepteerd en er is nog geen compilatiestap naar `m55_patch_t`. Het label van `911_EG` hangt af van #80/#81 (niet herlezen).
