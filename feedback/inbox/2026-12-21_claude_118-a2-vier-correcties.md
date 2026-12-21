# 2026-12-21 Claude: vier afgebakende A2-correcties (branch `claude/m55-v1-2-a2-corrections-2026-12-21`)

Basis: #118 head `80d80f7`, daarop mijn negatieve testbranch (`a18dbc7`). Alleen `web/m55-v1-2/` en `feedback/` gewijzigd. Geen main, firmware, DSP, fabriekspresets of opslagcontracten.

| Groep | Correctie | Bestand | Uitkomst (🟢 uitgevoerd, Node v22) |
|---|---|---|---|
| A2-1 | moduletype/poortnaam alleen als eigen registry-sleutel; gerichte melding | `a2/a2_1_prototype_keys.test.mjs` | 5/5, exit 0 (origineel: 2 falen) |
| A2-2 | `maxPatchBytes` afgedwongen in UTF-8-bytes van de JSON-vorm; grens en +1 | `a2/a2_2_patch_bytes.test.mjs` | 6/6, exit 0 (origineel: 4 falen) |
| A2-3 | NaN/Infinity/-Infinity in params geweigerd, met parameternaam | `a2/a2_3_nonfinite_params.test.mjs` | 6/6, exit 0 (origineel: 2 falen) |
| A2-4 | coupling op poort zonder coupling geweigerd | `a2/a2_4_coupling.test.mjs` | 7/7, exit 0 (origineel: 2 falen) |
| basis | 7 bestaande tests (Classic Lead, Popcorn Study, ...) | `m55_v1_2_tests.mjs` | 7/7, exit 0 |
| negatief | 6 eerdere negatieve tests + 2 `todo` | `m55_v1_2_negative_tests.mjs` | 6 pass, 2 todo, exit 0 |

Open (bewust niet aangeraakt): `switchId` tegen echte schakelaars (registry kent ze niet), 921B als modulatiebron (apart architectuurbesluit; audio -> CV blijft verboden), niet-numerieke params, geneste params, aggregatie per poort, historische module-inventaris (984, CP3A-M, 994/995, 992/993).
Niet gedaan: geen hardwaretest, geen CI, `tests/run_all.sh` niet aangepast (de m55-v1-2-tests zitten daar nog niet in).
