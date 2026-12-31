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

t('33 factory patches, unique ids, all validate', () => {
  assert.strictEqual(patches.length, 33); assert.strictEqual(new Set(patches.map(p => p.id)).size, patches.length);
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


t('HOME module geometry: all 13 modules are inside the 240x240 display, disjoint, and clear of routes/parameter strip', () => {
  const app = fs.readFileSync(path.join(__dirname, '..', 'firmware', 'app', 'app.c'), 'utf8');
  const match = app.match(/NODE\[N_COUNT\]\s*=\s*\{([\s\S]*?)\n\};/);
  assert(match, 'HOME NODE table must be present');
  const nodes = [...match[1].matchAll(/\{\s*(\d+)\s*,\s*(\d+)\s*,\s*"([^"]+)"\s*\}/g)]
    .map(m => ({ x: Number(m[1]), y: Number(m[2]), name: m[3], w: 44, h: 26 }));
  assert.strictEqual(nodes.length, 13, 'all HOME modules must be declared exactly once');
  for (const n of nodes) {
    assert(n.x >= 0 && n.y >= 20 && n.x + n.w <= 240 && n.y + n.h <= 138,
      n.name + ' must fit wholly in the HOME module region');
  }
  for (let i = 0; i < nodes.length; i++) for (let j = i + 1; j < nodes.length; j++) {
    const a = nodes[i], b = nodes[j];
    const overlap = a.x < b.x + b.w && a.x + a.w > b.x &&
                    a.y < b.y + b.h && a.y + a.h > b.y;
    assert(!overlap, a.name + ' overlaps ' + b.name);
  }
  const routeStart = 130, routeEnd = 136;
  for (const n of nodes)
    assert(n.y + n.h <= routeStart || n.y >= routeEnd,
      n.name + ' intersects the HOME cable lane');
  assert(routeEnd < 138, 'HOME cable lanes must end before the parameter strip');
});

console.log(`\n${pass} tests passed`);
