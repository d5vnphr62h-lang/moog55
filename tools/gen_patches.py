#!/usr/bin/env python3
"""One-off scaffold that wrote patches/*.json. After generation the JSON files are the source of truth;
edit them directly (this script is kept so the intent of each preset stays readable)."""
import json, pathlib, copy
out = pathlib.Path(__file__).resolve().parent.parent / 'patches'
POLY = 'https://www.muzines.co.uk/articles/patches/8948'
BASE = dict(poly=True, octave=0, master=0.75, wave=[2,1,0], baseHz=[440,440,440], fine=[0,0,0], pw=[.5,.5,.5], fmIndex=[0,0,0],
            mix=[1,1,1], noiseMix=0, noise=0, lfoHz=4, lfoWave=0, lfoPitch=0, lfoAmp=0, attack=.01, decay=.2, sustain=.7, release=.25,
            cutoff=1800, res=.25, vcaExp=False, vcaGain=.8, glide=0)
SAW,TRI,SIN,PUL = 2,1,0,3
def seq(notes, bpm=120, rate='1/16', gate=.6, swing=50, acc=()):
    st=[]
    for i in range(16):
        n = notes[i % len(notes)] if notes else 60
        on = 0 if n is None else 1
        st.append(dict(n=60 if n is None else n, g=on, a=1 if i in acc else 0))
    first = dict(len=len(notes) if notes else 8, steps=st)
    empty = lambda: dict(len=16, steps=[dict(n=60, g=0, a=0) for _ in range(16)])
    return dict(bpm=bpm, rate=rate, gate=gate, swing=swing, pat=0, patterns=[first] + [empty() for _ in range(15)])
def arp(**k):
    a = dict(on=False, mode='UP', oct=2, rate='1/16', gate=.6, swing=50, bpm=120, latch=False); a.update(k); return a
def fx(rev=0, decay=2.0, dly=0, time=.35, fb=.35, drive=0): return dict(rev=dict(mix=rev, decay=decay), dly=dict(mix=dly, time=time, fb=fb), drive=drive)
def cab(f,t,ty,a): return dict(**{'from':f,'to':t}, type=ty, amount=a)
CORE = ['KBD','VCO1','VCO2','VCO3','MIX','VCF','EG','VCA','OUT']
P = []
def add(id_, name, status, translation, sources, stated, recon, play, modules, params, cables, fxd, macros, sq=None, ar=None):
    p = copy.deepcopy(BASE); p.update(params); p['name'] = name
    P.append(dict(schema=1, id=id_, name=name, origin=dict(status=status, translation=translation, sources=sources, stated=stated, reconstructed=recon),
        play=play, modules=modules, params=p, cables=cables, fx=fxd, macros=macros, seq=sq or seq([60,None],bpm=100), arp=ar or arp()))
SRC_POLY = [dict(title='Polyphony, October 1976 (Patches column), via muzines.co.uk', url=POLY, note='Reader-submitted patches. The page names no synthesizer model; the Choir patch mentions a "4730" VCF module (not a Moog name). Fetched 2026-12-14.')]
SRC_NONE = lambda t: [dict(title=t, url=None, note='Named in the project brief by the user; no URL supplied and not independently checked.')]

add('lucky-man','LUCKY MAN','HISTORICAL','System 55 reconstruction of a synth-agnostic 1976 description', SRC_POLY,
 ['VCOs tuned near unison','triangle outputs','lowpass output','Q at maximum','initial frequency maximum','keyboard with a slight glide','long release, medium attack, full sustain'],
 ['mono mode','exact cent detune (-6/0/+7)','Q capped at 0.85 (ladder stays below self-oscillation; K2 goes to 0.96)','EG times in seconds','no reverb'],
 'Mono lead. Play legato for the glide; K1 opens/closes the filter by hand, K2 = resonance.',
 ['KBD','VCO1','VCO2','VCO3','MIX','VCF','EG','VCA','OUT'],
 dict(poly=False, wave=[TRI,TRI,TRI], fine=[-6,0,7], cutoff=18000, res=.85, attack=.18, decay=.3, sustain=1, release=1.6, glide=.08),
 [], fx(), ['vcf.cutoff','vcf.res','kbd.glide','eg.r'])

