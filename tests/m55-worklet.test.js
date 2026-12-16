'use strict';
const assert = require('assert');
const M55 = require('../web/m55-worklet.js');
let passed = 0;
function test(name, fn) { fn(); passed++; console.log('ok - ' + name); }

test('default patch is sanitized and contains a real typed EG-to-filter cable', () => {
  const p = M55.defaultPatch();
  assert.strictEqual(p.cables.length, 1);
  assert.strictEqual(p.cables[0].src, M55.SRC.EG1);
  assert.strictEqual(p.cables[0].dst, M55.DST.VCF_CUT);
  assert.strictEqual(p.cables[0].type, M55.SIG.CV);
  assert.strictEqual(M55.cableCompatible(p.cables[0].src, p.cables[0].dst, p.cables[0].type), true);
});

test('invalid patch cables are rejected by the DSP sanitizer', () => {
  const p = M55.defaultPatch();
  p.cables = [
    {src:M55.SRC.EG1,dst:M55.DST.VCF_CUT,type:M55.SIG.CV,amount:0.5,enabled:true},
    {src:999,dst:M55.DST.VCA,type:M55.SIG.CV,amount:1,enabled:true},
    {src:M55.SRC.NOISE,dst:M55.DST.VCA,type:M55.SIG.TRIGGER,amount:1,enabled:true}
  ];
  const clean = M55.sanitizePatch(p);
  assert.strictEqual(clean.cables.length, 1);
});

test('polyphonic allocation tracks simultaneous notes independently', () => {
  const e = new M55.Engine(48000);
  e.noteOn(60, 100); e.noteOn(64, 90); e.noteOn(67, 80);
  const held = e.voices.filter(v => v.gate).map(v => v.note).sort((a,b)=>a-b);
  assert.deepStrictEqual(held, [60,64,67]);
  e.noteOff(64);
  assert.strictEqual(e.voices.some(v => v.gate && v.note === 64), false);
  assert.strictEqual(e.voices.some(v => v.gate && v.note === 60), true);
});

test('pressure is note-specific and panic releases every active gate', () => {
  const e = new M55.Engine(48000);
  e.noteOn(60, 100); e.noteOn(67, 100);
  e.setPressure(60, 0.75);
  const v60 = e.voices.find(v => v.gate && v.note === 60);
  const v67 = e.voices.find(v => v.gate && v.note === 67);
  assert.strictEqual(v60.pressure, 0.75);
  assert.strictEqual(v67.pressure, 0);
  e.panic();
  assert.strictEqual(e.voices.some(v => v.gate), false);
  assert.strictEqual(e.voices.every(v => v.pressure === 0), true);
});

test('render produces finite bounded audio at supported host sample rates', () => {
  for (const rate of [44100, 48000, 96000]) {
    const e = new M55.Engine(rate), out = new Float32Array(2048);
    e.noteOn(69, 110);
    e.render(out, out.length, 0);
    for (const x of out) { assert(Number.isFinite(x)); assert(x >= -1 && x <= 1); }
    assert(out.some(x => Math.abs(x) > 1e-6), 'expected audible non-zero samples');
  }
});

test('note release and panic do not leave stuck gates', () => {
  const e = new M55.Engine(48000), out = new Float32Array(4096);
  e.noteOn(60, 100); e.render(out, 512, 0);
  e.noteOff(60);
  assert.strictEqual(e.voices.some(v => v.gate), false);
  e.noteOn(62, 100); e.render(out, 512, 0);
  e.panic();
  assert.strictEqual(e.voices.some(v => v.gate), false);
  e.render(out, out.length, 0);
  assert(e.voices.every(v => v.stage === M55.ENV.IDLE || v.stage === M55.ENV.RELEASE));
});

console.log(passed + ' M55 engine tests passed');
