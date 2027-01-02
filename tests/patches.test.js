// Patch library: every patch validates, and EVERY cable the LCD would draw (non-normalled) changes the audio.
const M = require('../web/m55-worklet.js'), Mo = require('../web/model.js'), assert = require('assert');
const fs = require('fs'), path = require('path');
const dir = path.join(__dirname, '..', 'patches');
const sourcePatches = fs.readdirSync(dir).filter(f => f.endsWith('.json')).sort().map(f => JSON.parse(fs.readFileSync(path.join(dir, f), 'utf8')));
const clone = (o) => JSON.parse(JSON.stringify(o));
// The production factory generator normalizes legacy pattern + s960 records to FM1.
// Keep sourcePatches intact for the song-pattern contract; use normalized copies elsewhere.
const patches = sourcePatches.map(p => {
  const q = clone(p);
  if (q.seq && q.seq.kind === 'pattern' && q.s960) q.seq.kind = 'FM1';
  return q;
});
let pass = 0; const t = (n, f) => { f(); pass++; console.log('ok  -', n); };
function render(patch, secs = 3.0) {
  const e = new M.Engine(48000); e.setPatch(Mo.toEngine(patch)); e.setExt(0, 0.7); e.setExt(1, 0.5);
  const n = Math.round(secs * 48000), out = new Float32Array(n), blk = new Float32Array(128);
  const notes = patch.params.poly ? [48, 55, 64] : [55];
  for (const nn of notes) e.noteOn(nn, 100);
  for (let i = 0; i < n; i += 128) { e.render(blk, Math.min(128, n - i)); out.set(blk.subarray(0, Math.min(128, n - i)), i); }
  return out;
}
const diff = (a, b) => { let s = 0, r = 0; for (let i = 0; i < a.length; i++) { s += (a[i] - b[i]) ** 2; r += a[i] ** 2; } return Math.sqrt(s / (r || 1)); };
const peak = (a) => { let m = 0; for (const x of a) m = Math.max(m, Math.abs(x)); return m; };
const rms = (a) => { let s = 0; for (const x of a) s += x * x; return Math.sqrt(s / a.length); };

function renderLoudnessProbe(patch, holdSeconds = 1.0, tailSeconds = 0.5) {
  const e = new M.Engine(48000);
  e.setPatch(Mo.toEngine(patch)); e.setExt(0, 0.7); e.setExt(1, 0.5);
  const note = 60, holdN = Math.round(holdSeconds * 48000);
  const totalN = Math.round((holdSeconds + tailSeconds) * 48000);
  const out = new Float32Array(totalN), blk = new Float32Array(128);
  e.noteOn(note, 100);
  for (let i = 0; i < totalN; i += 128) {
    if (i === holdN) e.noteOff(note);
    const n = Math.min(128, totalN - i);
    e.render(blk, n); out.set(blk.subarray(0, n), i);
  }
  return out;
}
function windowRms(samples, start, end) {
  let sum = 0;
  for (let i = start; i < end; i++) sum += samples[i] * samples[i];
  return Math.sqrt(sum / Math.max(1, end - start));
}
const dbfs = (x) => 20 * Math.log10(Math.max(x, 1e-12));

