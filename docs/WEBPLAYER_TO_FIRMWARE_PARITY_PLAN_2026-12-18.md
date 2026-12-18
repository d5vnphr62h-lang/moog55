# Webplayer → native FM-1 firmware parity plan

Updated: 18 December 2026 (native Moog 960 first port, pattern/arp/FX parity, stereo output design)

## Objective

Port the already implemented M55 Pocket webplayer instrument features into the native FM-1 firmware in controlled, testable slices. The FM-1 screen, 27-key layout and physical controls remain the fixed UI target. This is a feature-port plan, not a redesign.

The browser implementation is the behavioural reference, but not every browser implementation detail can be copied into a real-time embedded target. The C DSP and firmware scheduler remain native, allocation-free and deterministic. No GPL-3.0-only Felucca/Fune/RemoteFM1 code is copied.

## Current native foundation

- 44.1 kHz, 256-frame audio callback: one callback block is 5.805 ms.
- The FM-1's nominal 360 MHz clock represents about 2.09 million CPU cycles per callback; 396 MHz represents about 2.30 million cycles. These are theoretical budgets, not measured M55 execution costs.
- The Moog 960 feature branch host acceptance passed in run 50381941586; the PI32v2 target package passed in run 50381941614. Latest linker report: flash 175,860 bytes; RAM .data+.bss 40,076 bytes; pool 225,804 / 344,064 bytes (118,260 bytes remaining); RAM text 3,752 bytes; app slot 581,564 bytes. These are static build figures only; no PI32v2 render-time measurement.
- Remaining reported capacity: RAM 58,228 bytes; pool 119,924 bytes; app slot 409,476 bytes. The fixed delay ring uses 115,202 bytes and the Schroeder reverb buffers use 29,956 bytes. Do not treat all remaining pool as free: stack, runtime, DMA and future state reservations still need accounting.
- The host simulator reported 0.6% render time in the latest firmware acceptance run; this is host CPU only, not a PI32v2 timing measurement. Development artifact ID 17250424159; m55pocket.fwsc SHA-256 5da0b5a317f46845b84980a203d06d0d7aab6291c0bfc7b7dbeab5508b80e7b5; artifact ZIP SHA-256 7e230492b1e581617ca65c5c1205d66359738bf75e199ed0ef7bcd29b8fdf4ce.
- Native renderer already contains three band-limited VCOs, white/pink noise, mixer, calibrated 4-pole ladder filter, ADSR envelope, VCA, LFO, glide, cable-based CV/FM modulation, event and patch queues, and up to eight engine voices.
- The first FM-1 firmware uses a mono safety cap even when a factory patch's source metadata says polyphonic. Polyphony is gated on worst-case device timing.

## Factory patch bank — implemented in this development branch

The native firmware now loads all 12 canonical factory patch JSON files into a generated C table. The JSON files remain the source of truth; `firmware/generate_factory_patches.py` regenerates `firmware/app/factory_patches.c` on every build.

- 12 factory slots: LUCKY MAN, TOMITA CHOIR, FRANKEN SWOOSH, POP CORN, ALIEN DRONE, MONO GLIDE, MODULAR FX, ENGINE IN G, LEAD SEQ, EPIC BRASS, KARN EVIL 9 SEQ, TD SCHULZE SEQ.
- INIT is a separate thirteenth working buffer, selected with HOME.
- Factory patch parameters currently ported: oscillator waves/tuning/PW/FM, oscillator mix, noise type/level, LFO shape/rate/PMD/AMD, ADSR, filter cutoff/resonance, VCA curve/level, glide, mono/poly metadata and supported patch cables.
- The first target firmware intentionally forces all patches to mono until target CPU headroom is measured.
- The native 16-step pattern sequencer, physical-key/external-MIDI arpeggiator, drive/delay/reverb and first native Moog 960 scheduler/editor are implemented in this development branch. The 960 host acceptance and PI32v2 target package both pass; no physical FM-1 validation has been performed.
- Four persistent user slots are now implemented and host-simulator tested. Each has an independent fm1-base A/B storage object with CRC and torn-write protection. Do not repurpose OBJ_SETTINGS; the first three object IDs remain stable.


## Native FM-1 editor — first slice implemented

The current firmware branch now exposes a compact 240×240 parameter editor using the existing FM-1 controls; the physical layout is unchanged.

