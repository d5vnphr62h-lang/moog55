'use strict';
const assert = require('assert');
const fs = require('fs');
const path = require('path');
const M = require('../web/m55-worklet.js');
const Mo = require('../web/model.js');
const patches = JSON.parse(fs.readFileSync(path.join(__dirname, 'fixtures/m55-17-presets.json'), 'utf8'));

const clone = value => JSON.parse(JSON.stringify(value));
function render(patch, seconds = 2.0) {
  const engine = new M.Engine(48000);
  engine.setPatch(Mo.toEngine(patch));
  engine.setExt(0, 0.7);
  engine.setExt(1, 0.5);
  const frames = Math.round(seconds * 48000);
  const output = new Float32Array(frames);
  const block = new Float32Array(128);
  const notes = patch.params.poly ? [48, 55, 64] : [55];
  for (const note of notes) engine.noteOn(note, 100);
  for (let offset = 0; offset < frames; offset += 128) {
    const count = Math.min(128, frames - offset);
    engine.render(block, count);
    output.set(block.subarray(0, count), offset);
  }
  return output;
}
function rms(samples) {
  let sum = 0;
  for (const sample of samples) sum += sample * sample;
  return Math.sqrt(sum / samples.length);
}
function peak(samples) {
  let result = 0;
  for (const sample of samples) result = Math.max(result, Math.abs(sample));
  return result;
}
function relativeDiff(a, b) {
  let diff = 0, ref = 0;
  for (let i = 0; i < a.length; i++) {
    diff += (a[i] - b[i]) ** 2;
    ref += a[i] ** 2;
  }
  return Math.sqrt(diff / (ref || 1));
}

assert.strictEqual(patches.length, 17, 'bundle must contain exactly 17 presets');
assert.strictEqual(new Set(patches.map(p => p.id)).size, 17, 'preset IDs must be unique');
assert.strictEqual(new Set(patches.map(p => p.name)).size, 17, 'preset names must be unique');
for (const patch of patches) {
  assert.deepStrictEqual(Mo.validate(patch), [], patch.id + ' validation');
  assert.strictEqual(patch.origin.status, 'INSPIRED', patch.id + ' origin must remain INSPIRED');
  assert.strictEqual(patch.seq.patterns.length, 16, patch.id + ' sequencer pattern count');
  for (const pattern of patch.seq.patterns) assert.strictEqual(pattern.steps.length, 16, patch.id + ' step count');
  assert(patch.cables.length <= M.MAX_CABLES, patch.id + ' cable capacity');
}

const renderStats = [];
for (const patch of patches) {
  const baseline = render(patch);
  assert(baseline.every(Number.isFinite), patch.id + ' output must be finite');
  assert(peak(baseline) <= 1.000001, patch.id + ' output must be bounded');
  assert(rms(baseline) > 1e-4, patch.id + ' must produce audible output');
  renderStats.push({ id: patch.id, rms: rms(baseline), peak: peak(baseline) });

  for (const cable of Mo.connections(patch, { SEQ: true, ARP: true })) {
    if (cable.kind !== 'patch') continue;
    const disconnected = clone(patch);
    Mo.cableRemove(disconnected, cable.from, cable.to);
    const difference = relativeDiff(baseline, render(disconnected));
    assert(difference > 1e-5,
      patch.id + ' cable ' + cable.from + '>' + cable.to + ' did not measurably affect render (diff=' + difference + ')');
  }
}
console.log('17-preset bundle: 17/17 validate, render finite/bounded/audible, and stored patch cables affect output');
console.log(JSON.stringify(renderStats));
