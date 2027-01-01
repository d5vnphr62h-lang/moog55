/* Explicit WebPlayer audio graph contract — validation/compiler only.
 * This module does not alter DSP routing. Runtime integration is a later gated step.
 */
'use strict';

const M55AUDIOGRAPH = (() => {
  const SOURCES = Object.freeze([
    'VCO1.OUT', 'VCO2.OUT', 'VCO3.OUT', 'NOISE.OUT',
    'MIX.OUT', 'VCF.OUT', 'VCA.OUT', 'FX.OUT'
  ]);
  const DESTINATIONS = Object.freeze([
    'MIX.IN', 'VCF.IN', 'VCA.IN', 'FX.IN', 'OUT.IN'
  ]);
  const SOURCE_SET = new Set(SOURCES);
  const DESTINATION_SET = new Set(DESTINATIONS);
  const MAX_GAIN = 2;

  function validate(edges) {
    const errors = [];
    if (!Array.isArray(edges)) return ['audioCables must be an array'];
    const seen = new Set();
    const adjacency = new Map();
    const indegree = new Map();
    const nodes = new Set();
    const fail = message => errors.push(message);

    for (let i = 0; i < edges.length; i++) {
      const edge = edges[i];
      if (!edge || typeof edge !== 'object' || Array.isArray(edge)) {
        fail(`audioCables[${i}] must be an object`);
        continue;
      }
      const { from, to, amount } = edge;
      if (!SOURCE_SET.has(from)) fail(`audioCables[${i}] invalid source ${String(from)}`);
      if (!DESTINATION_SET.has(to)) fail(`audioCables[${i}] invalid destination ${String(to)}`);
      if (!Number.isFinite(amount) || amount < 0 || amount > MAX_GAIN) {
        fail(`audioCables[${i}] amount must be finite and in [0,${MAX_GAIN}]`);
      }
      if (Object.keys(edge).some(k => !['from', 'to', 'amount'].includes(k))) {
        fail(`audioCables[${i}] contains unsupported fields`);
      }
      if (!SOURCE_SET.has(from) || !DESTINATION_SET.has(to)) continue;
      const fromNode = from.split('.')[0], toNode = to.split('.')[0];
      if (fromNode === toNode) fail(`audioCables[${i}] self-loop at ${fromNode}`);
      const key = from + '>' + to;
      if (seen.has(key)) fail(`duplicate audio edge ${key}`);
      seen.add(key);
      nodes.add(fromNode); nodes.add(toNode);
      if (!adjacency.has(fromNode)) adjacency.set(fromNode, new Set());
      if (!adjacency.get(fromNode).has(toNode)) {
        adjacency.get(fromNode).add(toNode);
        indegree.set(toNode, (indegree.get(toNode) || 0) + 1);
      }
      if (!indegree.has(fromNode)) indegree.set(fromNode, 0);
    }

    if (errors.length) return errors;
    const queue = [...nodes].filter(n => (indegree.get(n) || 0) === 0).sort();
    let visited = 0;
    while (queue.length) {
      const node = queue.shift();
      visited++;
      const next = [...(adjacency.get(node) || [])].sort();
      for (const target of next) {
        indegree.set(target, indegree.get(target) - 1);
        if (indegree.get(target) === 0) {
          queue.push(target);
          queue.sort();
        }
      }
    }
    if (visited !== nodes.size) errors.push('audioCables contains a directed cycle');
    return errors;
  }

  function compile(edges) {
    const errors = validate(edges);
    if (errors.length) return { ok: false, errors, order: [], edges: [], incoming: {} };

    const nodes = new Set();
    const adjacency = new Map();
    const indegree = new Map();
    const incoming = {};
    const sortedEdges = edges.map(e => ({ from: e.from, to: e.to, amount: e.amount }))
      .sort((a, b) => a.to.localeCompare(b.to) || a.from.localeCompare(b.from));
    for (const edge of sortedEdges) {
      const from = edge.from.split('.')[0], to = edge.to.split('.')[0];
      nodes.add(from); nodes.add(to);
      if (!adjacency.has(from)) adjacency.set(from, new Set());
      adjacency.get(from).add(to);
      indegree.set(to, (indegree.get(to) || 0) + 1);
      if (!indegree.has(from)) indegree.set(from, 0);
      if (!incoming[edge.to]) incoming[edge.to] = [];
      incoming[edge.to].push(edge);
    }
    const queue = [...nodes].filter(n => (indegree.get(n) || 0) === 0).sort();
    const order = [];
    while (queue.length) {
      const node = queue.shift();
      order.push(node);
      for (const target of [...(adjacency.get(node) || [])].sort()) {
        indegree.set(target, indegree.get(target) - 1);
        if (indegree.get(target) === 0) {
          queue.push(target);
          queue.sort();
        }
      }
    }
    return { ok: true, errors: [], order, edges: sortedEdges, incoming };
  }

  return { SOURCES, DESTINATIONS, MAX_GAIN, validate, compile };
})();

if (typeof module !== 'undefined' && module.exports) module.exports = M55AUDIOGRAPH;
else if (typeof self !== 'undefined') self.M55AUDIOGRAPH = M55AUDIOGRAPH;