add('tomita-choir','TOMITA CHOIR','HISTORICAL','System 55 reconstruction of a synth-agnostic 1976 description', SRC_POLY,
 ['lowpass output','initial frequency maximum','Q control 80%','attack 10%','release 25%','reverb output mix 80%','variable output 75%','low octave on the keyboard'],
 ['two sawtooth VCOs detuned +-8 cents (no oscillator info in source)','percent -> seconds: linear over 0..5 s (attack 0.5 s, release 1.25 s)','Q 80% of our 0.96 range = 0.77','slow LFO -> VCF and a little vibrato (explicit reconstruction choice, as the brief says)','reverb decay 3.5 s'],
 'Poly pad, one octave down. Hold chords; K3 = reverb amount.',
 ['KBD','VCO1','VCO2','MIX','VCF','EG','LFO','VCA','FX','OUT'],
 dict(octave=-1, wave=[SAW,SAW,SAW], fine=[-8,8,0], mix=[1,1,0], cutoff=18000, res=.77, attack=.5, decay=.5, sustain=1, release=1.25,
      lfoHz=.25, lfoWave=SIN, lfoPitch=.02),
 [cab('LFO.OUT','VCF.CV','CV',.12)], fx(rev=.75, decay=3.5), ['vcf.cutoff','vcf.res','fx.rev.mix','eg.a'])

add('frankenstein','FRANKEN SWOOSH','HISTORICAL','System 55 reconstruction of a synth-agnostic 1976 description', SRC_POLY,
 ['trigger the VCF envelope','set VCF attack and decay for the right speed','turn Freq/Q slowly counter-clockwise','then turn the range slowly counter-clockwise'],
 ['noise + sawtooth VCO as the source (brief suggestion; source names no oscillator)','envelope shared by VCF and VCA (engine has one EG)','numeric values'],
 'One-shot sweep: press a key, then play with K1 (start frequency), K2 (Q), K3 (sweep range) and K4 (decay) while it moves.',
 ['KBD','VCO1','NOISE','MIX','VCF','EG','VCA','FX','OUT'],
 dict(poly=False, wave=[SAW,SAW,SAW], mix=[.5,0,0], noiseMix=1.2, cutoff=250, res=.8, attack=1.1, decay=1.4, sustain=0, release=.8),
 [cab('EG.OUT','VCF.CV','CV',1.0)], fx(rev=.25, decay=2.5), ['vcf.cutoff','vcf.res','vcf.env','eg.d'])

add('pop-corn','POP CORN','RECONSTRUCTION','Own sound after a described style; no patch card exists in the brief', SRC_NONE('Gershon Kingsley, Pop Corn (early Moog recording)'),
 [], ['everything: short envelope, pulse oscillator, filter accent on every note, repetitive articulation','the 16-step pattern is an original pattern, not the recorded melody'],
 'Press PLAY (SEQ) or switch ARP on and hold keys: staccato pulse notes, each with a filter blip.',
 ['SEQ','ARP','KBD','VCO1','MIX','VCF','EG','VCA','OUT'],
 dict(poly=False, wave=[PUL,PUL,PUL], pw=[.3,.5,.5], mix=[1,0,0], cutoff=900, res=.45, attack=.002, decay=.16, sustain=0, release=.08, vcaExp=True),
 [cab('EG.OUT','VCF.CV','CV',.8)], fx(rev=.1, decay=1.2), ['vcf.cutoff','vcf.res','vcf.env','eg.d'],
 seq([67,67,63,67,62,62,60,62,67,67,63,67,70,70,67,63], bpm=132, rate='1/16', gate=.45, acc=(0,4,8,12)), arp(mode='UP', oct=2, rate='1/16', gate=.4, bpm=132))