t('35 factory patches plus RAM-only INIT; all 36 source JSON files validate', () => {
  assert.strictEqual(patches.length, 36);
  assert.strictEqual(sourcePatches.filter(p => p.id !== 'init').length, 35);
  assert(sourcePatches.some(p => p.id === 'init'), 'RAM-only INIT source patch missing');
  assert.strictEqual(new Set(patches.map(p => p.id)).size, patches.length);
  for (const p of patches) assert.deepStrictEqual(Mo.validate(p), []);
});
t('six song-linked factory patterns match all 16 owner-supplied steps', () => {
  const expected = {
    'lucky-man': [120,[62,62,66,66,69,69,71,71,74,74,73,71,69,69,62,62],[1,0,1,0,1,0,1,0,1,0,1,1,1,0,1,0],[.90,0,.80,0,.85,0,.80,0,.95,0,.75,.75,.90,0,.85,0]],
    'tomita-choir': [72,[60,60,60,60,60,60,60,60,64,64,64,64,64,64,64,64],[1,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0],[.85,0,0,0,0,0,0,0,.80,0,0,0,0,0,0,0]],
    'frankenstein': [124,[45,45,45,45,57,57,57,57,48,48,43,43,45,45,45,45],[1,0,0,0,1,0,0,0,1,0,1,0,1,0,0,0],[1,0,0,0,.85,0,0,0,.90,0,.80,0,.95,0,0,0]],
    'pop-corn': [138,[74,74,72,72,74,74,69,69,65,65,69,69,62,62,62,62],[1,0,1,0,1,0,1,0,1,0,1,0,1,0,0,0],[.90,0,.80,0,.85,0,.80,0,.85,0,.75,0,.95,0,0,0]],
    'karn-evil-9': [136,[40,52,43,45,40,50,48,47,40,52,43,45,47,45,43,42],Array(16).fill(1),[.95,.75,.80,.85,.90,.75,.80,.85,.95,.75,.80,.85,.90,.75,.80,.70]],
    'tangerine-schulze': [118,[48,55,51,60,48,55,58,55,48,55,51,60,50,53,55,46],Array(16).fill(1),[.90,.65,.75,.70,.85,.65,.80,.65,.90,.65,.75,.70,.85,.70,.80,.65]]
  };
  for (const [id, [bpm, notes, gates, accents]] of Object.entries(expected)) {
    const p = sourcePatches.find(x => x.id === id);
    assert(p, id + ' factory patch missing');
    assert.strictEqual(p.seq.kind, 'pattern', id + ' must use the 16-step pattern sequencer');
    assert.strictEqual(p.seq.bpm, bpm);
    assert.strictEqual(p.seq.rate, '1/16');
    assert.strictEqual(p.seq.pat, 0);
    const pat = p.seq.patterns[0];
    assert.strictEqual(pat.len, 16);
    assert.strictEqual(pat.steps.length, 16);
    for (let i = 0; i < 16; i++) {
      assert.strictEqual(pat.steps[i].n, notes[i], id + ' note step ' + (i + 1));
      assert.strictEqual(pat.steps[i].g, gates[i], id + ' gate step ' + (i + 1));
      assert(Math.abs(pat.steps[i].a - accents[i]) < 1e-9, id + ' accent step ' + (i + 1));
    }
  }
});

t('every patch is audible, finite and within [-1,1]', () => {
  for (const p of patches) { const o = render(p); assert(o.every(Number.isFinite)); assert(peak(o) <= 1); assert(rms(o) > 1e-3, p.id + ' silent: ' + rms(o)); }
});