- **EDIT** toggles edit lock/unlock. K1–K4 detents are drained while locked so stale movement cannot be applied after unlocking.
- **SEL** cycles eight pages: VCO1, VCO2, VCO3, MIX, VCF, EG, LFO and VCA/OUT.
- **ENV**, **LFO** and **GLO** jump directly to their respective pages. **B_FX** opens the FX page; a second press toggles to REVERB.
- VCO pages: waveform, base frequency, pulse width and FM index.
- MIX: VCO1/2/3 levels and noise mix. VCF: cutoff and resonance (K3/K4 reserved). EG: attack, decay, sustain, release. LFO: waveform, rate, PMD and AMD. VCA/OUT: curve, VCA gain, glide and master gain.
- Frequency/time controls use bounded relative increments; all exposed parameters are clamped to defined ranges.
- The UI owns ui_patch in the main loop. Every edit is submitted with m55_engine_try_set_patch; if the bounded SPSC queue is full, the latest desired patch remains pending and is retried on later main-loop passes. The UI never reads engine.current_patch concurrently.
- The INIT buffer (base_patch) is updated when INIT is edited. Factory slots are not overwritten on disk; their edits are working-buffer changes and disappear when another preset is loaded. Four persistent user slots now exist; physical reboot/power-loss testing remains outstanding.
- Host acceptance exercises EDIT lock, K1 waveform edit, SEL page cycle and ENV/LFO/GLO jumps. The host simulator result is not a physical screen/encoder validation.



## Persistent user patch slots — implemented

The native preset selector now has 17 positions: 12 factory patches, INIT, then USER 1–4. The first three storage object IDs are unchanged (settings, panel calibration, BLE); four new objects were appended after them.

- Object IDs: OBJ_USER_PATCH0..OBJ_USER_PATCH3.
- A/B sector bases in APP_STORE_MAP: 0x97000, 0x99000, 0x9B000 and 0x9D000. Each object owns two 4 KiB sectors. The pinned fm1-base build's store-placement checks passed; the selected data window is 0x97000..0x9FFFF, outside the sample slots and below the update-loader staging area.
- Each record carries magic M5UP, schema version 2 and the complete `m55_saved_patch_t` payload: DSP patch plus 16×16 patterns, arp settings, 960 metadata and FX parameters. Schema-1 DSP-only records are migrated on load using the INIT auxiliary template. The platform store supplies CRC validation, A/B copy selection and torn-write safety. Schema must be bumped if the serialized layout/meaning changes.
- The record is validated before use (enum/range/cable checks). Member-wise copying zeroes struct padding for deterministic records. An absent/invalid slot falls back to the INIT template.
- SAVE on USER 1–4 writes the selected patch and then saves the selected preset/basic settings. SAVE on factory/INIT retains its existing basic-settings behaviour; it does not overwrite factory data.
- The host acceptance script verifies selecting an empty USER 1, editing a VCO waveform, saving, switching to USER 2 and reloading USER 1 with the saved value.
- This is host-simulator and target-build evidence only. Physical reboot/power-cut behavior and actual FM-1 flash writes still require owner testing after device identity and recovery gates.

## Native 16-step pattern sequencer — first port implemented

The native firmware now loads the full 16-pattern bank from each canonical patch JSON and runs the pattern-sequencer mode on the FM-1. It is not the Moog 960.

- Timing: `plat_ticks24()` at 24 MHz on hardware; the host simulator uses its virtual `plat_ms()` clock converted to 24 MHz ticks so scripted waits remain deterministic.
- The scheduler processes at most one step per main-loop pass. If the main loop stalls by more than two step intervals it skips stale events rather than bursting catch-up notes. Unsigned deadline subtraction is wrap-safe for the bounded intervals.
- Gate-off is scheduled in the main loop; note-offs have explicit source ownership and are also sent to USB/BLE MIDI. Repeated notes close the previous gate before reopening it. Stop/panic releases the active step note.
- B_SEQ opens/closes the sequencer editor. ALGO selects one of 16 patterns; SELECT chooses one of 16 steps. On the step page K1 edits pitch, K2 toggles gate/rest, K3 toggles accent, and K4 changes pattern length. SEL switches to the settings page where K1–K4 edit tempo, rate, gate and swing.
- REC captures physical-key presses and external USB/BLE/TRS MIDI Note Ons into successive steps, including velocity-based accents, and advances the cursor. PLAY/STOP starts/stops the pattern. Quantization and note-duration/gate capture remain outstanding.
- The Moog 960 uses a separate runtime from the digital 16-step pattern sequencer. It implements three 8-stage rows, 2/4/8 V ranges, NORMAL/SKIP/STOP, 8/16/24-stage chaining, row-1/2/3 pitch progression, row-2/3 internal CV sources, optional row-3 timing, 5 ms minimum gate and bounded no-burst recovery. It uses the existing 240×240 FM-1 screen and encoders. Host acceptance passes for KARN EVIL 9 playback, its two internal CV values, 8/16/24-stage chain progression, SKIP/STOP behaviour and editor/playhead controls; the PI32v2 target package also compiles and packages successfully. Physical FM-1 behaviour is not yet validated.

