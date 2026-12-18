// Patch library: every patch validates, and EVERY cable the LCD would draw (non-normalled) changes the audio.
const M = require('../web/m55-worklet.js'), Mo = require('../web/model.js'), assert = require('assert');
const fs = require('fs'), path = require('path');
const dir = path.join(__dirname, '..', 'patches');
const patches = fs.readdirSync(dir).filter(f => f.endsWith('.json')).sort().map(f => JSON.parse(fs.readFileSync(path.join(dir, f), 'utf8')));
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

t('EG2 CV is accepted as an LFO-rate modulation source', () => {
  assert.strictEqual(M.cableCompatible(M.SRC.EG2, M.DST.LFO_RATE, M.SIG.CV), true);
});
t('patch graph editor adds only legal engine-backed cables and removes only patch cables', () => {
  const p = JSON.parse(JSON.stringify(patches.find(x => x.id === 'init')));
  const before = p.cables.length;
  const added = Mo.addCable(p, 'LFO.OUT', 'VCF.CV', 0.42);
  assert.strictEqual(added.ok, true);
  assert.strictEqual(added.cable.type, 'CV');
  assert.strictEqual(p.cables.length, before + 1);
  assert.ok(Mo.toEngine(p).cables.some(c => c.src === Mo.SRC_MAP['LFO.OUT'] && c.dst === Mo.DST_MAP['VCF.CV']));
  assert.ok(Mo.connections(p, {}).some(c => c.from === 'LFO.OUT' && c.to === 'VCF.CV' && c.kind === 'patch'));
  assert.deepStrictEqual(Mo.addCable(p, 'LFO.OUT', 'VCF.CV', 0.2), { ok: false, reason: 'exists' });
  assert.deepStrictEqual(Mo.addCable(p, 'NOISE.OUT', 'VCO1.CV', 0.2), { ok: false, reason: 'incompatible' });
  const schema2 = JSON.parse(fs.readFileSync(path.join(__dirname, 'fixtures', 'dual911.schema2.json'), 'utf8'));
  assert.ok(Mo.sourceEndpoints(schema2).includes('EG-A.OUT') && Mo.sourceEndpoints(schema2).includes('EG-B.OUT'));
  assert.ok(!Mo.sourceEndpoints(schema2).includes('EG.OUT'));
  assert.strictEqual(Mo.removePatchCable(p, { from: 'LFO.OUT', to: 'VCF.CV', kind: 'normal' }), false);
  assert.strictEqual(Mo.removePatchCable(p, { from: 'LFO.OUT', to: 'VCF.CV', kind: 'patch' }), true);
  assert.strictEqual(p.cables.length, before);
});
t('patch graph editor enforces the engine cable capacity', () => {
  const p = JSON.parse(JSON.stringify(patches.find(x => x.id === 'init')));
  p.cables = [];
  const candidates = [];
  for (const from of Mo.sourceEndpoints(p)) for (const to of Object.keys(Mo.DST_MAP)) {
    if (Mo.cableTypeFor(from, to)) candidates.push([from, to]);
  }
  for (const [from, to] of candidates) {
    if (p.cables.length >= Mo.MAX_CABLES) break;
    const r = Mo.addCable(p, from, to, 0.3);
    if (r.ok) assert.strictEqual(r.cable.type, Mo.cableTypeFor(from, to));
  }
  assert.strictEqual(p.cables.length, Mo.MAX_CABLES);
  const extra = candidates.find(([from, to]) => !p.cables.some(c => c.from === from && c.to === to));
  assert.ok(extra, 'must have an additional legal route to test capacity');
  assert.deepStrictEqual(Mo.addCable(p, extra[0], extra[1], 0.2), { ok: false, reason: 'full' });
});
t('13 patches, unique ids, all validate', () => {
  assert.strictEqual(patches.length, 13); assert.strictEqual(new Set(patches.map(p => p.id)).size, 13);
  for (const p of patches) assert.deepStrictEqual(Mo.validate(p), []);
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
  const dual = JSON.parse(fs.readFileSync(path.join(__dirname, 'fixtures', 'dual911.schema2.json'), 'utf8'));
  for (const [k, d] of Object.entries(Mo.PARAMS)) {
    if (k.startsWith('cable:')) continue;
    const schema2Only = k.startsWith('egA.') || k.startsWith('egB.') || k === 'vca.env';
    const s = { patch: clone(schema2Only ? dual : patches[0]), step: 3 };
    for (const n of [0, 0.5, 1]) {
      d.set(s, Mo.fromNorm(d, n)); const v = d.get(s);
      assert(v >= d.min - 1e-9 && v <= d.max + 1e-9, `${k} -> ${v}`);
    }
  }
});

t('schema-2 dual 911 fixture validates and routes EG-A to VCF plus EG-B to VCA', () => {
  const dual = JSON.parse(fs.readFileSync(path.join(__dirname, 'fixtures', 'dual911.schema2.json'), 'utf8'));
  assert.deepStrictEqual(Mo.validate(dual), []);
  assert.strictEqual(Mo.toEngine(dual).envModel, '911');
  assert.strictEqual(Mo.toEngine(dual).vcaEnv, 'EG-B');
  const vcfDual = { patch: JSON.parse(JSON.stringify(dual)), step: 0 };
  Mo.PARAMS['vcf.env'].set(vcfDual, 0.6);
  assert(vcfDual.patch.cables.some(x => x.from === 'EG-A.OUT' && x.to === 'VCF.CV'));
  const vcfLegacy = { patch: JSON.parse(JSON.stringify(patches[0])), step: 0 };
  Mo.PARAMS['vcf.env'].set(vcfLegacy, 0.6);
  assert(vcfLegacy.patch.cables.some(x => x.from === 'EG.OUT' && x.to === 'VCF.CV'));
  const egA = JSON.parse(JSON.stringify(dual)); egA.params.vcaEnv = 'EG-A';
  assert(Mo.connections(egA, {}).some(x => x.from === 'EG-A.OUT' && x.to === 'VCA.CV'));
  const noEnv = JSON.parse(JSON.stringify(dual)); noEnv.params.vcaEnv = 'NONE';
  assert(!Mo.connections(noEnv, {}).some(x => x.to === 'VCA.CV' && x.from.startsWith('EG-')));
  const links = Mo.connections(dual, { SEQ: true, ARP: true });
  assert(links.some(x => x.from === 'EG-A.OUT' && x.to === 'VCF.CV'));
  assert(links.some(x => x.from === 'EG-B.OUT' && x.to === 'VCA.CV'));
  const e = new M.Engine(48000); e.setPatch(Mo.toEngine(dual)); e.noteOn(60, 100);
  const out = new Float32Array(4800); e.render(out, out.length);
  assert(e.voices[0].egALevel > 0.999);
  assert(e.voices[0].egBLevel > 0.49 && e.voices[0].egBLevel < 0.51);
});

t('source-grounded design templates validate but remain outside the 12+4 runtime bank', () => {
  const d = path.join(__dirname, '..', 'design-templates');
  const files = fs.readdirSync(d).filter(f => f.endsWith('.json')).sort();
  assert.deepStrictEqual(files, ['expressive-lead-1.json', 'expressive-lead-2.json', 'percussive-lead.json']);
  for (const f of files) {
    const p = JSON.parse(fs.readFileSync(path.join(d, f), 'utf8'));
    assert.deepStrictEqual(Mo.validate(p), [], f);
    assert.ok(!patches.some(factory => factory.id === p.id), 'design template must not enter factory bank');
  }
});
console.log(`\n${pass} tests passed`);