t('eight owner-supplied patches: fixed-note relative-loudness diagnostic', () => {
  const ids = ['factory-16', 'factory-17', 'factory-18', 'factory-19',
               'factory-20', 'factory-21', 'factory-32', 'factory-33'];
  const rows = ids.map(id => {
    const patch = patches.find(x => x.id === id);
    assert(patch, 'missing owner-supplied patch ' + id);
    const audio = renderLoudnessProbe(patch, 1.0, 0.5);
    assert(audio.every(Number.isFinite), id + ' produced non-finite output');
    const early = windowRms(audio, 0, 7200);             // first 150 ms
    const lateHold = windowRms(audio, 12000, 48000);     // 250 ms to 1 s, note still held
    const fullHold = windowRms(audio, 0, 48000);         // full 1 s held note
    const tail = windowRms(audio, 48000, 72000);         // 500 ms after Note Off
    const peakValue = peak(audio);
    assert(peakValue > 0, id + ' rendered silence');
    return { id, name: patch.name, peak: peakValue,
             early, lateHold, fullHold, tail };
  });
  const others = rows.filter(x => x.id !== 'factory-32').map(x => x.lateHold).sort((a,b) => a-b);
  const medianOtherLate = others[Math.floor(others.length / 2)];
  const report = [
    'Fixed note: MIDI 60, velocity 100; 48 kHz; one note; 1.0 s hold + 0.5 s release tail.',
    'No normalization or gain matching. Table values are dBFS; the relative ratio is linear.',
    'name | peak dBFS | first 150 ms RMS dBFS | held 250-1000 ms RMS dBFS | full hold RMS dBFS | release tail RMS dBFS',
    ...rows.map(x => [x.name, dbfs(x.peak), dbfs(x.early), dbfs(x.lateHold), dbfs(x.fullHold), dbfs(x.tail)].join(' | ')),
    'DISCO CIRCUIT late-hold RMS relative to median of other seven: ' +
      (rows.find(x => x.id === 'factory-32').lateHold / Math.max(medianOtherLate, 1e-12)).toFixed(4)
  ].join('\n');
  fs.mkdirSync(path.join(__dirname, 'build'), { recursive: true });
  fs.writeFileSync(path.join(__dirname, 'build', 'eight_patch_loudness.txt'), report + '\n');
  console.log('\n' + report + '\n');
});
t('each patch: every patch-cable and depth-cable on the screen changes the sound; each ctl/normal audio link exists', () => {
  const report = [];
  for (const p of patches) {
    const base = render(p, 4);
    for (const c of Mo.connections(p, {})) {
      if (c.kind === 'patch') {
        const q = clone(p); Mo.cableSet(q, c.from, c.to, 0);
        const d = diff(base, render(q, 4)); report.push(`${p.id} ${c.from}>${c.to} d=${d.toExponential(1)}`);
        assert(d > 1e-3, `${p.id}: cable ${c.from}>${c.to} is decorative (diff ${d})`);
      } else if (c.kind === 'depth') {
        const q = clone(p); if (c.to === 'VCA.CV') q.params.lfoAmp = 0; else q.params.lfoPitch = 0;
        const d = diff(base, render(q, 4)); report.push(`${p.id} ${c.from}>${c.to} depth d=${d.toExponential(1)}`);
        assert(d > 1e-3, `${p.id}: depth cable ${c.from}>${c.to} is decorative`);
      } else if (c.kind === 'normal' && c.from.startsWith('VCO') || c.from === 'NOISE.OUT') {
        const q = clone(p); if (c.from === 'NOISE.OUT') q.params.noiseMix = 0; else q.params.mix[+c.from[3] - 1] = 0;
        assert(diff(base, render(q, 4)) > 1e-3, `${p.id}: mixer input ${c.from} has no effect`);
      }
    }
  }
  fs.writeFileSync(path.join(__dirname, 'build', 'cable_effects.txt'), report.join('\n') + '\n');
});
t('vertical slice: one VCO/EG/VCF/VCA CV cable changes sound; removing it restores the baseline route', () => {
  const base = clone(patches[0]);
  base.params.poly = false;
  base.params.wave = [M.WAVE.SAW, M.WAVE.SINE, M.WAVE.SINE];
  base.params.mix = [1, 0, 0];
  base.params.noiseMix = 0;
  base.params.attack = 0.005;
  base.params.decay = 0.01;
  base.params.sustain = 1;
  base.params.release = 0.05;
  base.params.cutoff = 300;
  base.params.res = 0.2;
  base.params.vcaGain = 1;
  base.params.vcaExp = false;
  base.params.master = 1;
  base.params.lfoPitch = 0;
  base.params.lfoAmp = 0;
  base.cables = [];

  const baseline = render(base, 0.25);
  const connected = clone(base);
  connected.cables.push({ from: 'EG.OUT', to: 'VCF.CV', type: 'CV', amount: 0.75 });
  const withCable = render(connected, 0.25);
  assert(diff(baseline, withCable) > 1e-3, 'EG -> VCF CV must measurably change the sound');

  const removed = clone(connected);
  assert.strictEqual(Mo.cableRemove(removed, 'EG.OUT', 'VCF.CV'), true);
  assert.strictEqual(Mo.cableRemove(removed, 'EG.OUT', 'VCF.CV'), false);
  assert.strictEqual(Mo.toEngine(removed).cables.length, 0);
  assert(!Mo.connections(removed, {}).some(c => c.kind === 'patch' && c.from === 'EG.OUT' && c.to === 'VCF.CV'));
  assert(diff(baseline, render(removed, 0.25)) < 1e-8, 'removing the cable must restore the original sound route');
});
t('LFO-to-PW patch cable is legal, visible and changes the rendered pulse waveform', () => {
  const p = clone(patches[0]); p.params.poly = false; p.params.wave = [M.WAVE.RECT, M.WAVE.RECT, M.WAVE.RECT];
  p.params.mix = [1, 0, 0]; p.params.noiseMix = 0; p.params.attack = 0.001; p.params.sustain = 1; p.cables = [];
  const baseline = render(p, 0.25), connected = clone(p);
  connected.cables.push({ from: 'LFO.OUT', to: 'VCO1.PW', type: 'CV', amount: 0.8 });
  assert.deepStrictEqual(Mo.validate(connected), []);
  assert(Mo.connections(connected, {}).some(c => c.kind === 'patch' && c.from === 'LFO.OUT' && c.to === 'VCO1.PW'));
  assert(diff(baseline, render(connected, 0.25)) > 1e-3);
});
t('VCO1 audio-rate FM can target VCO3, is visible and affects sound', () => {
  const p = clone(patches[0]); p.params.poly = false; p.params.wave = [M.WAVE.SINE, M.WAVE.SINE, M.WAVE.SAW];
  p.params.mix = [0, 0, 1]; p.params.noiseMix = 0; p.params.fmIndex = [1, 1, 1];
  p.params.attack = 0.001; p.params.sustain = 1; p.cables = [];
  const baseline = render(p, 0.25), connected = clone(p);
  connected.cables.push({ from: 'VCO1.OUT', to: 'VCO3.FM', type: 'AUDIO', amount: 1 });
  assert.deepStrictEqual(Mo.validate(connected), []);
  assert(Mo.connections(connected, {}).some(c => c.kind === 'patch' && c.from === 'VCO1.OUT' && c.to === 'VCO3.FM'));
  assert(diff(baseline, render(connected, 0.25)) > 1e-3);
});
t('modules drawn = modules touched by connections; no cable to a module that is not shown', () => {
  for (const p of patches) { const act = new Set(Mo.activeModules(p, { SEQ: true, ARP: true })); for (const c of Mo.connections(p, { SEQ: true, ARP: true })) for (const e of [c.from, c.to]) assert(act.has(e.split('.')[0]), `${p.id}: ${e}`); }
});
t('macros resolve and change the engine patch', () => {
  for (const p of patches) for (const k of p.macros) {
    const d = Mo.PARAMS[k], s = { patch: clone(p), step: 0 }; const a = JSON.stringify([Mo.toEngine(s.patch), s.patch.fx]);
    d.set(s, Mo.fromNorm(d, Mo.toNorm(d, d.get(s)) > 0.5 ? 0.1 : 0.9)); assert.notStrictEqual(JSON.stringify([Mo.toEngine(s.patch), s.patch.fx]), a, p.id + ' ' + k);
  }
});
t('every parameter: set(fromNorm) -> get round-trips inside range', () => {
  for (const [k, d] of Object.entries(Mo.PARAMS)) { if (k.startsWith('cable:')) continue; const s = { patch: clone(patches[0]), step: 3 };
    for (const n of [0, 0.5, 1]) { d.set(s, Mo.fromNorm(d, n)); const v = d.get(s); assert(v >= d.min - 1e-9 && v <= d.max + 1e-9, `${k} -> ${v}`); } }
});

