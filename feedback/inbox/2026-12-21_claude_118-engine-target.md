# 2026-12-21 Claude: capability-woordenschat en engineTarget in de registry

Op akkoord van de eigenaar (chat volgt dit): `integrated`/`isolated`/`planned` + `engineTarget` per poort, in `web/m55-v1-2/m55_v1_2_schema.mjs`.
🟢 Uitgevoerd (Node v22), alle exit 0: basis 7/7; negatief 6 + 2 todo; a2_1 5/5; a2_2 6/6; a2_3 6/6; a2_4 7/7; a2_5 8/8; probe-script exit 0.
Mutatiecontrole: vervalste enginenaam en VCO3-LIN_FM-claim laten a2_5 falen (2 tests); registry daarna hersteld.
Verandert gedrag: `911_EG` is nu niet strict-speelbaar (Classic Lead strict ongeldig, structureel geldig). Geen hardware, geen CI.
