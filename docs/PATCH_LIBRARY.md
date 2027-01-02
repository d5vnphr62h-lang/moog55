# Patchbibliotheek (gegenereerd)

> Gegenereerd door `tools/build_patches.js` uit `patches/*.json`. Niet met de hand bewerken.
> Statussen: HISTORICAL = instellingen staan in een bron · RECONSTRUCTION = klank bekend, patch zelf gereconstrueerd · INSPIRED = eigen klank in een historische stijl.

## 01 LUCKY MAN — HISTORICAL

System 55 reconstruction of a synth-agnostic 1976 description

**Speelgedrag:** Mono lead. Play legato for the glide; K1 opens/closes the filter by hand, K2 = resonance.

**Bron:** Polyphony, October 1976 (Patches column), via muzines.co.uk <https://www.muzines.co.uk/articles/patches/8948> — Reader-submitted patches. The page names no synthesizer model; the Choir patch mentions a "4730" VCF module (not a Moog name). Fetched 2026-12-14.

**Staat in de bron:** VCOs tuned near unison; triangle outputs; lowpass output; Q at maximum; initial frequency maximum; keyboard with a slight glide; long release, medium attack, full sustain

**Reconstructiekeuzes:** mono mode; exact cent detune (-6/0/+7); Q capped at 0.85 (ladder stays below self-oscillation; K2 goes to 0.96); EG times in seconds; no reverb; v0.7: cutoff/res ongewijzigd; volgens de bron (frequentie/Q maximaal) staat het filter nu echt open resp. bij zelfoscillatie

| van | naar | type | soort | diepte |
|---|---|---|---|---|
| VCO1.OUT | MIX.IN | AUDIO | normal | +100% |
| VCO2.OUT | MIX.IN | AUDIO | normal | +100% |
| VCO3.OUT | MIX.IN | AUDIO | normal | +100% |
| MIX.OUT | VCF.IN | AUDIO | normal | +100% |
| VCF.OUT | VCA.IN | AUDIO | normal | +100% |
| EG.OUT | VCA.CV | CV | normal | +80% |
| VCA.OUT | OUT.IN | AUDIO | normal | +100% |
| KBD.CV | VCO1.CV | CV | ctl |  |
| KBD.CV | VCO2.CV | CV | ctl |  |
| KBD.CV | VCO3.CV | CV | ctl |  |
| KBD.GATE | EG.GATE | GATE | ctl |  |
| SEQ.CV | VCO1.CV | CV | ctl |  |
| SEQ.CV | VCO2.CV | CV | ctl |  |
| SEQ.CV | VCO3.CV | CV | ctl |  |
| SEQ.TRIG | EG.GATE | TRIGGER | ctl |  |
| ARP.CV | VCO1.CV | CV | ctl |  |
| ARP.CV | VCO2.CV | CV | ctl |  |
| ARP.CV | VCO3.CV | CV | ctl |  |
| ARP.TRIG | EG.GATE | TRIGGER | ctl |  |

## 02 TOMITA CHOIR — HISTORICAL

System 55 reconstruction of a synth-agnostic 1976 description

**Speelgedrag:** Poly pad, one octave down. Hold chords; K3 = reverb amount.

**Bron:** Polyphony, October 1976 (Patches column), via muzines.co.uk <https://www.muzines.co.uk/articles/patches/8948> — Reader-submitted patches. The page names no synthesizer model; the Choir patch mentions a "4730" VCF module (not a Moog name). Fetched 2026-12-14.

**Staat in de bron:** lowpass output; initial frequency maximum; Q control 80%; attack 10%; release 25%; reverb output mix 80%; variable output 75%; low octave on the keyboard

**Reconstructiekeuzes:** two sawtooth VCOs detuned +-8 cents (no oscillator info in source); percent -> seconds: linear over 0..5 s (attack 0.5 s, release 1.25 s); Q 80% of our 0.96 range = 0.77; slow LFO -> VCF and a little vibrato (explicit reconstruction choice, as the brief says); reverb decay 3.5 s; v0.7: cutoff/res ongewijzigd; volgens de bron (frequentie/Q maximaal) staat het filter nu echt open resp. bij zelfoscillatie

| van | naar | type | soort | diepte |
|---|---|---|---|---|
| VCO1.OUT | MIX.IN | AUDIO | normal | +100% |
| VCO2.OUT | MIX.IN | AUDIO | normal | +100% |
| MIX.OUT | VCF.IN | AUDIO | normal | +100% |
| VCF.OUT | VCA.IN | AUDIO | normal | +100% |
| EG.OUT | VCA.CV | CV | normal | +80% |
| VCA.OUT | FX.IN | AUDIO | normal | +100% |
| FX.OUT | OUT.IN | AUDIO | normal | +100% |
| KBD.CV | VCO1.CV | CV | ctl |  |
| KBD.CV | VCO2.CV | CV | ctl |  |
| KBD.GATE | EG.GATE | GATE | ctl |  |
| SEQ.CV | VCO1.CV | CV | ctl |  |
| SEQ.CV | VCO2.CV | CV | ctl |  |
| SEQ.TRIG | EG.GATE | TRIGGER | ctl |  |
| ARP.CV | VCO1.CV | CV | ctl |  |
| ARP.CV | VCO2.CV | CV | ctl |  |
| ARP.TRIG | EG.GATE | TRIGGER | ctl |  |
| LFO.OUT | VCO1.CV | CV | depth | +2% |
| LFO.OUT | VCO2.CV | CV | depth | +2% |
| LFO.OUT | VCF.CV | CV | patch | +12% |