t('dual 911 patch model exposes EG-A/EG-B pages, gates and legal patchbay routes', () => {
  const patch = clone(patches.find(x => x.id === 'init'));
  patch.params.envModel = 1;
  patch.params.egA = { delay: 0.03, attack: 0.12, decay: 0.25, sustain: 0.25, release: 0.4 };
  patch.params.egB = { delay: 0, attack: 0.005, decay: 0.02, sustain: 0.8, release: 0.05 };
  patch.modules.push('EGA', 'EGB');
  patch.cables.push({ from: 'EGB.OUT', to: 'VCA.CV', type: 'CV', amount: 0.2 });
  assert.deepStrictEqual(Mo.validate(patch), []);
  const engine = Mo.toEngine(patch);
  assert.strictEqual(engine.envModel, 1);
  assert.strictEqual(engine.egA.attack, 0.12);
  assert.strictEqual(engine.egB.attack, 0.005);
  assert(engine.cables.some(c => c.src === M.SRC.EG1 && c.dst === M.DST.VCF_CUT));
  assert(engine.cables.some(c => c.src === M.SRC.EG2 && c.dst === M.DST.VCA));
  const links = Mo.connections(patch, { SEQ: true, ARP: true });
  assert(links.some(c => c.from === 'EGA.OUT' && c.to === 'VCF.CV'));
  assert(links.some(c => c.from === 'EGB.OUT' && c.to === 'VCA.CV' && c.kind === 'normal'));
  assert(links.some(c => c.from === 'KBD.GATE' && c.to === 'EGA.GATE'));
  assert(links.some(c => c.from === 'KBD.GATE' && c.to === 'EGB.GATE'));
  const active = Mo.activeModules(patch, { SEQ: true, ARP: true });
  assert(active.includes('EGA') && active.includes('EGB'));
  assert(Mo.pagesFor(patch, 'EGA').flat().includes('ega.delay'));
  assert(Mo.pagesFor(patch, 'EGB').flat().includes('egb.release'));
});

