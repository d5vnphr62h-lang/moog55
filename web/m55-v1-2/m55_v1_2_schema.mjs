// M55 Architecture Master Specification v1.2 — isolated simulator contract.
// Prototype only: no firmware, DSP-engine, fm1link.js, or factory-preset mutation.

export const M55_V1_2_LIMITS = Object.freeze({
  maxModules: 24,
  maxRoutes: 64,
  maxParamsPerModule: 16,
  maxPatchBytes: 16 * 1024,
  uiTierMin: 0,
  uiTierMax: 4,
});

export const M55_ROUTE_CLASSES = Object.freeze([
  "PATCH_CABLE", "NORMAL_ROUTE", "SWITCH_ROUTE",
]);

export const M55_FM_COUPLINGS = Object.freeze([
  "LINEAR_AC", "LINEAR_DC", "EXPONENTIAL", "SYNC_TRIGGER",
]);

const port = (dir, signal, capability = "implemented", extra = {}) =>
  Object.freeze({ dir, signal, capability, ...extra });

export const M55_V1_2_REGISTRY = Object.freeze({
  "951_KBD": {
    tier: 0, capability: "implemented", role: "external keyboard control interface",
    ports: {
      out_pitch_cv: port("out", "CV"),
      out_gate: port("out", "GATE"),
      out_trigger: port("out", "TRIGGER"),
    },
  },
  "921A_DRV": {
    tier: 0, capability: "planned", role: "oscillator driver",
    driverFor: "921B_VCO",
    ports: {
      out_master_cv: port("out", "CV", "planned"),
      out_pwm_cv: port("out", "CV", "planned"),
      out_fm_exp_cv: port("out", "CV", "planned", { coupling: "EXPONENTIAL" }),
    },
  },
  "921B_VCO": {
    tier: 0, capability: "implemented", role: "voltage controlled oscillator",
    ports: {
      out_saw: port("out", "AUDIO"),
      out_pulse: port("out", "AUDIO"),
      out_triangle: port("out", "AUDIO"),
      in_pitch_cv: port("in", "CV"),
      in_fm_lin_ac: port("in", "CV", "implemented", { coupling: "LINEAR_AC" }),
      in_fm_lin_dc: port("in", "CV", "planned", { coupling: "LINEAR_DC" }),
      in_fm_exp: port("in", "CV", "implemented", { coupling: "EXPONENTIAL" }),
      in_sync: port("in", "TRIGGER", "planned", { coupling: "SYNC_TRIGGER" }),
      in_pwm_cv: port("in", "CV", "planned"),
    },
  },
  "903A_NOISE": {
    tier: 0, capability: "implemented", role: "white and pink noise source",
    ports: { out_white: port("out", "AUDIO"), out_pink: port("out", "AUDIO") },
  },
  "911_EG": {
    tier: 0, capability: "implemented", role: "envelope generator",
    ports: {
      in_trigger: port("in", "TRIGGER"),
      in_gate: port("in", "GATE"),
      out_cv: port("out", "CV"),
    },
  },
  "960_SEQ": {
    tier: 0, capability: "planned", role: "three-row analogue sequencer",
    ports: {
      in_clock: port("in", "TRIGGER", "planned"),
      out_cv_a: port("out", "CV", "planned"),
      out_cv_b: port("out", "CV", "planned"),
      out_cv_c: port("out", "CV", "planned"),
      out_gate: port("out", "GATE", "planned"),
    },
  },
  "984_MIXER": {
    tier: 1, capability: "implemented", role: "four-input audio mixer",
    aggregation: { inputSignal: "AUDIO", maxSourcesPerInput: 1, inputPorts: ["in_1", "in_2", "in_3", "in_4"] },
    ports: {
      in_1: port("in", "AUDIO"), in_2: port("in", "AUDIO"),
      in_3: port("in", "AUDIO"), in_4: port("in", "AUDIO"),
      out_audio: port("out", "AUDIO"),
    },
  },
  "904A_VCF": {
    tier: 2, capability: "implemented", role: "low-pass voltage controlled filter",
    ports: {
      in_audio: port("in", "AUDIO"), in_cv_cutoff: port("in", "CV", "implemented", { coupling: "EXPONENTIAL" }),
      out_audio: port("out", "AUDIO"),
    },
  },
  "904B_HPF": {
    tier: 2, capability: "planned", role: "high-pass filter",
    ports: { in_audio: port("in", "AUDIO", "planned"), out_audio: port("out", "AUDIO", "planned") },
  },
  "902_VCA": {
    tier: 3, capability: "implemented", role: "voltage controlled amplifier",
    ports: { in_audio: port("in", "AUDIO"), in_cv_ctl: port("in", "CV"), out_audio: port("out", "AUDIO") },
  },
  "914_FBB": {
    tier: 2, capability: "planned", role: "fixed filter bank",
    ports: { in_audio: port("in", "AUDIO", "planned"), out_audio: port("out", "AUDIO", "planned") },
  },
  "911A_TDLY": {
    tier: 0, capability: "planned", role: "dual trigger delay",
    ports: { in_trigger: port("in", "TRIGGER", "planned"), out_trigger: port("out", "TRIGGER", "planned") },
  },
  "961_IF": { tier: 1, capability: "planned", role: "trigger interface", ports: {} },
  "962_SW": { tier: 1, capability: "planned", role: "sequential switch", ports: {} },
  "992_CV": { tier: 1, capability: "planned", role: "CV switch panel", ports: {} },
  "993_TRG": { tier: 1, capability: "planned", role: "trigger/envelope switch panel", ports: {} },
  "OUT_BUS": {
    tier: 4, capability: "implemented", role: "audio output",
    ports: { in_audio: port("in", "AUDIO") },
  },
});

