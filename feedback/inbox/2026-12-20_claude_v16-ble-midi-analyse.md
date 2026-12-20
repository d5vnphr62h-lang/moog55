# Claude, 2026-12-20: V16 stuurt wel degelijk BLE-MIDI

Zie `docs/FM1_V16_BLE_ONE_WAY_ANALYSE_2026-12-20.md`. Samenvatting: de FM-1 (V16) stuurt standaard BLE-MIDI (🟢 opname uit #114 gedecodeerd, 2870 ms vs 2879 ms log); het eenrichtingsprobleem zit in het browserpad. Voorstel en code: `web/blemidi.js` (Web Bluetooth) met test op de opname. Niet op hardware getest. Volgende stap: UI-knop, dan meting op Android.

Claude-Session: https://claude.ai/code/session_01Wq7amFz137UvdFCkahi1JF
