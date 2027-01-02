# M55 Pocket v0.7

Moog System 55-geïnspireerde synth als webapp met een **FM-1-paneel** (27 pianotoetsen, 240×240-scherm), 13 patches met echte kabels, arpeggiator en sequencer. Doel op termijn: firmware voor de M-VAVE FM-1.

- **Starten:** open `dist/m55-pocket.html` (of host `web/` via HTTPS als PWA), tik om audio te starten. Telefoon draaien: portret wordt automatisch gedraaid.
- **Bediening in het kort:** HOME = patchdiagram + 4 macro's · EDIT + SELECT = module kiezen · ENV/LFO/FX/GLO = pagina's · ARP: knop 4 op pagina 1 = aan/uit · SEQ: SELECT kiest stap, knop 1 = noot · PLAY/STOP = sequencer · REC = stap-opname met de toetsen · SEL = lijst van alle kabels · ALGORITHM = kabel kiezen · PRESETS = patch · SAVE = bewaar in deze browser. Volledige tabel: `docs/FM1_VS_M55_MAPPING.md`.
- **Echte FM-1 aansluiten:** knop *FM-1 / MIDI* (een browserruntime met Web MIDI, bijvoorbeeld Chrome op Android of desktop; USB-C of gekoppelde Bluetooth-MIDI). Op iPhone/iPad bepaalt `navigator.requestMIDIAccess` de beschikbaarheid; ga niet alleen op de browsernaam of user-agent af. Zie `docs/FM1_VS_M55_MAPPING.md` en `docs/FM1_MIDI_TWOWAY_BLE.md`.
- **Sequencers:** PATTERN SEQ (FM-1-stijl, 16 patronen) en Moog 960-modus (SEQ-knop, pagina 3 wisselt het type).
- **Tests:** `sh tests/run_all.sh` (C-regressie, parity JS↔C, alle 27 MIDI-toetsen, één-VCO/EG/VCF/VCA-slice incl. CV-kabel toevoegen/verwijderen, patchbibliotheek, transport, headless UI).
- **Routekaart en afspraken voor alle AI's:** `ROADMAP.md`, `FEEDBACK_AAN_ALLE_AIS.md`. **C-engine v2 (firmware-richting):** `engine-c/` (fixes + filterkalibratie + band-limited VCO, parity met JS); `dsp-c/` is de ongewijzigde referentie v0.3.1.
- **Overdracht:** `HANDOVER.md` en `feedback/`.

Status: **hosttests en headless Chromium via CI. Voor handmatige FM-1-tests gebruikt de eigenaar stock V16 of RemoteFM1-customfirmware, afhankelijk van het gekozen profiel. FM1 Open V14 is geen testdoel. CI-resultaten bewijzen geen fysieke USB/BLE- of iOS-browsercompatibiliteit.**


## Factory bank revision — 2027-01-02

The shared and WebPlayer bank candidate contains 35 persistent factory patches at JSON indices 1–12 and 14–36. Index 13 remains RAM-only INIT. The WebPlayer preset schema is v3: 35 factory patches + INIT + eight browser-local user slots. The FM-1 firmware bank expansion is tracked separately in the firmware follow-up PR; no physical device validation is implied by this repository status.