const isRecord = value => value !== null && typeof value === "object" && !Array.isArray(value);
const issue = (errors, message) => errors.push(message);

function assertStrictJsonData(value, path = "$", ancestors = new Set()) {
  if (value === null || typeof value === "string" || typeof value === "boolean") return;
  if (typeof value === "number") {
    if (!Number.isFinite(value)) throw new TypeError(`non-finite number at ${path}`);
    return;
  }
  if (typeof value !== "object") {
    throw new TypeError(`unsupported JSON value (${typeof value}) at ${path}`);
  }
  if (ancestors.has(value)) throw new TypeError(`circular reference at ${path}`);

  const isArray = Array.isArray(value);
  const prototype = Object.getPrototypeOf(value);
  if (isArray) {
    if (prototype !== Array.prototype) throw new TypeError(`non-plain array prototype at ${path}`);
  } else if (prototype !== Object.prototype && prototype !== null) {
    throw new TypeError(`non-plain object prototype at ${path}`);
  }

  ancestors.add(value);
  try {
    const ownKeys = Reflect.ownKeys(value);
    if (isArray) {
      const expected = new Set(["length"]);
      for (let i = 0; i < value.length; i++) {
        const key = String(i);
        expected.add(key);
        const descriptor = Object.getOwnPropertyDescriptor(value, key);
        if (!descriptor || !descriptor.enumerable || !Object.hasOwn(descriptor, "value")) {
          throw new TypeError(`sparse or accessor array slot at ${path}[${i}]`);
        }
        assertStrictJsonData(descriptor.value, `${path}[${i}]`, ancestors);
      }
      for (const key of ownKeys) {
        if (typeof key === "symbol" || !expected.has(key)) {
          throw new TypeError(`unsupported extra/symbol array property at ${path}`);
        }
      }
    } else {
      for (const key of ownKeys) {
        if (typeof key === "symbol") throw new TypeError(`symbol key at ${path}`);
        const descriptor = Object.getOwnPropertyDescriptor(value, key);
        if (!descriptor || !descriptor.enumerable || !Object.hasOwn(descriptor, "value")) {
          throw new TypeError(`non-enumerable or accessor property at ${path}.${key}`);
        }
        assertStrictJsonData(descriptor.value, `${path}.${key}`, ancestors);
      }
    }
  } finally {
    ancestors.delete(value);
  }
}

