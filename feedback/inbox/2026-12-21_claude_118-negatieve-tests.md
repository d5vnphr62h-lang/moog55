# 2026-12-21 Claude: negatieve testset voor #118 getoetst

Aanleiding: een geplakte negatieve testset (andere AI) voor A2. Die draait op een eigen nepvalidator (`validateCandidatePatch`), niet op `validatePatchV1_2`.

## Bevindingen
- 🟢 Geplakte set tegen zijn eigen mock: 3 van 4 slagen, test 4 (SWITCH_ROUTE) faalt. Oorzaak: de testroute gebruikt een `in`-poort als bron, dus de mock stopt eerder met `invalid_port_dir`.
- 🟢 Tegen de echte validator weigert #118 AUDIO->CV (`signal mismatch`) en twee CV-bronnen op een ingang (`input aggregation limit exceeded`) al. Dat zijn dus geen gaten; ze zijn nu vastgepind.
- 🟢 Echte gaten (6, als `todo` in `web/m55-v1-2/m55_v1_2_negative_tests.mjs`): prototype-sleutels als type (`constructor` wordt alleen incidenteel geweigerd met "invalid UI tier"), `maxPatchBytes` niet gecontroleerd, NaN in params, coupling op poort zonder coupling, `switchId` alleen truthy-check (registry kent geen schakelaars), VCO-uitgang als modulatiebron niet te modelleren.
- Het "LFO ontbreekt"-punt uit het plan is te grof: op de System 55 wordt een 921B op lage frequentie als LFO gebruikt (❓ niet opnieuw bronnen opgezocht). Het echte modelgat is dat de 921B-uitgangen alleen `AUDIO` zijn, waardoor die toepassing onmogelijk is. Een aparte `LFO`-module zou een softwareuitbreiding zijn en moet zo gemarkeerd worden.

## Uitgevoerd
`node --test web/m55-v1-2/m55_v1_2_tests.mjs web/m55-v1-2/m55_v1_2_negative_tests.mjs` -> exit 0 (7 basis + 6 pass + 6 todo). Niets op hardware getest. `main` ongewijzigd.
