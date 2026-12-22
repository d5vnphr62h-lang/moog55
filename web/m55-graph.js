/* M55 patch graph validation and planning.
 * Pure control-thread utility: never call from the audio callback.
 * Port IDs and the canonical registry are supplied by the architecture layer.
 */
'use strict';

const SIGNAL = Object.freeze({ AUDIO: 0, CV: 1, GATE: 2, TRIGGER: 3 });
const ERROR = Object.freeze({
  INVALID_REGISTRY: 'INVALID_REGISTRY',
  UNKNOWN_SOURCE: 'UNKNOWN_SOURCE',
  UNKNOWN_DESTINATION: 'UNKNOWN_DESTINATION',
  DIRECTION: 'DIRECTION',
  SIGNAL_TYPE: 'SIGNAL_TYPE',
  DUPLICATE: 'DUPLICATE',
  SELF_LOOP: 'SELF_LOOP',
  CYCLE: 'CYCLE',
  CAPACITY: 'CAPACITY',
  INVALID_CABLE: 'INVALID_CABLE'
});

function fail(code, cableIndex, detail) {
  return { ok: false, code, cableIndex, detail: detail || code };
}

function prepareRegistry(registry) {
  if (!Array.isArray(registry) || registry.length === 0) return fail(ERROR.INVALID_REGISTRY);
  const byId = new Map();
  for (const p of registry) {
    if (!p || !Number.isInteger(p.id) || p.id < 0 ||
        typeof p.module !== 'string' || !p.module ||
        (p.direction !== 'in' && p.direction !== 'out') ||
        !Number.isInteger(p.signalType) || p.signalType < 0 || p.signalType > 3 ||
        byId.has(p.id)) return fail(ERROR.INVALID_REGISTRY, -1, 'Port registry contains an invalid or duplicate entry');
    byId.set(p.id, p);
  }
  return { ok: true, byId };
}

function validateAndPlan(registry, cables, options = {}) {
  const prepared = prepareRegistry(registry);
  if (!prepared.ok) return prepared;
  if (!Array.isArray(cables)) return fail(ERROR.INVALID_CABLE, -1, 'cables must be an array');
  const maxCables = options.maxCables === undefined ? Infinity : options.maxCables;
  if (!(maxCables === Infinity || (Number.isInteger(maxCables) && maxCables >= 0)))
    return fail(ERROR.CAPACITY, -1, 'maxCables must be a non-negative integer');
  if (cables.length > maxCables) return fail(ERROR.CAPACITY, -1, 'Cable count exceeds configured capacity');

  const { byId } = prepared;
  const seen = new Set();
  const modules = new Set(registry.map(p => p.module));
  const adjacency = new Map(Array.from(modules, m => [m, new Set()]));
  const indegree = new Map(Array.from(modules, m => [m, 0]));
  const normalized = [];

  for (let i = 0; i < cables.length; i++) {
    const c = cables[i];
    if (!c || !Number.isInteger(c.src) || !Number.isInteger(c.dst) ||
        !Number.isInteger(c.signalType) || c.signalType < 0 || c.signalType > 3)
      return fail(ERROR.INVALID_CABLE, i);
    const src = byId.get(c.src), dst = byId.get(c.dst);
    if (!src) return fail(ERROR.UNKNOWN_SOURCE, i, 'Source port does not exist');
    if (!dst) return fail(ERROR.UNKNOWN_DESTINATION, i, 'Destination port does not exist');
    if (src.direction !== 'out' || dst.direction !== 'in')
      return fail(ERROR.DIRECTION, i, 'A cable must connect output to input');
    if (src.signalType !== c.signalType || dst.signalType !== c.signalType)
      return fail(ERROR.SIGNAL_TYPE, i, 'Cable, source and destination signal types must match');
    if (src.module === dst.module) return fail(ERROR.SELF_LOOP, i, 'Connections within one module are not supported');
    const key = c.src + ':' + c.dst;
    if (seen.has(key)) return fail(ERROR.DUPLICATE, i, 'Duplicate cable');
    seen.add(key);
    normalized.push({ src: c.src, dst: c.dst, signalType: c.signalType });
    if (!adjacency.get(src.module).has(dst.module)) {
      adjacency.get(src.module).add(dst.module);
      indegree.set(dst.module, indegree.get(dst.module) + 1);
    }
  }

  // Deterministic Kahn topological sort. This runs when a patch changes,
  // not in the sample-processing callback.
  const ready = Array.from(modules).filter(m => indegree.get(m) === 0).sort();
  const order = [];
  while (ready.length) {
    const module = ready.shift();
    order.push(module);
    const next = Array.from(adjacency.get(module)).sort();
    for (const target of next) {
      const d = indegree.get(target) - 1;
      indegree.set(target, d);
      if (d === 0) {
        ready.push(target);
        ready.sort();
      }
    }
  }
  if (order.length !== modules.size)
    return fail(ERROR.CYCLE, -1, 'Patch graph contains a directed cycle');

  return { ok: true, cables: normalized, moduleOrder: order };
}

const api = { SIGNAL, ERROR, validateAndPlan };
if (typeof module !== 'undefined' && module.exports) module.exports = api;
if (typeof window !== 'undefined') window.M55_GRAPH = api;