## Native arpeggiator — first physical-key implementation

- Implemented seven modes: UP, DOWN, INCL, EXCL, RAND, ORDER and REPEAT; 1–4 octaves; latch; BPM, rate, gate and swing settings.
- B_ARP toggles arp, ALGO selects mode, SELECT sets octave span, SEL opens timing settings, REC toggles latch. The scheduler shares the 24 MHz / virtual-host clock adapter with the pattern sequencer.
- Physical held keys are transferred from direct-play ownership into arp ownership on enable and restored on disable. Separate output-note ownership prevents one local source from sending Note Off while another still owns the pitch. Stop/panic releases the active arp gate.
- Host tests cover modes, limits, latch, deterministic UP ordering, stop release and mutual exclusion with the sequence editor.
- External MIDI capture is now implemented for USB, BLE and TRS input. Each source/channel has independent per-note ownership; duplicate pitches from multiple sources remain held until the final source releases. MIDI notes already held when ARP starts are transferred into arp ownership and restored to direct-play ownership on stop. Physical and MIDI owners of the same pitch are reference-counted separately, including octave changes on a held physical key. Host acceptance covers source overlap, pre-held note transfer, stop restoration and octave changes. MIDI clock sync and latch persistence of runtime enabled/disabled state remain outstanding. Arp settings themselves are saved in schema-2 user patch state.
- Host acceptance covers pattern mode, tempo persistence through USER slot save/reload, playback gate activation/release, and the native 960 playback/CV path. The PI32v2 target package compiles and packages the scheduler; no PI32v2 runtime timing measurement or physical FM-1 listening test exists yet.

## Native drive, delay and reverb — first FX port implemented

The native FX path now covers the three browser effects that fit the current FM-1 memory budget. Parameters remain in the schema-2 auxiliary patch state; factory JSON, INIT and USER 1–4 use the same source-of-truth path.

- UI: B_FX selects the FX page; a second press toggles to REVERB. With EDIT enabled, FX K1=drive, K2=delay mix, K3=delay time (10–1200 ms), K4=delay feedback. REVERB K1=mix and K2=decay (0.1–6.0 s).
- Threading: the main loop converts ui_aux.fx into m55_fx_params_t and submits it through a separate SPSC effect queue. The audio callback is the sole consumer and applies updates at block boundaries. A full queue leaves a pending update to retry; no main-loop write touches audio-thread FX state.
- Drive: tanh(k*x)/tanh(k), k=1+14*drive, with 2× linear interpolation and a 3-tap low-pass decimator. This approximates the browser WaveShaperNode oversample='2x' path; it is not bit-identical.
- Delay: fixed 1.2 s mono ring at 48 kHz, stored as dithered Q15/16-bit samples (115,202 bytes). Feedback is bounded to 0.9 and passes through a 3.8 kHz one-pole low-pass; dry gain follows 1−0.35×mix.
- Reverb: four fixed comb lines and two all-pass diffusers (29,956 bytes of float state), with decay-derived feedback and 6.5 kHz damping. This is a compact Schroeder approximation, not the browser's convolution impulse response.
- DSP regressions cover drive signal change/queue bounds/sanitization, delay echo/feedback/max-time bounds and reverb tail/output bounds. FM-1 host acceptance covers page editing, queue application and USER-slot save/reload.
- No PI32v2 runtime timing or physical listening test has been performed. The target build proves memory layout and packaging only.
## Webplayer feature inventory and port status

