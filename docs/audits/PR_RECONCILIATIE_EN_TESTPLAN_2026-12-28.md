# M55 — inhoudelijke PR-reconciliatie en testplan
Datum: 28-12-2026  
Basistak: `claude/m55-base-2026-12-28`  
Baseline: PR #169, oorspronkelijke M0/M1-HEAD `e46f8db5adf74b818bf4e68b48ad26db9229cb69`; huidige geobserveerde HEAD `706a7b4454a662ea35825089286d8e19989b33e8`.

## 1. Doel en beoordelingsmethode

Dit document werkt de 97 PR's uit die in de overdracht van #169 zijn geïnventariseerd. De vier vonnissen betekenen:

- **AL AANWEZIG** — de relevante inhoud is aantoonbaar in de #169-baseline of een latere commit opgenomen. Dit is geen automatische goedkeuring van alle oorspronkelijke PR-inhoud.
- **OVERNEMEN** — een afgebakend ontwerp, testcontract of fix is nog nodig; alleen het relevante deel overnemen en opnieuw valideren op de actuele basis.
- **TESTEN** — er is bruikbare inhoud, maar toepassing, compatibiliteit, regressie of bewijs op de actuele basis ontbreekt.
- **AFWIJZEN** — niet als actuele wijziging of implementatiebasis opnemen. Historische waarnemingen mogen als context bewaard blijven.

Een conflictvrije proefmerge is geen kwaliteitsbewijs. Een conflicterende PR wordt inhoudelijk beoordeeld en niet alleen op basis van Git-conflict afgewezen. Geen van deze vonnissen autoriseert een merge naar `main`, flash, licentiewijziging of het sluiten/verwijderen van PR's.

## 2. Baseline en bewijs

### PR #169 — huidige status

De #169-branch bevat #150 + #165 + #160, de 911-releasefix, de twee nieuwe factory-patches en de USB-host-audiofix.

| Check op huidige HEAD `706a7b44` | Run | Status | Betekenis |
|---|---:|---|---|
| M55 FM-1 host validation | 52389382632 | **SUCCESS** | Host build, engine-regressies, app-harnesses en USB-host-audiotest |
| User-patch persistence harness | 52389382646 | **SUCCESS** | Persistence/migratie-harness |
| M55 FM-1 target package — target job | 52389382706 | **SUCCESS** | PI32v2 targetbuild en pakketgeneratie |
| FM1Kit static package and recovery audit | onderdeel van 52389382706 | **QUEUED** | Package-audit nog niet afgerond |

