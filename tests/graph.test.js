'use strict';
const assert = require('assert');
const fs = require('fs');
const path = require('path');
const G = require('../web/m55-graph.js');
const fixture = JSON.parse(fs.readFileSync(path.join(__dirname, 'fixtures/patchgraph_v1_1.json'), 'utf8'));
const E = G.ERROR;
let passed = 0;
function test(name, fn) {
  fn();
  passed++;
  console.log('ok - ' + name);
}
function runCase(c) {
  return G.validateAndPlan(fixture.registry, c.cables, c.options);
}
function semanticEdges(result) {
  return result.edges.map(e => [e.srcPortId, e.dstPortId, e.signalType]);
}

test('fixture declares the frozen v1.1 cable budget', () => {
  assert.strictEqual(fixture.constants.M55_MAX_CABLES, 12);
  assert.strictEqual(G.M55_MAX_CABLES, 12);
});

for (const c of fixture.cases) {
  if (c.name === 'deterministic_permutation') continue;
  test('shared fixture: ' + c.name, () => {
    const result = runCase(c);
    if (c.expect.ok) {
      assert.strictEqual(result.ok, true, JSON.stringify(result));
      if (c.expect.edgeIndices) assert.deepStrictEqual(result.edges.map(e => e.cableIndex), c.expect.edgeIndices);
    } else {
      assert.strictEqual(result.ok, false);
      assert.strictEqual(result.error, c.expect.error);
    }
  });
}

test('shared fixture: deterministic semantic plan across cable permutations', () => {
  const c = fixture.cases.find(x => x.name === 'deterministic_permutation');
  const a = G.validateAndPlan(fixture.registry, c.cables, c.options);
  const b = G.validateAndPlan(fixture.registry, c.permutedCables, c.options);
  assert.strictEqual(a.ok, true);
  assert.strictEqual(b.ok, true);
  assert.deepStrictEqual(a.moduleOrder, b.moduleOrder);
  assert.deepStrictEqual(semanticEdges(a), semanticEdges(b));
  for (const e of a.edges) {
    const sourceCable = c.cables[e.cableIndex];
    assert.strictEqual(sourceCable.src, e.srcPortId);
    assert.strictEqual(sourceCable.dst, e.dstPortId);
  }
  for (const e of b.edges) {
    const sourceCable = c.permutedCables[e.cableIndex];
    assert.strictEqual(sourceCable.src, e.srcPortId);
    assert.strictEqual(sourceCable.dst, e.dstPortId);
  }
});

test('options null returns the exact structured error, never TypeError', () => {
  assert.deepStrictEqual(G.validateAndPlan(fixture.registry, [], null), { ok: false, error: E.INVALID_OPTIONS });
});

test('options undefined returns the exact structured error, never TypeError', () => {
  assert.deepStrictEqual(G.validateAndPlan(fixture.registry, [], undefined), { ok: false, error: E.INVALID_OPTIONS });
});

test('options arrays and out-of-budget capacities are rejected', () => {
  assert.strictEqual(G.validateAndPlan(fixture.registry, [], []).error, E.INVALID_OPTIONS);
  assert.strictEqual(G.validateAndPlan(fixture.registry, [], { maxCables: 13 }).error, E.INVALID_OPTIONS);
  assert.strictEqual(G.validateAndPlan(fixture.registry, [], { maxCables: -1 }).error, E.INVALID_OPTIONS);
  assert.strictEqual(G.validateAndPlan(fixture.registry, [], { maxCables: 1.5 }).error, E.INVALID_OPTIONS);
});

test('disabled cable consumes source-array capacity but not fan-in or topology', () => {
  const c = fixture.cases.find(x => x.name === 'disabled_and_zero_amount_keep_source_indices');
  const result = runCase(c);
  assert.strictEqual(result.ok, true);
  assert.deepStrictEqual(result.edges.map(e => e.cableIndex), [1, 2]);
  assert.strictEqual(c.cables[result.edges[0].cableIndex].amount, 0);
});

test('rejects duplicate port IDs and invalid fan-in registry combinations', () => {
  const duplicate = [fixture.registry[0], fixture.registry[0]];
  assert.strictEqual(G.validateAndPlan(duplicate, [], { maxCables: 0 }).error, E.INVALID_REGISTRY);
  const invalidFanIn = fixture.registry.map(p => ({ ...p }));
  const target = invalidFanIn.find(p => p.id === 2);
  target.maxFanIn = 2;
  assert.strictEqual(G.validateAndPlan(invalidFanIn, [], { maxCables: 0 }).error, E.INVALID_REGISTRY);
  const invalidVoiceSum = fixture.registry.map(p => ({ ...p }));
  const out = invalidVoiceSum.find(p => p.id === 9);
  out.scope = G.SCOPE.PER_VOICE;
  assert.strictEqual(G.validateAndPlan(invalidVoiceSum, [], { maxCables: 0 }).error, E.INVALID_REGISTRY);
});

test('planned edges contain only topology fields and original cable indices', () => {
  const c = fixture.cases.find(x => x.name === 'disabled_and_zero_amount_keep_source_indices');
  const result = runCase(c);
  for (const edge of result.edges) {
    assert.deepStrictEqual(Object.keys(edge).sort(), ['cableIndex', 'dstPortId', 'signalType', 'srcPortId'].sort());
  }
});

console.log(passed + ' graph contract v1.1 tests passed');