## 03 FRANKEN SWOOSH — HISTORICAL

System 55 reconstruction of a synth-agnostic 1976 description

**Speelgedrag:** One-shot sweep: press a key, then play with K1 (start frequency), K2 (Q), K3 (sweep range) and K4 (decay) while it moves.

**Bron:** Polyphony, October 1976 (Patches column), via muzines.co.uk <https://www.muzines.co.uk/articles/patches/8948> — Reader-submitted patches. The page names no synthesizer model; the Choir patch mentions a "4730" VCF module (not a Moog name). Fetched 2026-12-14.

**Staat in de bron:** trigger the VCF envelope; set VCF attack and decay for the right speed; turn Freq/Q slowly counter-clockwise; then turn the range slowly counter-clockwise

**Reconstructiekeuzes:** noise + sawtooth VCO as the source (brief suggestion; source names no oscillator); envelope shared by VCF and VCA (engine has one EG); numeric values; v0.7: cutoff 250 Hz -> 136 Hz en res 0.8 -> 0.68 behouden de toon van v0.6 na de filterkalibratie (zelfde echte filterhoek en terugkoppeling); niet beluisterd

| van | naar | type | soort | diepte |
|---|---|---|---|---|
| VCO1.OUT | MIX.IN | AUDIO | normal | +50% |
| NOISE.OUT | MIX.IN | AUDIO | normal | +100% |
| MIX.OUT | VCF.IN | AUDIO | normal | +100% |
| VCF.OUT | VCA.IN | AUDIO | normal | +100% |
| EG.OUT | VCA.CV | CV | normal | +80% |
| VCA.OUT | FX.IN | AUDIO | normal | +100% |
| FX.OUT | OUT.IN | AUDIO | normal | +100% |
| KBD.CV | VCO1.CV | CV | ctl |  |
| KBD.GATE | EG.GATE | GATE | ctl |  |
| SEQ.CV | VCO1.CV | CV | ctl |  |
| SEQ.TRIG | EG.GATE | TRIGGER | ctl |  |
| ARP.CV | VCO1.CV | CV | ctl |  |
| ARP.TRIG | EG.GATE | TRIGGER | ctl |  |
| EG.OUT | VCF.CV | CV | patch | +100% |

## 04 POP CORN — RECONSTRUCTION

Own sound after a described style; no patch card exists in the brief

**Speelgedrag:** Press PLAY (SEQ) or switch ARP on and hold keys: staccato pulse notes, each with a filter blip.

**Bron:** Gershon Kingsley, Pop Corn (early Moog recording) — Named in the project brief by the user; no URL supplied and not independently checked.

**Staat in de bron:** —

**Reconstructiekeuzes:** everything: short envelope, pulse oscillator, filter accent on every note, repetitive articulation; the 16-step pattern is an original pattern, not the recorded melody; v0.7: cutoff 900 Hz -> 452 Hz en res 0.45 -> 0.39 behouden de toon van v0.6 na de filterkalibratie (zelfde echte filterhoek en terugkoppeling); niet beluisterd

| van | naar | type | soort | diepte |
|---|---|---|---|---|
| VCO1.OUT | MIX.IN | AUDIO | normal | +100% |
| MIX.OUT | VCF.IN | AUDIO | normal | +100% |
| VCF.OUT | VCA.IN | AUDIO | normal | +100% |
| EG.OUT | VCA.CV | CV | normal | +80% |
| VCA.OUT | FX.IN | AUDIO | normal | +100% |
| FX.OUT | OUT.IN | AUDIO | normal | +100% |
| KBD.CV | VCO1.CV | CV | ctl |  |
| KBD.GATE | EG.GATE | GATE | ctl |  |
| SEQ.CV | VCO1.CV | CV | ctl |  |
| SEQ.TRIG | EG.GATE | TRIGGER | ctl |  |
| ARP.CV | VCO1.CV | CV | ctl |  |
| ARP.TRIG | EG.GATE | TRIGGER | ctl |  |
| EG.OUT | VCF.CV | CV | patch | +80% |

## 05 ALIEN DRONE — INSPIRED

Own design under a documented sound name

**Speelgedrag:** Slowly moving drone. Hold one low note; the filter breathes by itself.

**Bron:** Jean-Michel Jarre modular sounds (Bob Moog Foundation statement cited in the brief) — Named in the project brief by the user; no URL supplied and not independently checked.

**Staat in de bron:** only the preset NAME is documented; no original settings are used

**Reconstructiekeuzes:** all parameters; v0.7: cutoff 600 Hz -> 303 Hz en res 0.55 -> 0.47 behouden de toon van v0.6 na de filterkalibratie (zelfde echte filterhoek en terugkoppeling); niet beluisterd

