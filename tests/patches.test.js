// Patch library: every patch validates, and EVERY cable the LCD would draw (non-normalled) changes the audio.
const M = require('../web/m55-worklet.js'), Mo = require('../web/model.js'), assert = require('assert');
const fs = require('fs'), path = require('path');
const root = path.join(__dirname, '..');
const factoryDir = path.join(root, 'shared', 'patches', 'factory');
const workingDir = path.join(root, 'shared', 'patches', 'working');
const patchFiles = fs.readdirSync(factoryDir).filter(f => f.endsWith('.json')).sort();
const factoryEntries = patchFiles.map(f => ({ file: f, patch: JSON.parse(fs.readFileSync(path.join(factoryDir, f), 'utf8')) })).sort((a, b) => a.patch.index - b.patch.index);
const initEntry = { file: '13-init.json', patch: JSON.parse(fs.readFileSync(path.join(workingDir, '13-init.json'), 'utf8')) };
const patches = [...factoryEntries.map(entry => entry.patch), initEntry.patch];
const bundleExpected = patches.map(p => JSON.parse(JSON.stringify(p)));
bundleExpected.forEach(p => { if (p.seq && p.seq.kind === 'pattern' && p.s960) p.seq.kind = 'FM1'; });
const aliasRegistry = JSON.parse(fs.readFileSync(path.join(root, 'shared', 'contracts', 'preset-aliases.json'), 'utf8'));
for (const [id, alias] of Object.entries(aliasRegistry.aliases)) {
  const p = bundleExpected.find(x => x.id === id);
  p.name = alias.webplayerDisplayName;
  p.firmwareNameCandidate = alias.firmwareNameCandidate;
  p.webplayerOnly = true;
}
let pass = 0; const t = (n, f) => { f(); pass++; console.log('ok  -', n); };
const clone = (o) => JSON.parse(JSON.stringify(o));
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