t('dual 911 model and contour controls activate dual mode; legacy ADSR controls return to ADSR', () => {
  const patch = clone(patches.find(x => x.id === 'init'));
  const state = { patch, step: 0 };
  Mo.PARAMS['eg.model'].set(state, 1);
  Mo.PARAMS['ega.delay'].set(state, 0.15);
  Mo.PARAMS['egb.attack'].set(state, 0.025);
  assert.strictEqual(patch.params.envModel, 1);
  assert.strictEqual(patch.params.egA.delay, 0.15);
  assert.strictEqual(patch.params.egB.attack, 0.025);
  Mo.PARAMS['eg.a'].set(state, 0.3);
  assert.strictEqual(patch.params.envModel, 0);
  assert.strictEqual(patch.params.attack, 0.3);
});


t('921B hard-sync cable is valid, visible and serialized as a trigger route', () => {
  const patch = clone(patches.find(x => x.id === 'init'));
  patch.cables.push({ from: 'VCO1.OUT', to: 'VCO2.SYNC', type: 'TRIGGER', amount: 1 });
  assert.deepStrictEqual(Mo.validate(patch), []);
  const engine = Mo.toEngine(patch);
  assert(engine.cables.some(c => c.src === M.SRC.VCO1 && c.dst === M.DST.VCO2_SYNC && c.type === M.SIG.TRIGGER));
  assert(Mo.connections(patch, {}).some(c => c.from === 'VCO1.OUT' && c.to === 'VCO2.SYNC' && c.type === 'TRIGGER'));
});


