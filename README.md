# M55 Pocket v0.7

Moog System 55-geïnspireerde synth als webapp met een **FM-1-paneel** (27 pianotoetsen, 240×240-scherm), 13 patches met echte kabels, arpeggiator en sequencer. Doel op termijn: firmware voor de M-VAVE FM-1.

- **Starten:** open `dist/m55-pocket.html` (of host `web/` via HTTPS als PWA), tik om audio te starten. Telefoon draaien: portret wordt automatisch gedraaid.
- **Bediening in het kort:** HOME = patchdiagram + 4 macro's · EDIT + SELECT = module kiezen · ENV/LFO/FX/GLO = pagina's · ARP: knop 4 op pagina 1 = aan/uit · SEQ: SELECT kiest stap, knop 1 = noot · PLAY/STOP = sequencer · REC = stap-opname met de toetsen · SEL = lijst van alle kabels · ALGORITHM = kabel kiezen · PRESETS = patch · SAVE = bewaar in deze browser. Volledige tabel: `docs/FM1_VS_M55_MAPPING.md`.
- **Diagnostiek:** de webplayer bevat nu een passieve DIAG-monitor voor iOS/browser, audio, FM1LINK MIDI RX/TX en lifecycle-events. Open DIAG rechtsonder en exporteer JSON via Copy JSON. iOS-backgroundsuspensie wordt expliciet gemeld; continue achtergrondlogging wordt niet beloofd.
- **Echte FM-1 aansluiten:** knop *FM-1 / MIDI* (Chrome op Android of computer; USB-C of gekoppelde Bluetooth-MIDI). iPhone-Safari kan dit niet; aanraken werkt wel. Zie `docs/FM1_VS_M55_MAPPING.md`.
- **Sequencers:** PATTERN SEQ (FM-1-stijl, 16 patronen) en Moog 960-modus (SEQ-knop, pagina 3 wisselt het type).
- **Tests:** `sh tests/run_all.sh` (C-regressie, parity JS↔C, alle 27 MIDI-toetsen, één-VCO/EG/VCF/VCA-slice incl. CV-kabel toevoegen/verwijderen, patchbibliotheek, transport, headless UI).
- **Routekaart en afspraken voor alle AI's:** `ROADMAP.md`, `FEEDBACK_AAN_ALLE_AIS.md`. **C-engine v2 (firmware-richting):** `engine-c/` (fixes + filterkalibratie + band-limited VCO, parity met JS); `dsp-c/` is de ongewijzigde referentie v0.3.1.
- **Overdracht:** `HANDOVER.md` en `feedback/`.

Status: **alleen getest op host en in headless Chromium; nog niet op echte telefoons of op FM-1-hardware.**