JARRE = SRC_NONE('Jean-Michel Jarre modular sounds (Bob Moog Foundation statement cited in the brief)')
JR_ST = ['only the preset NAME is documented; no original settings are used']
add('jarre-alien-drone','ALIEN DRONE','INSPIRED','Own design under a documented sound name', JARRE, JR_ST, ['all parameters'],
 'Slowly moving drone. Hold one low note; the filter breathes by itself.', ['KBD','VCO1','VCO2','VCO3','NOISE','MIX','VCF','EG','LFO','VCA','FX','OUT'],
 dict(poly=False, wave=[SAW,SAW,TRI], baseHz=[220,440,880], fine=[-20,0,35], fmIndex=[.6,0,0], noiseMix=.2, lfoHz=.15, lfoWave=TRI, lfoPitch=.04, cutoff=600, res=.55, attack=1.5, decay=1, sustain=1, release=3),
 [cab('LFO.OUT','VCF.CV','CV',.5), cab('VCO2.OUT','VCO1.FM','AUDIO',.3)], fx(rev=.5, decay=5), ['vcf.cutoff','vcf.res','vcf.lfo','lfo.rate'])
add('jarre-mono-glide','MONO GLIDE','INSPIRED','Own design under a documented sound name', JARRE, JR_ST, ['all parameters'],
 'Mono lead with a long portamento and a touch of vibrato.', ['KBD','VCO1','VCO2','MIX','VCF','EG','LFO','VCA','FX','OUT'],
 dict(poly=False, wave=[SAW,SAW,SAW], fine=[-5,5,0], mix=[1,1,0], lfoHz=5.5, lfoWave=TRI, lfoPitch=.03, cutoff=2200, res=.35, attack=.01, decay=.25, sustain=.6, release=.3, glide=.25),
 [cab('EG.OUT','VCF.CV','CV',.5)], fx(rev=.15, decay=2), ['kbd.glide','vcf.cutoff','vcf.env','lfo.pmd'])
add('jarre-modular-fx','MODULAR FX','INSPIRED','Own design under a documented sound name', JARRE, JR_ST, ['all parameters'],
 'Bleeps and sweeps: a square LFO steps the pitch of VCO1, VCO3 frequency-modulates VCO2.', ['KBD','VCO1','VCO2','VCO3','NOISE','MIX','VCF','EG','LFO','VCA','FX','OUT'],
 dict(poly=False, wave=[PUL,SIN,TRI], baseHz=[440,440,880], fmIndex=[0,.8,0], mix=[1,.8,0], noiseMix=.15, lfoHz=6, lfoWave=3, cutoff=3000, res=.6, attack=.005, decay=.4, sustain=.4, release=.4),
 [cab('LFO.OUT','VCO1.CV','CV',.35), cab('VCO3.OUT','VCO2.FM','AUDIO',.6), cab('LFO.OUT','VCF.CV','CV',.4)], fx(rev=.3, decay=2.5, dly=.3, time=.28, fb=.45), ['vcf.cutoff','vcf.res','lfo.rate','vco2.fm'])
add('jarre-engine-g','ENGINE IN G','INSPIRED','Own design under a documented sound name', JARRE, JR_ST, ['all parameters','pattern notes (own)'],
 'Low pulsing drone around G: the LFO chops the VCA. PLAY runs a pattern of G2 and D3.', ['SEQ','KBD','VCO1','VCO2','VCO3','MIX','VCF','EG','LFO','VCA','OUT'],
 dict(poly=False, wave=[SAW,SAW,SAW], baseHz=[110,220,110], fine=[-4,3,0], lfoHz=3.5, lfoWave=SIN, lfoAmp=.85, cutoff=500, res=.5, attack=.05, decay=.3, sustain=1, release=.4),
 [], fx(rev=.2, decay=2), ['vcf.cutoff','vca.lfo','lfo.rate','vcf.res'], seq([43,43,43,50,43,43,43,50], bpm=110, rate='1/8', gate=.9, acc=(0,4)))
add('jarre-lead-seq','LEAD SEQ','INSPIRED','Own design under a documented sound name', JARRE, JR_ST, ['all parameters','pattern notes (own)'],
 'Bright sequenced lead. PLAY runs the 16 steps; edit them on the SEQ page.', ['SEQ','ARP','KBD','VCO1','VCO2','MIX','VCF','EG','VCA','FX','OUT'],
 dict(poly=False, wave=[SAW,PUL,SAW], pw=[.5,.4,.5], fine=[0,6,0], mix=[1,.7,0], cutoff=1400, res=.4, attack=.004, decay=.22, sustain=.2, release=.12, vcaExp=True),
 [cab('EG.OUT','VCF.CV','CV',.7)], fx(rev=.2, decay=2, dly=.25, time=.3, fb=.4), ['vcf.cutoff','vcf.res','vcf.env','eg.d'],
 seq([55,58,62,67,62,58,55,58,62,65,69,65,62,58,57,60], bpm=124, rate='1/16', gate=.55, acc=(0,4,8,12)))
