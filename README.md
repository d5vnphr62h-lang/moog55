# M55 Pocket v0.7

Moog System 55-geïnspireerde synth als webapp met een **FM-1-paneel** (27 pianotoetsen, 240×240-scherm), 12 beschermde fabriekspatches, 4 gebruikersslots en een aparte M55 INIT-werkbuffer, arpeggiator en sequencer. Doel op termijn: firmware voor de M-VAVE FM-1.

- **Starten:** de bedoelde browser-ingang is `https://d5vnphr62h-lang.github.io/moog55/` zodra GitHub Pages een geslaagde deployment heeft. Dezelfde player staat als één bestand in `dist/m55-pocket.html`; tik om audio te starten. Telefoon draaien: portret wordt automatisch gedraaid.
- **Bediening in het kort:** HOME = patchdiagram + 4 macro's · EDIT + SELECT = module kiezen · ENV/LFO/FX/GLO = pagina's · ARP: knop 4 op pagina 1 = aan/uit · SEQ: SELECT kiest stap, knop 1 = noot · PLAY/STOP = sequencer · REC = stap-opname met de toetsen · SEL = lijst van alle kabels · ALGORITHM = kabel kiezen · PRESETS = 12 fabriekspatches + USER 1–4 + INIT · SAVE = bewaar uitsluitend in een gebruikersslot. Volledige tabel: `docs/FM1_VS_M55_MAPPING.md`. Patchkabels en design-template-import: `docs/PATCH_GRAPH_EDITOR.md`. Patchbankcontract: `docs/PATCH_BANK.md`.
- **Diagnostiek:** open DIAG rechtsonder. Automatische sessie-upload staat standaard uit en kan daar na toestemming worden ingeschakeld. Upload werkt pas nadat de afzonderlijke HTTPS-relay is gedeployed en geconfigureerd; zonder relay blijft de player volledig werken en kan de rapportage lokaal worden bewaard. iOS-backgroundsuspensie wordt expliciet gemeld.
- **Echte FM-1 aansluiten:** knop *FM-1 / MIDI* (desktop/Android met Web MIDI; USB-C of gekoppelde Bluetooth-MIDI indien als MIDI-poort aangeboden). Op iPhone bepaalt de daadwerkelijke Web MIDI-API-beschikbaarheid de verbinding; Chrome en Safari gebruiken WebKit. DIAG toont dit expliciet. De touch-synth blijft onafhankelijk bruikbaar. USB/BLE/Wi-Fi op echte FM-1-hardware is nog niet gevalideerd. Zie `docs/FM1_VS_M55_MAPPING.md`.
- **Sequencers:** PATTERN SEQ (FM-1-stijl, 16 patronen) en Moog 960-modus (SEQ-knop, pagina 3 wisselt het type).
- **Tests:** `sh tests/run_all.sh` (C-regressie, parity JS↔C, alle 27 MIDI-toetsen, één-VCO/EG/VCF/VCA-slice incl. CV-kabel toevoegen/verwijderen, patchbibliotheek, transport, headless UI).
- **Routekaart en afspraken voor alle AI's:** `ROADMAP.md`, `FEEDBACK_AAN_ALLE_AIS.md`. **C-engine v2 (firmware-richting):** `engine-c/` (fixes + filterkalibratie + band-limited VCO, parity met JS); `dsp-c/` is de ongewijzigde referentie v0.3.1.
- **Overdracht:** `HANDOVER.md` en `feedback/`.

Status: **alleen getest op host en in headless Chromium; nog niet op echte telefoons of op FM-1-hardware.**