| Webplayer feature | Native C/firmware status | Next work |
|---|---|---|
| VCO1–3, four waveforms, tuning, pulse width, FM | DSP core present; factory data now loaded | Physical listening, parameter editor |
| Noise white/pink and mix | DSP core present; factory data now loaded | Verify level and colour on hardware |
| 904A-style ladder VCF and resonance | DSP core present | PI32v2 stability/CPU and audio validation |
| ADSR / 911-inspired contour | ADSR present; not a full historical 911 contour generator | Port the additional contour stages only if the webplayer's actual patch behaviour needs them |
| LFO wave/rate/PMD/AMD | DSP core present | Parameter editor and MIDI CC mapping |
| VCA and glide | DSP core present | Parameter editor and note ownership tests |
| Patch cables / CV / FM | Core supports a bounded 12-cable patch graph and validates cable types | Port complete JSON cable parity; audit each endpoint's real DSP effect |
| Drive | Native bounded tanh waveshaper via SPSC FX queue; DSP regression and FM-1 UI/save tests pass | Measure PI32v2 worst-case CPU and listen on hardware; compare aliasing against webplayer reference |
| Delay | Native fixed 1.2 s dithered Q15 mono ring, feedback and 3.8 kHz low-pass; host DSP regression and FM-1 UI/save tests pass | Measure target CPU, noise floor and echo time on hardware |
| Reverb | Native four-comb/two-allpass Schroeder approximation; host DSP regression and FM-1 UI/save tests pass | Listen on hardware, validate decay range and tune density/damping against browser reference |
| 16-step pattern sequencer | Native scheduler + 16×16 pattern bank implemented; host tests pass | Improve step-edit UX, add MIDI recording/quantization and physical timing/audio tests |
| Arpeggiator | Native physical-key arp implemented: seven modes, 1–4 octaves, latch, tempo/rate/gate/swing; host tests cover UP order, latch, stop release and editor mutual exclusion | Add per-mode regression vectors, MIDI-input arpeggiation and external MIDI clock sync; physical FM-1 listening test |
| Moog 960 sequencer | First native port added: 3×8 stage model, 2/4/8 V ranges, NORMAL/SKIP/STOP, 8/16/24 chaining, row-2/3 internal CV events and row-3 timing; host acceptance and PI32v2 target package pass | Compare chained row progression, SKIP/STOP boundaries, row-3 timing curve and internal CV patch-cable response against webplayer; physical FM-1 listening still required. No analog CV hardware output is claimed |
| Patch edit pages / macros | Basic native editor plus FX and REVERB pages implemented | EDIT toggles parameter editing; SEL cycles VCO1/2/3, MIX, VCF, EG, LFO, VCA/OUT, FX and REVERB; ENV/LFO/GLO/FX jump to their pages. B_FX toggles FX/REVERB. K1–K4 edit the implemented drive/delay/reverb controls. Macro controls and cable editing remain outstanding |
| Record / sequence capture | REC captures physical-key and external MIDI Note On events; velocity >=112 records accent | Add quantization, note-duration/gate capture and overwrite rules |
| 12 factory + 4 user patch bank | 12 factory + INIT + four persistent full-state user slots implemented | Schema 2 stores DSP, 16×16 sequencer patterns, arp, 960 and FX metadata; schema-1 migration retained. Physical flash persistence/reboot still needs owner testing |
| MIDI learn / panel feedback | Existing MIDI note routing only; no full panel parameter mapping | Normalized adapter; standard CC/NRPN first, no proprietary decoder dependency |
| MIDI clock / external sync | Not implemented in firmware scheduler | Validate timestamp semantics and external clock loss/restart handling |
| Standalone USB audio / GarageBand | USB audio enabled in build, not physically tested | Owner's iPhone test: audio input separately from USB MIDI |
| AUv3 instrument | Separate iOS deliverable, not FM-1 firmware | Continue after embedded DSP interface stabilizes |

## Port order

1. **Factory bank and INIT** — done in this branch; host build must verify generated table and all 13 selectable indices.
2. **Basic patch editor** — implemented in firmware/app/app.c: K1–K4 parameter pages using the existing EDIT/SEL/ENV/LFO/GLO controls, with a main-loop-owned patch mirror and SPSC patch-queue handoff. The audio thread is never mutated directly. Remaining: fine tuning, complete module/cable editing and macro controls. Factory edits are working-buffer edits only; INIT is a separate RAM working buffer. USER 1–4 are durable A/B-store slots; SAVE while a USER slot is selected writes it. The physical flash/reboot path has not yet been exercised on an FM-1.
3. **16-step sequencer** — basic scheduler and 16×16 patch data implemented; next add MIDI recording/quantization, robust UI review and physical timing validation.
4. **Arpeggiator** — first physical-key implementation is done on the bounded main-loop scheduler. Next: per-mode golden vectors, optional MIDI-input arpeggiation, external MIDI clock sync and physical listening/ownership tests.
5. **Drive, delay and reverb** — all three are now implemented using a bounded SPSC FX queue, a 1.2 s Q15 delay ring and a compact Schroeder reverb. Next: measure PI32v2 worst-case CPU, verify target memory headroom under full firmware load, and listen/tune on physical hardware.
6. **Moog 960** — first native scheduler/editor port is on `firmware/moog960-8stage-2026-12-18`; host acceptance and PI32v2 target package pass. Next compare stage timing, chain progression, SKIP/STOP and CV response against the webplayer, then perform owner-controlled physical validation.
7. **MIDI learn, external clock and GarageBand acceptance** — test USB MIDI, BLE-MIDI, USB audio and physical feedback independently on the owner's iPhone.

