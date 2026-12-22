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
  "LINEAR_AC", "LINEAR_DC", "EXPONENTIAL", "PHASE_LOCK_SYNC",
]);

// Capability vocabulary (implementation status on engine-c/main, not historical verification):
//   integrated = present in the render route (reachable via the fixed chain or an m55_patch_t cable)
//   isolated   = code and unit tests exist, but the render route does not call it
//   planned    = not implemented
export const M55_CAPABILITIES = Object.freeze(["integrated", "isolated", "planned"]);

// engineTarget: where a registry port lands in engine-c/m55_dsp.h, or null when there is no counterpart.
//   { src, instances?, note? }  engine cable source   (m55_src_t), `{n}` expanded over `instances`
//   { dst, instances?, note? }  engine cable destination (m55_dst_t)
//   { fixed, note? }            implied by the fixed voice chain, no cable involved
const src = (name, instances, note) => Object.freeze({ src: name, ...(instances ? { instances } : {}), ...(note ? { note } : {}) });
const dst = (name, instances, note) => Object.freeze({ dst: name, ...(instances ? { instances } : {}), ...(note ? { note } : {}) });
const fixed = (text, note) => Object.freeze({ fixed: text, ...(note ? { note } : {}) });

const port = (dir, signal, capability = "integrated", extra = {}) =>
  Object.freeze({ dir, signal, capability, engineTarget: null, ...extra });
const planned = (dir, signal, extra = {}) => port(dir, signal, "planned", extra);
const isolated = (dir, signal, extra = {}) => port(dir, signal, "isolated", extra);

const VCO3 = [1, 2, 3], VCO2 = [1, 2];

const deepFreeze = value => {
  if (value !== null && typeof value === "object") {
    for (const key of Reflect.ownKeys(value)) deepFreeze(value[key]);
    Object.freeze(value);
  }
  return value;
};

