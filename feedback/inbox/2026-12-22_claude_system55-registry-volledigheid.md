# Report: Registry v1.2 Compared with the System 55 Module List
Date: 2026-12-22 · Author: Claude · Version: branch `claude/m55-120-kleine-taken-2026-12-22`

## Sources and limitations
Retailer and archive listings for the reissued System 55, read only as search snippets:
- https://www.bhphotovideo.com/c/product/1114356-REG/moog_mod_sys_55_01_system_55_modular.html
- https://vintagetechnologyarchive.com/synth/moog/modular-55/

These are not primary Moog sources. The list may be incomplete; quantities and missing modules still need to be checked against the 1974 brochure.

## Comparison (registry: 🔵 read from `m55_v1_2_schema.mjs`)
| Module in source list | Quantity | In registry | Registry status |
|---|---:|---|---|
| 921 VCO | 1 | **no** | — |
| 921A | 2 | 921A_DRV | planned |
| 921B | 6 | 921B_VCO | integrated |
| 902 VCA | 5 | 902_VCA | integrated |
| 903A | 1 | 903A_NOISE | integrated |
| 904A | 1 | 904A_VCF | integrated |
| 904B | 1 | 904B_HPF | planned |
| 911 | 5 | 911_EG | isolated |
| 911A | 1 | 911A_TDLY | planned |
| 914 | 1 | 914_FBB | planned |
| 960 / 961 / 962 | 1 each | 960_SEQ, 961_IF, 962_SW | planned |
| 992 / 993 | 1 each | 992_CV, 993_TRG | planned (without ports) |
| 994 Dual Multiples | 1 | **no** | — |
| 995 Attenuator | 1 | **no** | — |
| Console panels CP2, CP3A (3×), CP8 | 5 | **no** | — |

Not found in the source list as a System 55 module: `984_MIXER` (marked as an internal software mixer).

## Proposal (not implemented)
1. Confirm the list against a primary source.
2. Then add 921, 994, 995 and the CP panels as `planned`.
3. Record module quantities; the registry currently validates types only.
