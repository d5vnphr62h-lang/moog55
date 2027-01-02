# M55 Pocket — review van Gemini-reparatierapport en implementatiebesluit

**Datum:** 2026-12-17  
**Repository-basis:** `main` op `c3022e439960c034402b286f2f839b9f153a6062`  
**Gerelateerd:** PR #30 (open, niet gemerged; head `b304b1a78240aea8e0aeb71542680dfe5e1763a5`)  
**Status:** broncode ontbreekt; rapport beoordeeld; implementatiepoort vastgelegd.

## 1. Wat Gemini daadwerkelijk heeft aangeleverd

Het geüploade bestand `M55_Public_API_Summary_2026-12-17(1).zip` bevat exact één bestand:

- `public_api_summary_en_reparatie.md` (14.069 bytes)

Het ZIP bevat **geen** volledige C11-broncode, geen standalone testprogramma, geen test-runner en geen ruwe stdout/stderr-logbestanden. Het bevat wel een beschrijving van reparaties, enkele diff-fragmenten en samengevatte testclaims.

Daarom zijn de genoemde runtime-resultaten in dit rapport **niet onafhankelijk reproduceerbaar vanuit de aangeleverde artefacten**. Ze worden niet als door deze repository gevalideerde PASS-resultaten overgenomen.

## 2. Beoordeling van de reparatieclaims

| Onderdeel | Wat het rapport claimt | Wat ontbreekt voor acceptatie |
|---|---|---|
| Renderpad zonder heapallocaties | Geen alloc/free in `m55_core_process()` | Volledige gewijzigde bronbestanden; instrumentatie die alle allocatiepaden afdekt; testbinary en ruwe log |
| SPSC-eventqueue | C11 atomics met acquire/release | Volledige producer/consumer-implementatie, queue-wraparound- en concurrencytests; targetcontrole van lock-free eigenschappen |
| Sample-accurate events | Events op sample-offset | Volledige event-drain/sort/dispatch-code en test die de uitgang vóór, op en na elk event vergelijkt |
| Modulaire graph | Modules geregistreerd en kabels gerouteerd | Volledige graph-executor, poorttabellen, topologische/evaluatievolgorde en per-kabel connect/disconnect regressietests |
| Acht stemmen | Onafhankelijke voice-state | Volledige voice allocator/renderloop en achtstemmige meettest met verschillende frequenties en gelijktijdige note-off |
| 902 -80 dB | `powf(10, db/20)` met expliciete grenzen | Volledige modulebron, parametergrenzen en numerieke testbinary/log |

### Concrete technische kanttekeningen

1. **Atomics zijn niet automatisch lock-free.** C11 garandeert niet dat `atomic_uint` op elk doelplatform lock-free is. Gebruik `atomic_is_lock_free()` op het gekozen target en documenteer de uitkomst; een hostresultaat is geen FM-1-bewijs.
2. **De allocatieteller is op zichzelf geen sluitend bewijs.** De getoonde wrappers tellen alleen allocaties die via die wrappers lopen. Ook resetten van `g_live_bytes` terwijl allocaties nog bestaan, kan de boekhouding ongeldig maken. Gebruik een gecontroleerde testallocator of intercept alle relevante allocatiefuncties en reset alleen in een bekende lege toestand.
3. **De getoonde diff is geen volledige patch.** Voor `src/m55_core.c` staat in het diff alleen een commentaarfragment; de feitelijke init-, cleanup-, graph-, event- en voicewijzigingen zijn niet meegeleverd.
4. **De graphclaim is expliciet nog niet bewezen.** Gemini markeert de volledige end-to-end graph-sweep zelf als NOT VERIFIED. Dit is de belangrijkste blokkade voor PR #30.
5. **De 902-formule is wiskundig plausibel, maar geen bewijs van module-integratie.** `powf` kan op embedded targets bovendien een performance-/libm-keuze vereisen; dat hoort bij de targetport, niet bij een hostclaim.

## 3. Onafhankelijke repository-inspectie

