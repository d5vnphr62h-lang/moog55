# 960 Sequential Controller — wiskundig en toestandscontract

**Status:** draft  
**Scope:** geïsoleerd referentiecontract voor de 960 Sequential Controller.  
**Implementatiegrens:** dit contract beschrijft geen productie-engine-integratie, module-adapter, historische elektrische interface of bewezen fabriekskalibratie.

## 1. Toestandsruimte

De 960 wordt gemodelleerd als een discrete toestandsmachine met acht stappen, genummerd als indices \(0,\ldots,7\), overeenkomend met frontpaneelstappen 1 t/m 8.

De in de aangeleverde bron bedoelde volledige toestandsvector en enkele bijbehorende symbolen zijn in de ontvangen tekst weggevallen. Daarom legt dit document alleen de ondubbelzinnig leesbare toestandsvelden vast:

- actieve stap \(s\), met \(s\in\{0,\ldots,7\}\);
- loopstatus \(running\in\{false,true\}\);
- drie CV-rijen \(R_A,R_B,R_C\), elk met acht eindige waarden;
- stapmodus per stap: \(NORMAL\), \(SKIP\) of \(STOP\);
- interne klokfase \(\phi\).

### Interne klok

De ontvangen tekst vermeldt dat de fase per sample wordt verhoogd en bij een grensoverschrijding modulo 1 wordt teruggebracht. De exacte fase-updatevergelijking is in de aangeleverde tekst weggevallen.

De bestaande geïsoleerde Python- en C-referentie gebruiken momenteel:

\[
\phi \leftarrow \phi + \frac{f_{clock}}{f_s}
\]

Als \(\phi\geq 1\), voeren zij uit:

\[
\phi \leftarrow \phi-\lfloor\phi\rfloor
\]

en genereren zij maximaal één interne shift-gebeurtenis op dat sample, mits \(running=true\). Dit is de huidige referentie-implementatie; de exacte formule moet nog expliciet door de contracteigenaar worden bevestigd.

Ook wanneer \(f_{clock}>f_s\), wordt per sample maximaal één interne shift uitgevoerd. Een grotere fase-increment leidt dus niet tot meerdere shifts binnen hetzelfde sample.

### Numerieke grens voor de fase-accumulator

De software-referenties gebruiken IEEE-754 double precision. Herhaalde optelling kan een theoretisch exacte grens net onder 1.0 laten eindigen (bijvoorbeeld 0.9999999999999999 voor 10 Hz bij 100 Hz sample rate). Om een sample-late trigger door uitsluitend afrondingsfout te voorkomen, mag een implementatie een waarde binnen vier ULP van 1.0 als grensoverschrijding behandelen. Bij zo'n grenscorrectie wordt de fase op 0.0 gezet; bij een echte overschrijding blijft modulo-1 gedrag gelden. Dit is een numerieke softwarecorrectie, geen historische hardwareclaim.

## 2. Overgangsregels bij `shift`

Gegeven de huidige actieve stap \(s\):

1. Bepaal de volgende kandidaat:
   \[
   s'=(s+1)\bmod 8
   \]
2. Zolang de modus van \(s'\) gelijk is aan \(SKIP\), en er minder dan acht kandidaten zijn onderzocht, ga verder:
   \[
   s'\leftarrow(s'+1)\bmod 8
   \]
3. Als alle acht stappen op \(SKIP\) staan:
   - behoud de huidige actieve stap;
   - zet \(running=false\);
   - genereer geen \(trigger\_pulse\).
4. Als de gevonden kandidaat \(STOP\) is:
   - activeer die stap;
   - zet \(running=false\);
   - genereer wel \(trigger\_pulse\), omdat een actieve stapovergang heeft plaatsgevonden.
5. Als de gevonden kandidaat \(NORMAL\) is:
   - activeer die stap;
   - behoud de bestaande loopstatus;
   - genereer \(trigger\_pulse\).