t('ten additional song-linked patterns match owner-supplied 16-step notes, gates and accents', () => {
  const expected = [
    ['jarre-alien-drone',104,[52,52,55,55,59,59,57,57,52,52,55,55,59,59,62,62],[1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0],[.8,0,.65,0,.75,0,.65,0,.8,0,.65,0,.75,0,.7,0]],
    ['rainglass-gtr',91,[54,61,58,54,52,59,63,59,54,61,58,54,52,59,63,59],[1,0,1,1,0,0,1,0,1,0,1,1,0,0,1,0],[.9,0,0,0,0,0,0,0,.9,0,0,0,0,0,0,0]],
    ['factory-32',126,[41,41,44,41,48,44,41,39,41,41,44,41,48,44,41,39],[1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0],[.9,0,0,0,.9,0,0,0,.9,0,0,0,.9,0,0,0]],
    ['factory-33',120,[64,59,64,68,66,64,59,64,69,68,66,64,59,61,64,66],Array(16).fill(1),[.9,0,0,0,0,0,0,0,.9,0,0,0,0,0,0,0]],
    ['jarre-mono-glide',118,[67,67,69,69,71,71,74,74,72,72,71,71,69,69,67,67],[1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0],[.9,0,.75,0,.85,0,.8,0,.9,0,.7,0,.8,0,.75,0]],
    ['m55-disco-pulse-var',130,[41,41,41,53,41,41,41,53,36,36,48,36,38,38,50,38],Array(16).fill(1),[.9,.6,.75,.7,.85,.6,.75,.7,.9,.6,.75,.65,.85,.6,.8,.65]],
    ['jarre-engine-g',111,[43,43,43,46,46,48,43,43,43,43,41,41,43,46,46,43],[1,0,1,1,0,1,1,0,1,0,1,0,1,1,0,1],[.95,0,.7,.85,0,.8,.75,0,.9,0,.8,0,.85,.75,0,.7]],
    ['shine-on-you-crazy-diamond',68,[55,55,55,55,55,55,55,55,62,55,55,55,55,55,55,55],[1,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0],[.85,0,0,0,0,0,0,0,.8,0,0,0,0,0,0,0]],
    ['autobahn',160,[48,48,48,48,55,55,52,52,48,48,48,48,50,50,43,43],[1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0],[.85,0,.7,0,.8,0,.75,0,.85,0,.7,0,.8,0,.75,0]],
    ['cars',129,[62,62,62,62,64,64,67,67,69,69,67,67,64,64,62,62],[1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0],[.9,0,.75,0,.85,0,.9,0,.95,0,.8,0,.85,0,.8,0]]
  ];
  for (const [id,bpm,notes,gates,accents] of expected) {
    const p = sourcePatches.find(x => x.id === id);
    assert(p, id + ' missing');
    assert.strictEqual(p.seq.bpm,bpm,id + ' BPM');
    assert.strictEqual(p.seq.patterns[0].len,16,id + ' length');
    assert.strictEqual(p.seq.patterns[0].steps.length,16,id + ' step count');
    assert.deepStrictEqual(p.seq.patterns[0].steps.map(s=>s.n),notes,id + ' notes');
    assert.deepStrictEqual(p.seq.patterns[0].steps.map(s=>s.g),gates,id + ' gates');
    assert.deepStrictEqual(p.seq.patterns[0].steps.map(s=>s.a),accents,id + ' accents');
  }
  assert.strictEqual(sourcePatches.find(x=>x.id==='shine-on-you-crazy-diamond').index,34);
  assert.strictEqual(sourcePatches.find(x=>x.id==='autobahn').index,35);
  assert.strictEqual(sourcePatches.find(x=>x.id==='cars').index,36);
  const timing = [
    ['rainglass-gtr','1/8',.68,54],
    ['factory-32','1/16',.72,50],
    ['factory-33','1/8',.86,50]
  ];
  for (const [id,rate,gate,swing] of timing) {
    const p=sourcePatches.find(x=>x.id===id);
    assert.strictEqual(p.seq.rate,rate,id+' rate');
    assert.strictEqual(p.seq.gate,gate,id+' gate');
    assert.strictEqual(p.seq.swing,swing,id+' swing');
  }
});
console.log(`\n${pass} tests passed`);
