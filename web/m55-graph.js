/* M55 patch graph validation and planning — contract v1.1.
 * Control-thread only. Never call from the audio callback.
 * The result is a topology plan; DSP values remain in the source patch.
 */
'use strict';

const SIGNAL = Object.freeze({ AUDIO: 0, CV: 1, GATE: 2, TRIGGER: 3 });
const SCOPE = Object.freeze({ PER_VOICE: 0, GLOBAL: 1 });
const AGGREGATION = Object.freeze({ VOICE_SUM: 'VOICE_SUM' });
const M55_MAX_CABLES = 12;

const ERROR = Object.freeze({
  INVALID_OPTIONS: 'ERR_INVALID_OPTIONS',
  INVALID_REGISTRY: 'ERR_INVALID_REGISTRY',
  UNKNOWN_SOURCE: 'ERR_UNKNOWN_SOURCE',
  UNKNOWN_DESTINATION: 'ERR_UNKNOWN_DESTINATION',
  DIRECTION: 'ERR_DIRECTION',
  SIGNAL_TYPE: 'ERR_SIGNAL_TYPE',
  DUPLICATE: 'ERR_DUPLICATE_CABLE',
  SELF_LOOP: 'ERR_SELF_LOOP',
  CYCLE: 'ERR_CYCLE',
  CAPACITY: 'ERR_CAPACITY',
  FANIN_LIMIT: 'ERR_FANIN_LIMIT',
  SCOPE_MISMATCH: 'ERR_SCOPE_MISMATCH',
  INVALID_CABLE: 'ERR_INVALID_CABLE'
});

function fail(error, cableIndex, detail) {
  const result = { ok: false, error };
  if (Number.isInteger(cableIndex)) result.cableIndex = cableIndex;
  if (detail) result.detail = detail;
  return result;
}

function prepareRegistry(registry) {
  if (!Array.isArray(registry) || registry.length === 0)
    return fail(ERROR.INVALID_REGISTRY);
  const byId = new Map();
  const moduleIds = new Set();
  for (const p of registry) {
    if (!p || !Number.isInteger(p.id) || p.id < 0 || p.id > 0xffff ||
        !Number.isInteger(p.moduleId) || p.moduleId < 0 || p.moduleId > 0xffff ||
        (p.direction !== 'in' && p.direction !== 'out') ||
        !Number.isInteger(p.signalType) || p.signalType < SIGNAL.AUDIO || p.signalType > SIGNAL.TRIGGER ||
        (p.scope !== SCOPE.PER_VOICE && p.scope !== SCOPE.GLOBAL) ||
        (p.aggregation !== undefined && p.aggregation !== AGGREGATION.VOICE_SUM) ||
        (p.aggregation !== undefined && p.direction !== 'in') ||
        (p.maxFanIn !== undefined && (!Number.isInteger(p.maxFanIn) || p.maxFanIn < 1 || p.maxFanIn > 255)) ||
        (p.allowSumming !== undefined && typeof p.allowSumming !== 'boolean') ||
        ((p.allowSumming === undefined || p.allowSumming === false) && p.maxFanIn !== undefined && p.maxFanIn > 1) ||
        (p.aggregation === AGGREGATION.VOICE_SUM && p.scope !== SCOPE.GLOBAL) ||
        byId.has(p.id)) {
      return fail(ERROR.INVALID_REGISTRY, -1, 'Port registry contains an invalid or duplicate entry');
    }
    byId.set(p.id, p);
    moduleIds.add(p.moduleId);
  }
  return { ok: true, byId, moduleIds };
}

function compareEdges(a, b) {
  if (a.srcModuleId !== b.srcModuleId) return a.srcModuleId - b.srcModuleId;
  if (a.dstModuleId !== b.dstModuleId) return a.dstModuleId - b.dstModuleId;
  if (a.srcPortId !== b.srcPortId) return a.srcPortId - b.srcPortId;
  return a.dstPortId - b.dstPortId;
}

