# Rapport: registry v1.2 tegenover System 55-modulelijst
Datum: 2026-12-22 · Door: Claude · Versie: branch `claude/m55-120-kleine-taken-2026-12-22`

## Bron en beperking
Winkel- en archiefvermeldingen van de System 55 (heruitgave), alleen als zoekfragment gelezen:
- https://www.bhphotovideo.com/c/product/1114356-REG/moog_mod_sys_55_01_system_55_modular.html
- https://vintagetechnologyarchive.com/synth/moog/modular-55/
Dit is geen primaire Moog-bron. De lijst kan onvolledig zijn; aantallen en ontbrekende modules moeten nog tegen de 1974-brochure worden gelegd.

## Vergelijking (registry: 🔵 uitgelezen uit `m55_v1_2_schema.mjs`)
| Module in bronlijst | Aantal | In registry | Status in registry |
|---|---|---|---|
| 921 VCO | 1 | **nee** | - |
| 921A | 2 | 921A_DRV | planned |
| 921B | 6 | 921B_VCO | integrated |
| 902 VCA | 5 | 902_VCA | integrated |
| 903A | 1 | 903A_NOISE | integrated |
| 904A | 1 | 904A_VCF | integrated |
| 904B | 1 | 904B_HPF | planned |
| 911 | 5 | 911_EG | isolated |
| 911A | 1 | 911A_TDLY | planned |
| 914 | 1 | 914_FBB | planned |
| 960 / 961 / 962 | 1 elk | 960_SEQ, 961_IF, 962_SW | planned |
| 992 / 993 | 1 elk | 992_CV, 993_TRG | planned (zonder poorten) |
| 994 Dual Multiples | 1 | **nee** | - |
| 995 Attenuator | 1 | **nee** | - |
| Consolepanelen CP2, CP3A (3x), CP8 | 5 | **nee** | - |

Niet in de bronlijst als System 55-module gezien: `984_MIXER` (gemarkeerd als interne softwaremixer).

## Voorstel (niet uitgevoerd)
1. Eerst de lijst bevestigen met een primaire bron.
2. Daarna 921, 994, 995 en de CP-panelen als `planned` opnemen.
3. Aantallen per module vastleggen; de registry controleert nu alleen typen.