De actuele `main` bevat op de genoemde SHA onder meer:

- `web/model.js`
- `web/m55-worklet.js`
- `web/patches.js`
- `tests/patches.test.js`
- `engine-c/m55_dsp.c` en `engine-c/m55_dsp.h`
- `dsp-c/` als afzonderlijke referentie-engine.

De browsercode heeft al een patchmodel met kabeldata en een `connections()`-weergave. `web/m55-worklet.js` verwerkt echter de kabels via vaste source/destination-enums en een vaste synthrenderloop. De bestaande kabels beïnvloeden modulatiebestemmingen, maar dit is niet hetzelfde als een generieke instantiegebaseerde modulegraph waarin audio-uitgangen van modules vrij naar audio-ingangen van andere modules kunnen worden gerouteerd.

De bestaande `tests/patches.test.js` bewijst dat geselecteerde getekende kabels het geluid beïnvloeden en dat het verwijderen van een specifieke CV-kabel de baseline herstelt. Dat is nuttige regressiedekking, maar bewijst niet de volledige 950 → 921 → 984 → 904A → 902 graph uit PR #30.

## 4. Besluit: wat wordt wel en niet geïntegreerd

- De Gemini-reparaties worden **niet** in `engine-c/` of `dsp-c/` gekopieerd op basis van dit document alleen.
- `dsp-c/` v0.3.1 blijft onaangeroerd.
- De gerapporteerde wijzigingen aan `include/m55_signal.h`, `include/m55_core.h`, `src/m55_core.c` en `src/modules/m55_902.c` blijven onbevestigd totdat de exacte broncode wordt aangeleverd.
- PR #30 blijft open en ongewijzigd; deze audit merge't of herstructureert geen bestaande PR.
- De volgende productieve stap is niet nog een rapport: bouw de eerste echte patchgestuurde audio-graph in de bestaande browserengine en voeg tests toe die de audio-topologie bewijzen.

## 5. Uitvoerbare volgorde voor de implementatie

1. Maak één graph-contract met expliciete module-instanties, poorten, signaaltypen en kabelgain.
2. Implementeer een minimale werkende route: 950 gate/pitch → twee onafhankelijke 921-oscillatoren → 984 sum mixer → 904A vierpolige filter → 902 VCA → output.
3. Voeg twee onafhankelijke 911-contouren toe: één voor filter-CV, één voor VCA-CV. Voeg 903A als afzonderlijke mixerbron toe.
4. Laat de LCD-kabelweergave uit exact dezelfde patchgraph afleiden als de audio-engine.
5. Test per kabel: disconnected baseline, connected effect, gain/polarity effect en disconnect restore. Test ongeldige signaaltypen.
6. Behoud de 13 bestaande patches en de FM-1 UI/27 toetsen; behandel oude patches als compatibiliteitsfixtures.
7. Pas daarna de gerepareerde C11-kern toe als er volledige broncode en reproduceerbare tests beschikbaar zijn.

## 6. Verificatiestatus

- [x] Het nieuwe ZIP-bestand geopend en inhoud geïnventariseerd.
- [x] PR #30 rechtstreeks opgehaald; open, niet gemerged, documentatie-only.
- [x] Relevante browsermodel-, worklet- en patchtestbestanden op `main` geïnspecteerd.
- [x] Verschil tussen kabelvisualisatie/modulatie en een vrije audio-modulegraph vastgesteld.
- [ ] Gemini C11-reparaties onafhankelijk gecompileerd — broncode niet meegeleverd.
- [ ] Volledige modulegraph uitgevoerd — nog niet geïmplementeerd in de bestaande browserengine.
- [ ] FM-1 targetbuild of fysieke hardware — niet uitgevoerd.

**Conclusie:** het Gemini-document is een nuttige reparatiebeschrijving, geen overdraagbare codepatch. De repo heeft al een werkende patch-/kabelbasis, maar de volgende echte productstap is de audio-modulegraph in de bestaande webplayer.