| van | naar | type | soort | diepte |
|---|---|---|---|---|
| VCO1.OUT | MIX.IN | AUDIO | normal | +100% |
| VCO2.OUT | MIX.IN | AUDIO | normal | +100% |
| VCO3.OUT | MIX.IN | AUDIO | normal | +100% |
| NOISE.OUT | MIX.IN | AUDIO | normal | +20% |
| MIX.OUT | VCF.IN | AUDIO | normal | +100% |
| VCF.OUT | VCA.IN | AUDIO | normal | +100% |
| EG.OUT | VCA.CV | CV | normal | +80% |
| VCA.OUT | FX.IN | AUDIO | normal | +100% |
| FX.OUT | OUT.IN | AUDIO | normal | +100% |
| KBD.CV | VCO1.CV | CV | ctl |  |
| KBD.CV | VCO2.CV | CV | ctl |  |
| KBD.CV | VCO3.CV | CV | ctl |  |
| KBD.GATE | EG.GATE | GATE | ctl |  |
| SEQ.CV | VCO1.CV | CV | ctl |  |
| SEQ.CV | VCO2.CV | CV | ctl |  |
| SEQ.CV | VCO3.CV | CV | ctl |  |
| SEQ.TRIG | EG.GATE | TRIGGER | ctl |  |
| ARP.CV | VCO1.CV | CV | ctl |  |
| ARP.CV | VCO2.CV | CV | ctl |  |
| ARP.CV | VCO3.CV | CV | ctl |  |
| ARP.TRIG | EG.GATE | TRIGGER | ctl |  |
| LFO.OUT | VCO1.CV | CV | depth | +4% |
| LFO.OUT | VCO2.CV | CV | depth | +4% |
| LFO.OUT | VCO3.CV | CV | depth | +4% |
| LFO.OUT | VCF.CV | CV | patch | +50% |
| VCO2.OUT | VCO1.FM | AUDIO | patch | +30% |

## 06 MONO GLIDE — INSPIRED

Own design under a documented sound name

**Speelgedrag:** Mono lead with a long portamento and a touch of vibrato.

**Bron:** Jean-Michel Jarre modular sounds (Bob Moog Foundation statement cited in the brief) — Named in the project brief by the user; no URL supplied and not independently checked.

**Staat in de bron:** only the preset NAME is documented; no original settings are used

**Reconstructiekeuzes:** all parameters; v0.7: cutoff 2200 Hz -> 1123 Hz en res 0.35 -> 0.3 behouden de toon van v0.6 na de filterkalibratie (zelfde echte filterhoek en terugkoppeling); niet beluisterd

| van | naar | type | soort | diepte |
|---|---|---|---|---|
| VCO1.OUT | MIX.IN | AUDIO | normal | +100% |
| VCO2.OUT | MIX.IN | AUDIO | normal | +100% |
| MIX.OUT | VCF.IN | AUDIO | normal | +100% |
| VCF.OUT | VCA.IN | AUDIO | normal | +100% |
| EG.OUT | VCA.CV | CV | normal | +80% |
| VCA.OUT | FX.IN | AUDIO | normal | +100% |
| FX.OUT | OUT.IN | AUDIO | normal | +100% |
| KBD.CV | VCO1.CV | CV | ctl |  |
| KBD.CV | VCO2.CV | CV | ctl |  |
| KBD.GATE | EG.GATE | GATE | ctl |  |
| SEQ.CV | VCO1.CV | CV | ctl |  |
| SEQ.CV | VCO2.CV | CV | ctl |  |
| SEQ.TRIG | EG.GATE | TRIGGER | ctl |  |
| ARP.CV | VCO1.CV | CV | ctl |  |
| ARP.CV | VCO2.CV | CV | ctl |  |
| ARP.TRIG | EG.GATE | TRIGGER | ctl |  |
| LFO.OUT | VCO1.CV | CV | depth | +3% |
| LFO.OUT | VCO2.CV | CV | depth | +3% |
| EG.OUT | VCF.CV | CV | patch | +50% |

## 07 MODULAR FX — INSPIRED

Own design under a documented sound name

**Speelgedrag:** Bleeps and sweeps: a square LFO steps the pitch of VCO1, VCO3 frequency-modulates VCO2.

**Bron:** Jean-Michel Jarre modular sounds (Bob Moog Foundation statement cited in the brief) — Named in the project brief by the user; no URL supplied and not independently checked.

**Staat in de bron:** only the preset NAME is documented; no original settings are used

**Reconstructiekeuzes:** all parameters; v0.7: cutoff 3000 Hz -> 1553 Hz en res 0.6 -> 0.51 behouden de toon van v0.6 na de filterkalibratie (zelfde echte filterhoek en terugkoppeling); niet beluisterd

| van | naar | type | soort | diepte |
|---|---|---|---|---|
| VCO1.OUT | MIX.IN | AUDIO | normal | +100% |
| VCO2.OUT | MIX.IN | AUDIO | normal | +80% |
| NOISE.OUT | MIX.IN | AUDIO | normal | +15% |
| MIX.OUT | VCF.IN | AUDIO | normal | +100% |
| VCF.OUT | VCA.IN | AUDIO | normal | +100% |
| EG.OUT | VCA.CV | CV | normal | +80% |
| VCA.OUT | FX.IN | AUDIO | normal | +100% |
| FX.OUT | OUT.IN | AUDIO | normal | +100% |
| KBD.CV | VCO1.CV | CV | ctl |  |
| KBD.CV | VCO2.CV | CV | ctl |  |
| KBD.GATE | EG.GATE | GATE | ctl |  |
| SEQ.CV | VCO1.CV | CV | ctl |  |
| SEQ.CV | VCO2.CV | CV | ctl |  |
| SEQ.TRIG | EG.GATE | TRIGGER | ctl |  |
| ARP.CV | VCO1.CV | CV | ctl |  |
| ARP.CV | VCO2.CV | CV | ctl |  |
| ARP.TRIG | EG.GATE | TRIGGER | ctl |  |
| LFO.OUT | VCO1.CV | CV | patch | +35% |
| VCO3.OUT | VCO2.FM | AUDIO | patch | +60% |
| LFO.OUT | VCF.CV | CV | patch | +40% |