De zoeklus is begrensd tot maximaal acht kandidaten en kan dus niet oneindig blijven zoeken.

## 3. Uitgangen

Voor de actieve stap \(s\) gelden de uitgangen:

\[
row\_a\_out=R_A[s]
\]
\[
row\_b\_out=R_B[s]
\]
\[
row\_c\_out=R_C[s]
\]

\(trigger\_pulse\) is hoog op het sample waarop een stapovergang plaatsvindt naar een actieve stap. Dit omvat ook de overgang naar een \(STOP\)-stap. Als alle acht stappen \(SKIP\) zijn, vindt geen stapovergang plaats en blijft de trigger laag.

De exacte elektrische vorm, polariteit, amplitude en pulsbreedte van fysieke triggeruitgangen zijn buiten de scope van dit softwaretoestandscontract en blijven historisch/elektrisch ongeverifieerd.

## 4. Domein- en foutcontract

| Situatie | Verwacht gedrag |
|---|---|
| \(f_s\leq0\), NaN of \(\pm\infty\) | Afwijzen met `invalid_sample_rate` |
| \(f_{clock}<0\), NaN of \(\pm\infty\) | Afwijzen met `invalid_clock_rate` |
| \(f_{clock}=0\) | Geldige klokinstelling; geen interne klokovergangen |
| \(f_{clock}>f_s\) | Maximaal één interne stapovergang per sample; fase modulo 1 |
| \(s\notin\{0,\ldots,7\}\) | Afwijzen met `invalid_stage` |
| CV-waarde in \(R_A,R_B,R_C\) is NaN of \(\pm\infty\) | Afwijzen met `invalid_cv_value` |
| Ongeldige stapmodus | Afwijzen met `invalid_mode` |
| Gecombineerde `set_stage_values`-update bevat een ongeldig veld | Atomisch afwijzen; geen gedeeltelijke toestandsaanpassing |
| Alle acht stappen staan op \(SKIP\) | Geen oneindige lus; actieve stap behouden; \(running=false\); geen trigger |

## 5. Atomiciteit van `set_stage_values`

Een gecombineerde update wordt volledig gevalideerd vóór enige mutatie. Pas als alle opgegeven CV-waarden en de eventuele modus geldig zijn, worden de nieuwe waarden gezamenlijk vastgelegd.

Bij een validatiefout blijven alle waarden en de modus van de betreffende stap ongewijzigd.

## 6. Open punten en expliciete grenzen

De volgende punten worden niet door de leesbare aangeleverde tekst vastgesteld en mogen niet als historisch geverifieerd worden beschouwd:

- de oorspronkelijke volledige toestandsvectornotatie;
- de definitieve, door de contracteigenaar bevestigde fase-updatevergelijking;
- de fysieke betekenis en elektrische specificaties van shift- en stage-select-triggers;
- triggerpolariteit, drempel, pulsbreedte en spanningsniveau;
- de elektrische bereiken, schaalfactoren en referenties van de drie CV-uitgangen;
- prioriteit/arbitering van gelijktijdige fysieke signalen buiten het softwaregedrag dat hierboven is vastgelegd;
- historische bevestiging van de softwaremodi \(NORMAL\), \(SKIP\) en \(STOP\).

## 7. Implementatiestatus

Dit document is een draft-contract voor de geïsoleerde referentie-implementaties. Het bewijst geen historische hardwarewerking en geeft geen toestemming voor productie-integratie.

De Python- en C-referenties moeten afzonderlijk worden getest op:
- de domein- en foutgevallen uit §4;
- atomische gecombineerde updates;
- skip-begrenzing;
- STOP-overgang met trigger;
- klokfase modulo 1 bij \(f_{clock}>f_s\);
- sample-voor-sample Python/C-pariteit.

Een geslaagde softwaretest verhoogt op zichzelf niet de historische provenance-status en maakt de module niet vrij voor de productie-engine.
