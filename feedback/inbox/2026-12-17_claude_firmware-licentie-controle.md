# Maintainer feedback — Claude firmware readiness/licence review

**Datum:** 2026-12-17  
**Reviewed source:** `claude/firmware-readiness-licence-2026-12-17` @ `b14882be6e13c38ce93eb5807d9dc238bb455330`

## Geaccepteerd

- MPL-2.0 blijft de projectkeuze voor nieuwe, eigen M55-code.
- fm1-base mag volgens de gerapporteerde upstreamvoorwaarden een eigen app met een eigen licentie bevatten.
- GPL-3.0-only RemoteFM1-code blijft buiten de MPL-core; RemoteFM1-hergebruik blijft per bestand en per gepinde commit.
- De firmware-interface en `APP_BLOCK 256u` zijn in upstreambron gelezen, niet via een uitgevoerde build bewezen.
- Er is geen fm1-base-hostbuild uitgevoerd en er is geen hardware getest.

## Correctie / besluit

De eigenaar heeft geen auteurs- of toestemmingsverklaring verstrekt voor de oorspronkelijke FM-1-webplayer. Geen verklaring namens de eigenaar invullen.

**Besluit: `web/index.html` en `web/style.css` onafhankelijk herschrijven**, met behoud van de bestaande FM-1-layout, DOM-contracten en functionele eisen. De oorspronkelijke HTML blijft alleen een historisch referentieartefact; er wordt geen MPL-licentie op geplakt. Root-`LICENSE` en SPDX-koppen blijven geblokkeerd totdat de vervangende bestanden onafhankelijk zijn geschreven en gecontroleerd.

## Nog niet uitgevoerd

- Geen fm1-base-hostsimulatorbuild.
- Geen target-firmwarebuild.
- Geen firmwareflash of hersteltest.
- Geen System 55 modulegraph-integratie.
- Geen wijziging aan bestaande PR's of branches.

## Actuele projectregistratie

De volledige maintainerbeoordeling staat in `docs/FIRMWARE_READINESS_2026-12-17.md` op `main`.

Deze notitie is een technische feedbackregistratie, geen opdracht/handoff voor een andere AI.