add('jarre-epic-brass','EPIC BRASS','INSPIRED','Own design under a documented sound name', JARRE, JR_ST, ['all parameters'],
 'Poly brass swell: the filter opens as the note attacks. Play chords.', ['KBD','VCO1','VCO2','VCO3','MIX','VCF','EG','VCA','FX','OUT'],
 dict(wave=[SAW,SAW,SAW], fine=[-9,0,9], cutoff=700, res=.2, attack=.12, decay=.4, sustain=.75, release=.25),
 [cab('EG.OUT','VCF.CV','CV',.7)], fx(rev=.3, decay=2.5), ['vcf.cutoff','vcf.env','eg.a','fx.rev.mix'])

add('karn-evil-9','KARN EVIL 9 SEQ','RECONSTRUCTION','System-based reconstruction (separate sequencer, oscillator, filter, contour generators)', SRC_NONE('Sound On Sound, described in the brief'),
 ['960 sequencer + oscillator + filter + contour generators as building blocks'], ['all values','the 8-step pattern is original'],
 'PLAY starts the 960-style sequencer: pitch (SEQ.CV) and trigger (SEQ.TRIG) are separate cables. Select steps with SELECT on the SEQ page.',
 ['SEQ','KBD','VCO1','VCO2','MIX','VCF','EG','VCA','OUT'],
 dict(poly=False, wave=[SAW,PUL,SAW], pw=[.5,.35,.5], baseHz=[440,220,440], fine=[0,5,0], mix=[1,.8,0], cutoff=1500, res=.5, attack=.003, decay=.2, sustain=.3, release=.15),
 [cab('EG.OUT','VCF.CV','CV',.7)], fx(rev=.12, decay=1.5), ['vcf.cutoff','vcf.res','vcf.env','eg.d'],
 seq([48,48,55,48,51,48,58,55], bpm=140, rate='1/16', gate=.5, acc=(0,3)))

add('tangerine-schulze','TD SCHULZE SEQ','RECONSTRUCTION','Style reconstruction: evolving sequence, layered oscillators, slow LFO, filter movement', SRC_NONE('Tangerine Dream / Klaus Schulze style, described in the brief'),
 ['repeating pattern, oscillator layers, slow LFO, filter movement, variable length, editable during playback'], ['all values','pattern is original'],
 'Evolving sequence: PLAY, then change steps (SEQ page), length and the filter while it runs.',
 ['SEQ','KBD','VCO1','VCO2','VCO3','MIX','VCF','EG','LFO','VCA','FX','OUT'],
 dict(poly=False, wave=[SAW,TRI,PUL], pw=[.5,.5,.4], baseHz=[440,220,440], fine=[0,4,-6], lfoHz=.07, lfoWave=TRI, cutoff=900, res=.5, attack=.01, decay=.3, sustain=.5, release=.4),
 [cab('LFO.OUT','VCF.CV','CV',.5), cab('EG.OUT','VCF.CV','CV',.4)], fx(rev=.45, decay=4.5, dly=.3, time=.375, fb=.5), ['vcf.cutoff','vcf.res','lfo.rate','vcf.lfo'],
 seq([57,57,64,57,60,57,67,64,57,57,64,57,60,59,55,52], bpm=108, rate='1/16', gate=.7, acc=(0,8)))

add('init','M55 INIT','INSPIRED','Neutral starting patch', [], [], ['all'], 'Poly saw/triangle/sine with an envelope on the filter.', CORE,
 dict(), [cab('EG.OUT','VCF.CV','CV',.45)], fx(), ['vcf.cutoff','vcf.res','vcf.env','eg.r'])

for i,p in enumerate(P):
    p['index']=i+1
    (out / f'{i+1:02d}-{p["id"]}.json').write_text(json.dumps(p, indent=1)+'\n')
print(len(P),'patches')
