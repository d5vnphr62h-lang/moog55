# Overdracht aan ChatGPT — van losse voorstellen naar één firmware

Datum: 28-12-2026. Van: Claude, in opdracht van de eigenaar. Roadmap: issue #168.

## Opdracht van de eigenaar
Voeg alles wat waarde heeft samen en ga verder richting firmware die de Moog System 55 zo dicht mogelijk benadert: alle FM-1-bediening benutten, zoveel mogelijk modules, de twee nieuwe patches, minstens 2 stemmen via de 952.
Voorstellen die eerder opzij zijn gelegd zijn het onderzoeken waard. **Geen voorstel mag nog stil verdwijnen.**

## Startpunt
`claude/m55-base-2026-12-28` (draft #169). Code-HEAD e46f8db: host-CI, opslagharness en targetbuild geslaagd (zie #168). Niet op hardware getest.

## Werkregels
1. Werk op #169 of een tak daarvan. Eén PR/onderwerp per stap; na elke stap tests + notitie in #168.
2. Elke open PR uit de bijlage krijgt een vonnis: **OVERNEMEN**, **TESTEN**, **AL AANWEZIG** of **AFWIJZEN** — met reden en bewijs (SHA, bestand, test). "Niet van toepassing", "HOLD" of "later" zonder reden telt niet.
3. "Conflict" betekent: handmatig overzetten, niet overslaan. Controleer eerst of de inhoud al via een andere route aanwezig is.
4. Niet "alles blind mergen": niets naar `main`, niets verwijderen, geen licentiewijziging en geen flash zonder akkoord van de eigenaar.
5. Geen nieuwe audit of nieuw voorsteldocument zolang een bestaand voorstel over hetzelfde onderwerp geen vonnis heeft.

## Eerst beoordelen (in deze volgorde)
| # | Onderwerp | Waar | Wat moet er gebeuren |
|---|---|---|---|
| 1 | Tweede stem via 952 (DUO) | #165, #162 notitie 3 | #165 is alleen mono-retrigger. Bouw laag→stem 1, hoog→stem 2; meet CPU. |
| 2 | Dubbele audio bij USB-hostweergave | #116 | Niet in #169. Controleer of de fout nog bestaat en neem de fix over. |
| 3 | Panic-replay en patchbereiken / CC / StateSync | #110–#112, #115, #117 | #109 en #106 zitten erin; de rest niet. Vonnis per PR. |
| 4 | Scherm zoals de webplayer (modulediagram, grafieken) | #160, #162 INT-2 | Knopvakken zitten erin; diagram ontbreekt. |
| 5 | Loader met dual-JEDEC-controle | integrate/gemini-audit-2026-12-28, #162 INT-3 | Eerst herstellen: UBOOT nooit blokkeren, JEDEC herlezen. |
| 6 | Vrij patchbare geluidsweg | #134, #139, PatchGraph-planner op integratietak | Planner stuurt de audio nog niet aan; module-ID's vastleggen. |
| 7 | Ontbrekende modules 911A, 995, 994, 904B, 914, 961, 962, 921A/B | #167, #17, #16 | Eén module per keer, met bedieningsschema (alle knoppen zijn al in gebruik: pagina's/SEL). |
| 8 | 64-staps meersporige sequencer, CI-opsplitsing | #167 | Vonnis; na eerste flash. |
| 9 | Webemulator-test faalt | #162 WP1-1 t/m 4 | Test bewaart laatste framebuffer; EDIT ≥80 ms. |
| 10 | Bluetooth, CPU, geheugen, scherm op echte FM-1 | — | Nooit bewezen. Meten bij eerste flash, niet opnieuw onderzoeken op papier. |

Eerste flash: pas met computer als vangnet, chip-ID en volledige back-up (#162 notities 7 en 8).

## Bijlage: open PR's t.o.v. e46f8db
Bepaald met git (volledige geschiedenis). "Al aanwezig" = head-commit zit in #169. "Schoon/conflict" = proefmerge; zegt niets over kwaliteit.

| PR | Stand | Titel | Vonnis |
|---|---|---|---|
| #167 | conflict | [Draft] Reconcile prior M55 proposals and add missing research plans | |
| #166 | conflict | Add PULSE VAR and SOLAR BRASS VAR patches | |
| #165 | al aanwezig | [Draft] Add bounded 952-inspired mono retrigger controller | |
| #164 | schoon | [Draft] Docs: Moog55 repository cleanup and cross-project audit | |
| #163 | al aanwezig | Draft: bound fm1-base BLE diagnostic formatting | |
| #161 | schoon | [Draft] Docs: shared FM-1 verification method for M55 | |
| #160 | al aanwezig | FM1: volledig scherm en knopvakken zoals de webplayer | |
| #158 | schoon | [Draft] Docs: define MIDI event identity and state reconciliation revi | |
| #157 | schoon | [Draft] Test: harden S960 boundary and stereo clipping regressions | |
| #156 | schoon | [Draft] Docs: map PR #150 host evidence and remaining gates | |
| #153 | conflict | [Draft] CI: use Intel macOS runner for FM1Kit audit | |
| #150 | al aanwezig | [Draft] M55 firmwarekandidaat: #149 + #103 + #105 + #93 | |
| #149 | al aanwezig | [DRAFT] Add isolated M55 user-patch persistence audit harness | |
| #145 | conflict | draft: RemoteFM1 production opt-in with release safety | |
| #144 | conflict | draft: add isolated RemoteFM1 runtime adapter | |
| #143 | conflict | draft: selectively port RemoteFM1 protocol modules | |
| #142 | conflict | Document M55 boundary to generic FM-1 interop proposal | |
| #141 | conflict | [Draft] docs: Moog Modeler 55 project status and handover | |
| #140 | conflict | [Draft] fix: protect RemoteFM1's 27 musical keys from MIDI Learn | |
| #139 | conflict | [Draft] test: PatchGraph R-05 legacy adapter fixture parity | |
| #137 | conflict | [Draft] Prepare independent Gemini second-pass audit package | |
| #135 | conflict | [Draft] Document Roland audit applicability for Moog55 | |
| #134 | conflict | [Draft] Ontwerp: vrij patchbare geluidsweg (mixer, VCF, VCA) | |
| #133 | conflict | [Draft] Kabinetscherm: stijlen toepassen en kabels zichtbaar maken (op | |
| #132 | conflict | [Draft] #131 met herbouwde standalone bundel (27-toetsenbeveiliging) | |
| #130 | conflict | [Draft] FM-1 automatic MIDI identification and control-map contract | |
| #129 | conflict | [Draft] integration: PR #125 PWM parity + PR #128 DSP readiness | |
| #128 | conflict | [Draft] audit: enforce M55 v2 DSP readiness checks (#127) | |
| #126 | conflict | [Draft] Werklog en kleine correcties op PR #120 | |
| #125 | conflict | [Draft] firmware: close C/JS PWM patch-cable parity gap | |
| #124 | conflict | [Draft] webplayer: interactive System 55 cabinet and patch cables | |
| #122 | conflict | [Draft] M55 v1.2 general architecture and integration contract | |
| #120 | conflict | [Draft] M55 v1.2 A2 + strict JSON validator reconciliation | |
| #118 | conflict | [Draft] M55 v1.2 isolated A+C registry and simulator prototype | |
| #117 | conflict | fix(build): fetch pinned AC79 SDK commit from stable mirror | |
| #116 | conflict | fix(firmware): prevent double audio during USB host playback | |
| #115 | conflict | fix(firmware): enforce 16 total M55 preset positions | |
| #114 | conflict | Document FM-1 BLE platform findings relevant to Moog55 | |
| #113 | conflict | docs: record Harbor Android audio real-time lessons | |
| #112 | conflict | feat(web-midi): integrate M55 parameter StateSync and reconnect flow | |
| #111 | conflict | feat(firmware): add transactional MIDI parameter state sync | |
| #110 | schoon | feat(midi): add versioned M55 parameter snapshot codec | |
| #109 | al aanwezig | Fix P1 panic queue replay and DSP patch range truncation | |
| #108 | conflict | docs: record stock V16 one-way FM-1 MIDI finding | |
| #107 | conflict | fix(webplayer): hint when custom FM-1 panel traffic uses STOCK profile | |
| #106 | al aanwezig | Add bounded MIDI CC control input and prioritized note releases | |
| #105 | al aanwezig | Clarify M55 preset bank: 16 stored patches plus INIT working buffer | |
| #104 | al aanwezig | FM-1 panel MIDI control output | |
| #103 | al aanwezig | feat(dsp): add ordered 921B hard sync between oscillators | |
| #102 | al aanwezig | feat(dsp): integrate dual 911 envelope parity in webplayer | |
| #93 | al aanwezig | feat(webplayer): prioritize Android and desktop MIDI compatibility | |
| #92 | al aanwezig | feat(dsp): extract 921A/921B oscillator waveform core | |
| #91 | al aanwezig | feat(dsp): extract 904A ladder filter into a tested module | |
| #89 | conflict | fix: align web FX time controls with FM-1 firmware | |
| #88 | conflict | fix: preserve dual 911 retriggers inside active trigger pulse | |
| #87 | conflict | feat: expose dual 911 envelopes in the FM-1 web editor | |
| #82 | conflict | fix: prevent late Moog 960 catch-up bursts and short gates | |
| #81 | al aanwezig | feat: integrate dual 911 envelopes into native M55 Pocket firmware | |
| #80 | conflict | test: verify dual 911 C and AudioWorklet sample parity | |
| #79 | al aanwezig | ci: add iPhone FM-1 package audit and install path | |
| #78 | al aanwezig | dsp: add stereo render path and webplayer parity | |
| #77 | al aanwezig | firmware: native Moog 960 sequencer and FM-1 editor | |
| #75 | conflict | Fix RemoteFM1 panel CC channel decoding | |
| #74 | schoon | Architecture: universal FM-1 MIDI control paths | |
| #72 | al aanwezig | firmware: first native M55 FM-1 prototype | |
| #67 | conflict | M55 Pocket: integrate PR #56/#59/#60 and add editable patch graph | |
| #60 | conflict | Fix MIDI channel ownership, C/JS parity and implement the patch bank | |
| #59 | conflict | M55 Pocket: iOS-safe diagnostics, opt-in telemetry and FM-1 plug-and-p | |
| #58 | conflict | M55 Pocket: add passive iPhone diagnostics to the live webplayer | |
| #57 | conflict | M55 Pocket: opt-in diagnostics telemetry and runtime-aware FM-1 MIDI p | |
| #56 | conflict | Audit remediation: fail-closed tests, dual 911 and note ownership | |
| #50 | conflict | Issue #46: define independent EG-A / EG-B integration contract | |
| #43 | conflict | Apply Moog black, silver, orange and ochre LCD palette | |
| #35 | schoon | Fix POSIX clock declarations in host benchmark | |
| #34 | schoon | Add complete M55 Pocket conversation handoff | |
| #33 | conflict | Apply Moog-inspired palette to FM-1 LCD | |
| #32 | schoon | audit: evaluate Gemini C11 repair report and define implementation gat | |
| #31 | schoon | docs: audit FM-1 public API and Gemini repair ZIP | |
| #30 | schoon | docs: focused Claude handoff for real System 55 implementation | |
| #29 | schoon | Review Gemini C11 engine candidate and prepare focused follow-up audit | |
| #25 | schoon | Add concrete Gemini M55 engine implementation task | |
| #24 | schoon | docs: Gemini review brief for M55 Pocket architecture contract | |
| #23 | schoon | docs: focused Gemini second-pass audit brief | |
| #22 | schoon | docs: maintainer cross-check of fm1-base audit | |
| #21 | schoon | docs: add Gemini fm1-base firmware audit brief | |
| #20 | schoon | docs: triage Gemini review for firmware path | |
| #19 | schoon | docs: complete M55 Pocket handoff for Claude and Gemini | |
| #18 | schoon | docs: organise repository map and set licensing policy | |
| #17 | conflict | docs: Gemini collaboration guide and source-checked 1974 System 55 cat | |
| #16 | conflict | feat: first executable System 55 module graph DSP slice | |
| #15 | conflict | audit: verify Claude handover, upstream licenses and C engine | |
| #14 | schoon | docs: code- en licentie-audit M55 Pocket / RemoteFM1 | |
| #13 | conflict | test: add RemoteFM1 MIDI and AudioWorklet test page | |
| #12 | schoon | docs: RemoteFM1, volledige Moog-modulatie en flashbare firmware | |
| #9 | schoon | docs: note that Bluetooth has not been tested | |
| #8 | schoon | docs: voeg Gemini-projectinstructies toe | |
| #3 | schoon | docs: audit M55 Pocket repository and platform feasibility | |


---

## ChatGPT-reconciliatie en teststatus — 28-12-2026

De volledige inhoudelijke motivering van de 97 PR-vonnissen staat in [docs/audits/PR_RECONCILIATIE_EN_TESTPLAN_2026-12-28.md](audits/PR_RECONCILIATIE_EN_TESTPLAN_2026-12-28.md). De tabel hierboven is alleen de index; de nieuwe audit werkt per PR de inhoud, bewijsgrens en resterende actie uit.

Samenvatting vonnissen: **24 AL AANWEZIG, 11 OVERNEMEN, 41 TESTEN, 21 AFWIJZEN**. PR #166 is gecorrigeerd: de twee patchbestanden zijn in #169 opgenomen met dezelfde Git blob-SHA; de eerdere uitspraak dat er geen gemeenschappelijke basis was, was onjuist. De volledige merge van #166 is niet nodig om die twee bestanden te behouden.

### Nieuwe Claude-input: PR #170 loader

Claude heeft PR #170 geopend vanaf #169 HEAD `706a7b44`, op branch `claude/m55-loader-2026-12-28`, commit `1aad321bb9c343398f04f8d6e1345e8bf0db9494`.

- Targetjob run 52389557776: SUCCESS, inclusief loaderpatch-toepassing en package generation.
- Hostvalidatie run 52391133309: SUCCESS.
- FM1Kit static package/recovery audit: QUEUED.
- Geen fysieke JEDEC-, loader-, UBOOT- of rescue-test. De statische grep-check is geen runtimebewijs.
- PR #170 blijft een afzonderlijke Draft; niet stilzwijgend opnemen in #169.

### Huidige #169 CI

Op HEAD `706a7b4454a662ea35825089286d8e19989b33e8`:
- Hostvalidatie run 52389382632: SUCCESS.
- User-patch persistence run 52389382646: SUCCESS.
- Targetjob run 52389382706: SUCCESS.
- Afhankelijke FM1Kit package/recovery audit: QUEUED.

### Volgende gerichte teststappen

1. Definitieve status van beide queued FM1Kit-jobs verkrijgen; #153's Intel-runner alleen overnemen na bevestiging dat runnerlabel en capaciteit beschikbaar zijn.
2. #82 S960 schedulerfix gericht porten en host + target testen.
3. #128 filterstabiliteits- en voice-steal-gates toevoegen aan de huidige engine-testketen.
4. #157 persistence- en #88/#80 dual-911 regressies apart porten en testen.
5. DUO via #165 als expliciete eigenaarseis ontwerpen en testen; #165 zelf blijft mono-retrigger.
6. PatchGraph productie-renderer en modulediagram blijven open; de huidige graph-planner is geen audiograph.

Geen merge naar main, geen flash, geen licentiewijziging en geen PR's gesloten.


### Uitvoering na de reconciliatie — S960 (#82)

De gerichte schedulerfix uit #82 is toegevoegd aan deze basistak in commit `5700603d6b088635283a9c84d12eac103e522905`:
- helper `firmware/app/s960_scheduler.h`;
- zeven unit assertions in `firmware/app/tests/s960_scheduler_test.c`;
- `app.c` gebruikt re-anchor na halve stage en berekent gate-off vanaf dispatch;
- hostworkflow voert de nieuwe unit-test uit.

Lokale strikte C11-unit-test: **PASS**. GitHub CI op exacte commit: push-host run 52391812708 IN_PROGRESS; PR-host run 52391818011 QUEUED; target run 52391818114 QUEUED; persistence run 52391818113 QUEUED. De fix blijft CI-PENDING tot die jobs eindigen. Zie het auditrapport voor de volledige teststatus.


S960-testresultaat op commit `5700603d6b088635283a9c84d12eac103e522905`: push-host run 52391812708 **SUCCESS** (schedulerstap SUCCESS), PR-host run 52391818011 **SUCCESS**, persistence run 52391818113 **SUCCESS**, targetjob van run 52391818114 **SUCCESS**. De afhankelijke FM1Kit-audit staat nog **QUEUED**. De schedulerfix is CI-PROVEN voor deze host/persistence/target gates; hardware timing blijft open.


### DSP-readiness #128 — testuitbreiding gestart

De volgende stap is toegevoegd zonder productie-DSP te wijzigen:
- `engine-c/test_m55_filter_stability.c`: 60 filtercombinaties met finite/saturation assertions.
- `engine-c/test_m55_voice_steal.c`: release-first en oldest-held fallback.
- Beide tests toegevoegd aan strict-C11 `build_and_test.sh` en ASan/UBSan-tests; ook opgenomen in `run_sanitizers.sh`.
- HEAD: `ce95efde5183e3fab0008bff89d888c8e635d356`.

CI: host run 52392064363 QUEUED; target run 52392064462 QUEUED; persistence run 52392064364 QUEUED. Deze testuitbreiding blijft CI-PENDING tot exacte runs slagen.


DSP-readiness #128 is now CI-PROVEN on corrected HEAD `947ea8fcaed22ddaa2ccb4dfcd7742c42df80262`. The first run failed only because the upstream test used stale field `vcf_s`; it was adapted to current `vcf.stage`. Corrected host run 52392213604 **SUCCESS** (including 60 filter combinations, voice-steal, ASan/UBSan and S960 test); persistence run 52392213544 **SUCCESS**; targetjob run 52392213590 **SUCCESS**. FM1Kit package/recovery audit remains QUEUED.


### PR #157-regressies — uitgevoerd op 707ee52

- Stereo near-clipping/fold-down regression toegevoegd aan `engine-c/test_m55_dsp_regression.c`.
- Schema-2 S960 legacy clock boundary toegevoegd aan persistence harness: 20.0 Hz accepted, nextafter(20.0) en 25 Hz rejected.
- Persistence run 52392501607: SUCCESS (log bevat `PASS M55-S960-LEGACY-CLOCK-BOUNDARY`).
- Host run 52392501701: canonical engine suite en alle hoststappen SUCCESS.
- Targetjob run 52392501728: SUCCESS.
- FM1Kit package/recovery audit blijft QUEUED.


### PR #88 dual-911 retriggerfix — CI-PROVEN op 7a1a8743

C-engine en AudioWorklet resetten nu beide `trigger_prev`-flags bij iedere Note On in dual-911 mode. C- en JS-regressietests bewijzen retrigger binnen de actieve 1 ms triggerpuls. Host validation run 52392785324 **SUCCESS**, inclusief C-engine suite, JavaScript AudioWorklet tests en overige hostchecks. Targetjob run 52392785260 **SUCCESS**; FM1Kit-audit QUEUED. Persistence run 52392785205 was nog IN_PROGRESS bij de laatste check (fm1-base storage job SUCCESS).


### PR #88 / #80 dual-911 regressies — CI-PROVEN

Op #88 HEAD `7a1a8743`: C- en JS-retriggertests geslaagd in host run 52392785324; persistence run 52392785205 inmiddels SUCCESS; targetjob run 52392785260 SUCCESS; FM1Kit-audit QUEUED.

Op #80 parity HEAD `9b2069a000c9126d84644dc729c8506180343b84`:
- 10-seconden C/AudioWorklet paritytest (480.000 samples per EG) toegevoegd en in hostworkflow uitgevoerd.
- Host run 52393071244 SUCCESS; persistence run 52393071315 SUCCESS; targetjob run 52393071258 SUCCESS.
- FM1Kit package/recovery audit blijft QUEUED.


### WP1 WASM-emulator — apart houden van #169

De bestaande branch `experiment/m55-wp1-wasm-emulator-2026-12-27` is HEAD `c6a68ed` en is 22 commits ahead / 108 behind de actuele #169-basistak (merge-base `d6c6675`). De eerdere WASM/browser PASS (run 52180277163) hoort bij oudere HEAD `60f39ee`, niet bij de huidige branch of #169.

WP1-smoketest bevat nog de vier bekende gaten: framebuffer overschrijven na 120 ms, ongeldige -1-baseline, pointerpress korter dan 80 ms en slechts één toets/OCT+ met alleen aria-statecontrole. De laatste WP1-head heeft geen aangetoonde nieuwe geslaagde workflowrun. Niet samenvoegen met #169; eerst testfixes en een nieuwe exacte-HEAD WASM-run op de aparte branch.

### Hardware- en packagegates

FM1Kit package/recovery audit blijft QUEUED op recente #169/#170 targetruns. Geen fysieke flash of hardwaretest. JEDEC is niet gemeten; Android readback is geen bewezen restore. Eerste flash blijft geblokkeerd totdat een computer of onafhankelijke bewezen rescue/restore-route beschikbaar is. DUO via 952 en PatchGraph-productierenderer blijven open.


### Actuele HEAD en PR #170-basiscontrole

Actuele #169 HEAD: `43068fecb72158d9f2cca13f35757fe77904c0f1`. De laatste codewijziging is #80 op `9b2069a`; latere commits wijzigen alleen audit-/handoffdocumentatie. Alle host/persistence/targetjobs op 9b2069a zijn groen; FM1Kit-audit blijft QUEUED.

PR #170 staat nog op loadercommit `1aad321`, met merge-base `706a7b44`; tegenover de actuele #169 branch is #170 **1 ahead / 35 behind**. De eerdere #170 target/host PASS geldt alleen op die oude basis. Loaderpatch moet na akkoord gericht op de actuele #169 HEAD worden overgezet en opnieuw getest. Geen branchmerge zonder die stap; mask-ROM/rescue blijft HARDWARE-PENDING.


### Standalone bundle en laatste testbasis

De dual-911 retriggerfix is ook bijgewerkt in beide ingebedde workletkopieën van `dist/m55-pocket.html`. Host-CI controleert nu de standalone bundle en volgt wijzigingen aan de JS-worklet, engine-tests, parityfixtures en dist-bundle.

Laatste code-/workflowtest-HEAD: `df5c61a01059d505db0bde59620b30af4b06f4cd`:
- Host validation run 52393766669: **SUCCESS** (C, JS, standalone bundle consistency, dual-911 parity, S960, app harnesses, benchmark, firmware acceptance, USB-host-audio).
- Persistence run 52393766665: **SUCCESS**.
- Target run 52393766650: targetjob **SUCCESS**.
- FM1Kit package/recovery audit: **QUEUED**.

De latere commits tot de huidige branch HEAD wijzigen alleen documentatie. Geen fysieke hardwarevalidatie.