## 08 ENGINE IN G — INSPIRED

Own design under a documented sound name

**Speelgedrag:** Low pulsing drone around G: the LFO chops the VCA. PLAY runs a pattern of G2 and D3.

**Bron:** Jean-Michel Jarre modular sounds (Bob Moog Foundation statement cited in the brief) — Named in the project brief by the user; no URL supplied and not independently checked.

**Staat in de bron:** only the preset NAME is documented; no original settings are used

**Reconstructiekeuzes:** all parameters; pattern notes (own); v0.7: cutoff 500 Hz -> 254 Hz en res 0.5 -> 0.43 behouden de toon van v0.6 na de filterkalibratie (zelfde echte filterhoek en terugkoppeling); niet beluisterd

| van | naar | type | soort | diepte |
|---|---|---|---|---|
| VCO1.OUT | MIX.IN | AUDIO | normal | +100% |
| VCO2.OUT | MIX.IN | AUDIO | normal | +100% |
| VCO3.OUT | MIX.IN | AUDIO | normal | +100% |
| MIX.OUT | VCF.IN | AUDIO | normal | +100% |
| VCF.OUT | VCA.IN | AUDIO | normal | +100% |
| EG.OUT | VCA.CV | CV | normal | +80% |
| VCA.OUT | FX.IN | AUDIO | normal | +100% |
| FX.OUT | OUT.IN | AUDIO | normal | +100% |
| KBD.CV | VCO1.CV | CV | ctl |  |
| KBD.CV | VCO2.CV | CV | ctl |  |
| KBD.CV | VCO3.CV | CV | ctl |  |
| KBD.GATE | EG.GATE | GATE | ctl |  |
| SEQ.CV | VCO1.CV | CV | ctl |  |
| SEQ.CV | VCO2.CV | CV | ctl |  |
| SEQ.CV | VCO3.CV | CV | ctl |  |
| SEQ.TRIG | EG.GATE | TRIGGER | ctl |  |
| ARP.CV | VCO1.CV | CV | ctl |  |
| ARP.CV | VCO2.CV | CV | ctl |  |
| ARP.CV | VCO3.CV | CV | ctl |  |
| ARP.TRIG | EG.GATE | TRIGGER | ctl |  |
| LFO.OUT | VCA.CV | CV | depth | +85% |

## 09 LEAD SEQ — INSPIRED

Own design under a documented sound name

**Speelgedrag:** Bright sequenced lead. PLAY runs the 16 steps; edit them on the SEQ page.

**Bron:** Jean-Michel Jarre modular sounds (Bob Moog Foundation statement cited in the brief) — Named in the project brief by the user; no URL supplied and not independently checked.

**Staat in de bron:** only the preset NAME is documented; no original settings are used

**Reconstructiekeuzes:** all parameters; pattern notes (own); v0.7: cutoff 1400 Hz -> 706 Hz en res 0.4 -> 0.34 behouden de toon van v0.6 na de filterkalibratie (zelfde echte filterhoek en terugkoppeling); niet beluisterd

| van | naar | type | soort | diepte |
|---|---|---|---|---|
| VCO1.OUT | MIX.IN | AUDIO | normal | +100% |
| VCO2.OUT | MIX.IN | AUDIO | normal | +70% |
| MIX.OUT | VCF.IN | AUDIO | normal | +100% |
| VCF.OUT | VCA.IN | AUDIO | normal | +100% |
| EG.OUT | VCA.CV | CV | normal | +80% |
| VCA.OUT | FX.IN | AUDIO | normal | +100% |
| FX.OUT | OUT.IN | AUDIO | normal | +100% |
| KBD.CV | VCO1.CV | CV | ctl |  |
| KBD.CV | VCO2.CV | CV | ctl |  |
| KBD.GATE | EG.GATE | GATE | ctl |  |
| SEQ.CV | VCO1.CV | CV | ctl |  |
| SEQ.CV | VCO2.CV | CV | ctl |  |
| SEQ.TRIG | EG.GATE | TRIGGER | ctl |  |
| ARP.CV | VCO1.CV | CV | ctl |  |
| ARP.CV | VCO2.CV | CV | ctl |  |
| ARP.TRIG | EG.GATE | TRIGGER | ctl |  |
| EG.OUT | VCF.CV | CV | patch | +70% |

## 10 EPIC BRASS — INSPIRED

Own design under a documented sound name

**Speelgedrag:** Poly brass swell: the filter opens as the note attacks. Play chords.

**Bron:** Jean-Michel Jarre modular sounds (Bob Moog Foundation statement cited in the brief) — Named in the project brief by the user; no URL supplied and not independently checked.

**Staat in de bron:** only the preset NAME is documented; no original settings are used

**Reconstructiekeuzes:** all parameters; v0.7: cutoff 700 Hz -> 352 Hz en res 0.2 -> 0.17 behouden de toon van v0.6 na de filterkalibratie (zelfde echte filterhoek en terugkoppeling); niet beluisterd