function validateAndPlan(registry, cables, options) {
  if (options === null || typeof options !== 'object' || Array.isArray(options) ||
      !Number.isInteger(options.maxCables) || options.maxCables < 0 ||
      options.maxCables > M55_MAX_CABLES) {
    return fail(ERROR.INVALID_OPTIONS);
  }
  const prepared = prepareRegistry(registry);
  if (!prepared.ok) return prepared;
  if (!Array.isArray(cables)) return fail(ERROR.INVALID_CABLE, -1, 'cables must be an array');

  // Capacity is a patch-storage limit: disabled cable slots still occupy the source array.
  if (cables.length > options.maxCables)
    return fail(ERROR.CAPACITY, -1, 'Source cable array exceeds configured patch capacity');

  const { byId, moduleIds } = prepared;
  const seen = new Set();
  const fanIn = new Map();
  const adjacency = new Map(Array.from(moduleIds, id => [id, new Set()]));
  const indegree = new Map(Array.from(moduleIds, id => [id, 0]));
  const edges = [];

  for (let i = 0; i < cables.length; i++) {
    const c = cables[i];
    if (!c || !Number.isInteger(c.src) || c.src < 0 || c.src > 0xffff ||
        !Number.isInteger(c.dst) || c.dst < 0 || c.dst > 0xffff ||
        !Number.isInteger(c.signalType) || c.signalType < SIGNAL.AUDIO || c.signalType > SIGNAL.TRIGGER ||
        (c.enabled !== undefined && typeof c.enabled !== 'boolean')) {
      return fail(ERROR.INVALID_CABLE, i, 'Cable fields are invalid');
    }
    // Disabled cable records remain in the source patch and retain their indices,
    // but do not participate in the executable topology, fan-in or cycle checks.
    if (c.enabled === false) continue;

    const src = byId.get(c.src), dst = byId.get(c.dst);
    if (!src) return fail(ERROR.UNKNOWN_SOURCE, i, 'Source port does not exist');
    if (!dst) return fail(ERROR.UNKNOWN_DESTINATION, i, 'Destination port does not exist');
    if (src.direction !== 'out' || dst.direction !== 'in')
      return fail(ERROR.DIRECTION, i, 'A cable must connect output to input');
    if (src.signalType !== c.signalType || dst.signalType !== c.signalType)
      return fail(ERROR.SIGNAL_TYPE, i, 'Cable, source and destination signal types must match');
    if (src.moduleId === dst.moduleId)
      return fail(ERROR.SELF_LOOP, i, 'Connections within one module are not supported');
    if (src.scope === SCOPE.PER_VOICE && dst.scope === SCOPE.GLOBAL &&
        dst.aggregation !== AGGREGATION.VOICE_SUM) {
      return fail(ERROR.SCOPE_MISMATCH, i, 'PER_VOICE to GLOBAL requires an explicit VOICE_SUM destination');
    }

    const key = c.src + ':' + c.dst;
    if (seen.has(key)) return fail(ERROR.DUPLICATE, i, 'Duplicate cable');
    seen.add(key);

    const count = (fanIn.get(c.dst) || 0) + 1;
    const maxFanIn = dst.maxFanIn === undefined ? 1 : dst.maxFanIn;
    const allowSumming = dst.allowSumming === undefined ? false : dst.allowSumming;
    if ((!allowSumming && count > 1) || count > maxFanIn) {
      return fail(ERROR.FANIN_LIMIT, i, 'Destination port fan-in limit exceeded');
    }
    fanIn.set(c.dst, count);

    edges.push({
      cableIndex: i,
      srcPortId: c.src,
      dstPortId: c.dst,
      signalType: c.signalType,
      srcModuleId: src.moduleId,
      dstModuleId: dst.moduleId
    });
    if (!adjacency.get(src.moduleId).has(dst.moduleId)) {
      adjacency.get(src.moduleId).add(dst.moduleId);
      indegree.set(dst.moduleId, indegree.get(dst.moduleId) + 1);
    }
  }

  // Kahn's algorithm with numeric uint16 moduleId ordering only.
  const ready = [];
  for (const id of moduleIds) if (indegree.get(id) === 0) ready.push(id);
  ready.sort((a, b) => a - b);
  const moduleOrder = [];
  while (ready.length) {
    const moduleId = ready.shift();
    moduleOrder.push(moduleId);
    const next = Array.from(adjacency.get(moduleId));
    next.sort((a, b) => a - b);
    for (const target of next) {
      const d = indegree.get(target) - 1;
      indegree.set(target, d);
      if (d === 0) {
        let at = 0;
        while (at < ready.length && ready[at] < target) at++;
        ready.splice(at, 0, target);
      }
    }
  }
  if (moduleOrder.length !== moduleIds.size)
    return fail(ERROR.CYCLE, -1, 'Patch graph contains a directed cycle');

  // Stable semantic edge ordering; cableIndex always remains the source-array index.
  edges.sort(compareEdges);
  return {
    ok: true,
    edges: edges.map(({ cableIndex, srcPortId, dstPortId, signalType }) =>
      ({ cableIndex, srcPortId, dstPortId, signalType })),
    moduleOrder
  };
}

const api = { SIGNAL, SCOPE, AGGREGATION, ERROR, M55_MAX_CABLES, validateAndPlan };
if (typeof module !== 'undefined' && module.exports) module.exports = api;
if (typeof window !== 'undefined') window.M55_GRAPH = api;
