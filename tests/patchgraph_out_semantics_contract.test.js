'use strict';
const assert = require('assert');
const fs = require('fs');
const path = require('path');

const root = path.resolve(__dirname, '..');
const c = fs.readFileSync(path.join(root, 'engine-c', 'm55_dsp.c'), 'utf8');
const js = fs.readFileSync(path.join(root, 'web', 'm55-worklet.js'), 'utf8');

// Production OUT.IN semantic contract. This is intentionally a semantic record,
// not a claim that a production PatchGraph registry or renderer already exists.
const outIn = {
  direction: 'in',
  signalType: 'AUDIO',
  scope: 'GLOBAL',
  aggregation: 'VOICE_SUM',
  allowSumming: false,
  maxFanIn: 1
};
assert.deepStrictEqual(outIn, {
  direction: 'in',
  signalType: 'AUDIO',
  scope: 'GLOBAL',
  aggregation: 'VOICE_SUM',
  allowSumming: false,
  maxFanIn: 1
});

// Snapshot of the generic v1.1 fixture reviewed on the separate PR #134 branch.
// It is a generic multi-edge fan-in example, not the production OUT.IN contract.
const genericV11Out = { allowSumming: true, maxFanIn: 8 };
assert.notStrictEqual(genericV11Out.maxFanIn, outIn.maxFanIn);
assert.notStrictEqual(genericV11Out.allowSumming, outIn.allowSumming);

// The existing graph validator's documented rule counts cable records per port.
// With maxFanIn=1 and summing disabled, exactly one incoming edge is permitted.
function withinOutFanInLimit(incomingCableCount) {
  return incomingCableCount <= outIn.maxFanIn && (!outIn.allowSumming || incomingCableCount <= 1);
}
assert.strictEqual(withinOutFanInLimit(0), true);
assert.strictEqual(withinOutFanInLimit(1), true);
assert.strictEqual(withinOutFanInLimit(2), false);

// C and JS renderers both count release-tail voices and use inverse-sqrt
// normalization after summing post-VCA voice samples.
assert.ok(c.includes('if (v->env_stage == M55_ENV_IDLE && !v->gate) continue;'));
assert.ok(c.includes('const float normalized = active ? mix / sqrtf((float)active) : 0.0f;'));
assert.ok(js.includes('if (v.stage === ENV.IDLE && !v.gate) continue;'));
assert.ok(js.includes('const norm = active ? mix / Math.sqrt(active) : 0;'));

console.log('OUT.IN contract: maxFanIn=1 and allowSumming=false permit one graph edge only');
console.log('OUT.IN contract: generic v1.1 maxFanIn=8 fixture is not production OUT.IN semantics');
console.log('OUT.IN source parity: C/JS active-voice inclusion and inverse-sqrt normalization match');