export const M55_V1_2_REGISTRY = deepFreeze({
  "951_KBD": {
    tier: 0, capability: "integrated", role: "external keyboard control interface",
    ports: {
      out_pitch_cv: port("out", "CV", "integrated", { engineTarget: fixed("voice pitch from note events (no cable source)") }),
      out_gate: port("out", "GATE", "integrated", { engineTarget: fixed("note on/off events gate the voice envelope (no cable source)") }),
      out_trigger: port("out", "TRIGGER", "integrated", { engineTarget: src("M55_SRC_TRIG1") }),
    },
  },
  "921A_DRV": {
    tier: 0, capability: "planned", role: "oscillator driver",
    driverFor: "921B_VCO",
    ports: {
      out_master_cv: planned("out", "CV"),
      out_pwm_cv: planned("out", "CV"),
      out_fm_exp_cv: planned("out", "CV", { coupling: "EXPONENTIAL" }),
    },
  },
  "921B_VCO": {
    tier: 0, capability: "integrated", role: "voltage controlled oscillator",
    ports: {
      out_saw: port("out", "AUDIO", "integrated", { engineTarget: src("M55_SRC_VCO{n}_OUT", VCO3, "engine has one selected waveform per VCO (vco_wave), not three simultaneous outputs") }),
      out_pulse: port("out", "AUDIO", "integrated", { engineTarget: src("M55_SRC_VCO{n}_OUT", VCO3, "see out_saw") }),
      out_triangle: port("out", "AUDIO", "integrated", { engineTarget: src("M55_SRC_VCO{n}_OUT", VCO3, "see out_saw") }),
      in_pitch_cv: port("in", "CV", "integrated", { engineTarget: dst("M55_DST_VCO{n}_1V_OCT", VCO3) }),
      // AC-coupled linear FM passes the alternating/audio-rate component and blocks DC offset.
      in_fm_lin_ac: port("in", "AUDIO", "integrated", { coupling: "LINEAR_AC", engineTarget: dst("M55_DST_VCO{n}_LIN_FM", VCO2, "VCO3 has no linear-FM destination in the engine") }),
      in_fm_lin_dc: planned("in", "CV", { coupling: "LINEAR_DC" }),
      in_fm_exp: port("in", "CV", "integrated", { coupling: "EXPONENTIAL", engineTarget: dst("M55_DST_VCO{n}_1V_OCT", VCO3, "same engine destination as in_pitch_cv (1V/oct is already exponential)") }),
      // Phase-lock sync takes another oscillator's waveform, not a trigger.
      in_sync: planned("in", "AUDIO", { coupling: "PHASE_LOCK_SYNC" }),
      in_pwm_cv: planned("in", "CV"),
    },
  },
  "903A_NOISE": {
    tier: 0, capability: "integrated", role: "white and pink noise source",
    ports: {
      out_white: port("out", "AUDIO", "integrated", { engineTarget: src("M55_SRC_NOISE", null, "noise_mode selects white or pink, one at a time") }),
      out_pink: port("out", "AUDIO", "integrated", { engineTarget: src("M55_SRC_NOISE", null, "noise_mode selects white or pink, one at a time") }),
    },
  },
  "911_EG": {
    tier: 0, capability: "isolated", role: "envelope generator",
    note: "engine-c/modules/m55_911 has unit tests but the render route still uses the older envelope_step(); M55_SRC_EG1_OUT is that older envelope",
    ports: {
      in_trigger: isolated("in", "TRIGGER"),
      in_gate: isolated("in", "GATE"),
      out_cv: isolated("out", "CV"),
    },
  },
  "960_SEQ": {
    tier: 0, capability: "planned", role: "three-row analogue sequencer",
    ports: {
      in_clock: planned("in", "TRIGGER"),
      out_cv_a: planned("out", "CV"),
      out_cv_b: planned("out", "CV"),
      out_cv_c: planned("out", "CV"),
      out_gate: planned("out", "GATE"),
    },
  },
  "984_MIXER": {
    tier: 1, capability: "integrated", role: "four-input audio mixer",
    note: "internal software summing stage; not verified as an original System 55 module",
    aggregation: { inputSignal: "AUDIO", maxSourcesPerInput: 1, inputPorts: ["in_1", "in_2", "in_3", "in_4"] },
    ports: {
      in_1: port("in", "AUDIO", "integrated", { engineTarget: fixed("984 sum; engine wires VCO1-3 and noise in fixed order, levels via mix[] and noise_mix", "not freely patchable") }),
      in_2: port("in", "AUDIO", "integrated", { engineTarget: fixed("984 sum; engine wires VCO1-3 and noise in fixed order, levels via mix[] and noise_mix", "not freely patchable") }),
      in_3: port("in", "AUDIO", "integrated", { engineTarget: fixed("984 sum; engine wires VCO1-3 and noise in fixed order, levels via mix[] and noise_mix", "not freely patchable") }),
      in_4: port("in", "AUDIO", "integrated", { engineTarget: fixed("984 sum; engine wires VCO1-3 and noise in fixed order, levels via mix[] and noise_mix", "not freely patchable") }),
      out_audio: port("out", "AUDIO", "integrated", { engineTarget: fixed("984 sum output feeds the 904A ladder filter") }),
    },
  },
  "904A_VCF": {
    tier: 2, capability: "integrated", role: "low-pass voltage controlled filter",
    ports: {
      in_audio: port("in", "AUDIO", "integrated", { engineTarget: fixed("984 output feeds the ladder filter") }),
      in_cv_cutoff: port("in", "CV", "integrated", { coupling: "EXPONENTIAL", engineTarget: dst("M55_DST_VCF_CUTOFF") }),
      out_audio: port("out", "AUDIO", "integrated", { engineTarget: src("M55_SRC_VCF_OUT") }),
    },
  },
  "904B_HPF": {
    tier: 2, capability: "planned", role: "high-pass filter",
    ports: { in_audio: planned("in", "AUDIO"), out_audio: planned("out", "AUDIO") },
  },
  "902_VCA": {
    tier: 3, capability: "integrated", role: "voltage controlled amplifier",
    ports: {
      in_audio: port("in", "AUDIO", "integrated", { engineTarget: fixed("904A output feeds the 902 gain stage") }),
      in_cv_ctl: port("in", "CV", "integrated", { engineTarget: dst("M55_DST_VCA_GAIN") }),
      out_audio: port("out", "AUDIO", "integrated", { engineTarget: fixed("902 output goes to the master gain") }),
    },
  },
  "914_FBB": {
    tier: 2, capability: "planned", role: "fixed filter bank",
    ports: { in_audio: planned("in", "AUDIO"), out_audio: planned("out", "AUDIO") },
  },
  "911A_TDLY": {
    tier: 0, capability: "planned", role: "dual trigger delay",
    ports: { in_trigger: planned("in", "TRIGGER"), out_trigger: planned("out", "TRIGGER") },
  },
  "961_IF": { tier: 1, capability: "planned", role: "trigger interface", ports: {} },
  "962_SW": { tier: 1, capability: "planned", role: "sequential switch", ports: {} },
  "992_CV": { tier: 1, capability: "planned", role: "CV switch panel", ports: {} },
  "993_TRG": { tier: 1, capability: "planned", role: "trigger/envelope switch panel", ports: {} },
  "OUT_BUS": {
    tier: 4, capability: "integrated", role: "audio output",
    ports: { in_audio: port("in", "AUDIO", "integrated", { engineTarget: fixed("master_gain stage")}) },
  },
});

