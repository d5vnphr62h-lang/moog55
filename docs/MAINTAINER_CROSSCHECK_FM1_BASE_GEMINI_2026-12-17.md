# Maintainer cross-check: Gemini fm1-base audit

Datum: 2026-12-17
Scope: vergelijking van Gemini's rapport met actuele M55 main en upstream-bestanden.
Status: documentatie-audit; geen firmwarebuild, simulatorrun of hardwaretest uitgevoerd.

## 1. Samenvatting

Gemini's rapport is bruikbaar als risicoregister, maar niet als broncode-audit: Gemini meldt zelf dat het geen directe toegang had tot repositories, branches of exacte commits. De maintainer heeft relevante bestanden rechtstreeks gecontroleerd.

Voorlopig advies: fm1-base verdient een gecontroleerde proof-of-build als eerste zelfstandige firmwarebasis, maar nog geen integratiebesluit en geen submodule-import. De actuele README, LICENSE/LICENSING.md, platform-header en template tonen een echte FM-1-platformlaag en host/browser targets. De interface is expliciet beta en kan wijzigen.

## 2. M55 main — rechtstreeks gecontroleerd

- engine-c/ is de actuele C-engine v2-kandidaat; dsp-c/ blijft de bevroren referentie v0.3.1.
- engine-c/README.md noemt openstaande libm-vervangers, C-transport, FM-1 SDK-integratie en SoC-metingen.
- ROADMAP.md markeert B1–B3 als uitgevoerd; B4–B7 blijven open.
- docs/FIRMWARE_ROADMAP.md bevat verouderde formuleringen: dsp-c/m55_dsp.c als engine en JS-extra's als nog niet naar C geporteerd. Dat botst met ROADMAP.md en engine-c/README.md.
- docs/FIRMWARE_FEASIBILITY.md beschrijft de officiële fm1_open-route, maar zegt expliciet dat niets gebouwd of op hardware getest is.
- docs/REMOTEFM1_REUSE.md beschrijft een afzonderlijke RemoteFM1-route en markeert FM1VST ABI-werk als open.
- docs/LICENSING_POLICY.md en docs/REPOSITORY_MAP.md bestaan niet op main; verwijs er niet naar als canonieke documenten.

## 3. fm1-base — rechtstreeks gelezen

Bestanden: README.md, LICENSE, LICENSING.md, .gitmodules, include/plat.h, template/app.h, template/app.c, template/fm1.toml, tools/build.py, tools/toolchain.lock.

SHA's van de gecontroleerde bestanden:
- README.md: 9aec215b31404b5cd29dd95d23070bb3443a79eb
- LICENSE: 14e2f777f6c395e7e04ab4aa306bbcc4b0c1120e
- LICENSING.md: 16995245b235fb2d0472833e3c9b2d3c96aaf850
- .gitmodules: 74fc1577b8ed3b7d74a11ca8ce8f00d8b9675cd4
- include/plat.h: f01c94c3c8e32d221274ae19ed59e2e921baf819
- template/app.h: a899cfc823831150020796e65bd7f29bf6f3eae6
- template/app.c: f282c15ea60f8613b6a38e24d3b84963089fee6
- template/fm1.toml: bd9a674ffb8d57902e7aff3a269d3aa9c000065c
- tools/build.py: ddb127b9a4b3787fd91863c6f2743f33461884ec
- tools/toolchain.lock: eff185c8007dcf4f709b01cf620772fd4ab53637