Dit corrigeert de eerdere momentopname waarin de targetrun als geheel nog queued stond: de target-job is inmiddels SUCCESS, maar de afhankelijke macOS FM1Kit-audit blijft queued. Zie [run 52389382706](https://github.com/d5vnphr62h-lang/moog55/actions/runs/52389382706).

### PR #170 — laatste Claude-input, loader

Claude heeft na #169 PR #170 aangemaakt vanaf #169 HEAD `706a7b44`, branch `claude/m55-loader-2026-12-28`, commit `1aad321bb9c343398f04f8d6e1345e8bf0db9494`.

- Targetjob van run [52389557776](https://github.com/d5vnphr62h-lang/moog55/actions/runs/52389557776): **SUCCESS**. De stap die de loaderpatch op de gepinde BSP toepast, de targetbuild, pakketcontrole en artifact-upload zijn geslaagd.
- Hostvalidatie run 52391133309: **SUCCESS**.
- Afhankelijke FM1Kit-audit in run 52389557776: **QUEUED**.
- De workflow controleert de loadergate met twee `grep`-controles. Dit is statische aanwezigheid, geen runtime-test van JEDEC-fouten, UBOOT-handoff of flash-writeblokkering.
- Geen fysieke hardware-, rescue- of onbekende-chiptest uitgevoerd.

De patch gate-t erase/program- en updatepaden met `ldr_flash_ok`, probeert JEDEC maximaal drie keer te lezen en toont bij onbekende chip `UNSUPPORTED / NO FLASH WRITES`. De PR-titel noemt terecht dat mask-ROM-herstel nog een open punt is. De code en de build bewijzen niet dat een externe rescue-tool of ROM-updater beide chipvarianten veilig kan herstellen. PR #170 blijft daarom een afzonderlijk Draft-onderwerp en mag niet stilzwijgend als volledig herstelbewijs in #169 worden beschouwd.

### Bewijsstatussen

- **CI-PROVEN:** alleen voor de genoemde exacte commit en de concrete geslaagde job.
- **DESIGN PROPOSAL:** architectuur, modulevolgorde of testcontract zonder uitvoeringsbewijs.
- **UNVERIFIED:** inhoudelijke claim die nog geen passende test heeft.
- **HARDWARE-PENDING:** fysieke FM-1, chip-ID, scherm, MIDI, audio, CPU/WCET en recovery.
- Een targetbuild bewijst compile/link/package voor de gepinde SDK; het bewijst geen correcte werking op het toestel.

## 3. PR-vonnissen — AL AANWEZIG (24)

### Native firmware, DSP en MIDI

- **#165 — AL AANWEZIG.** `engine-c/modules/m55_952_ctrl.[ch]` en `test_m55_952_ctrl.c` zitten in #169. Dit is de bounded 952-geïnspireerde monofone note-priority/retriggercontroller. Het is uitdrukkelijk géén twee-stemmige DUO-implementatie. De eigenaarseis van minstens twee gelijktijdige stemmen blijft open.
- **#150 — AL AANWEZIG.** De firmwarekandidaat vormt de platform-, engine- en opslagbasis van #169. De actuele kandidaat gebruikt fm1-base-pin `e635cda7a27e30d6d20876a5ae2eefac511e4705`; oudere branches met `aa90426` mogen niet als identiek worden behandeld.
- **#149 — AL AANWEZIG.** De geïsoleerde user-patch persistence-harness is opgenomen als `firmware/app/tests/user_patches_harness.c`; de bijbehorende workflow op de huidige #169-HEAD is SUCCESS.
- **#109 — AL AANWEZIG.** Panic queue ownership/replay en patchrange-afhandeling zijn via app-code en `panic_ownership_harness.c` opgenomen. De huidige hostworkflow voert deze harness uit.
- **#106 — AL AANWEZIG.** Begrensde CC-input en prioritaire note-release/patchhandoff zijn in app-code en `cc_handoff_harness.c` aanwezig; huidige hostvalidatie is SUCCESS.
- **#105 — AL AANWEZIG.** Het onderscheid tussen factory-bank, INIT en user-patches is vervangen door de huidige expliciete 14 factory + INIT + 4 user-indeling. Het oude getal 16 is niet langer de actuele opslagindeling.
- **#104 — AL AANWEZIG.** FM-1 panel-MIDI-output is aanwezig in de firmware-app. Dit bewijst niet dat iedere fysieke knop/encoder op de echte FM-1 gevalideerd is.
- **#103 — AL AANWEZIG.** Ordered 921B hard-sync is aanwezig in de huidige DSP-engine. De precieze fysieke FM-1-bediening en hardware-WCET blijven aparte gates.
- **#102 — AL AANWEZIG.** Dual-911 AudioWorklet/webplayer-parity is aanwezig in de bestaande web-engine. Dit is niet hetzelfde als bewijs dat elke native firmwareroute met beide envelopes is verbonden.
- **#93 — AL AANWEZIG.** Android/desktop MIDI-compatibiliteitsbasis is in de bestaande webplayer aanwezig. Dit is geen bewijs voor iedere USB/BLE-combinatie op de FM-1.
- **#92 — AL AANWEZIG.** De 921A/921B oscillator-core is geëxtraheerd in de bestaande DSP-implementatie. Dit is niet hetzelfde als een volledige historische 921-bank of alle modulatiepaden.
- **#91 — AL AANWEZIG.** De 904A-ladderfilter is een bestaande engine-module met regressietests. Verdere filtermodules uit #167 blijven afzonderlijk werk.
- **#81 — AL AANWEZIG.** De native dual-911 contourstate en testbasis zijn aanwezig in engine-c. Dit bewijst niet dat de eigenaarseis voor 952-DUO is geleverd.
- **#78 — AL AANWEZIG.** Het stereo-renderpad bestaat in engine-c. Dit is niet automatisch bewijs voor een stereo-uitgang op FM-1; de firmwarebaseline blijft mono.
- **#77 — AL AANWEZIG.** De native 960-sequencer en editor zijn aanwezig. De late-dispatch/gate-deadlinefix uit #82 ontbreekt nog en wordt apart overgenomen.
- **#72 — AL AANWEZIG.** Het native M55 FM-1-prototype is onderdeel van de firmwarelijn waarop #150/#169 voortbouwen.
- **#50 — AL AANWEZIG.** De onafhankelijke EG-A/EG-B-state en contourparameters bestaan in de huidige engine via het latere dual-911-werk. Niet alle mogelijke EG2-modulatieroutes zijn daarmee automatisch ondersteund.
- **#116 — AL AANWEZIG.** De USB-host-audio-exclusiviteitfix is op #169 HEAD `706a7b44` opgenomen. `firmware/app/tests/usb_host_audio.txt` bewijst in hostsimulatie dat de interne synth stil blijft zolang de host-audiostream open is en terugkeert na afsluiten. Een stille maar geopende stream dempt eveneens; BLE-only wordt niet herkend. Geen hardwaretest.
- **#125 — AL AANWEZIG.** PWM-destinations en de DSP-renderlogica bestaan in de huidige engine; `test_pwm_and_per_voice_filter_state()` staat in `engine-c/test_m55_dsp_regression.c`. De extra filterstabiliteits- en voice-stealing-gates uit #128 zijn daarmee niet automatisch aanwezig.
- **#163 — AL AANWEZIG.** De bounded BLE-diagnostic patch en controle-script staan in #169. Dit is platformdiagnostiek, geen BLE-MIDI hardwarebewijs.
- **#160 — AL AANWEZIG.** Het 240×240-scherm en de vier knopvakken zitten in de #169-baseline. Het modulediagram/grafieken uit de webplayer ontbreken nog. Canvasbuffer: 115.200 bytes totaal; de extra kosten ten opzichte van 240×144 zijn 46.080 bytes.
- **#79 — AL AANWEZIG.** De FM1Kit package-audit workflow bestaat. De aanwezigheid van de workflow is geen geslaagde audit op de huidige HEAD: de macOS-job staat queued.
- **#9 — AL AANWEZIG als bewijsgrens.** De notitie dat Bluetooth op echte hardware niet getest is, blijft juist. Dit is geen implementatie-PR; de hardwaretest blijft HARDWARE-PENDING.
- **#166 — AL AANWEZIG.** Beide nieuwe patchbestanden zijn in #169 opgenomen met dezelfde Git blob-SHA als PR #166. Generator/header gebruiken 14 factory-patches, INIT-index 14 en 4 user-slots: totaal 19 posities. De eerdere claim dat #166 geen gemeenschappelijke basis had, was onjuist; de inhoudelijke mergeproef gaf conflicten, maar de patchbestanden zijn afzonderlijk en identiek overgenomen.

## 4. PR-vonnissen — OVERNEMEN (11)

- **#167 — OVERNEMEN als leidend ontwerp.** De modulevolgorde, 64-step multitrack-sequencer en CI-validatiepartitionering zijn nuttige plannen. Geen van die documenten is op zichzelf implementatiebewijs. Eerst de ontbrekende module- en bedieningscontracten afbakenen; achtstemmen/polyfonie niet als v1-baseline aannemen.
- **#164 — OVERNEMEN als projectgebonden auditbevindingen.** De cross-project-audit helpt dubbele implementaties en scopevermenging voorkomen. Alleen M55-relevante bevindingen in de M55-documentatie verwerken; generieke interop-afspraken horen in fm1-interop-specs.
- **#161 — OVERNEMEN als verificatiemethode.** V0 host → V1 emulator/WASM → V2 targetbuild → V3 package/emulator → V4 fysieke FM-1 is een bruikbare ladder. Leg de relatie tussen fm1-base- en fm1-emu-pins uit en map de generieke labels op de formele M55-statussen. Een package-audit is geen uitvoering van native firmware.
- **#158 — OVERNEMEN als MIDI-statecontract.** Event identity, ownership, full-state reconciliation en Master/CC-contracten zijn nodig voor betrouwbare reconnect/panic. Eerst compatibiliteit met bestaande note ownership en #165 controleren; geen wire-format of CC-gedrag veranderen zonder aparte testvectoren.
- **#142 — OVERNEMEN als scopegrens.** M55-projectprotocol, RemoteFM1 en generieke FM-1 interop moeten afzonderlijk blijven. De documentgrens behouden; geen placeholder-ID zoals experimenteel `0x7D` als productieprotocol vastleggen.
- **#134 — OVERNEMEN als audiograph-ontwerp.** De vrije patchbare route moet uiteindelijk de echte productie-renderer aansturen. De huidige planner/validator is niet genoeg: lege graph → stilte en VCO→VCA→OUT moeten echte renderer-tests worden. Eerst module-ID's, typed ports, cycle policy en DSP-parity vastleggen.
- **#130 — OVERNEMEN als profielcontract.** Automatische MIDI-identificatie mag stock V16 geen custom RemoteFM1-knobmap toekennen. Profielherkenning moet fail-closed zijn; onbekende devices krijgen geen gegokte mapping.
- **#128 — OVERNEMEN als testgates.** De PR beschrijft 60 filterstabiliteitscombinaties, release-first voice stealing en een veilige C++ opaque-handle test. De actuele `engine-c/build_and_test.sh` in #169 voert de twee nieuwe filter/voice tests niet uit. Voeg de relevante tests gericht toe, behoud `dsp-c` als historische referentie en valideer opnieuw op #169.
- **#82 — OVERNEMEN als gerichte 960-fix.** De huidige `s960_tick()` gebruikt nog de oude `late > duration * 2u`-reanchor en baseert de gate-off op de ideale starttijd. PR #82 bevat een wrap-safe helper, deadline vanaf werkelijke dispatch en randwaardetests. Port de helper/test afzonderlijk en valideer host + target op de actuele branch.
- **#20 — OVERNEMEN als triage-informatie.** Bewaar de bruikbare firmwaretriage, maar verouderde pin- en statusclaims niet als actueel bewijs presenteren.
- **#17 — OVERNEMEN als historische System 55-catalogus.** Gebruik de brongecontroleerde modulelijst als historische referentie en module-inventaris. Catalogusvermelding bewijst geen huidige implementatie en verleent geen licentierechten.

## 5. PR-vonnissen — TESTEN (41)

- **#153 — TESTEN.** De PR stelt `macos-15-intel` voor in plaats van `macos-26` en voegt een branch-trigger toe. De huidige #169-workflow gebruikt `macos-15`; FM1Kit staat queued op zowel #169 als #170. Runnerbeschikbaarheid en correcte FM1Kit-uitvoering moeten worden bevestigd voordat de runnerwijziging wordt overgenomen.
- **#145 — TESTEN.** RemoteFM1 production opt-in moet als aparte custom-firmwaremodus worden getest. Niet in de standaard M55-route activeren.
- **#144 — TESTEN.** Runtime-adapter testen op lifecycle, ownership en transportgrenzen; geen native app-afhankelijkheid toevoegen voordat het contract is bewezen.
- **#143 — TESTEN.** Protocolmodules alleen selectief porten na bestand-voor-bestand upstream- en licentiecontrole. Geen licentiewijzigingen.
- **#140 — TESTEN.** Bescherming van de 27 muzikale toetsen tegen MIDI Learn is RemoteFM1-profielspecifiek. Test alle 27 keys, encoder-/panel-CC's en ongewenste learn-berichten op de juiste profielkeuze.
- **#139 — TESTEN.** R-05 legacy adapter fixture parity is een bruikbare testbron. De geslaagde eigen PR-CI bewijst niet dat de huidige productie-renderer de PatchGraph uitvoert.
- **#157 — TESTEN.** De PR voegt stereo near-clipping assertions en een schema-2 S960 legacy boundary test toe. De huidige #169-testbron bevat deze aanvullingen niet. Port ze en voer de persistence-harness opnieuw uit.
- **#156 — TESTEN.** RAM/workspace-evidence en resterende gates op exact #150-baseline opnieuw mappen. Oude vrije-RAM-claims niet zonder actuele map-/linkeruitvoer herhalen.
- **#133 — TESTEN.** Cabinet UI-stijlen/kabelweergave zijn webplayerreferentie. De brede web-layout niet direct naar 240×240 porten; eerst fysieke schermpixels, leesbaarheid en encoderfocus toetsen.
- **#129 — TESTEN.** PWM-functionaliteit is al aanwezig via #125; de PR's extra readiness-integratie moet worden vergeleken met #128 en de actuele CI om dubbele tests of afwijkende grenzen te voorkomen.
- **#126 — TESTEN.** v1.2-werklog en correcties als historische bron nalopen. Geen oude architectuurclaims als actuele productiebeslissingen aannemen.
- **#124 — TESTEN.** Interactieve System 55-cabinet en kabels zijn een webplayer/UI-referentie. Test standalone bundel, 27-key-guard en bediening; geen bewijs voor native DSP-graph.
- **#122 — TESTEN.** v1.2-architectuurcontracten vergelijken met de huidige engine, patchbank en #167. Alleen actuele, niet-conflicterende contracten behouden.
- **#120 — TESTEN.** A2 en strikte JSON-validator afzonderlijk tegen de actuele patchbestanden testen. De geïsoleerde registry is geen native runtime.
- **#118 — TESTEN.** A+C registry/simulator als afzonderlijke experimentele laag houden; schema-validatie, determinisme en foutafhandeling testen voordat er een runtime-integratie wordt overwogen.
- **#114 — TESTEN.** BLE-platformbevindingen opnieuw koppelen aan exacte firmware- en Android/iOS-testcontext. Platformwaarneming niet verwarren met M55 BLE-MIDI end-to-end.
- **#113 — TESTEN.** Harbor Android-audiorealtime-lessen alleen als hypothese/meetplan gebruiken. Geen PI32v2 WCET-bewijs.
- **#112 — TESTEN.** Web MIDI StateSync/reconnect-flow testen op stale state, disconnect, panic, ownership en bounded queue. De volledige native/web end-to-end-flow is niet aangetoond.
- **#111 — TESTEN.** Transactionele native parameter StateSync testen op partial apply, duplicate/out-of-order updates en reset. Niet aannemen dat #169 alle patchparameters synchroniseert.
- **#110 — TESTEN.** Snapshotcodec testen op versie, lengte, CRC, unknown fields en round-trip. Het huidige protocolcontract is nog geen volledige patch-stateconvergentie.
- **#107 — TESTEN.** STOCK-profielhint voor custom FM-1-paneltraffic testen zonder stock V16-CC-mapping te veranderen.
- **#89 — TESTEN.** FX-tijdranges vergelijken met actuele DSP-units en webplayersemantiek; testen op min/max, zero, extreme sample rate en opgeslagen patchmigratie.
- **#88 — TESTEN.** Dual-911 retrigger binnen actieve 1 ms triggerpuls is een gerichte bugfix met C/JS regressies. Test op huidige engine en AudioWorklet; de bestaande #169-engine suite bevat de volledige specifieke regressie nog niet aantoonbaar.
- **#87 — TESTEN.** Dual-911 editorbediening en UI-to-state mapping vergelijken met native bediening; test zowel parameterwijziging als hoorbaar effect.
- **#80 — TESTEN.** C/AudioWorklet 10-seconden paritytest opnieuw uitvoeren op de actuele 911-code en Float32-semantiek. Oude parity-run is niet automatisch bewijs voor huidige commit.
- **#75 — TESTEN.** RemoteFM1 panel CC-channel decode en resetgedrag testen op het custom profiel; stock V16 apart houden.
- **#74 — TESTEN.** Universele control-patharchitectuur toetsen aan USB-MIDI, BLE-MIDI, TRS en lokale bediening. De centrale router mag geen tweede note-ownershiptabel introduceren.
- **#60 — TESTEN.** De oude ownership/patchbankbranch bevat deels later geïntegreerde functionaliteit. Vergelijk resterende C/JS parity en EG2-modulatieroutes met huidige `m55_cable_compatible()`; alleen ontbrekende, bewezen cases overnemen.
- **#59 — TESTEN.** Telemetry opt-in, consent, rate limiting en plug-and-play opnieuw controleren. Geen telemetry zonder expliciete opt-in; webdiagnostiek niet als firmwarediagnostiek tellen.
- **#58 — TESTEN.** Passieve iPhone-diagnostiek testen op privacy, lifecycle en niet-invasieve audio. Geen invloed op realtime audio callback.
- **#57 — TESTEN.** Runtime-aware MIDI pairing en opt-in telemetry testen met disconnect/reconnect en onjuiste profielen. Niet automatisch als firmwarefeature opnemen.
- **#56 — TESTEN.** Fail-closed remediation en dual-911 regressies tegen de huidige #169 code opnieuw uitvoeren; een deel van de functionaliteit is later opgenomen, maar de volledige testmatrix niet.
- **#43 — TESTEN.** Moog zwart/zilver/oranje/oker LCD-palet vergelijken met fysieke FM-1-behuizing en schermcontrast. Geen groene/mint-accenten introduceren.
- **#33 — TESTEN.** Oudere Moog-kleurthema's vergelijken met #160 en de fysieke FM-1; niet als afzonderlijke UI-baseline toepassen.
- **#31 — TESTEN.** API- en Gemini ZIP-audit als bron gebruiken, maar iedere upstream-codeherkomst opnieuw tegen de exacte SHA en licentie controleren.
- **#22 — TESTEN.** fm1-base maintainer-crosscheck opnieuw tegen de huidige pin `e635cda` beoordelen; oude pin-aannames zijn niet actueel.
- **#18 — TESTEN.** Repositorymap/licentiebeleid inhoudelijk bewaren waar correct; de voorgestelde cleanup niet uitvoeren zonder actuele dependency- en herkomstcontrole.
- **#15 — TESTEN.** Upstream license audit opnieuw koppelen aan daadwerkelijk te porten bestanden. Geen wijziging van LICENSE of licentieheaders zonder eigenaarstoestemming.
- **#14 — TESTEN.** RemoteFM1/M55 licentiegrenzen als historische bron controleren op exacte upstreambron. Geen generieke toestemming afleiden.
- **#13 — TESTEN.** RemoteFM1 MIDI/AudioWorklet testpagina uitvoeren op de relevante browser/device matrix. Geen native FM-1 bewijs.
- **#12 — TESTEN.** RemoteFM1 bronindex en protocolreferenties gebruiken voor vergelijking; code alleen met expliciete herkomst- en compatibiliteitscontrole.

## 6. PR-vonnissen — AFWIJZEN (21)

- **#141 — AFWIJZEN als actuele handoff.** De statusoverdracht is ingehaald door #169 en dit rapport. Bewaar alleen unieke historische bevindingen die nog niet elders zijn vastgelegd.
- **#137 — AFWIJZEN als zelfstandige wijziging.** Dit is een auditopdracht, geen implementatiebewijs. De bruikbare reconciliatie is later in #167 uitgewerkt.
- **#135 — AFWIJZEN als M55-implementatie.** Roland-specifieke auditcontext niet overzetten. Alleen generieke lessen mogen via de juiste gedeelde interop-documentatie worden verwerkt.
- **#132 — AFWIJZEN als aparte fix.** Oudere 27-key MIDI-Learn-guard is ingehaald door de specifiekere RemoteFM1-profielcontrole in #140.
- **#117 — AFWIJZEN als huidige SDK-fetchfix.** De branch is gekoppeld aan een oudere fm1-base-pin; #169 gebruikt `e635cda`. De huidige build moet de eigen pinned fetch blijven gebruiken.
- **#115 — AFWIJZEN als presetlimiet.** De 16-positiestrategie is achterhaald door de eigenaar-goedgekeurde 19-positiestructuur: 14 factory + INIT + 4 user. Geen oude indexmigratie blind toepassen.
- **#108 — AFWIJZEN als actuele algemene conclusie.** De oude one-way MIDI-observatie is te breed en gedateerd; latere Android/BLE-waarnemingen tonen ten minste inkomende notes. Bewaar de oude testcontext, maar formuleer geen universele transportclaim.
- **#67 — AFWIJZEN als samengestelde integratiebranch.** Oude branch combineert meerdere subsystemen en overlappende wijzigingen. Bruikbare componenten zijn later afzonderlijk via #150/#160/#165 en gerelateerde PR's opgenomen.
- **#35 — AFWIJZEN als actuele hostbuildfix.** POSIX clock-declaratie betrof een oudere benchmarkcontext; alleen opnieuw openen als de huidige build reproduceerbaar faalt.
- **#34 — AFWIJZEN als actuele overdracht.** Vervangen door #169 en dit rapport.
- **#32 — AFWIJZEN als actuele auditopdracht.** Oudere Gemini C11-repairrapportage; de actuele source-backed gates zijn specifieker.
- **#30 — AFWIJZEN als ontwikkelrichting.** Webplayer-first portstrategie is ingehaald door de firmware-first productrichting.
- **#29 — AFWIJZEN als implementatiebasis.** Oude Gemini C11-engine-kandidaat niet als productiecode overnemen; bron en parity opnieuw beoordelen per module.
- **#25 — AFWIJZEN als zelfstandige opdracht.** De oude opdracht om een nieuwe engine te bouwen is vervangen door de huidige native engine- en moduleplannen.
- **#24 — AFWIJZEN als actuele reviewbrief.** Oudere architectuurreviewbrief vervangen door #167 en de huidige overdracht.
- **#23 — AFWIJZEN als actuele auditopdracht.** Historische tweede-auditbrief zonder nieuwe implementatie- of testwaarde.
- **#21 — AFWIJZEN als actuele platformbaseline.** Oude fm1-base-auditbrief is ingehaald door latere pin- en maintainercontrole.
- **#19 — AFWIJZEN als actuele handoff.** Vervangen door de huidige overdracht; unieke historische technische details alleen behouden indien elders niet aanwezig.
- **#16 — AFWIJZEN als productie-audiograph.** Het eerste executable module-graph prototype is niet bewezen geïntegreerd in de productie-renderer. Tests/algoritmen mogen als referentie worden bewaard; de implementatieclaim wordt niet overgenomen.
- **#8 — AFWIJZEN als actuele projectinstructie.** Oude Gemini-instructies vervangen door de huidige projectgovernance en exacte bewijsstatussen.
- **#3 — AFWIJZEN als actuele feasibility-baseline.** Initiële platformfeasibility-audit op een verouderde repositorybaseline.

## 7. Testinventaris en uitvoeringsstatus

### Reeds uitgevoerd op huidige #169 HEAD

1. **Hostvalidatie — SUCCESS** (run 52389382632): firmware hostbuild, engine-C regressies, 911/952 tests, panic ownership, CC handoff, FX benchmark, basic hostsim en USB-host-audio.
2. **Persistence harness — SUCCESS** (run 52389382646): user-patch persistence/migratie.
3. **Targetbuild — SUCCESS** (target-job van run 52389382706): build pinned FM-1 target, package generation, artifact en SHA-256 manifest.
4. **FM1Kit package/recovery audit — QUEUED** (zelfde run): geen eindstatus. Dit is het enige nog openstaande CI-jobresultaat voor de huidige #169-HEAD.

### Reeds uitgevoerd op #170 loaderbranch

1. **Targetbuild — SUCCESS** (target-job van run 52389557776), inclusief statische loader-gate checks en artifact.
2. **Hostvalidatie — SUCCESS** (run 52391133309).
3. **FM1Kit audit — QUEUED** (run 52389557776).
4. **Loader runtime, unknown-JEDEC en mask-ROM recovery — NIET GETEST.** De grep-stap is geen gedragstest.

### Bestaande tests die nog gericht moeten worden opgenomen/uitgevoerd

- **S960 #82:** voeg `s960_scheduler.h` en `s960_scheduler_test.c` gericht toe; test deadline jitter, re-anchor, unsigned wrap en gate-off vanaf dispatch. De huidige #169 app-code bevat nog de oude deadlineberekening.
- **DSP-readiness #128:** voeg filterstabiliteitssweep (60 combinaties) en release-first/oldest-held voice-steal assertions toe aan `engine-c/build_and_test.sh`. Houd legacy `dsp-c`-diagnostiek apart van de v2-gates.
- **Dual 911 #88/#80:** run C/JS sample parity en retrigger-inside-active-trigger-pulse regressies op exacte huidige engine/worklet commits.
- **Persistence #157:** neem stereo near-clipping assertions en schema-2 S960 clock boundary tests over in de huidige harness.
- **PatchGraph #134/#139:** voeg echte renderer-tests toe; planner-only tests zijn onvoldoende. Lege graph moet stilte opleveren; VCO→VCA→OUT moet hoorbaar en meetbaar werken.
- **WP1 emulator:** laatste framebuffer vasthouden; voor-handtekening moet geldig zijn (niet -1); EDIT/SEQ/PLAY minstens 80 ms vasthouden; 27 keys en panelknoppen moeten app-effect controleren, niet alleen `aria-pressed`.
- **FM1Kit:** queueprobleem onderzoeken. #169 en #170 hebben beide een queued macOS package-audit. #153 stelt `macos-15-intel` voor; eerst runnerlabel/beschikbaarheid bevestigen, daarna pas workflow aanpassen.
- **Loader #170:** test fail-closed gedrag bij unknown/unstable JEDEC, maximaal drie read attempts, geen erase/program, UBOOT handoff en recovery. Zonder geschikte hardware/emulator blijven deze HARDWARE-PENDING.
- **DUO 952:** bouw nog geen tweede ownershiptable. Gebruik #165 als bestaande owner-transition authority en test een aparte low/high voice assignment. Eén JS/C testmatrix met vijf toetsen, volgorde, release en retrigger is nodig.
- **Hardware:** chip-ID, volledige backup, V15-baseline, opstarten, 27 toetsen, LCD, audio, CPU/XRUN, USB-MIDI, BLE-MIDI, flash/recovery. Niet uitvoerbaar in CI.

## 8. Prioriteiten na deze reconciliatie

1. Laat de queued FM1Kit-audits voor #169 en #170 een definitieve status krijgen; controleer runnercapaciteit en bewaar exact SHA/artifact.
2. Port #82 S960 schedulerfix als één afgebakende stap; run host + target.
3. Port #128 filter/voice-steal readiness tests als volgende afzonderlijke stap; run engine suite, sanitizers en host CI.
4. Voeg #157 en #88/#80 regressies afzonderlijk toe; geen gecombineerde ongedocumenteerde wijziging.
5. DUO via #165 plannen als expliciete eigenaarseis; eerst ontwerpcontract, dan C/JS tests, dan implementatie. Geen achtstemmenpolyfonie als substituut.
6. Behandel #170 loader als aparte Draft PR. Targetbuild is groen, maar mask-ROM/rescue en onbekende JEDEC zijn nog niet hardware-bewezen.
7. Daarna modulebedieningsschema en PatchGraph renderer. Modules één per keer, met module-ID, CV/audio-type, UI-toewijzing, CPU-budget, parity en rollback.
8. Geen eerste flash zonder computer als vangnet, exacte chip-ID, volledige backup en geverifieerde terugvalroute.

## 9. Scope- en governancebevestiging

Deze reconciliatie wijzigt geen productcode, merged geen PR, sluit geen PR, wijzigt geen licentie en voert geen flash uit. De enige code die als bestaand bewijs wordt aangehaald is wat op de genoemde commit/branch is waargenomen. Openstaande CI-jobs worden niet als geslaagd voorgesteld. Fysieke FM-1-validatie blijft HARDWARE-PENDING.


## 10. Uitvoering na de reconciliatie — PR #82 S960 (28-12-2026)

De eerste gerichte overname is uitgevoerd op de #169-basistak als één afzonderlijk onderwerp.

- Commit met de integratie en workflowtest: `5700603d6b088635283a9c84d12eac103e522905`.
- `firmware/app/s960_scheduler.h`: bounded re-anchor helper en dispatch-based gate deadline.
- `firmware/app/tests/s960_scheduler_test.c`: zeven assertions voor exact deadline, kleine jitter, late re-anchor, wrap-around en gate-deadline wrap.
- `firmware/app/app.c`: S960 gebruikt nu `m55_s960_schedule_start()`; de gate-off deadline wordt vanaf de werkelijke dispatch berekend.
- `.github/workflows/m55-fm1-host.yml`: de scheduler-unit-test is toegevoegd aan host-CI.

**Lokale exacte unit-test:** `cc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror` en de zeven assertions zijn uitgevoerd: **PASS**.

**GitHub CI op commit 5700603:** gestart:
- push host validation run 52391812708: IN_PROGRESS;
- pull-request host validation run 52391818011: QUEUED;
- target package run 52391818114: QUEUED;
- persistence harness run 52391818113: QUEUED;
- pull-request host run 52391818011 is de volledige host gate inclusief nieuwe scheduler test.

De lokale unit-test is geen vervanging voor de volledige host-/target-CI. De PR #82-fix is daarom pas CI-PROVEN als de relevante GitHub-jobs op deze exacte commit slagen. Geen hardwarevalidatie.


### Definitieve CI-uitkomst S960-fix op commit 5700603

- Push host validation run 52391812708: **SUCCESS**; stap “Test Moog 960 scheduler deadline arithmetic” SUCCESS.
- PR host validation run 52391818011: **SUCCESS**; dezelfde schedulerstap SUCCESS.
- Persistence harness run 52391818113: **SUCCESS** (persistence en fm1-base storage jobs).
- Target package run 52391818114: targetjob **SUCCESS**; artifact upload voltooid.
- Afhankelijke FM1Kit package/recovery audit van run 52391818114: **QUEUED**.

Daarmee is de #82 schedulerfix **CI-PROVEN op commit 5700603** voor host, persistence en targetbuild. FM1Kit package audit blijft open; fysieke sequencer timing/gate-output blijft HARDWARE-PENDING.


## 11. Uitvoering na de S960-stap — DSP-readiness #128 gestart

Op #169 is de testuitbreiding uit #128 als afzonderlijke stap toegevoegd. De engine-productiecode is in deze stap niet aangepast.

- `engine-c/test_m55_filter_stability.c`: 60 combinaties (5 sample rates × 4 resonanties × 3 cutoffs), finite-state en filter-state saturation assertions.
- `engine-c/test_m55_voice_steal.c`: release-first voice stealing en oldest-held fallback.
- `engine-c/build_and_test.sh`: beide tests toegevoegd aan de normale strict-C11 testketen en aan de ASan/UBSan-run.
- `engine-c/run_sanitizers.sh`: beide tests ook in de afzonderlijke ASan/UBSan-script opgenomen.
- Laatste commit op #169 tijdens deze stap: `ce95efde5183e3fab0008bff89d888c8e635d356`.

GitHub Actions op deze commit:
- Host validation run 52392064363: QUEUED.
- Target package run 52392064462: QUEUED.
- Persistence harness run 52392064364: QUEUED.

De #128-testuitbreiding is daarom **CI-PENDING**. Er is nog geen resultaat voor de 60 filtercombinaties of voice-steal assertions op de actuele #169-HEAD. Geen implementatiecode is gewijzigd in deze stap; als een test faalt, eerst de failure isoleren voordat een DSP-fix wordt voorgesteld.


### Definitieve #128-uitkomst op commit 947ea8f

De eerste hostrun 52392064363 faalde tijdens compile van `test_m55_filter_stability.c`: het upstream-testbestand gebruikte `vcf_s`, terwijl de actuele #169-engine `m55_voice_t.vcf.stage[4]` gebruikt. De testport is gecorrigeerd naar `vcf.stage`; de eerste failure blijft als historische testadaptatiefout geregistreerd.

Op gecorrigeerde HEAD `947ea8fcaed22ddaa2ccb4dfcd7742c42df80262`:
- Host validation run 52392213604: **SUCCESS**. Canonical engine suite, 60 filtercombinaties, voice-steal assertions, ASan/UBSan, S960 helper, panic/CC harnesses, benchmark, firmware acceptance en USB-host-audio stap zijn geslaagd.
- Persistence run 52392213544: **SUCCESS**.
- Target package run 52392213590: targetjob **SUCCESS**.
- Afhankelijke FM1Kit package/recovery audit: **QUEUED**.

De #128-filter- en voice-steal-testgates zijn nu CI-PROVEN op 947ea8f voor host. Targetbuild is eveneens CI-PROVEN op dezelfde HEAD. FM1Kit en fysieke hardware blijven afzonderlijke open gates.


## 12. Uitvoering — PR #157 boundary- en stereo-clippingregressies

Op #169 is PR #157 inhoudelijk geport naar de huidige teststructuur, niet als volledige branchmerge.

- `engine-c/test_m55_dsp_regression.c`: high-polyphony stereo clipping/fold-down test toegevoegd. Hij controleert finite/range, dat center clipping optreedt, dat side-informatie nabij clipping actief blijft en dat fold-down mono-equivalent blijft.
- `firmware/app/tests/user_patches_harness.c`: schema-2 legacy S960 clock boundary test toegevoegd: 20.0 Hz accepted, `nextafterf(20.0f, INFINITY)` rejected, 25.0 Hz rejected.
- HEAD: `707ee52e1e00f2da73af27219effb70abc6770d1`.

CI:
- Persistence run 52392501607: **SUCCESS**, log toont `PASS M55-S960-LEGACY-CLOCK-BOUNDARY`.
- Host run 52392501701: de canonical engine suite en alle daaropvolgende hoststappen zijn **SUCCESS**; de nieuwe stereo-clipping test is in die suite opgenomen.
- Target run 52392501728: targetjob **SUCCESS**.
- Afhankelijke FM1Kit package/recovery audit: **QUEUED**.

De #157-regressies zijn CI-PROVEN op host/persistence; de targetbuild op dezelfde HEAD is geslaagd. Geen hardware stereo-/displayclaim.


## 13. Uitvoering — PR #88 dual-911 retriggerfix

De dual-911 retriggerfix is gericht geport naar de huidige C-engine en AudioWorklet. Dit is een echte productiegedragsfix, niet alleen een testwijziging.

- `engine-c/m55_dsp.c`: bij iedere nieuwe Note On in dual-911 mode worden beide `trigger_prev`-flags gereset, zodat een tweede Note On binnen de nog actieve 1 ms triggerpuls opnieuw een rising edge oplevert.
- `engine-c/test_m55_dsp_regression.c`: C-regressie test dat EG-A en EG-B tijdens een actieve triggerpuls opnieuw beginnen.
- `web/m55-worklet.js`: dezelfde trigger-edge reset in de JS engine.
- `tests/engine.test.js`: overeenkomstige AudioWorklet-engine test.
- `.github/workflows/m55-fm1-host.yml`: Node-engine regressies worden nu expliciet door host-CI uitgevoerd.
- HEAD: `7a1a8743c0c09f33d0afcfdb8a07545ca0160097`.

CI:
- Host validation run 52392785324: **SUCCESS**. Canonical C-engine suite SUCCESS, JavaScript AudioWorklet engine regressions SUCCESS, scheduler test SUCCESS, panic/CC harnesses, benchmark, firmware acceptance en USB-host-audio SUCCESS.
- Target run 52392785260: targetjob **SUCCESS**; FM1Kit package/recovery audit **QUEUED**.
- Persistence run 52392785205: fm1-base storage job SUCCESS; persistence job was still in progress at the last status check.

De #88 C- en JS-retriggerregressies zijn CI-PROVEN op 7a1a8743. Persistence-run is niet nodig om deze retriggerclaim te bewijzen, maar blijft als volledige candidate-gate open tot die job eindigt. Geen fysieke MIDI/EG hardwaretest.


## 14. Uitvoering — PR #80 dual-911 sample parity

De 10-seconden C/JavaScript sample-paritytest is toegevoegd en uitgevoerd op #169 HEAD `9b2069a000c9126d84644dc729c8506180343b84`.

- `tests/911_parity_dump.c` produceert 480.000 sampleparen (48 kHz × 10 s) voor twee onafhankelijke 911-contouren.
- `tests/911_parity.js` gebruikt de productie AudioWorklet-helper en controleert max error, RMS, outliers, contour-separatie en eind-release.
- `.github/workflows/m55-fm1-host.yml` voert de paritytest expliciet uit.
- De bestaande `tests/run_all.sh`-stap 13 is nu ook voorzien van de ontbrekende bronbestanden.

CI op exacte HEAD:
- Host validation run 52393071244: **SUCCESS**. C engine, JavaScript engine, 10-second dual-911 parity, S960, panic/CC, benchmark, firmware acceptance en USB-host-audio stappen geslaagd.
- Persistence run 52393071315: **SUCCESS**.
- Target run 52393071258: targetjob **SUCCESS**; FM1Kit package/recovery audit **QUEUED**.

De #80 sample-paritygate is CI-PROVEN op 9b2069a. Dit bewijst de 911 primitive parity in de hostomgeving, niet de volledige audio graph of fysieke FM-1.


## 15. WP1 WASM-emulator gate — separate and currently blocked

Issue #162's WP1 notes were re-read. The existing experiment branch is `experiment/m55-wp1-wasm-emulator-2026-12-27`, HEAD `c6a68ed934d970c5396326601e1c6ce26e574513`.

- The branch is **diverged** from the current #169 base: compare reports 22 commits ahead, 108 behind, merge-base `d6c66756e63133505a45dc9b60c69d10efd5dcc3`.
- Its earlier WASM/browser success was run #9 / ID `52180277163` on older candidate HEAD `60f39ee6b386afc2fd96f53111cfce7d35bd2124`; that does not validate current #169 or current WP1 HEAD.
- The latest smoke test still contains the four documented weaknesses:
  1. reads only the latest `window.emuLast.fb` after 120 ms rather than retaining the latest non-empty framebuffer;
  2. allows a missing pre-framebuffer signature (`-1`) to make any later frame count as a change;
  3. releases pointer buttons immediately after `aria-pressed` instead of holding ≥80 ms;
  4. presses only White key 1 and OCT+ and checks `aria-pressed`, not all 27 keys or actual app response.
- The current WP1 head `c6a68ed` changes the Playwright init hook to an immediately invoked function, but no matching current-head workflow run was returned by the run lookup. Issue #162 records the PRESETS/EDIT/KNOB1 failures and the four test corrections.
- The WP1 workflow builds a WASM emulator with Emscripten 3.1.74 and pinned fm1-base `aa904269...`. It is not the native `.fwsc` target package and cannot be treated as target or hardware evidence.

**Disposition:** do not merge the diverged WP1 branch into #169. The four smoke-test corrections must be made on an isolated WP1 experiment branch and the WASM workflow rerun on its exact new HEAD. A later source/fixture reconciliation is needed before claiming WP1 applies to the current #169 candidate. The existing browser test cannot be represented as passing on current #169.

## 16. Remaining non-CI gates

- **FM1Kit package/recovery:** queued on the current target workflow runs for #169 and #170. No completed result at last check. PR #153's Intel runner proposal has no demonstrated successful run; do not switch runner labels on assumption.
- **Physical flash/recovery:** no flash. The device's JEDEC is not measured; suspected chip identity is not evidence. Android-only readback is not a proven restore path. No first flash until a computer or independently proven restore/rescue path is available.
- **Physical audio/MIDI/display:** no physical FM-1 validation. Host and target builds do not prove LCD, key/encoder, USB, BLE, CPU/XRUN, stack or WCET behaviour.
- **PatchGraph production renderer:** no current proof that the graph planner controls the production renderer. The empty-graph silence and VCO→VCA→OUT runtime tests remain open.
- **952 DUO:** owner requirement remains open. Existing #165 is mono-retrigger; no second voice assignment is implemented by this reconciliation.


## 17. PR #170 loaderbranch na latere #169-teststappen

Na de S960-, DSP-readiness-, #157-, #88- en #80-stappen is de huidige #169 HEAD `43068fecb72158d9f2cca13f35757fe77904c0f1`. De laatste codewijziging is #80 op `9b2069a000c9126d84644dc729c8506180343b84`; de commits daarna wijzigen alleen deze overdracht/auditdocumenten.

PR #170 / `claude/m55-loader-2026-12-28` staat nog op zijn oorspronkelijke loadercommit `1aad321bb9c343398f04f8d6e1345e8bf0db9494` en is nu **1 commit ahead / 35 commits behind** de actuele #169 branch, met merge-base `706a7b4454a662ea35825089286d8e19989b33e8`.

De loaderpatch is inhoudelijk een aparte drie-bestandenwijziging:
- `.github/workflows/m55-fm1-target-build.yml`
- `firmware/build.sh`
- `firmware/patches/fm1-base-loader-dual-jedec.patch`

PR #170's eerdere targetbuild- en host-PASS blijven bewijs op zijn eigen oude basis. Ze bewijzen niet dat de loaderpatch op de latere #169 HEAD toepast. De loaderpatch moet daarom na akkoord gericht op de actuele #169 HEAD worden gerebased/overgezet en opnieuw host/target/package getest. Niet de volledige #170-branch samenvoegen en niet als onderdeel van #169 beschouwen voordat dat gebeurd is. Mask-ROM/rescue blijft HARDWARE-PENDING.


## 18. Standalone webplayer bundle bijgewerkt en gevalideerd

De #88 dual-911 fix is ook in `dist/m55-pocket.html` bijgewerkt. De bundle bevat twee embedded copies van de worklet (plain-text source en executable script); beide zijn exact bijgewerkt met de nieuwe `triggerPrev`-reset.

Een expliciete host-CI-regressie is toegevoegd:
- `tests/engine.test.js` controleert dat de standalone bundle exact twee actuele dual-911 retriggerregels bevat.
- `.github/workflows/m55-fm1-host.yml` controleert dezelfde bundle en volgt nu ook wijzigingen aan `web/m55-worklet.js`, `tests/engine.test.js`, de dual-911 parityfixtures en `dist/m55-pocket.html`.

CI op #169 HEAD `df5c61a01059d505db0bde59620b30af4b06f4cd`:
- Host validation run 52393766669: **SUCCESS**, inclusief JS-engine regressies, standalone bundle consistency, C/JS 911 parity, S960, app harnesses, benchmark, firmware acceptance en USB-host-audio.
- Persistence run 52393766665: **SUCCESS**.
- Target run 52393766650: targetjob **SUCCESS**; FM1Kit package/recovery audit **QUEUED**.

Dit is de laatste code-/workflowtestbasis in de actuele #169 branch; daaropvolgende commits in de rapportage zijn documentatie-only. De bundle is bronconsistent op de twee ingebedde workletkopieën.