| van | naar | type | soort | diepte |
|---|---|---|---|---|
| VCO1.OUT | MIX.IN | AUDIO | normal | +100% |
| VCO2.OUT | MIX.IN | AUDIO | normal | +100% |
| VCO3.OUT | MIX.IN | AUDIO | normal | +100% |
| MIX.OUT | VCF.IN | AUDIO | normal | +100% |
| VCF.OUT | VCA.IN | AUDIO | normal | +100% |
| EG.OUT | VCA.CV | CV | normal | +80% |
| VCA.OUT | FX.IN | AUDIO | normal | +100% |
| FX.OUT | OUT.IN | AUDIO | normal | +100% |
| KBD.CV | VCO1.CV | CV | ctl |  |
| KBD.CV | VCO2.CV | CV | ctl |  |
| KBD.CV | VCO3.CV | CV | ctl |  |
| KBD.GATE | EG.GATE | GATE | ctl |  |
| SEQ.CV | VCO1.CV | CV | ctl |  |
| SEQ.CV | VCO2.CV | CV | ctl |  |
| SEQ.CV | VCO3.CV | CV | ctl |  |
| SEQ.TRIG | EG.GATE | TRIGGER | ctl |  |
| ARP.CV | VCO1.CV | CV | ctl |  |
| ARP.CV | VCO2.CV | CV | ctl |  |
| ARP.CV | VCO3.CV | CV | ctl |  |
| ARP.TRIG | EG.GATE | TRIGGER | ctl |  |
| EG.OUT | VCF.CV | CV | patch | +70% |

## 11 KARN EVIL 9 SEQ — RECONSTRUCTION

System-based reconstruction (separate sequencer, oscillator, filter, contour generators)

**Speelgedrag:** PLAY start de 960-stijl sequencer: rij 1 = toonhoogte (SEQ 960 CV1), rij 2 = filter-CV (CV2 > VCF), trigger per stap. SEQ-knop > SELECT = stage, ALGORITHM = rij, knop 1 = spanning, knop 2 = NORMAL/SKIP/STOP.

**Bron:** Sound On Sound, described in the brief — Named in the project brief by the user; no URL supplied and not independently checked.

**Staat in de bron:** 960 sequencer + oscillator + filter + contour generators as building blocks

**Reconstructiekeuzes:** all values; the 8-step pattern is original; 960 data (3x8 volts) is an original pattern; row 2 drives the filter through an external-CV cable; v0.7: cutoff 1500 Hz -> 757 Hz en res 0.5 -> 0.43 behouden de toon van v0.6 na de filterkalibratie (zelfde echte filterhoek en terugkoppeling); niet beluisterd

| van | naar | type | soort | diepte |
|---|---|---|---|---|
| VCO1.OUT | MIX.IN | AUDIO | normal | +100% |
| VCO2.OUT | MIX.IN | AUDIO | normal | +80% |
| MIX.OUT | VCF.IN | AUDIO | normal | +100% |
| VCF.OUT | VCA.IN | AUDIO | normal | +100% |
| EG.OUT | VCA.CV | CV | normal | +80% |
| VCA.OUT | FX.IN | AUDIO | normal | +100% |
| FX.OUT | OUT.IN | AUDIO | normal | +100% |
| KBD.CV | VCO1.CV | CV | ctl |  |
| KBD.CV | VCO2.CV | CV | ctl |  |
| KBD.GATE | EG.GATE | GATE | ctl |  |
| SEQ.CV | VCO1.CV | CV | ctl |  |
| SEQ.CV | VCO2.CV | CV | ctl |  |
| SEQ.TRIG | EG.GATE | TRIGGER | ctl |  |
| ARP.CV | VCO1.CV | CV | ctl |  |
| ARP.CV | VCO2.CV | CV | ctl |  |
| ARP.TRIG | EG.GATE | TRIGGER | ctl |  |
| EG.OUT | VCF.CV | CV | patch | +70% |
| S960.CV2 | VCF.CV | CV | patch | +60% |

## 12 TD SCHULZE SEQ — RECONSTRUCTION

Style reconstruction: evolving sequence, layered oscillators, slow LFO, filter movement

**Speelgedrag:** PLAY: 962-stijl keten van 16 stappen (rij 1 daarna rij 2 als toonhoogte); verander tijdens het spelen stappen, stage-modi en de keten (SEQ-knop pagina 1).

**Bron:** Tangerine Dream / Klaus Schulze style, described in the brief — Named in the project brief by the user; no URL supplied and not independently checked.

**Staat in de bron:** repeating pattern, oscillator layers, slow LFO, filter movement, variable length, editable during playback

**Reconstructiekeuzes:** all values; pattern is original; v0.7: cutoff 900 Hz -> 452 Hz en res 0.5 -> 0.43 behouden de toon van v0.6 na de filterkalibratie (zelfde echte filterhoek en terugkoppeling); niet beluisterd

| van | naar | type | soort | diepte |
|---|---|---|---|---|
| VCO1.OUT | MIX.IN | AUDIO | normal | +100% |
| VCO2.OUT | MIX.IN | AUDIO | normal | +100% |
| VCO3.OUT | MIX.IN | AUDIO | normal | +100% |
| MIX.OUT | VCF.IN | AUDIO | normal | +100% |
| VCF.OUT | VCA.IN | AUDIO | normal | +100% |
| EG.OUT | VCA.CV | CV | normal | +80% |
| VCA.OUT | FX.IN | AUDIO | normal | +100% |
| FX.OUT | OUT.IN | AUDIO | normal | +100% |
| KBD.CV | VCO1.CV | CV | ctl |  |
| KBD.CV | VCO2.CV | CV | ctl |  |
| KBD.CV | VCO3.CV | CV | ctl |  |
| KBD.GATE | EG.GATE | GATE | ctl |  |
| SEQ.CV | VCO1.CV | CV | ctl |  |
| SEQ.CV | VCO2.CV | CV | ctl |  |
| SEQ.CV | VCO3.CV | CV | ctl |  |
| SEQ.TRIG | EG.GATE | TRIGGER | ctl |  |
| ARP.CV | VCO1.CV | CV | ctl |  |
| ARP.CV | VCO2.CV | CV | ctl |  |
| ARP.CV | VCO3.CV | CV | ctl |  |
| ARP.TRIG | EG.GATE | TRIGGER | ctl |  |
| LFO.OUT | VCF.CV | CV | patch | +50% |
| EG.OUT | VCF.CV | CV | patch | +40% |