t('WebPlayer bundle mirrors 35 shared factory presets followed by RAM-only INIT', () => {
  global.window = {};
  require('../web/patches.js');
  const web = global.window.M55_PATCHES;
  assert.strictEqual(web.length, 36);
  assert.deepStrictEqual(web.map(p => p.id), patches.map(p => p.id));
  assert.deepStrictEqual(web, bundleExpected, 'generated browser bundle must match shared patch records plus WebPlayer display aliases');
  assert.strictEqual(web[35].id, 'init');
  assert.strictEqual(web[35].name, 'M55 INIT');
});
t('36 patches, unique ids, all validate', () => {
  assert.strictEqual(patches.length, 36); assert.strictEqual(new Set(patches.map(p => p.id)).size, 36);
  for (const p of patches) assert.deepStrictEqual(Mo.validate(p), []);
});
t('18 additional factory patches match the approved bank order', () => {
  const expected = ['REACTOR PULSE','REACTOR BASS','CHROME PLUCK','AFTERGLOW PAD','LONG ARC BASS','RAINGLASS GUITAR','M55 PIANO','SYNTH LEAD','VIOLIN','CELLO','E GUITAR','TRUMPET','SAXOPHONE','FLUTE','CLARINET','ORGAN','DISCO CIRCUIT','SOLAR BRASS'];
  assert.deepStrictEqual(bundleExpected.slice(14, 32).map(p => p.name), expected);
  assert.deepStrictEqual(bundleExpected.slice(14, 32).map(p => p.index), Array.from({ length: 18 }, (_, i) => i + 16));
  assert.deepStrictEqual(bundleExpected.slice(14, 32).map(p => p.id), Array.from({ length: 18 }, (_, i) => 'factory-' + (i + 16)));
  assert.deepStrictEqual(bundleExpected.filter(p => p.webplayerOnly === true).map(p => p.id), ['factory-21', 'factory-33']);
  assert.strictEqual(bundleExpected.find(p => p.id === 'factory-21').name, 'RAINGLASS GUITAR');
  assert.strictEqual(bundleExpected.find(p => p.id === 'factory-21').firmwareNameCandidate, 'RAINGLASS GTR');
  assert.strictEqual(bundleExpected.find(p => p.id === 'factory-33').name, 'SOLAR BRASS');
  assert.strictEqual(bundleExpected.find(p => p.id === 'factory-33').firmwareNameCandidate, 'CHARIOTS FIRE');
  assert.strictEqual(Mo.toEngine(bundleExpected.find(p => p.id === 'factory-21')).name, 'RAINGLASS GTR');
  assert.strictEqual(Mo.toEngine(bundleExpected.find(p => p.id === 'factory-33')).name, 'CHARIOTS FIRE');
  assert.strictEqual(Mo.PRESET_BANK.factoryCount, 35);
  assert.strictEqual(Mo.PRESET_BANK.initIndex, 35);
  assert.strictEqual(Mo.PRESET_BANK.userSlotCount, 8);
  assert.strictEqual(Mo.PRESET_BANK.totalCount, 44);
});
t('Moog 960 editor exposes all four stage states including REST', () => {
  const d = Mo.PARAMS['s960.stage'];
  assert.deepStrictEqual(d.labels, ['NORMAL', 'SKIP', 'STOP', 'REST']);
  assert.strictEqual(d.max, 3);
  assert.strictEqual(Mo.fromNorm(d, 1), 3);
  const p = clone(patches.find(x => x.s960));
  p.s960.stage[0] = 3;
  assert.deepStrictEqual(Mo.validate(p), []);
});
t('generated patch library documents all 36 records in index order', () => {
  const doc = fs.readFileSync(path.join(root, 'docs', 'PATCH_LIBRARY.md'), 'utf8');
  const headings = [...doc.matchAll(/^## (\d{2}) /gm)].map(m => Number(m[1]));
  assert.strictEqual(headings.length, 36);
  assert.deepStrictEqual(headings, Array.from({ length: 36 }, (_, i) => i + 1));
});
t('legacy browser preset indices migrate while preserving factory indices', () => {
  assert.strictEqual(Mo.PRESET_BANK.migrateIndex(0, 1), 0);
  assert.strictEqual(Mo.PRESET_BANK.migrateIndex(13, 1), 13);
  assert.strictEqual(Mo.PRESET_BANK.migrateIndex(14, 1), 35);
  assert.strictEqual(Mo.PRESET_BANK.migrateIndex(15, 1), 36);
  assert.strictEqual(Mo.PRESET_BANK.migrateIndex(18, 1), 39);
  assert.strictEqual(Mo.PRESET_BANK.migrateIndex(32, 2), 35);
  assert.strictEqual(Mo.PRESET_BANK.migrateIndex(33, 2), 36);
  assert.strictEqual(Mo.PRESET_BANK.migrateIndex(40, 2), 43);
  assert.strictEqual(Mo.PRESET_BANK.migrateIndex(43, 3), 43);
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
    const p = patches.find(x => x.id === id);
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

t('sequencer type and Moog 960 settings are instrument state, not patch metadata', () => {
  const patch = clone(patches[0]);
  const s960 = clone(patch.s960);
  const state = { patch, s960, seqKind: 'pattern', row: 0, step: 0 };
  Mo.PARAMS['seq.kind'].set(state, 1);
  assert.strictEqual(state.seqKind, '960');
  assert.strictEqual(patch.seq.kind, 'pattern');
  Mo.PARAMS['s960.val'].set(state, 1.25);
  assert(Math.abs(state.s960.rows[0][0] - 1.25) < 1e-9);
  assert.notStrictEqual(state.s960, patch.s960);
  assert(Mo.activeModules(patch, { seqKind: '960' }).includes('S960'));
  assert(Mo.connections(patch, { seqKind: '960' }).some(c => c.from === 'S960.CV1'));
  const legacy960 = clone(patch); legacy960.seq.kind = '960';
  assert(!Mo.activeModules(legacy960, { seqKind: 'pattern' }).includes('S960'), 'patch metadata must not override global sequencer type');
  assert(Mo.activeModules(legacy960, { seqKind: '960' }).includes('S960'));
  assert.strictEqual(Mo.pagesFor(patch, 'SEQ').length, 2);
  assert.strictEqual(Mo.pagesFor(patch, 'S960').length, 2);
});
t('patch editor exposes only engine-mapped endpoints and respects sequencer mode', () => {
  const p = clone(patches[0]);
  assert(Mo.sourceEndpoints(p, { seqKind: 'pattern' }).every(x => !x.startsWith('S960.')));
  assert(Mo.sourceEndpoints(p, { seqKind: '960' }).some(x => x.startsWith('S960.')));
  assert(Mo.destinationEndpoints().includes('VCF.CV'));
  assert(Mo.cableTypeFor('LFO.OUT', 'VCF.CV') === 'CV');
  assert.strictEqual(Mo.cableTypeFor('VCO1.OUT', 'VCF.CV'), 'CV', 'VCO1 can drive the VCF CV input according to the engine contract');
  assert.strictEqual(Mo.cableTypeFor('NOISE.OUT', 'LFO.RATE'), null, 'noise cannot drive the LFO rate input');
});
t('patch editor adds a compatible cable with bounded amount and removes only patch cables', () => {
  const p = clone(patches[0]), before = p.cables.length;
  const added = Mo.addCable(p, 'EG.OUT', 'VCF.CV', 1.4);
  assert.strictEqual(added.ok, true);
  assert.strictEqual(added.cable.amount, 1);
  assert.strictEqual(p.cables.length, before + 1);
  assert.strictEqual(Mo.validate(p).length, 0);
  assert.strictEqual(Mo.removePatchCable(p, { kind: 'normal', from: 'EG.OUT', to: 'VCF.CV' }), false);
  assert.strictEqual(Mo.removePatchCable(p, { kind: 'patch', from: 'EG.OUT', to: 'VCF.CV' }), true);
  assert.strictEqual(p.cables.length, before);
});
t('patch editor rejects duplicate, invalid and over-capacity routes without mutation', () => {
  const p = clone(patches[0]);
  const first = Mo.addCable(p, 'LFO.OUT', 'VCO1.PW', 0.25);
  assert.strictEqual(first.ok, true);
  const duplicate = Mo.addCable(p, 'LFO.OUT', 'VCO1.PW', 0.5);
  assert.strictEqual(duplicate.reason, 'exists');
  assert.strictEqual(Mo.cableTypeFor('NOISE.OUT', 'LFO.RATE'), null);
  const beforeInvalid = p.cables.length;
  const invalid = Mo.addCable(p, 'UNKNOWN.OUT', 'LFO.RATE', 0.5);
  assert.strictEqual(invalid.ok, false);
  assert.strictEqual(p.cables.length, beforeInvalid);
  while (p.cables.length < M.MAX_CABLES) {
    const pair = [['LFO.OUT','VCO2.PW'],['LFO.OUT','VCO3.PW'],['LFO.OUT','VCO1.CV'],['LFO.OUT','VCO2.CV'],['LFO.OUT','VCO3.CV'],['LFO.OUT','VCF.CV'],['LFO.OUT','VCA.CV'],['LFO.OUT','LFO.RATE']];
    const next = pair.find(([f,t]) => !p.cables.some(c => c.from === f && c.to === t) && Mo.cableTypeFor(f,t));
    if (!next) break;
    Mo.addCable(p, next[0], next[1], 0.2);
  }
  if (p.cables.length === M.MAX_CABLES) {
    const snapshot = JSON.stringify(p.cables);
    assert.strictEqual(Mo.addCable(p, 'LFO.OUT', 'VCO1.FM', 0.5).reason, 'full');
    assert.strictEqual(JSON.stringify(p.cables), snapshot);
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
  fs.mkdirSync(path.join(__dirname, 'build'), { recursive: true });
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
t('HOME module inventory includes all 17 modules while active view stays patch-scoped', () => {
  const p = patches[0];
  assert.deepStrictEqual(Mo.modulesForView(p, {}, true), Mo.MODULE_ORDER);
  assert.deepStrictEqual(Mo.modulesForView(p, {}, false), Mo.activeModules(p, {}));
  assert.strictEqual(Mo.modulesForView(p, {}, true).length, 17);
  const positions = Mo.MODULE_ORDER.map(id => { const m = Mo.MODULES[id]; return m.col + ':' + m.row; });
  assert.strictEqual(new Set(positions).size, 17, 'all HOME module tiles must have unique grid positions');
  for (const id of Mo.MODULE_ORDER) {
    const m = Mo.MODULES[id];
    assert(Number.isInteger(m.col) && m.col >= 0 && m.col < 5, id + ' HOME column is inside 240px canvas grid');
    assert(Number.isInteger(m.row) && m.row >= 0 && m.row < 4, id + ' HOME row is inside 240px canvas grid');
  }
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

console.log(`\n${pass} tests passed`);
