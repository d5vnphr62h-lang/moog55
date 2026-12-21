# M55 v1.2 validator: heraudit na A2-1..4 (2026-12-21)

Door: Claude. Basis: branch `claude/m55-v1-2-a2-corrections-2026-12-21` (bovenop #118 `80d80f7`). Script: `web/m55-v1-2/a2/audit_probe_2026-12-21.mjs` (🟢 uitgevoerd, Node v22, exit 0). Uitkomst van de probes is feitelijk; de kolom "oordeel" is mijn inschatting.

## Bevestigd afgewezen (🟢)
schemaVersion als string, onbekende poort, GATE<->TRIGGER-mismatch, dubbele route (zelfde of ander id), audio-cyclus (ook over twee modules), `amount` als string, >24 modules, >64 routes, modules/routes geen array.

## Resterende gaten (🟢 gedrag gemeten; oordeel = mijn inschatting)
| # | Probe | Nu | Oordeel |
|---|---|---|---|
| V1 | CV-waarschuwing "cycle/bounded modulation not fully modelled" | verschijnt bij elke patch met minstens één CV-route; in de huidige registry heeft **geen enkele module CV-in én CV-uit**, dus een CV-cyclus kan nu niet bestaan | misleidende waarschuwing; echte cyclusdetectie hoeft pas bij een module met CV-in en CV-uit |
| V2 | params: onbekende naam (`cutoff` op 911_EG), tekstwaarde, waarde buiten fysiek bereik (`attack:-5`, `decay:1e9`), geneste objecten (ook met NaN), `__proto__`-sleutel | alles akkoord | registry kent geen parameterschema; vereist besluit over parameterbereiken per module (bron: handleidingen, ❓) |
| V3 | SWITCH_ROUTE met `switchId: 42` (getal) | akkoord | minstens typecontrole (string) is goedkoop; echte schakelaarcontrole wacht op registry-schakelaars |
| V4 | `amount` op AUDIO-route (0.5) | akkoord | semantiek ongedefinieerd (VCA-achtig niveau?); beslissen of amount alleen voor CV geldt |
| V5 | fan-out: één CV-uitgang naar twee ingangen zonder 994 Dual Multiples | akkoord | ❓ of de System 55 dat zonder multiple toestaat niet uit bron gecontroleerd |
| V6 | module-id `__proto__`, id met voorloopspaties/100+ tekens, `patch.id` van 5000 tekens | akkoord | `__proto__` is nu veilig (Map/Set) maar kan elders (simulator-UI, JSON-opslag met gewone objecten) breken; id-formaat vastleggen (bijv. `^[a-z][a-z0-9_]{0,31}$`) |
| V7 | patch zonder OUT_BUS, lege patch, losse module | akkoord, geen waarschuwing | waarschuwing "geen hoorbare uitgang" is goedkoop en nuttig |
| V8 | onbekende velden op patch/module/route | stil genegeerd | beslissen: weigeren of waarschuwen (voorkomt typfouten zoals `coupleing`) |
| V9 | 65 routes op één ingang | 61 identieke foutregels | foutmeldingen ontdubbelen/afkappen |
| V10 | registry | niet diep bevroren (`ports` van modules muteerbaar); 3 `planned` poorten op de `implemented` 921B (bewust, strict-modus vangt ze) | `deepFreeze` is goedkoop |

Registry-consistentie (🟢 gecontroleerd): alle signalen, richtingen, couplings en `aggregation.inputPorts` verwijzen naar bestaande items; `driverFor` bestaat; geen coupling op uitgangen behalve 921A (planned).

## Niet gemeten
Twee van mijn eerste probes waren ongeldig (CV-cyclus zonder routes, strict-modus met verkeerde parameters) en tellen niet mee. Gedrag in de simulator-UI is niet getest. Geen hardware.

## Voorstel volgorde (aan de eigenaar)
1. V6 (id-formaat) en V3 (type van `switchId`): klein, geen historische bron nodig.
2. V1, V7, V9, V10: waarschuwingen en foutvorm; geen bronnen nodig.
3. V2, V4, V5, V8: eerst besluiten of de registry een parameter-/signaalschema krijgt.