Belangrijke feiten:
- fm1-base beschrijft zichzelf als MPL-2.0 platformlaag/template boven felucca-bsp; app-code mag een eigen licentie hebben.
- link = true activeert de afzonderlijke Ableton Link-component onder GPL-3.0-only; de build eist dan een GPL-3.0-licentiekeuze in fm1.toml.
- felucca-bsp is een git submodule op pad bsp.
- include/plat.h definieert 27 toetsen F3–G5, 12 functieknoppen en 7 encoder-detent inputs. MASTER is afzonderlijk beschikbaar via plat_master(). De M55-contracttelling van acht bedieningselementen moet dus worden beschreven als zeven encoders plus MASTER-potentiometer.
- template/app.h stelt APP_BLOCK 256u in (5,8 ms bij 44,1 kHz). De aanname dat de fm1-base-template standaard 128-frameblokken gebruikt is onjuist. De blokgrootte moet expliciet worden gekozen en tegen platform/audio-drivercontracten worden getest.
- Template callbacks zijn app_render, app_panic, app_ui_init, app_frame en app_input_only; app_render draait in de audio-interrupt.
- include/plat.h documenteert PLAT_RAM_CODE en beperkingen voor code die in RAM draait, inclusief indirecte calls en XIP.
- Template heeft interne flash-objecten via APP_STORE_MAP en een platform-updatepad. Dat bewijst niet dat de 13 M55-patches al in het juiste formaat zijn opgeslagen.
- tools/build.py ondersteunt target, host simulator, browser emulator en .rfm1-builds. Target-build en flash/recovery zijn nog niet door ons uitgevoerd.
- tools/toolchain.lock noemt AC79NN_SDK_V1.2.1_2023-12-13 en hash-gecontroleerde SDK-componenten. Distributierechten van elke externe tool/binary moeten apart worden gecontroleerd.

## 4. Correcties en nuances op Gemini

1. De hoofdlijn van de licentieanalyse klopt: fm1-base MPL-2.0, Ableton Link GPL-3.0-only, fm1_open GPLv3 met SDK linking exception en afzonderlijke binaire SDK-voorwaarden. Controleer de exacte buildconfiguratie en dependency closure; maak geen algemene claims over alle binaries.
2. De door Gemini genoemde API-symbolen zijn niet allemaal relevant voor de eerste M55 skeleton. Begin met de app callbacks en de concrete audio/panel/storage-API die in de gekozen buildconfig bestaan.
3. 44,1 kHz is in de template als frequentie gebruikt; 128 frames is niet de standaard templatewaarde. APP_BLOCK staat op 256.
4. De hardwaretelling is zeven encoder-detent inputs plus een aparte MASTER-potentiometer.
5. Het bestaan van object storage bewijst niet dat 13 JSON-patches zonder serialisatie-, migratie- en capacity-plan passen.
6. Een minimale template-fork is plausibel; eerst host- en browserbuild uitvoeren. Geen target- of flashclaims zonder toolchainbuild en hardwaretest.

## 5. Besluitvoorstel

Voer nog geen brede integratie uit. Volgende stap: een minimale, afzonderlijke fm1-base proof-of-build. Pin fm1-base en felucca-bsp op exacte commits; leg submodule- en licentieprovenance vast; maak een eigen M55 app-map zonder DSP; bouw eerst host en browser; bevestig target-toolchain en audio callback contract apart. Laat engine-c/ en dsp-c/ ongewijzigd. Schakel Ableton Link niet in. Neem geen JieLi binary Bluetooth/Wi-Fi dependencies op tenzij noodzakelijk en afzonderlijk goedgekeurd. Flash niets vóór stock-backup en herstelroute bewezen zijn.

## 6. Vervolgvragen voor Gemini

Vraag in een tweede ronde geen nieuwe algemene audit. Laat Gemini specifiek toetsen:
- Is APP_BLOCK=128 ondersteund door platformcode, of bestaan verborgen aannames over 256?
- Welke exacte plat.h-functies en callbacks zijn minimaal nodig voor een M55 audio/UI skeleton?
- Wat is de kleinste host-only app die de template laat zien zonder DSP?
- Welke buildchecks eisen RAM-residentie voor audio en hoe controleert tools/build.py de call graph?
- Welke interne storage-objectlimieten en erase/write-semantiek gelden, en welke data blijft behouden bij firmware-update?
- Hoe pinnen we de submodulecommit en genereren we een controleerbaar licentie-/provenance-manifest?

## 7. Niet uitgevoerd

Geen build, tests, emulator, SDK-download, firmwarepakket of hardwareflash uitgevoerd. Target-, performance- en recoveryclaims blijven open.