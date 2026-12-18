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

t('user-save overwrite confirmation fails closed when confirmation is unavailable', () => {
  assert.strictEqual(Mo.confirmUserSlotOverwrite(null, null), true);
  assert.strictEqual(Mo.confirmUserSlotOverwrite('', null), true);
  assert.strictEqual(Mo.confirmUserSlotOverwrite('occupied', null), false);
  assert.strictEqual(Mo.confirmUserSlotOverwrite('occupied', () => false), false);
  assert.strictEqual(Mo.confirmUserSlotOverwrite('occupied', () => true), true);
  assert.strictEqual(Mo.confirmUserSlotOverwrite('occupied', () => { throw new Error('dialog unavailable'); }), false);
});
t('12 factory patches plus M55 INIT working template; all 13 assets validate', () => {
  assert.strictEqual(patches.length, 13); assert.strictEqual(new Set(patches.map(p => p.id)).size, 13);
  const bank = Mo.presetBank(patches);
  assert.strictEqual(bank.factory.length, 12); assert.strictEqual(bank.template.id, 'init');
  assert.strictEqual(bank.factoryCount, 12); assert.strictEqual(bank.firstUserSlot, 13);
  assert.strictEqual(bank.totalSlots, 16); assert.strictEqual(bank.userSlotCount, 4);
  assert.notStrictEqual(bank.template, patches.find(p => p.id === 'init'), 'working template must be an independent copy');
  bank.template.name = 'MUTATED TEST COPY';
  assert.strictEqual(patches.find(p => p.id === 'init').name, 'M55 INIT', 'editing the working template must not mutate the source asset');
  assert.throws(() => Mo.presetBank(patches.filter(p => p.id !== 'init').slice(0, 11)), /12 factory patches/);
  for (const p of patches) assert.deepStrictEqual(Mo.validate(p), []);
});
t('schema 2 explicitly carries two independent 911-inspired contours', () => {
  const q = clone(patches[0]);
  q.schema = 2;
  q.params.envModel = 1;
  q.params.egA = { delay: 0, attack: 0.004, decay: 0.008, sustain: 0.85, release: 0.02 };
  q.params.egB = { delay: 0, attack: 0.12, decay: 0.08, sustain: 0.25, release: 0.10 };
  assert.deepStrictEqual(Mo.validate(q), []);
  const e = new M.Engine(48000); e.setPatch(Mo.toEngine(q)); e.noteOn(60, 100);
  const out = new Float32Array(2400); e.render(out, out.length);
  assert(e.voices[0].egALevel > e.voices[0].egBLevel);
  const bad = clone(q); delete bad.params.egB;
  assert(Mo.validate(bad).some(x => x.includes('egB')));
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
  for (const [k, d] of Object.entries(Mo.PARAMS)) { if (k.startsWith('cable:')) continue; const s = { patch: clone(patches[0]), step: 3 };
    for (const n of [0, 0.5, 1]) { d.set(s, Mo.fromNorm(d, n)); const v = d.get(s); assert(v >= d.min - 1e-9 && v <= d.max + 1e-9, `${k} -> ${v}`); } }
});
console.log(`\n${pass} tests passed`);