## 13 M55 INIT — INSPIRED

Neutral starting patch

**Speelgedrag:** Poly saw/triangle/sine with an envelope on the filter.

**Bron:** —

**Staat in de bron:** —

**Reconstructiekeuzes:** all; v0.7: cutoff 1800 Hz -> 912 Hz en res 0.25 -> 0.21 behouden de toon van v0.6 na de filterkalibratie (zelfde echte filterhoek en terugkoppeling); niet beluisterd

| van | naar | type | soort | diepte |
|---|---|---|---|---|
| VCO1.OUT | MIX.IN | AUDIO | normal | +100% |
| VCO2.OUT | MIX.IN | AUDIO | normal | +100% |
| VCO3.OUT | MIX.IN | AUDIO | normal | +100% |
| MIX.OUT | VCF.IN | AUDIO | normal | +100% |
| VCF.OUT | VCA.IN | AUDIO | normal | +100% |
| EG.OUT | VCA.CV | CV | normal | +80% |
| VCA.OUT | OUT.IN | AUDIO | normal | +100% |
| KBD.CV | VCO1.CV | CV | ctl |  |
| KBD.CV | VCO2.CV | CV | ctl |  |
| KBD.CV | VCO3.CV | CV | ctl |  |
| KBD.GATE | EG.GATE | GATE | ctl |  |
| SEQ.CV | VCO1.CV | CV | ctl |  |
| SEQ.CV | VCO2.CV | CV | ctl |  |
| SEQ.CV | VCO3.CV | CV | ctl |  |
| SEQ.TRIG | EG.GATE | TRIGGER | ctl |  |
| ARP.CV | VCO1.CV | CV | ctl |  |
| ARP.CV | VCO2.CV | CV | ctl |  |
| ARP.CV | VCO3.CV | CV | ctl |  |
| ARP.TRIG | EG.GATE | TRIGGER | ctl |  |
| EG.OUT | VCF.CV | CV | patch | +45% |


Soorten: `patch` = kabel in de engine-patchlijst; `depth` = ingebouwde modulatiediepte (PMD/AMD); `normal` = vaste interne verbinding; `ctl` = toetsen/sequencer/arp → noteOn/gate.



# Additional factory patches (16–33)

These entries extend the WebPlayer bank after the original 14 factory patches. INIT remains a separate RAM-only working patch at index 32 (display position 33). Eight browser-local user slots follow INIT. The cable tables below list explicit patch-authored cables; normalled/default engine routes remain implicit.

## 16 REACTOR PULSE — INSPIRED

Own M55 patch inspired by the general sound of Blondie, Atomic (1979)

**Play behaviour:** Speel zelf of start SEQ (neutraal pulspatroon).

**Source:** Atomic (Blondie) - sound reference only — No original preset data, melody or bass line copied.

**Source-stated:** only the song title as a sound reference

**Reconstruction notes:** all parameters, cables and pattern

| From | To | Signal | Amount |
|---|---|---|---|
| EG.OUT | VCF.CV | CV | 45% |
| LFO.OUT | VCF.CV | CV | 12% |

## 17 REACTOR BASS — INSPIRED

Own M55 patch inspired by the general sound of Blondie, Atomic (1979)

**Play behaviour:** Speel zelf of start SEQ (neutraal pulspatroon).

**Source:** Atomic (Blondie) - sound reference only — No original preset data, melody or bass line copied.

**Source-stated:** only the song title as a sound reference

**Reconstruction notes:** all parameters, cables and pattern

| From | To | Signal | Amount |
|---|---|---|---|
| EG.OUT | VCF.CV | CV | 55% |

## 18 CHROME PLUCK — INSPIRED

Own M55 patch inspired by the general sound of Blondie, Atomic (1979)

**Play behaviour:** Speel zelf.

**Source:** Atomic (Blondie) - sound reference only — No original preset data, melody or bass line copied.

**Source-stated:** only the song title as a sound reference

**Reconstruction notes:** all parameters, cables and pattern

| From | To | Signal | Amount |
|---|---|---|---|
| EG.OUT | VCF.CV | CV | 50% |

## 19 AFTERGLOW PAD — INSPIRED

Own M55 patch inspired by the general sound of Blondie, Atomic (1979)

**Play behaviour:** Speel zelf.

**Source:** Atomic (Blondie) - sound reference only — No original preset data, melody or bass line copied.

**Source-stated:** only the song title as a sound reference

**Reconstruction notes:** all parameters, cables and pattern

| From | To | Signal | Amount |
|---|---|---|---|
| EG.OUT | VCF.CV | CV | 30% |
| LFO.OUT | VCF.CV | CV | 25% |

## 20 LONG ARC BASS — INSPIRED

Own M55 patch inspired by the general sound of Deep Purple, Child in Time (bass guitar sound)

**Play behaviour:** Speel zelf.

**Source:** Child in Time (Deep Purple) - bass sound reference only — No original preset data, melody or bass line copied.

**Source-stated:** only the song title as a sound reference

**Reconstruction notes:** all parameters, cables and pattern

