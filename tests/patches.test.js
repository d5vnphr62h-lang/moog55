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
  for (const [k, d] of Object.entries(Mo.PARAMS)) { if (k.startsWith('cable:')) continue; const s = { patch: clone(patches[0]), step: 3 };
    for (const n of [0, 0.5, 1]) { d.set(s, Mo.fromNorm(d, n)); const v = d.get(s); assert(v >= d.min - 1e-9 && v <= d.max + 1e-9, `${k} -> ${v}`); } }
});
t('dual 911 patch model exposes EG-A/EG-B pages, gates and legal patchbay routes', () => {
  const p = clone(patches.find(x => x.id === 'init'));
  p.params.envModel = 1;
  p.params.egA = { delay: 0.03, attack: 0.12, decay: 0.25, sustain: 0.25, release: 0.4 };
  p.params.egB = { delay: 0, attack: 0.005, decay: 0.02, sustain: 0.8, release: 0.05 };
  p.modules.push('EGA', 'EGB');
  p.cables.push({ from: 'EGB.OUT', to: 'VCA.CV', type: 'CV', amount: 0.2 });
  assert.deepStrictEqual(Mo.validate(p), []);
  const e = Mo.toEngine(p);
  assert.strictEqual(e.envModel, 1);
  assert.strictEqual(e.egA.attack, 0.12);
  assert.strictEqual(e.egB.attack, 0.005);
  assert(e.cables.some(c => c.src === M.SRC.EG1 && c.dst === M.DST.VCF_CUT));
  assert(e.cables.some(c => c.src === M.SRC.EG2 && c.dst === M.DST.VCA));
  const links = Mo.connections(p, { SEQ: true, ARP: true });
  assert(links.some(c => c.from === 'EGA.OUT' && c.to === 'VCF.CV'));
  assert(links.some(c => c.from === 'EGB.OUT' && c.to === 'VCA.CV' && c.kind === 'normal'));
  assert(links.some(c => c.from === 'KBD.GATE' && c.to === 'EGA.GATE'));
  assert(links.some(c => c.from === 'KBD.GATE' && c.to === 'EGB.GATE'));
  const active = Mo.activeModules(p, { SEQ: true, ARP: true });
  assert(active.includes('EGA') && active.includes('EGB'));
  assert(Mo.pagesFor(p, 'EGA').flat().includes('ega.delay'));
  assert(Mo.pagesFor(p, 'EGB').flat().includes('egb.release'));
});

t('dual 911 model and contour controls activate dual mode; legacy ADSR controls return to ADSR', () => {
  const p = clone(patches.find(x => x.id === 'init'));
  const s = { patch: p, step: 0 };
  Mo.PARAMS['eg.model'].set(s, 1);
  Mo.PARAMS['ega.delay'].set(s, 0.15);
  Mo.PARAMS['egb.attack'].set(s, 0.025);
  assert.strictEqual(p.params.envModel, 1);
  assert.strictEqual(p.params.egA.delay, 0.15);
  assert.strictEqual(p.params.egB.attack, 0.025);
  Mo.PARAMS['eg.a'].set(s, 0.3);
  assert.strictEqual(p.params.envModel, 0);
  assert.strictEqual(p.params.attack, 0.3);
});


t('FX editor ranges match firmware panel limits for delay time and reverb decay', () => {
  const delay = Mo.PARAMS['fx.dly.time'];
  const reverb = Mo.PARAMS['fx.rev.decay'];
  assert.strictEqual(delay.min, 0.01, 'delay minimum must match firmware 10 ms');
  assert.strictEqual(delay.max, 1.2, 'delay maximum must match firmware 1.2 s');
  assert.strictEqual(reverb.min, 0.1, 'reverb minimum must match firmware 100 ms');
  assert.strictEqual(reverb.max, 6, 'reverb maximum must match firmware 6 s');
  const p = clone(patches.find(x => x.id === 'init'));
  const s = { patch: p, step: 0 };
  delay.set(s, delay.min); assert.strictEqual(delay.get(s), 0.01);
  delay.set(s, delay.max); assert.strictEqual(delay.get(s), 1.2);
  reverb.set(s, reverb.min); assert.strictEqual(reverb.get(s), 0.1);
  reverb.set(s, reverb.max); assert.strictEqual(reverb.get(s), 6);
});

console.log(`\n${pass} tests passed`);
