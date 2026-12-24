'use strict';
const assert = require('assert');
const fs = require('fs');
const path = require('path');
const graph = require('../web/m55-graph.js');

const root = path.resolve(__dirname, '..');
const c = fs.readFileSync(path.join(root, 'engine-c', 'm55_dsp.c'), 'utf8');
const js = fs.readFileSync(path.join(root, 'web', 'm55-worklet.js'), 'utf8');
const generic = JSON.parse(fs.readFileSync(path.join(__dirname, 'fixtures', 'patchgraph_v1_1.json'), 'utf8'));

const outIn = {
  id: 900,
  moduleId: 90,
  direction: 'in',
  signalType: graph.SIGNAL.AUDIO,
  scope: graph.SCOPE.GLOBAL,
  aggregation: graph.AGGREGATION.VOICE_SUM,
  allowSumming: false,
  maxFanIn: 1
};
const vcaOut = {
  id: 901,
  moduleId: 89,
  direction: 'out',
  signalType: graph.SIGNAL.AUDIO,
  scope: graph.SCOPE.PER_VOICE
};
const sourceOut = {
  id: 902,
  moduleId: 88,
  direction: 'out',
  signalType: graph.SIGNAL.AUDIO,
  scope: graph.SCOPE.PER_VOICE
};
const options = { maxCables: 12 };

let result = graph.validateAndPlan({ registry: [vcaOut, outIn], cables: [{ src: 901, dst: 900 }], options });
assert.strictEqual(result.ok, true, 'one per-voice cable to OUT.IN must validate');

result = graph.validateAndPlan({
  registry: [vcaOut, sourceOut, outIn],
  cables: [{ src: 901, dst: 900 }, { src: 902, dst: 900 }],
  options
});
assert.strictEqual(result.ok, false, 'two graph cables into OUT.IN must fail');
assert.strictEqual(result.error, graph.ERROR.FANIN_LIMIT);

const genericOut = generic.registry.find(p => p.direction === 'in' &&
  p.scope === graph.SCOPE.GLOBAL && p.aggregation === graph.AGGREGATION.VOICE_SUM);
assert.ok(genericOut, 'generic fixture VOICE_SUM endpoint must exist');
assert.strictEqual(genericOut.allowSumming, true);
assert.strictEqual(genericOut.maxFanIn, 8);
assert.notStrictEqual(genericOut.maxFanIn, outIn.maxFanIn,
  'generic 8-edge fan-in example must not be mistaken for production OUT.IN');

assert.ok(c.includes('if (v->env_stage == M55_ENV_IDLE && !v->gate) continue;'));
assert.ok(c.includes('const float normalized = active ? mix / sqrtf((float)active) : 0.0f;'));
assert.ok(js.includes('if (v.stage === ENV.IDLE && !v.gate) continue;'));
assert.ok(js.includes('const norm = active ? mix / Math.sqrt(active) : 0;'));

console.log('OUT.IN contract: one graph edge accepted; second edge rejected (FANIN_LIMIT)');
console.log('OUT.IN contract: generic fixture maxFanIn=8 is distinct from production maxFanIn=1');
console.log('OUT.IN source parity: C/JS active-voice inclusion and inverse-sqrt normalization match');