// Strict JSON boundary: canonicalize while measuring the exact JSON UTF-8 byte length.
// The budget is enforced during traversal, before a complete copy or JSON.stringify allocation.
// Reflect.ownKeys necessarily materializes the immediate key list (the JS object API has no
// bounded own-key iterator); its size is checked before any property values are traversed.
const MAX_JSON_DEPTH = 32;

function chargeBytes(budget, amount, path) {
  budget.bytes -= amount;
  if (budget.bytes < 0) throw new TypeError(`patch size limit exceeded (${M55_V1_2_LIMITS.maxPatchBytes} bytes) at ${path}`);
}

function jsonStringByteLength(value, budget, path) {
  // Count exactly the bytes JSON.stringify emits for a string, without creating an encoded copy.
  let bytes = 2; // opening and closing quotes
  for (let i = 0; i < value.length; i++) {
    const code = value.charCodeAt(i);
    if (code === 0x22 || code === 0x5c || code === 0x08 || code === 0x09 ||
        code === 0x0a || code === 0x0c || code === 0x0d) {
      bytes += 2;
    } else if (code < 0x20) {
      bytes += 6; // \\u00XX
    } else if (code >= 0xd800 && code <= 0xdbff) {
      const next = value.charCodeAt(i + 1);
      if (next >= 0xdc00 && next <= 0xdfff) {
        bytes += 4; // one UTF-8 supplementary code point
        i++;
      } else {
        bytes += 6; // JSON.stringify escapes lone surrogates
      }
    } else if (code >= 0xdc00 && code <= 0xdfff) {
      bytes += 6; // JSON.stringify escapes lone surrogates
    } else if (code < 0x80) {
      bytes += 1;
    } else if (code < 0x800) {
      bytes += 2;
    } else {
      bytes += 3;
    }
    if (bytes > budget.bytes) throw new TypeError(`patch size limit exceeded (${M55_V1_2_LIMITS.maxPatchBytes} bytes) at ${path}`);
  }
  chargeBytes(budget, bytes, path);
}

function copyStrictJsonData(value, path = "$", ancestors = new Set(), budget = {
  values: M55_V1_2_LIMITS.maxPatchBytes,
  bytes: M55_V1_2_LIMITS.maxPatchBytes,
}) {
  if (--budget.values < 0) throw new TypeError(`value count exceeds maximum possible patch payload at ${path}`);
  if (value === null) { chargeBytes(budget, 4, path); return null; }
  if (typeof value === "boolean") { chargeBytes(budget, value ? 4 : 5, path); return value; }
  if (typeof value === "string") {
    jsonStringByteLength(value, budget, path);
    return value;
  }
  if (typeof value === "number") {
    if (!Number.isFinite(value)) throw new TypeError(`non-finite number at ${path}`);
    chargeBytes(budget, Object.is(value, -0) ? 1 : String(value).length, path);
    return value;
  }
  if (typeof value !== "object") throw new TypeError(`unsupported JSON value (${typeof value}) at ${path}`);
  if (ancestors.has(value)) throw new TypeError(`circular reference at ${path}`);

  const array = Array.isArray(value);
  if (array && value.length > M55_V1_2_LIMITS.maxPatchBytes) {
    throw new TypeError(`array length exceeds maximum possible patch payload at ${path}`);
  }
  const prototype = Object.getPrototypeOf(value);
  if (array ? prototype !== Array.prototype : (prototype !== Object.prototype && prototype !== null)) {
    throw new TypeError(`non-plain object prototype at ${path}`);
  }
  if (ancestors.size >= MAX_JSON_DEPTH) throw new TypeError(`nesting depth exceeds ${MAX_JSON_DEPTH} at ${path}`);

  ancestors.add(value);
  try {
    const keys = Reflect.ownKeys(value);
    if (keys.length > budget.values + (array ? 1 : 0)) {
      throw new TypeError(`value count exceeds maximum possible patch payload at ${path}`);
    }

    if (array) {
      chargeBytes(budget, 2, path); // [ ]
      const expected = new Set(["length"]);
      const copy = [];
      for (let i = 0; i < value.length; i++) {
        const key = String(i);
        expected.add(key);
        const descriptor = Object.getOwnPropertyDescriptor(value, key);
        if (!descriptor || !descriptor.enumerable || !Object.hasOwn(descriptor, "value")) {
          throw new TypeError(`sparse or accessor array slot at ${path}[${i}]`);
        }
        if (i > 0) chargeBytes(budget, 1, path); // comma
        copy.push(copyStrictJsonData(descriptor.value, `${path}[${i}]`, ancestors, budget));
      }
      for (const key of keys) {
        if (typeof key === "symbol" || !expected.has(key)) {
          throw new TypeError(`unsupported extra/symbol array property at ${path}`);
        }
      }
      Object.defineProperty(copy, "toJSON", { value: undefined, enumerable: false });
      return copy;
    }

    chargeBytes(budget, 2, path); // { }
    const copy = Object.create(null);
    let first = true;
    for (const key of keys) {
      if (typeof key === "symbol") throw new TypeError(`symbol key at ${path}`);
      const descriptor = Object.getOwnPropertyDescriptor(value, key);
      if (!descriptor || !descriptor.enumerable || !Object.hasOwn(descriptor, "value")) {
        throw new TypeError(`non-enumerable or accessor property at ${path}.${key}`);
      }
      if (!first) chargeBytes(budget, 1, path); // comma
      first = false;
      jsonStringByteLength(key, budget, `${path}.[key]`);
      chargeBytes(budget, 1, path); // colon
      copy[key] = copyStrictJsonData(descriptor.value, `${path}.${key}`, ancestors, budget);
    }
    return copy;
  } finally {
    ancestors.delete(value);
  }
}

