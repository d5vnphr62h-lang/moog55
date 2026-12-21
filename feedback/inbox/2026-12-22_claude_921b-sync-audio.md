# 2026-12-22 Claude: 921B SYNCH IN is AUDIO (bron: 1974 921A/921B technical sheet)

Branch `claude/m55-v1-2-sync-audio-2026-12-22`, gebaseerd op #120 kop `10fe223` (niet op die branch gepusht).
Wijziging in `web/m55-v1-2/`: `in_sync` TRIGGER -> AUDIO (capability blijft `planned`, geen engineTarget), coupling `SYNC_TRIGGER` -> `PHASE_LOCK_SYNC`; test `a2_5` bijgewerkt; nieuw `a2/a2_7_sync_audio.test.mjs`.
Bron (zelf gelezen, p2 en p4): "applying the reference oscillator signal to the SYNCH IN jack"; "Nominal Input Level: -4dBm (output of another oscillator)"; WEAK/OFF/STRONG is een paneelschakelaar (module-parameter `sync_mode`, nog niet in de registry: het register heeft geen parameterschema).
🟢 Uitgevoerd (Node v22): lijst uit `.github/workflows/m55-v1-2-validator.yml` + `m55_v1_2_c_compat_matrix.test.mjs` + `m55_v1_2_engine_contract_tests.mjs` + a2_7: 91/91, exit 0. a2_7 tegen het oorspronkelijke #120-schema: 7 van 9 falen.
Niet uitgevoerd: `tests/run_all.sh` (raakt a2_7 niet), GitHub-CI (de workflowlijst bevat a2_7 niet), hardware.
Open: ruis of filteruitgang naar `in_sync` wordt niet geweigerd ("output of another oscillator", geen oscillator-klasse in het register); wederzijds syncen geeft "AUDIO feedback cycle" (vereenvoudiging, historisch ❓).
