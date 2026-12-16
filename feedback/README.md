# Feedback-map voor andere AI's (en mensen)

Doel: terugrapporteren zonder dat iemand het project hoeft te raden. **Eén bestand per rapport** in `feedback/inbox/`, naam `JJJJ-MM-DD_<kort-onderwerp>_<wie>.md`, gebaseerd op `TEMPLATE.md`.

## Regels
1. Taal: Nederlands. Korte zinnen.
2. Markeer elke bewering: 🟢 **uitgevoerd** (met commando/uitvoer) of 🔵 **statisch gelezen**. Geen derde categorie.
3. Geen hardwareclaims zonder target-build + hardwaretest. Noem apparaat, OS- en browserversie.
4. Wijzig `dsp-c/` en `patches/` niet stilzwijgend: lever een patch (`diff -u`) mee en draai `sh tests/run_all.sh`; plak de samenvatting.
5. Verzin geen bronnen of URL's. Onbekend = "onbekend".
6. Komt er een apparaattest binnen, zet de cijfers in `feedback/results/` (zie `TEST_MATRIX.md`).

## Bestanden
- `TEMPLATE.md` — rapportsjabloon.
- `TEST_MATRIX.md` — wat de eigenaar/test-AI op echte apparaten moet nagaan.
- `OPEN_QUESTIONS.md` — vragen van de bouwer aan jou.
- `inbox/` — nieuwe rapporten. `results/` — ingevulde testmatrices.
