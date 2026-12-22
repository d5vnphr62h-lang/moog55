# 902 — Voltage Controlled Amplifier (Wiskundig Contract Draft)

> **Status:** Conceptcontract (`draft`). Dit document definieert het referentiemodel voor de 902 VCA naast de bestaande C-engine.

## 1. Kernrelatie (differentiële in- en uitgang)

De 902 versterkt het verschilsignaal `x = x_1 - x_2` met een gain `G(V_c)` die afhangt van de effectieve stuurspanning `V_c = clamp(V_cv + V_offset, 0, V_max)`:

```
y_1 = G(V_c) * (x_1 - x_2)
y_2 = -y_1
```

In het genormaliseerde referentiemodel geldt `V_max = 1.0`.

## 2. Gain-modi

- **Lineaire modus (`linear`):** `G_lin(V_c) = V_c / V_max`.
- **Exponentiële modus (`exponential`):**
  - `G_exp(V_c) = 0` als `V_c <= 0`.
  - Anders: `G_exp(V_c) = 10^((D_dB / 20) * (V_c / V_max - 1))`.

Een standaard dynamisch bereik `D_dB = 80 dB` dient uitsluitend als softwaretestreferentie, niet als historische fabriekskalibratie.

## 3. Domein- en foutcontract

| Situatie | Verwacht gedrag |
|---|---|
| `x_1`, `x_2` of `V_cv` is NaN of ±infinity | Afwijzen (`invalid_input`) |
| `mode` niet `linear` of `exponential` | Afwijzen (`invalid_mode`) |
| `V_max <= 0` of niet-eindig | Afwijzen (`invalid_parameter`) |
| `D_dB <= 0` of niet-eindig | Afwijzen (`invalid_parameter`) |
| `V_cv + V_offset` buiten [0, `V_max`] | Expliciet begrenzen op [0, `V_max`] |

## 4. Beperkingen en vrijgavestatus

- Dit is een genormaliseerd software-referentiemodel; het bewijst geen historische 902-schaal, control-law, inputimpedantie, headroom of differentiële uitgangsbalans.
- `V_max = 1.0` en `D_dB = 80` zijn testreferenties, geen fabriekskalibraties.
- De C-struct is een publieke data-structuur. Aanroepen vereisen een succesvol uitgevoerde init en ongewijzigde geldige configuratie.
- Eindige inputs garanderen niet dat tussenresultaten of uitgangen eindig blijven (bijvoorbeeld bij extreme audio-inputs). Output-overflowafhandeling is nog niet formeel vastgelegd.
- Geïsoleerd houden: geen koppeling aan productie-engine, module-adapters, presetserialisatie of hardware-routing.

`engine_status: not_released`; `allowed_in_production: false`.
