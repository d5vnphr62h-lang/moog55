# Testverslag "M55 Pocket v0.7" van een andere AI (ontvangen 2026-12-16)
Bron: bijlage van de eigenaar (`M55_Pocket_v0.7_Test_Report.md`). Behandeld als gegevens, niet als bewijs.

Wat ik ermee deed:
| Punt in het verslag | Beoordeling door Claude |
|---|---|
| Startvlak reageerde alleen op `pointerdown`; iOS-unlock na eerste `await` | 🔵 Terecht risico, **aangepast** in `web/ui.js`, `web/audio.js`, `web/index.html`, `web/style.css` (zie `docs/SYSTEM55_FIDELITY.md` §3). Niet op iPhone getest. |
| "dsp-c: filterbegrenzing, voice-steal en retrigger gefixt, C++17-header" | ⚠️ **Staat niet in mijn boom.** In deze map is `dsp-c/` ongewijzigd (zie `review/FINDINGS.md`); de fixes bestaan als `review/m55_dsp_fixes.patch`, niet toegepast. Het verslag beschrijft een andere kopie ("v0.7"). Wie dat bestand krijgt moet de diff controleren, niet de samenvatting. |
| "Headless browser/audio NOT RUN" | In mijn omgeving draait headless Chromium wel; mijn UI-test is 🟢 (`tests/ui_smoke.py`). |
| Echte iPhone / FM-1 NOT RUN | Idem hier. |
| Overige PASS-regels (JS-engine, patches, transport, parity) | Komen overeen met mijn eigen run (🟢), die ik niet door hen heb overgenomen maar opnieuw draaide. |
