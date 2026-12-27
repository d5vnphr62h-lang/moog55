# M55 Pocket — FM-1 hardware UX observation

- Datum: 27 december 2026
- Repository: `d5vnphr62h-lang/moog55`
- Branch: `audit/m55-ble-central-test`
- Basis-HEAD vóór deze notitie: `484a46bef2e97a3f780567235bc41928ec09e632`
- Bewijssoort: **HARDWARE-PENDING / USER OBSERVATION**
- Herkomst: gebruikerswaarneming op een fysiek FM-1 met de recent geïnstalleerde M55-firmware.
- Dit document legt waargenomen gedrag vast; het is geen diagnose van de onderliggende oorzaak.

## 1. Waargenomen bediening

De gebruiker rapporteert:

1. Module-/paginawissel wordt geactiveerd met de **SELECT-drukknop**.
2. De gebruiker heeft geen bezwaar tegen deze bediening. Het is dus geen wijzigingsverzoek: SELECT-druk mag module-/paginawissel blijven bedienen.
3. Na het selecteren van VCO1, VCO2, VCO3 en andere functies reageren de fysieke draaiknoppen/parameterencoders niet zoals de vier parameterknoppen in de WebPlayer. Het draaien resulteert niet in een bruikbare/hoorbare parameterwijziging.
4. De displayinterface is in de praktijk onvoldoende bruikbaar: een deel van het scherm is niet zichtbaar en de informatiepresentatie is gebrekkig.
5. Daardoor kan de gebruiker niet betrouwbaar zien welke parameter actief is of welke waarde wordt gewijzigd. Zelfs als een wijziging intern plaatsvindt, kan de gebruiker die niet fysiek verifiëren.

## 2. Belangrijke interpretatiegrenzen

- Dit is **geen** verzoek om SELECT-druk en SELECT-draaifunctie te verwisselen.
- De observatie bewijst nog niet dat K1–K4 geen encoder-events genereren. De fout kan ook zitten in encoder-toewijzing, actieve pagina-/parameterindex, eventroutering, patchcommit, DSP-update, audio-uitvoer of displayfeedback.
- "Niet hoorbaar" en "niet zichtbaar" moeten als twee aparte observaties worden onderzocht; geen van beide mag zonder meting worden afgeleid uit de andere.
- Het deels niet zichtbare scherm is een fysieke layout-/viewport-/renderprobleem totdat het tegendeel is aangetoond.

## 3. Vereiste vervolgdiagnose

### A. Bedieningsinput
- Test SELECT-druk afzonderlijk: module-/paginawissel moet reproduceerbaar blijven.
- Test SELECT-rotatie afzonderlijk: leg vast welke functie die in elke modus heeft.
- Test K1, K2, K3 en K4 elk afzonderlijk op VCO1, VCO2, VCO3, MIX, VCF, EG, LFO, VCA/OUT en FX.
- Controleer encoder delta, richting, acceleratie, debounce en actieve parameterbinding.

### B. Volledige parameterketen
Voor elke testparameter registreer:
`physical encoder → input event → selected page/parameter ID → patch/UI state → queued DSP patch/event → sanitized active DSP value → audible output`

Een encoder telt pas als werkend wanneer de bedoelde parameter-ID en waarde aantoonbaar veranderen én de verandering hoorbaar is waar dat voor die parameter verwacht wordt.

### C. Display en feedback
- Verifieer de effectieve zichtbare pixelgrenzen op het fysieke 240×240-display.
- Controleer clipping, overscan, rotatie, scaling, safe margins en redraw.
- Zorg dat modus, module/pagina, K1–K4 parameterlabels en actuele waarden volledig zichtbaar zijn.
- Toon editwaarde en actieve DSP-waarde niet als één waarde wanneer een queued update of sanitizer ze tijdelijk uiteen laat lopen.
- De gebruiker moet zonder externe debugger kunnen vaststellen welke parameter een encoder bestuurt en wat de huidige waarde is.

## 4. Acceptatiecriteria voor de volgende hardwarekandidaat

1. SELECT-druk wisselt reproduceerbaar van module/pagina; bestaand gedrag blijft behouden.
2. SELECT-rotatie heeft een afzonderlijk gedefinieerde en zichtbare functie en veroorzaakt geen onbedoelde parameterwijzigingen.
3. K1–K4 wijzigen op iedere ondersteunde editpagina de juiste vier parameters, met correcte richting, bereik en stapgrootte.
4. Iedere wijziging werkt door naar de actieve native DSP en heeft de verwachte hoorbare uitwerking.
5. De volledige 240×240-interface is op het fysieke scherm zichtbaar; geen essentiële informatie valt buiten het scherm.
6. Module, pagina, parameterlabels, actuele waarden en statusfeedback zijn leesbaar tijdens het draaien.
7. Geen enkele hardwarebedieningsclaim wordt als CI-PROVEN beschouwd: fysieke verificatie blijft een afzonderlijke HARDWARE-PENDING gate totdat de test op het apparaat is uitgevoerd.

## 5. Status en governance

Deze notitie is een gebruikersobservatie, geen implementatieopdracht. Er zijn geen firmware- of broncodewijzigingen uitgevoerd. Geen flash, merge, licentiewijziging of FM-1-platformwijziging. PR #150 blijft Draft/HOLD.


## Cross-project validation reference

This observation is also transferred as a validation-method input to the standalone [FM-1 firmware build, control-surface and installation acceptance gates](https://github.com/d5vnphr62h-lang/fm1-interop-specs/blob/draft/central-validation-hub/docs/fm1-firmware-acceptance-and-flash-gates.md). That document generalizes the evidence gates for other FM-1 firmware projects; it does not make M55-specific controls or DSP mappings universal, and it does not authorize downstream implementation or flashing.


## Aanvullende broncodecontrole — EDIT-gating

Controle van `firmware/app/app.c` op de auditbranch laat een belangrijke bedieningsvoorwaarde zien:

- `edit_mode` is een statische globale variabele en wordt bij normale C-initialisatie met nul gestart; de opstartcode initialiseert wel `edit_page = PAGE_VCO1`, maar zet `edit_mode` niet aan.
- De fysieke K1–K4 encoderdelta's worden alleen naar `edit_parameter(i, turns)` gestuurd binnen de `else if (edit_mode)`-tak van `app_input_only()`.
- Als EDIT uit staat, worden de K1–K4 encoderdelta's expliciet uitgelezen en weggegooid. De SELECT-drukknop kan intussen wel pagina's selecteren.
- Het normale scherm toont `EDIT ON` of `EDIT OFF` rechts van de paginanaam.
- Na een geaccepteerde encoderwijziging werkt `edit_parameter()` op een kopie van `ui_patch` of op `ui_aux`, en roept het `commit_ui_patch()` of `commit_ui_fx()` aan. De patch wordt via `m55_engine_try_set_patch()` aangeboden aan de engine; een blijvende pending-update wordt bij volgende inputrondes opnieuw geflusht.

**Gevolg voor de fysieke hertest:** voordat K1–K4 als defect worden aangemerkt, moet EDIT expliciet worden ingeschakeld en moet de gebruiker kunnen zien dat het scherm `EDIT ON` toont. Test daarna K1, K2, K3 en K4 afzonderlijk. Dit is een broncode-onderbouwde gatingvoorwaarde, geen bewijs dat dit tijdens de eerdere fysieke test de oorzaak was. De fysieke observatie blijft HARDWARE-PENDING.
