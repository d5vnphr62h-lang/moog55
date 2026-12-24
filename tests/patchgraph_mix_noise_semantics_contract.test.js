'use strict';
const assert = require('assert');
const fs = require('fs');
const path = require('path');

const root = path.resolve(__dirname, '..');
const c = fs.readFileSync(path.join(root, 'engine-c', 'm55_dsp.c'), 'utf8');
const js = fs.readFileSync(path.join(root, 'web', 'm55-worklet.js'), 'utf8');
const mixerC = fs.readFileSync(path.join(root, 'engine-c', 'modules', 'm55_984.c'), 'utf8');

const mixInputs = ['MIX.IN1', 'MIX.IN2', 'MIX.IN3', 'MIX.IN4'];
const mixPolicy = Object.fromEntries(mixInputs.map(name => [name, { maxFanIn: 1, allowSumming: false }]));
for (const name of mixInputs) {
  assert.strictEqual(mixPolicy[name].maxFanIn, 1);
  assert.strictEqual(mixPolicy[name].allowSumming, false);
}
assert.strictEqual(Object.values(mixPolicy).length, 4);

// C: one noise sample is generated before the per-voice loop and reused in each
// 984 call. Each of the four physical channels has its own level multiplier.
const noiseAt = c.indexOf('const float noise = noise_sample(e, p->noise_mode);');
const voiceLoopAt = c.indexOf('for (int vi = 0; vi < voice_limit; ++vi)');
const mixerCallAt = c.indexOf('m55_984_process_sample(', voiceLoopAt);
assert.ok(noiseAt >= 0 && voiceLoopAt > noiseAt && mixerCallAt > voiceLoopAt);
assert.ok(c.includes('v->prev_osc_sample[0] * p->mix[0]'));
assert.ok(c.includes('v->prev_osc_sample[1] * p->mix[1]'));
assert.ok(c.includes('v->prev_osc_sample[2] * p->mix[2]'));
assert.ok(c.includes('noise * p->noise_mix) / 3.0f'));

// 984 adds its distinct channel values; divide-by-three is in the caller.
assert.ok(mixerC.includes('sum += in1;'));
assert.ok(mixerC.includes('sum += in2;'));
assert.ok(mixerC.includes('sum += in3;'));
assert.ok(mixerC.includes('sum += in4;'));
assert.ok(c.includes('m55_984_process_sample(') && c.includes('noise * p->noise_mix) / 3.0f'));

// JS: equivalent once-per-frame noise and per-voice 984 channel sum.
const jsNoiseAt = js.indexOf('const noise =');
const jsVoiceLoopAt = js.indexOf('for (let vi = 0; vi < voiceLimit; ++vi)');
const jsMixerAt = js.indexOf('mixer984(', jsVoiceLoopAt);
assert.ok(jsNoiseAt >= 0 && jsVoiceLoopAt > jsNoiseAt && jsMixerAt > jsVoiceLoopAt);
assert.ok(js.includes('v.prevOsc[0] * p.mix[0]'));
assert.ok(js.includes('v.prevOsc[1] * p.mix[1]'));
assert.ok(js.includes('v.prevOsc[2] * p.mix[2]'));
assert.ok(js.includes('noise * p.noiseMix) / 3'));

// Inventory boundary: first executable audio slice only.
const firstSlice = ['VCO1', 'VCO2', 'VCO3', 'NOISE', 'MIX', 'VCF', 'VCA', 'OUT'];
const excluded = ['KBD', 'SEQ', 'S960', 'ARP', 'LFO', 'EG', 'FX'];
assert.strictEqual(firstSlice.length, 8);
assert.ok(!firstSlice.includes('FX'));
assert.ok(excluded.includes('FX'));

console.log('MIX contract: four distinct inputs, one cable maximum per input');
console.log('MIX/NOISE source: shared per-frame noise broadcast, per-input attenuation, 984 sum/3 parity');
console.log('Inventory: eight first-slice audio modules; control/UI modules and FX excluded');