| From | To | Signal | Amount |
|---|---|---|---|
| EG.OUT | VCF.CV | CV | 34% |

## 21 RAINGLASS GUITAR — INSPIRED

Own M55 patch inspired by the general sound of Jimi Hendrix, The Wind Cries Mary (clean guitar tone)

**Play behaviour:** Speel zelf.

**Source:** The Wind Cries Mary (Hendrix) - guitar tone reference only — No original preset data, melody or bass line copied.

**Source-stated:** only the song title as a sound reference

**Reconstruction notes:** all parameters, cables and pattern

| From | To | Signal | Amount |
|---|---|---|---|
| EG.OUT | VCF.CV | CV | 36% |

## 22 DISCO CIRCUIT — INSPIRED

Owner-supplied System 55-inspired parameter brief; native/web approximation candidate, not an original hardware patch transcription.

**Play behaviour:** Eight-step 16th-note pattern template at 126 BPM. Notes are intentionally left as rests until the bassline note sequence is specified.

**Source:** No external source supplied.

**Source-stated:** VCO1 saw one octave down; VCO2 pulse PW 0.35 and +0.06 semitones; VCO3 saw and -0.05 semitones; Noise off; LPF 280 Hz; amp ADSR 0.004/0.14/0/0.08 s; Reverb mix 0.12; requested reverb feedback 0.45; Requested HPF 60 Hz and independent filter EG2 0.002/0.16/0.05/0.09 s

**Reconstruction notes:** No HPF or independent second envelope exists in the current web/native patch schema; those features are not emulated; Reverb decay is left at schema baseline 2.0 s and is not a conversion of feedback 0.45; Pattern length/rate/tempo are set to 8 steps, 1/16, 126 BPM; step notes/gates are left as rests because the exact bassline was not supplied

**Explicit patch cables:** none; default routes are preserved.

## 23 SOLAR BRASS — INSPIRED

Owner-supplied System 55-inspired parameter brief; native/web approximation candidate, not an original hardware patch transcription.

**Play behaviour:** Expressive live-play brass-like patch approximation; melody is played from the keyboard.

**Source:** No external source supplied.

**Source-stated:** VCO1 saw; VCO2 saw +0.11 semitones; VCO3 pulse one octave down and -0.07 semitones; Pink noise 0.02; LPF 420 Hz; amp ADSR 0.14/0.45/0.85/0.75 s; Reverb mix 0.42; requested reverb feedback 0.84; Requested HPF 45 Hz and independent filter EG2 0.18/0.55/0.60/0.65 s

**Reconstruction notes:** No HPF or independent second envelope exists in the current web/native patch schema; those features are not emulated; Reverb decay is left at schema baseline 2.0 s and is not a conversion of feedback 0.84; The melody remains live-played; the pattern sequencer is not enabled

**Explicit patch cables:** none; default routes are preserved.

## 24 M55 PIANO — INSPIRED

Own M55 approximation of an instrument: M55 PIANO

**Play behaviour:** Speel zelf.

**Source:** M55 PIANO (instrument approximation) — Synthesis approximation, not a sample.

**Source-stated:** instrument requested by owner

**Reconstruction notes:** all parameters, cables and pattern

| From | To | Signal | Amount |
|---|---|---|---|
| EG.OUT | VCF.CV | CV | 60% |

## 25 SYNTH LEAD — INSPIRED

Own M55 approximation of an instrument: SYNTH LEAD

**Play behaviour:** Speel zelf.

**Source:** SYNTH LEAD (instrument approximation) — Synthesis approximation, not a sample.

**Source-stated:** instrument requested by owner

**Reconstruction notes:** all parameters, cables and pattern

| From | To | Signal | Amount |
|---|---|---|---|
| EG.OUT | VCF.CV | CV | 35% |

## 26 VIOLIN — INSPIRED

Own M55 approximation of an instrument: VIOLIN

**Play behaviour:** Speel zelf.

**Source:** VIOLIN (instrument approximation) — Synthesis approximation, not a sample.

**Source-stated:** instrument requested by owner

**Reconstruction notes:** all parameters, cables and pattern

| From | To | Signal | Amount |
|---|---|---|---|
| EG.OUT | VCF.CV | CV | 20% |

## 27 CELLO — INSPIRED

Own M55 approximation of an instrument: CELLO

**Play behaviour:** Speel zelf.

**Source:** CELLO (instrument approximation) — Synthesis approximation, not a sample.

**Source-stated:** instrument requested by owner

**Reconstruction notes:** all parameters, cables and pattern

| From | To | Signal | Amount |
|---|---|---|---|
| EG.OUT | VCF.CV | CV | 22% |

## 28 E GUITAR — INSPIRED

Own M55 approximation of an instrument: E GUITAR

**Play behaviour:** Speel zelf.

**Source:** E GUITAR (instrument approximation) — Synthesis approximation, not a sample.

**Source-stated:** instrument requested by owner

**Reconstruction notes:** all parameters, cables and pattern

| From | To | Signal | Amount |
|---|---|---|---|
| EG.OUT | VCF.CV | CV | 45% |

## 29 TRUMPET — INSPIRED

Own M55 approximation of an instrument: TRUMPET

**Play behaviour:** Speel zelf.

**Source:** TRUMPET (instrument approximation) — Synthesis approximation, not a sample.

**Source-stated:** instrument requested by owner

**Reconstruction notes:** all parameters, cables and pattern

| From | To | Signal | Amount |
|---|---|---|---|
| EG.OUT | VCF.CV | CV | 65% |