## Stereo output — phase 1 renderer added; full stereo effects remain next

The C engine now has an additive `m55_engine_render_stereo_f32()` entry point; the existing `m55_engine_render_f32()` mono API is unchanged. The FM-1 app writes the stereo renderer's left and right samples independently into the interleaved 24-bit platform buffer. Polyphonic voices use a conservative pitch-based pan (MIDI note 60 centred, low notes left, high notes right); mono mode remains centred. The web AudioWorklet has the same panning rule, requests two output channels, and the standalone `dist/m55-pocket.html` bundle has been regenerated.

The stereo DSP path preserves mono fold-down before effects by adding the existing mono delay/reverb return equally to both channels. Thus the current native effects remain centred mono; they are not yet independent stereo delay/reverb. The browser's existing Web Audio effect nodes process the two channels independently. This is an intentional first slice, not a claim of bit-identical stereo FX.

Important hardware gate: `select_preset()` still forces `poly_mode = false` for all stock FM-1 presets until PI32v2 worst-case CPU timing is measured. Consequently, the current stock firmware preset path remains centred mono despite the new stereo API and output plumbing. Do not remove that CPU safety gate or claim audible FM-1 stereo until target profiling and owner-controlled hardware testing justify it.

Host regressions now verify that polyphonic pitch spread creates distinct L/R samples, mono fold-down matches the legacy mono renderer within tolerance, and monophonic output stays centred. The browser engine has matching regression cases. The full standalone bundle is regenerated from the canonical web sources. The pinned PI32v2 target package passes in run #124: image 176,464 bytes; RAM .data+.bss 40,076 / 98,304 bytes; pool 226,828 / 344,064 bytes (117,236 bytes remaining); RAM text 3,752 / 32,768 bytes. Firmware SHA-256: `32e539fc9f2e7a6981bae3f6afd56da1acd53a2f9386f5a8505312b4075e518f`. This is static build evidence only, not a target render-time measurement.

Next stereo work:
1. Add an explicit, persisted stereo-width/pan parameter with a deliberate patch-schema migration and a matching FM-1 editor control, without changing the existing 27-key chassis layout.
2. Measure worst-case PI32v2 render time and memory before enabling polyphony or adding more DSP load.
3. Design memory-bounded stereo delay and reverb. Keep the current 1.2 s mono Q15 delay until a stereo buffer budget is proven; a second full ring would add about 115 KB, close to the current remaining pool budget.
4. Verify mono fold-down, peak headroom, NaN handling, bounded CPU, left/right determinism and USB audio recording on a physical FM-1.
5. Keep firmware, worklet and standalone bundle changes in the same feature slice so channel count and pan semantics remain aligned.

The FM-1's interleaved stereo transport is now fed by a stereo-capable renderer, but the current stock preset path still forces mono. No physical FM-1 stereo listening or DAW recording test has been performed.

## Timing and memory rules

- A 256-frame block at 44.1 kHz lasts (256 / 44100 = 5.805) ms.
- At 360 MHz the theoretical total is (360,000,000 × 256 / 44,100 ≈ 2.09) million cycles per block; at 396 MHz ≈ 2.30 million.
- The native target currently uses one SPSC producer (main loop) and one audio consumer. Do not add a second queue producer or enable CPU2 without replacing the target synchronization model.
- Scheduler resolution is bounded by the main-loop cadence unless timestamped events are added to the engine. Use the platform's 24 MHz free-running clock, handle 32-bit wrap with unsigned subtraction, and do not replay a burst of missed steps after a stall.
- Every scheduled Note On must have a bounded Note Off path. Reserve output-queue capacity for Note Off/STOP/PANIC before sending more Note Ons.
- Never put patch decoding, flash writes, memory allocation, filesystem access, UI drawing or MIDI port enumeration in the audio callback.
- Do not infer polyphony from host CPU figures. Benchmark worst-case target render at maximum active voices, high resonance, all three oscillators, noise, modulation and effects enabled.

## Acceptance criteria for each ported feature

- A host test covers normal operation, boundary values, wraparound, queue overflow and stop/panic.
- The same patch or pattern data is compared against webplayer reference behaviour where practical.
- Target compilation and linker reports pass.
- PI32v2 render-time and xrun measurements are recorded before increasing CPU load.
- Physical FM-1 test is performed only after matching device identity, verified whole-flash backup and recovery path.
- GarageBand claims are based on owner-supplied physical iPhone test results, not host CI or simulator assumptions.
