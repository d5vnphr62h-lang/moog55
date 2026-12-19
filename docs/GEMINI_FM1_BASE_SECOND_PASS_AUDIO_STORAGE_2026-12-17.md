# Gemini tweede ronde: fm1-base audio-, RAM- en storagecontract

Datum: 2026-12-17
Repository: d5vnphr62h-lang/moog55
Doel: een gerichte broncode-audit van de resterende integratievragen. Geen algemene herhaling van de vorige audit.

## Plakopdracht voor Gemini

Je vorige rapport was transparant over het ontbreken van directe git-/file-toegang. ChatGPT heeft intussen zelf de volgende fm1-base-bestanden rechtstreeks gelezen: README.md, LICENSE, LICENSING.md, .gitmodules, include/plat.h, template/app.h, template/app.c, template/fm1.toml, tools/build.py en tools/toolchain.lock. De actuele template stelt APP_BLOCK 256u in; de eerdere aanname dat de standaard 128 frames gebruikt wordt dus niet als feit geaccepteerd.

Voer nu uitsluitend deze tweede-ronde-analyse uit. Gebruik alleen bronnen die je werkelijk kunt openen. Als je geen directe broncode kunt inspecteren, zeg dat aan het begin en geef geen API- of geheugenclaims alsof ze geverifieerd zijn.

### 1. Audio block en callback contract
- Onderzoek de volledige route van APP_BLOCK naar de audio-driver/platform callback.
- Is APP_BLOCK=128 technisch toegestaan, of zijn er compile-time/runtime aannames die 256 vereisen?
- Welke bufferlengte, stereo-interleaving, sampleformaat, master gain en callbackfrequentie gelden?
- Kan de app zelf 128 kiezen zonder platformcode te wijzigen? Noem exacte bestanden, symbolen en checks.
- Wat is het kleinste valide app_render() dat stilte produceert?

### 2. Realtime / RAM-code
- Welke code draait in de audio interrupt en welke op de main loop / tweede core?
- Welke functies moeten PLAT_RAM_CODE zijn? Hoe controleert tools/build.py de call graph, indirecte calls, compiler helpers en XIP?
- Welke verboden bewerkingen gelden in app_render (heap, locks, flash, libm, indirect calls)? Citeer de bron.
- Is er een ondersteunde worker/offload route en wat zijn de synchronisatie-/bufferregels?

### 3. Panel en inputs
- Geef exacte functies en datatypes voor 27 keys F3–G5, 12 function buttons, 7 encoder detents en aparte MASTER control.
- Leg de event-/pollingsemantiek uit: held state, edge events, debounce, detents since last call, encoder role IDs.
- Toon hoe REC en octave buttons geteld worden; maak de 12/14 knoppenverwarring expliciet.

### 4. Internal storage en update
- Beschrijf APP_STORE_MAP, object ID's, toegestane flashregio's, grootte-/sectorbeperkingen, erase/write-semantiek en atomiciteit.
- Wat blijft behouden bij een firmware-update? Wat wordt gewist of gereserveerd?
- Is er een ondersteunde object API of moet de app zelf de platformfuncties aanroepen?
- Kan de patchbibliotheek van 13 JSON-patches veilig als één of meer interne objecten worden opgeslagen? Maak alleen een berekening als bronwaarden beschikbaar zijn; anders benoem de ontbrekende gegevens.

### 5. Minimaal M55 skeleton en build
- Geef het exacte minimum aan bestanden voor een nieuwe app-map naast template/.
- Geef de exacte host-build-, browser-build- en target-build-commando's uit de actuele tools/build.py.
- Welke toolchain/SDK-bestanden worden gedownload, waar vandaan, met welke hashes, en welke mogen niet in onze repo/distributie?
- Welke buildchecks en outputbestanden bewijzen elke fase?

### 6. Outputformat
Lever een tabel met beweringen en labels VERIFIED / INFERRED / UNVERIFIED, plus exacte file paths, symbolen en relevante bronpassages. Geef daarna:
A. aanbevolen APP_BLOCK-keuze voor eerste skeleton, met bewijs;
B. minimale app-map / callbackstructuur;
C. audio callback realtime-regels;
D. inputmapping;
E. interne storage-risico's;
F. concrete host → browser → target proof-of-build volgorde;
G. open vragen die alleen een fysieke FM-1 of eigenaar kan beantwoorden.

### 7. Grenzen
- Geen repositorywijzigingen, commits of PR's.
- Geen code kopiëren of licenties aanpassen.
- Niet beweren dat een build of hardwaretest is uitgevoerd als dat niet zo is.
- Houd engine-c/ als actieve C-engine kandidaat en dsp-c/ bevroren op v0.3.1.
- Geen Ableton Link of GPL-code activeren in het voorgestelde MPL-pad.
- Geen flashen zonder stock-backup en bewezen recovery.

ChatGPT is repository-maintainer en voert na verificatie eventuele wijzigingen uit.