## 30 SAXOPHONE — INSPIRED

Own M55 approximation of an instrument: SAXOPHONE

**Play behaviour:** Speel zelf.

**Source:** SAXOPHONE (instrument approximation) — Synthesis approximation, not a sample.

**Source-stated:** instrument requested by owner

**Reconstruction notes:** all parameters, cables and pattern

| From | To | Signal | Amount |
|---|---|---|---|
| EG.OUT | VCF.CV | CV | 45% |

## 31 FLUTE — INSPIRED

Own M55 approximation of an instrument: FLUTE

**Play behaviour:** Speel zelf.

**Source:** FLUTE (instrument approximation) — Synthesis approximation, not a sample.

**Source-stated:** instrument requested by owner

**Reconstruction notes:** all parameters, cables and pattern

| From | To | Signal | Amount |
|---|---|---|---|
| EG.OUT | VCF.CV | CV | 15% |

## 32 CLARINET — INSPIRED

Own M55 approximation of an instrument: CLARINET

**Play behaviour:** Speel zelf.

**Source:** CLARINET (instrument approximation) — Synthesis approximation, not a sample.

**Source-stated:** instrument requested by owner

**Reconstruction notes:** all parameters, cables and pattern

| From | To | Signal | Amount |
|---|---|---|---|
| EG.OUT | VCF.CV | CV | 20% |

## 33 ORGAN — INSPIRED

Own M55 approximation of an instrument: ORGAN

**Play behaviour:** Speel zelf.

**Source:** ORGAN (instrument approximation) — Synthesis approximation, not a sample.

**Source-stated:** instrument requested by owner

**Reconstruction notes:** all parameters, cables and pattern

| From | To | Signal | Amount |
|---|---|---|---|
| EG.OUT | VCF.CV | CV | 5% |


## 34 SHINE ON — INSPIRED

Original System 55-style patch and sequencer arrangement inspired by Pink Floyd — Shine On You Crazy Diamond; not a note-for-note transcription.

**Play behaviour:** Play the 16-step pattern at 68 BPM; the sound is an original patch inspired by Pink Floyd — Shine On You Crazy Diamond.

**Source:** —

**Source-stated:** Track reference: Pink Floyd — Shine On You Crazy Diamond; Tempo 68 BPM; Owner-supplied oscillator, filter, envelope, effects and 16-step note/gate/accent brief.

**Reconstruction notes:** osc2DetuneCents 8.5 is stored as VCO2 fine tune +8.5 cents.; Filter envelope amount 0.40 is represented by EG.OUT -> VCF.CV cable amount 0.40.; Chorus mix 0.42 has no native chorus processor in the current patch format/runtime and is not emulated.; Requested macro labels/initial values (FilterSwell .50, Chorus .42, Release .85, Reverb .65) are retained here as design intent; macros currently store parameter IDs only, not per-macro default values.; Reverb decay is set to 5.0 s as a documented approximation because no decay time was specified.

| From | To | Signal | Amount |
|---|---|---|---|
| EG.OUT | VCF.CV | CV | 40% |

## 35 AUTOBAHN — INSPIRED

Original System 55-style patch and sequencer arrangement inspired by Kraftwerk — Autobahn; not a note-for-note transcription.

**Play behaviour:** Play the 16-step pattern at 160 BPM; the sound is an original patch inspired by Kraftwerk — Autobahn.

**Source:** —

**Source-stated:** Track reference: Kraftwerk — Autobahn; Tempo 160 BPM; Owner-supplied oscillator, filter, envelope, effects and 16-step note/gate/accent brief.

**Reconstruction notes:** Square wave is approximated with the engine's pulse waveform at 50% pulse width.; osc2DetuneCents 3.5 is stored as VCO2 fine tune +3.5 cents.; Filter envelope amount 0.58 is represented by EG.OUT -> VCF.CV cable amount 0.58.; Delay time 188 ms is stored as 0.188 s; delay mix .28 and feedback .25 are used from the supplied Delay macro intent and a conservative engine setting.; Requested macro labels/initial values (Cutoff .52, Resonance .34, Decay .32, Delay .28) are retained as design intent; the Delay macro targets fx.dly.time (not wet mix). Macros currently store parameter IDs only, not per-macro default values.

| From | To | Signal | Amount |
|---|---|---|---|
| EG.OUT | VCF.CV | CV | 58% |

## 36 CARS — INSPIRED

Original System 55-style patch and sequencer arrangement inspired by Gary Numan — Cars; not a note-for-note transcription.

**Play behaviour:** Play the 16-step pattern at 129 BPM; the sound is an original patch inspired by Gary Numan — Cars.

**Source:** —

**Source-stated:** Track reference: Gary Numan — Cars; Tempo 129 BPM; Owner-supplied oscillator, filter, envelope, effects and 16-step note/gate/accent brief.

**Reconstruction notes:** osc2DetuneCents 6.5 is stored as VCO2 fine tune +6.5 cents.; Filter envelope amount 0.42 is represented by EG.OUT -> VCF.CV cable amount 0.42.; Chorus mix 0.30 has no native chorus processor in the current patch format/runtime and is not emulated.; Requested macro labels/initial values (Brightness .68, Detune .40, Chorus .30, Release .30) are retained as design intent; macros currently store parameter IDs only, not per-macro default values. The Chorus slot targets VCF resonance as a limited placeholder, not a chorus effect.

| From | To | Signal | Amount |
|---|---|---|---|
| EG.OUT | VCF.CV | CV | 42% |