// Own-property lookup: registry/port names such as "constructor" or "__proto__" must never resolve via Object.prototype.
const ownEntry = (table, key) =>
  table !== null && typeof table === "object" && typeof key === "string" && Object.prototype.hasOwnProperty.call(table, key)
    ? table[key] : undefined;
const isRecord = value => value !== null && typeof value === "object" && !Array.isArray(value);
const issue = (errors, message) => errors.push(message);

export function validatePatchV1_2(patch, registry = M55_V1_2_REGISTRY, opts = {}) {
  const errors = [], warnings = [];
  if (!isRecord(patch)) return { ok: false, errors: ["patch must be an object"], warnings };
  // Canonicalize first: inherited fields and prototype toJSON hooks cannot affect validation or byte counting.
  try { patch = copyStrictJsonData(patch); }
  catch (error) {
    const message = error instanceof Error ? error.message : "invalid JSON data";
    issue(errors, message.startsWith("patch size limit exceeded")
      ? message
      : `strict JSON-only violation: ${message}`);
    return { ok: false, errors, warnings };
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
    if (typeof m.type !== "string") { issue(errors, `module type must be a string on ${m.id}`); continue; }
    const def = ownEntry(registry, m.type);
    if (!def) { issue(errors, `unknown module type: ${m.type} (not an own registry key)`); continue; }
    if (!Number.isInteger(def.tier) || def.tier < M55_V1_2_LIMITS.uiTierMin || def.tier > M55_V1_2_LIMITS.uiTierMax) {
      issue(errors, `invalid UI tier on ${m.id}`);
    }
    if (strictCapability(opts) && def.capability !== "integrated") issue(errors, `module ${m.id} (${m.type}) is not implemented`);
    if (m.params !== undefined && (!isRecord(m.params) || Object.keys(m.params).length > M55_V1_2_LIMITS.maxParamsPerModule)) {
      issue(errors, `invalid/excessive params on ${m.id}`);
    } else if (m.params !== undefined) {
      for (const [key, value] of Object.entries(m.params)) {
        if (typeof value === "number" && !Number.isFinite(value)) issue(errors, `non-finite param ${key} on ${m.id}`);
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
    const sp = ownEntry(src.def.ports, r.srcPort), dp = ownEntry(dst.def.ports, r.dstPort);
    if (!sp || sp.dir !== "out" || !dp || dp.dir !== "in") {
      issue(errors, `invalid port direction/reference: ${r.srcMod}.${r.srcPort} -> ${r.dstMod}.${r.dstPort}`); continue;
    }
    if (sp.signal !== dp.signal) { issue(errors, `signal mismatch on ${r.id}`); continue; }
    if (r.amount !== undefined && (!Number.isFinite(r.amount) || r.amount < -1 || r.amount > 1)) issue(errors, `amount out of range on ${r.id}`);
    if (r.coupling !== undefined && !M55_FM_COUPLINGS.includes(r.coupling)) issue(errors, `unknown coupling on ${r.id}`);
    else if (r.coupling !== undefined && !dp.coupling) issue(errors, `coupling ${r.coupling} not supported by ${r.dstMod}.${r.dstPort} on ${r.id}`);
    if (dp.coupling && r.coupling !== dp.coupling) issue(errors, `coupling mismatch on ${r.id}: expected ${dp.coupling}`);
    if (strictCapability(opts) && (sp.capability !== "integrated" || dp.capability !== "integrated")) issue(errors, `port capability not implemented on ${r.id}`);
    if (strictCapability(opts) && src.def.capability !== "integrated") issue(errors, `source module not implemented on ${r.id}`);
    if (strictCapability(opts) && dst.def.capability !== "integrated") issue(errors, `destination module not implemented on ${r.id}`);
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
    const signal = ownEntry(byId.get(r.srcMod).def.ports, r.srcPort)?.signal;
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
