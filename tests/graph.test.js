'use strict';
const assert = require('assert');
const G = require('../web/m55-graph.js');
const S = G.SIGNAL, E = G.ERROR;
const ports = [
  { id: 1, module: 'VCO1', direction: 'out', signalType: S.AUDIO },
  { id: 2, module: 'MIX', direction: 'in', signalType: S.AUDIO },
  { id: 3, module: 'MIX', direction: 'out', signalType: S.AUDIO },
  { id: 4, module: 'VCF', direction: 'in', signalType: S.AUDIO },
  { id: 5, module: 'VCF', direction: 'out', signalType: S.AUDIO },
  { id: 6, module: 'VCA', direction: 'in', signalType: S.AUDIO },
  { id: 7, module: 'VCA', direction: 'out', signalType: S.AUDIO },
  { id: 8, module: 'OUT', direction: 'in', signalType: S.AUDIO },
  { id: 9, module: 'LFO', direction: 'out', signalType: S.CV },
  { id: 10, module: 'VCF', direction: 'in', signalType: S.CV },
  { id: 11, module: 'KBD', direction: 'out', signalType: S.GATE },
  { id: 12, module: 'VCA', direction: 'in', signalType: S.GATE }
];
const cable = (src, dst, signalType) => ({ src, dst, signalType });
let passed = 0;
function test(name, fn) { fn(); passed++; console.log('ok - ' + name); }

test('plans a fully explicit AUDIO path deterministically', () => {
  const cs = [cable(1,2,S.AUDIO), cable(3,4,S.AUDIO), cable(5,6,S.AUDIO), cable(7,8,S.AUDIO)];
  const a = G.validateAndPlan(ports, cs);
  const b = G.validateAndPlan(ports, cs);
  assert.strictEqual(a.ok, true);
  assert.deepStrictEqual(a, b);
  assert(a.moduleOrder.indexOf('VCO1') < a.moduleOrder.indexOf('MIX'));
  assert(a.moduleOrder.indexOf('MIX') < a.moduleOrder.indexOf('VCF'));
  assert(a.moduleOrder.indexOf('VCF') < a.moduleOrder.indexOf('VCA'));
  assert(a.moduleOrder.indexOf('VCA') < a.moduleOrder.indexOf('OUT'));
});

test('allows independent CV and GATE edges', () => {
  const r = G.validateAndPlan(ports, [cable(9,10,S.CV), cable(11,12,S.GATE)]);
  assert.strictEqual(r.ok, true);
});

test('rejects unknown source and destination', () => {
  assert.strictEqual(G.validateAndPlan(ports,[cable(99,2,S.AUDIO)]).code,E.UNKNOWN_SOURCE);
  assert.strictEqual(G.validateAndPlan(ports,[cable(1,99,S.AUDIO)]).code,E.UNKNOWN_DESTINATION);
});

test('rejects input-to-input and output-to-output', () => {
  assert.strictEqual(G.validateAndPlan(ports,[cable(2,4,S.AUDIO)]).code,E.DIRECTION);
  assert.strictEqual(G.validateAndPlan(ports,[cable(1,3,S.AUDIO)]).code,E.DIRECTION);
});

test('rejects mismatched signal types', () => {
  assert.strictEqual(G.validateAndPlan(ports,[cable(9,10,S.AUDIO)]).code,E.SIGNAL_TYPE);
});

test('rejects duplicate cables and same-module loops', () => {
  assert.strictEqual(G.validateAndPlan(ports,[cable(1,2,S.AUDIO),cable(1,2,S.AUDIO)]).code,E.DUPLICATE);
  assert.strictEqual(G.validateAndPlan(ports,[cable(3,2,S.AUDIO)]).code,E.SELF_LOOP);
});

test('rejects directed feedback cycles', () => {
  const r = G.validateAndPlan(ports,[cable(1,2,S.AUDIO),cable(3,4,S.AUDIO),cable(5,6,S.AUDIO),cable(7,8,S.AUDIO),cable(5,2,S.AUDIO)]);
  assert.strictEqual(r.ok,false);
  assert.strictEqual(r.code,E.CYCLE);
});

test('enforces caller-supplied capacity without hard-coding the old 12-cable limit', () => {
  assert.strictEqual(G.validateAndPlan(ports,[],{maxCables:0}).ok,true);
  assert.strictEqual(G.validateAndPlan(ports,[cable(1,2,S.AUDIO)],{maxCables:0}).code,E.CAPACITY);
  assert.strictEqual(G.validateAndPlan(ports,[cable(1,2,S.AUDIO)],{maxCables:24}).ok,true);
});

test('rejects malformed or duplicate port registries', () => {
  assert.strictEqual(G.validateAndPlan([],[]).code,E.INVALID_REGISTRY);
  assert.strictEqual(G.validateAndPlan([ports[0],ports[0]],[]).code,E.INVALID_REGISTRY);
});

console.log(passed + ' graph tests passed');
