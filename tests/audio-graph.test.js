'use strict';
const assert = require('assert');
const G = require('../web/audio-graph.js');
let pass = 0;
const test = (name, fn) => { fn(); pass++; console.log('ok -', name); };

test('declares the v1 source and destination vocabulary', () => {
  assert.deepStrictEqual(G.SOURCES, ['VCO1.OUT','VCO2.OUT','VCO3.OUT','NOISE.OUT','MIX.OUT','VCF.OUT','VCA.OUT','FX.OUT']);
  assert.deepStrictEqual(G.DESTINATIONS, ['MIX.IN','VCF.IN','VCA.IN','FX.IN','OUT.IN']);
  assert.strictEqual(G.MAX_GAIN, 2);
});

test('accepts and compiles a conventional explicit signal path', () => {
  const edges = [
    { from:'VCO1.OUT', to:'MIX.IN', amount:1 },
    { from:'MIX.OUT', to:'VCF.IN', amount:1 },
    { from:'VCF.OUT', to:'VCA.IN', amount:1 },
    { from:'VCA.OUT', to:'OUT.IN', amount:1 }
  ];
  assert.deepStrictEqual(G.validate(edges), []);
  const compiled = G.compile(edges);
  assert.strictEqual(compiled.ok, true);
  assert.deepStrictEqual(compiled.order, ['VCO1','MIX','VCF','VCA','OUT']);
  assert.deepStrictEqual(compiled.incoming['MIX.IN'], [{from:'VCO1.OUT',to:'MIX.IN',amount:1}]);
});

test('compilation is deterministic regardless of input edge order', () => {
  const edges = [
    { from:'VCO2.OUT', to:'MIX.IN', amount:0.5 },
    { from:'VCO1.OUT', to:'MIX.IN', amount:1 },
    { from:'MIX.OUT', to:'OUT.IN', amount:1 }
  ];
  assert.deepStrictEqual(G.compile(edges), G.compile(edges.slice().reverse()));
});

test('empty graph is valid and contains no implicit route', () => {
  const compiled = G.compile([]);
  assert.strictEqual(compiled.ok, true);
  assert.deepStrictEqual(compiled.order, []);
  assert.deepStrictEqual(compiled.edges, []);
  assert.deepStrictEqual(compiled.incoming, {});
});

test('rejects unknown endpoints, invalid gain and extra fields', () => {
  assert(G.validate([{from:'UNKNOWN.OUT',to:'OUT.IN',amount:1}]).some(x => x.includes('invalid source')));
  assert(G.validate([{from:'VCO1.OUT',to:'UNKNOWN.IN',amount:1}]).some(x => x.includes('invalid destination')));
  for (const amount of [-0.01, 2.01, NaN, Infinity]) {
    assert(G.validate([{from:'VCO1.OUT',to:'OUT.IN',amount}]).some(x => x.includes('amount must be finite')));
  }
  assert(G.validate([{from:'VCO1.OUT',to:'OUT.IN',amount:1,enabled:true}]).some(x => x.includes('unsupported fields')));
});

test('rejects duplicate edges and same-module loops', () => {
  assert(G.validate([
    {from:'VCO1.OUT',to:'MIX.IN',amount:1},
    {from:'VCO1.OUT',to:'MIX.IN',amount:0.5}
  ]).some(x => x.includes('duplicate audio edge')));
  assert(G.validate([{from:'MIX.OUT',to:'MIX.IN',amount:1}]).some(x => x.includes('self-loop')));
});

test('rejects directed feedback cycles', () => {
  const errors = G.validate([
    {from:'MIX.OUT',to:'VCF.IN',amount:1},
    {from:'VCF.OUT',to:'MIX.IN',amount:1}
  ]);
  assert(errors.includes('audioCables contains a directed cycle'));
  assert.strictEqual(G.compile([
    {from:'MIX.OUT',to:'VCF.IN',amount:1},
    {from:'VCF.OUT',to:'MIX.IN',amount:1}
  ]).ok, false);
});

test('does not mutate the caller edge list', () => {
  const edges = [{from:'VCO1.OUT',to:'OUT.IN',amount:0.75}];
  const before = JSON.stringify(edges);
  G.compile(edges);
  assert.strictEqual(JSON.stringify(edges), before);
});

console.log('Audio graph tests: ' + pass + '/' + pass + ' passed');
