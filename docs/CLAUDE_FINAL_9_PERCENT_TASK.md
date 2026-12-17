# Claude — gerichte eindopdracht binnen resterende 9% contextbudget

Datum: 17 december 2026  
Project: M55 Pocket / FM-1  
Doel: lever binnen het resterende context-/gebruikbudget één kleine, controleerbare technische verbetering op. Geen nieuwe architectuur voorstellen zonder codebewijs.

## Eerst beantwoorden: wat is realistisch haalbaar?

Claude, je hebt volgens de gebruiker nog ongeveer 9% gebruiksbudget. Geef daarom eerst een korte, eerlijke inschatting:

1. Welke concrete werkzaamheden kun je met dat resterende budget daadwerkelijk afronden?
2. Welke daarvan kun je met tests aantonen?
3. Wat is te groot of te riskant om nu aan te pakken?
4. Welke bestanden en tests heb je daarvoor nodig?

Kies daarna zelf maximaal één kleine taak met de hoogste waarde. Geef de voorkeur aan een aantoonbare correctie in de C-engine boven een brede review of een nieuw ontwerp.

## Voorgestelde prioriteit

Voer, indien haalbaar, een gerichte C-engine hardening uit op basis van de bestaande code in `engine-c/m55_dsp.h` en `engine-c/m55_dsp.c`.

Controleer en behandel in deze volgorde:

### A. Realtime-eventverwerking
- Beoordeel de huidige eventqueue en de `while (pop_event())`-verwerking in de sampleloop.
- Voorkom een onbegrensde of disproportionele piekbelasting in de audio callback.
- Laat NOTE_OFF en panic niet verloren gaan door een generieke eventbudgetlimiet.
- Voeg overloadtests toe en documenteer het gekozen beleid.

### B. Parameter-events
- `M55_EVT_PARAM` is gedeclareerd. Controleer of het bewust gereserveerd is of dat implementatie haalbaar is.
- Als je het implementeert: valideer parameter-ID's, begrens waarden, voorkom ongecontroleerde allocations/locks in de callback en voeg tests toe.
- Als het niet veilig haalbaar is: verwijder geen bestaande API stilzwijgend; documenteer expliciet dat het gereserveerd/niet ondersteund is en voeg een test toe die het gedrag vastlegt.

### C. Patchbehoud en sanitization
- Controleer `sanitize_patch()` en alle grenzen rond kabels, events en patchdata.
- De 13 bestaande presets zijn projectassets en mogen niet stilzwijgend worden aangepast, ingekort of verwijderd.
- Een engine-projectie mag niet-ondersteunde kabels afwijzen, maar moet een expliciet resultaat/diagnostiek opleveren. Bewaar de originele patchdata.
- Voeg regressietests toe waar dat binnen het budget past.

### D. C/C++ ABI
- De publieke struct bevat C `atomic_uint` versus C++ `std::atomic<unsigned>`. Claim geen ABI-compatibiliteit op basis van alleen header-syntax.
- Als een robuuste oplossing klein en veilig is, voer die uit met een echte C↔C++ compile/link/runtime-test. Anders documenteer de beperking en stel een opaque C API voor; verander de ABI niet halfslachtig.

## Harde projectvoorwaarden

- Behoud de huidige FM-1-interface en de bestaande browser-/AudioWorklet-engine.
- Verwijder of hernoem geen bestaande modules, API's of presets zonder migratie en regressietests.
- Alle 13 presets blijven aanwezig: Lucky Man, Tomita Choir, Franken Swoosh, Pop Corn, Alien Drone, Mono Glide, Modular FX, Engine in G, Lead Seq, Epic Brass, Karn Evil 9 Seq, TD Schulze Seq en M55 Init.
- Geen claims over fysieke FM-1, iPhone, GarageBand, BLE/USB of firmwareflash tenzij je die daadwerkelijk op hardware hebt getest.
- Geen performanceclaims op de FM-1 baseren op hostmetingen.
- Houd de licentiegrenzen aan. M-VAVE SDK APP/headers zijn GPL-3.0-only WITH GPL-3.0-linking-exception; proprietary SDK-engine heeft afzonderlijke voorwaarden. RemoteFM1 is per bestand/commit gemengd gelicentieerd. Kopieer geen code uit een anders gelicentieerd bestand zonder de exacte licentie en commit te controleren.
- Voeg geen dependencies toe tenzij noodzakelijk en expliciet gemotiveerd.

## Werkwijze en oplevering

1. Lees eerst de actuele branch en tests; ga niet uit van oude overdrachtsnotities als de code intussen is veranderd.
2. Meld in één alinea welke taak je kiest en waarom die haalbaar is binnen het resterende budget.
3. Maak maximaal één kleine, samenhangende codewijziging.
4. Voeg gerichte regressietests toe en voer de relevante tests daadwerkelijk uit.
5. Meld exacte commando's, testresultaten en eventuele waarschuwingen.
6. Geef gewijzigde bestanden en commit-SHA.
7. Noem expliciet wat je niet hebt getest.
8. Als een wijziging niet veilig af te ronden is: stop na de analyse, leg de concrete blokkade vast en verzin geen schijnimplementatie.

## Verwachte reactie aan de gebruiker

Begin met een realistische inschatting van wat je met de resterende 9% kunt voltooien. Ga daarna alleen over tot de gekozen kleine taak. Een heldere, geteste bugfix is waardevoller dan een omvangrijk, onvolledig ontwerp.
