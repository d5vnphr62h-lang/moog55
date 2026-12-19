# Werklog Claude, 2026-12-19: PR #77-#81, issue #73, PR #74

Bijgeschreven zodat een volgende sessie (of een andere AI) weet wat al gedaan en getest is. Geen wijzigingen aan `main`. Legenda: 🟢 zelf uitgevoerd, 🔵 gelezen, ❓ niet getest.

## PR-reviews (commentaar geplaatst op de PR's)
| PR | Kop | `sh tests/run_all.sh` | Kern |
|---|---|---|---|
| #77 960-firmware | `24eaf36` | 🟢 exit 0, console_errors [] | tijdtabel rij 3 klopt met `web/transport.js` r. 73 (max 9,4e-4 relatief); ❓ 24 MHz-aanname, volle wachtrij, SPSC-producer, firmware-acceptatiecases alleen in CI |
| #78 stereo | `6f9fc69` | 🟢 exit 0 | pan: één kanaal 1,5x aan de uiteinden (headroom); monopad niet bit-identiek |
| #80 dubbele 911 parity | `229584d` | 🟢 exit 0 | maxA 1,081e-7, maxB 6,081e-8, RMS 1,048e-8 over 480000 samples/EG; 0 samples > 5e-5 |
| #81 dubbele EG in firmware | `8c37c8c` | 🟢 **exit 1** | linkfout `m55_911_init` ontbreekt: `engine-c/run_sanitizers.sh` r. 7 (TSAN) en `tests/run_all.sh` r. 28, 29, 31, 33 missen `modules/m55_911.c`. Alleen r. 7 lokaal gepatcht: niet genoeg; niets gepusht. Schema-3-migratie in `user_patches.c` alleen gelezen. |
**Update 2026-12-19 avond:** #81 kop `5562134` 🟢 exit 0, console_errors [] (linkfout verholpen door `720433c`); mijn exit 1 gold alleen voor `8c37c8c`. Update-comment op #81 geplaatst.
Niet gedaan: #79, #72, #75 (PR #74 hieronder).

## Issue #73
- Bronnen lokaal ondiep gekloond en gelezen: RemoteFM1IOS `bb83b0a`, FM1VST `b76c291`, RemoteFM1 `3c11686`.
- Rapport: `docs/REMOTE_FM1_RFM1_AUV3_FEASIBILITY_CLAUDE_ADDENDUM.md` op branch `docs/rfm1-auv3-feasibility-2026-12-19` (geen PR). Eerste commit `53f0b51` gebruikte de bestandsnaam `REMOTE_FM1_RFM1_AUV3_FEASIBILITY.md`; die botst met hetzelfde bestand in PR #74 en is hernoemd.
- 🟢 Eigen meting: `tests/c_perf.c` op de firmwarebranch (x86 sandbox, `-O2`, 8 stemmen): 10 s audio in 1,273 s = 7,9x realtime, 12,73 % van één kern, `sizeof(engine)=150920`.
- Kernbevindingen: een `.rfm1` is een volledige FM-1-firmware (paneel, LCD, flash) in wasm; brug naar M55 = `firmware/app` + fm1base-glue in FM1VST, niet `engine-c` direct; PLAN.md noemt 15-25x native voor wasm3 (ChoralRoot) = risico voor M55; `fm1core.h`, `rfm1_shim.c`, `FM1Rfm1.cmake`, fm1base-glue zijn GPL-3.0-only; GarageBand-hosttest ontbreekt in de bron.
- ❓ Geen `.rfm1` gebouwd (geen Emscripten), niets op iPhone/FM-1/GarageBand.

## PR #74 (review geplaatst als commentaar, kop `66db681`)
Gecontroleerd tegen eigen clones 🟢: blob-SHA's van `fm1core.h`, `RFM1-FORMAT.md`, `proto/rfm1.h`, `rfm_app.c`, `LICENSING.md` kloppen met het rapport in #74; MPL-SPDX op vier genoemde bestanden klopt; MASTER CC7/CC39 kanaal 15, encoders CC16+e met 64+delta en max 63, BLE-audio 0.3.6 kloppen. Gelezen 🔵: `docs/FM1_UNIVERSAL_CONTROL_ARCHITECTURE.md`, `docs/REMOTE_FM1_PANEL_ADAPTER_AUDIT.md`, `docs/REMOTE_FM1_RFM1_AUV3_FEASIBILITY.md`. Docs-only, dus geen `run_all` nodig.
Review: geen blokkers; vier aanvullingen geplaatst. Open punten voor #74: ontbrekende fm1base-glue-route (zie issue #73), geen eigen M55-rekenkost, bestandsnaamconflict met mijn addendum (opgelost aan mijn kant).

Claude-Session: https://claude.ai/code/session_01Wq7amFz137UvdFCkahi1JF