export function validatePatchV1_2(patch, registry = M55_V1_2_REGISTRY, opts = {}) {
  const errors = [], warnings = [];
  if (!isRecord(patch)) return { ok: false, errors: ["patch must be an object"], warnings };
  try {
    assertStrictJsonData(patch);
  } catch (error) {
    issue(errors, `strict JSON-only violation: ${error instanceof Error ? error.message : "invalid JSON data"}`);
    return { ok: false, errors, warnings };
  }

  let serializedPatch;
  try {
    serializedPatch = JSON.stringify(patch);
  } catch {
    issue(errors, "patch is not JSON serializable");
    return { ok: false, errors, warnings };
  }
  if (typeof serializedPatch !== "string") {
    issue(errors, "patch is not JSON serializable");
    return { ok: false, errors, warnings };
  }
  if (new TextEncoder().encode(serializedPatch).byteLength > M55_V1_2_LIMITS.maxPatchBytes) {
    issue(errors, `patch size limit exceeded (${M55_V1_2_LIMITS.maxPatchBytes} bytes)`);
  }
  if (typeof patch.id !== "string" || !patch.id.trim()) issue(errors, "patch.id is required");
  if (typeof patch.name !== "string" || !patch.name.trim()) issue(errors, "patch.name is required");
  if (patch.schemaVersion !== 1) issue(errors, "unsupported schemaVersion (expected 1)");
  if (!Array.isArray(patch.modules) || !Array.isArray(patch.routes)) {
    return { ok: false, errors: [...errors, "modules and routes must be arrays"], warnings };
  }
  if (patch.modules.length > M55_V1_2_LIMITS.maxModules) issue(errors, "module limit exceeded");
  if (patch.routes.length > M55_V1_2_LIMITS.maxRoutes) issue(errors, "route limit exceeded");

  const ids = new Set(), byId = new Map();
  for (const [index, m] of patch.modules.entries()) {
    if (!isRecord(m) || typeof m.id !== "string" || !m.id.trim()) {
      issue(errors, `invalid module at index ${index}`); continue;
    }
    if (ids.has(m.id)) { issue(errors, `duplicate module id: ${m.id}`); continue; }
    ids.add(m.id);
    const hasModuleType = registry !== null && typeof registry === "object" && Object.hasOwn(registry, m.type);
    const def = hasModuleType ? registry[m.type] : undefined;
    if (!def) { issue(errors, `unknown module type: ${m.type}`); continue; }
    if (!Number.isInteger(def.tier) || def.tier < M55_V1_2_LIMITS.uiTierMin || def.tier > M55_V1_2_LIMITS.uiTierMax) {
      issue(errors, `invalid UI tier on ${m.id}`);
    }
    if (strictCapability(opts) && def.capability !== "implemented") issue(errors, `module ${m.id} (${m.type}) is not implemented`);
    if (m.params !== undefined) {
      if (!isRecord(m.params) || Object.keys(m.params).length > M55_V1_2_LIMITS.maxParamsPerModule) {
        issue(errors, `invalid/excessive params on ${m.id}`);
      } else if (containsNonFiniteNumber(m.params)) {
        issue(errors, `non-finite param value on ${m.id}`);
      }
    }
    byId.set(m.id, { instance: m, def });
  }

  const routeIds = new Set(), destinationUse = new Map();
  for (const [index, r] of patch.routes.entries()) {
    if (!isRecord(r)) { issue(errors, `invalid route at index ${index}`); continue; }
    if (typeof r.id !== "string" || !r.id.trim() || routeIds.has(r.id)) issue(errors, `missing/duplicate route id: ${r.id ?? "?"}`);
    else routeIds.add(r.id);
    if (!M55_ROUTE_CLASSES.includes(r.routeClass)) { issue(errors, `invalid routeClass on ${r.id ?? "?"}`); continue; }
    const src = byId.get(r.srcMod), dst = byId.get(r.dstMod);
    if (!src || !dst) { issue(errors, `missing module for route ${r.id ?? "?"}`); continue; }
    const sp = src.def.ports?.[r.srcPort], dp = dst.def.ports?.[r.dstPort];
    if (!sp || sp.dir !== "out" || !dp || dp.dir !== "in") {
      issue(errors, `invalid port direction/reference: ${r.srcMod}.${r.srcPort} -> ${r.dstMod}.${r.dstPort}`); continue;
    }
    if (sp.signal !== dp.signal) { issue(errors, `signal mismatch on ${r.id}`); continue; }
    if (r.amount !== undefined && (!Number.isFinite(r.amount) || r.amount < -1 || r.amount > 1)) issue(errors, `amount out of range on ${r.id}`);
    if (r.coupling !== undefined) {
      if (!M55_FM_COUPLINGS.includes(r.coupling)) {
        issue(errors, `unknown coupling on ${r.id}`);
      } else if (!dp.coupling) {
        issue(errors, `coupling not supported by destination port on ${r.id}`);
      } else if (r.coupling !== dp.coupling) {
        issue(errors, `coupling mismatch on ${r.id}: expected ${dp.coupling}`);
      }
    }
    if (strictCapability(opts) && (sp.capability !== "implemented" || dp.capability !== "implemented")) issue(errors, `port capability not implemented on ${r.id}`);
    if (strictCapability(opts) && src.def.capability !== "implemented") issue(errors, `source module not implemented on ${r.id}`);
    if (strictCapability(opts) && dst.def.capability !== "implemented") issue(errors, `destination module not implemented on ${r.id}`);
    if (sp.signal === "AUDIO" && r.srcMod === r.dstMod) issue(errors, `AUDIO self-loop forbidden on ${r.id}`);
    const destKey = `${r.dstMod}.${r.dstPort}`;
    destinationUse.set(destKey, (destinationUse.get(destKey) ?? 0) + 1);
    const maxSources = dst.def.aggregation?.maxSourcesPerInput ?? 1;
    if (destinationUse.get(destKey) > maxSources) issue(errors, `input aggregation limit exceeded at ${destKey}`);
    if (r.routeClass === "SWITCH_ROUTE" && !r.switchId) issue(errors, `SWITCH_ROUTE requires switchId on ${r.id}`);
    if (r.routeClass === "NORMAL_ROUTE" && r.switchId) warnings.push(`NORMAL_ROUTE ${r.id} carries an unused switchId`);
  }

  // Reject direct audio cycles; CV loops are warnings pending bounded-cycle semantics.
  const audioEdges = new Map(), cvEdges = [];
  for (const r of patch.routes) {
    if (!r || !byId.has(r.srcMod) || !byId.has(r.dstMod)) continue;
    const signal = byId.get(r.srcMod).def.ports?.[r.srcPort]?.signal;
    if (signal === "AUDIO") {
      const edges = audioEdges.get(r.srcMod) ?? [];
      edges.push(r.dstMod); audioEdges.set(r.srcMod, edges);
    } else if (signal === "CV") cvEdges.push(r);
  }
  const visiting = new Set(), visited = new Set();
  function visit(node) {
    if (visiting.has(node)) return true;
    if (visited.has(node)) return false;
    visiting.add(node);
    for (const next of audioEdges.get(node) ?? []) if (visit(next)) return true;
    visiting.delete(node); visited.add(node); return false;
  }
  for (const node of audioEdges.keys()) if (visit(node)) { issue(errors, "AUDIO feedback cycle forbidden in v1.2"); break; }
  if (cvEdges.length) warnings.push("CV cycle/bounded modulation semantics are not fully modelled in v1.2");

  return { ok: errors.length === 0, errors, warnings };
}

function strictCapability(opts) { return opts.strictCapability === true; }
