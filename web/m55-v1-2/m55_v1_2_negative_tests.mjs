// Negatieve tests tegen de ECHTE validatePatchV1_2 (PR #118). Geen nepvalidator.
// Bestaand gedrag, vier aangescherpte validatorregels en twee expliciet gescheiden open punten.
// Alleen de switchId-registrykoppeling blijft als todo staan; 921B volgt de aparte domeinbeslissing.
import test from "node:test";
import assert from "node:assert/strict";
import { validatePatchV1_2, M55_V1_2_LIMITS, M55_V1_2_REGISTRY } from "./m55_v1_2_schema.mjs";

const base = (modules, routes, extra = {}) => ({ id: "neg", name: "neg", schemaVersion: 1, modules, routes, ...extra });
const cable = (id, srcMod, srcPort, dstMod, dstPort, extra = {}) => ({ id, routeClass: "PATCH_CABLE", srcMod, srcPort, dstMod, dstPort, ...extra });
const has = (res, text) => res.errors.some(e => e.includes(text));

// ---- Deel 1: bestaand validatorgedrag dat met tests wordt vastgepind ----
test("neg: AUDIO -> CV wordt geweigerd (signal mismatch)", () => {
  const res = validatePatchV1_2(base(
    [{ id: "v", type: "921B_VCO" }, { id: "f", type: "904A_VCF" }],
    [cable("r1", "v", "out_saw", "f", "in_cv_cutoff", { coupling: "EXPONENTIAL" })]));
  assert.equal(res.ok, false); assert.ok(has(res, "signal mismatch"));
});
test("neg: twee CV-bronnen op één CV-ingang worden geweigerd", () => {
  const res = validatePatchV1_2(base(
    [{ id: "k", type: "951_KBD" }, { id: "e", type: "911_EG" }, { id: "f", type: "904A_VCF" }],
    [cable("r1", "k", "out_pitch_cv", "f", "in_cv_cutoff", { coupling: "EXPONENTIAL" }),
     cable("r2", "e", "out_cv", "f", "in_cv_cutoff", { coupling: "EXPONENTIAL" })]));
  assert.equal(res.ok, false); assert.ok(has(res, "input aggregation limit exceeded"));
});
test("neg: onbekend moduletype wordt geweigerd", () => {
  const res = validatePatchV1_2(base([{ id: "x", type: "NOPE" }], []));
  assert.equal(res.ok, false); assert.ok(has(res, "unknown module type"));
});
test("neg: SWITCH_ROUTE zonder switchId wordt geweigerd", () => {
  const res = validatePatchV1_2(base(
    [{ id: "k", type: "951_KBD" }, { id: "e", type: "911_EG" }],
    [{ id: "r1", routeClass: "SWITCH_ROUTE", srcMod: "k", srcPort: "out_gate", dstMod: "e", dstPort: "in_gate" }]));
  assert.equal(res.ok, false); assert.ok(has(res, "requires switchId"));
});
test("neg: AUDIO-zelflus wordt geweigerd", () => {
  const res = validatePatchV1_2(base([{ id: "m", type: "984_MIXER" }],
    [cable("r1", "m", "out_audio", "m", "in_1")]));
  assert.equal(res.ok, false); assert.ok(has(res, "self-loop"));
});
test("neg: amount buiten -1..1 wordt geweigerd; NaN valt onder Strict JSON-only", () => {
  const invalidRange = validatePatchV1_2(base(
    [{ id: "e", type: "911_EG" }, { id: "a", type: "902_VCA" }],
    [cable("r1", "e", "out_cv", "a", "in_cv_ctl", { amount: 2 })]));
  assert.equal(invalidRange.ok, false);
  assert.ok(has(invalidRange, "amount out of range"));

  const nonFinite = validatePatchV1_2(base(
    [{ id: "e", type: "911_EG" }, { id: "a", type: "902_VCA" }],
    [cable("r1", "e", "out_cv", "a", "in_cv_ctl", { amount: NaN })]));
  assert.equal(nonFinite.ok, false);
  assert.ok(has(nonFinite, "strict JSON-only violation"));
});

// ---- Vier validatorregels die in deze branch worden afgedwongen ----
test("neg: BigInt en circulaire verwijzingen worden door Strict JSON-only afgewezen", () => {
  const withBigInt = base([{ id: "e", type: "911_EG", params: { value: 1n } }], []);
  const bigIntResult = validatePatchV1_2(withBigInt);
  assert.equal(bigIntResult.ok, false);
  assert.ok(has(bigIntResult, "strict JSON-only violation"));

  const circular = base([{ id: "e", type: "911_EG", params: {} }], []);
  circular.meta = {}; circular.meta.self = circular.meta;
  const circularResult = validatePatchV1_2(circular);
  assert.equal(circularResult.ok, false);
  assert.ok(has(circularResult, "strict JSON-only violation"));
});
test("neg: prototype-sleutels als moduletype geven 'unknown module type'", () => {
  for (const type of ["constructor", "toString", "__proto__", "hasOwnProperty"]) {
    const res = validatePatchV1_2(base([{ id: "x", type }], []));
    assert.ok(has(res, "unknown module type"), `type=${type}: ${res.errors.join("; ")}`);
  }
});
test("neg: maxPatchBytes meet UTF-8-bytes, niet JavaScript string.length", () => {
  const patch = base([{ id: "e", type: "911_EG", params: { note: "é".repeat(8192) } }], []);
  assert.ok(JSON.stringify(patch).length < M55_V1_2_LIMITS.maxPatchBytes);
  assert.ok(new TextEncoder().encode(JSON.stringify(patch)).byteLength > M55_V1_2_LIMITS.maxPatchBytes);
  const res = validatePatchV1_2(patch);
  assert.equal(res.ok, false); assert.ok(has(res, "patch size limit exceeded"));
});
test("neg: maxPatchBytes accepteert de exacte grens en weigert één byte erboven", () => {
  const patch = base([{ id: "e", type: "911_EG", params: { note: "" } }], []);
  const initialBytes = new TextEncoder().encode(JSON.stringify(patch)).byteLength;
  patch.modules[0].params.note = "x".repeat(M55_V1_2_LIMITS.maxPatchBytes - initialBytes);
  assert.equal(new TextEncoder().encode(JSON.stringify(patch)).byteLength, M55_V1_2_LIMITS.maxPatchBytes);
  assert.equal(validatePatchV1_2(patch).ok, true);
  patch.modules[0].params.note += "x";
  const res = validatePatchV1_2(patch);
  assert.equal(res.ok, false); assert.ok(has(res, "patch size limit exceeded"));
});
test("neg: niet-eindige parameterwaarden worden ook genest in objecten en arrays geweigerd", () => {
  for (const value of [NaN, Infinity, -Infinity]) {
    const patch = base([{ id: "e", type: "911_EG", params: { nested: { curve: [0.1, value] } } }], []);
    const res = validatePatchV1_2(patch);
    assert.equal(res.ok, false, `nested=${value}`);
    assert.ok(has(res, "strict JSON-only violation"));
  }
});
test("pos: eindige geneste parameters en -0 blijven geldig", () => {
  const patch = base([{ id: "e", type: "911_EG", params: { nested: { curve: [0.1, -0, 1] } } }], []);
  const res = validatePatchV1_2(patch);
  assert.equal(res.ok, true, res.errors.join("; "));
});
test("neg: coupling op een poort zonder coupling wordt geweigerd", () => {
  const res = validatePatchV1_2(base(
    [{ id: "e", type: "911_EG" }, { id: "a", type: "902_VCA" }],
    [cable("r1", "e", "out_cv", "a", "in_cv_ctl", { coupling: "LINEAR_DC" })]));
  assert.equal(res.ok, false); assert.ok(has(res, "not supported by a.in_cv_ctl"));
});
test("gap: unknown switchId is currently accepted because only truthiness is checked", () => {
  const res = validatePatchV1_2(base(
    [{ id: "k", type: "951_KBD" }, { id: "e", type: "911_EG" }],
    [{ id: "r1", routeClass: "SWITCH_ROUTE", switchId: "bestaat_niet", srcMod: "k", srcPort: "out_gate", dstMod: "e", dstPort: "in_gate" }]));
  // This is a documented open gap, not an expected validator rejection.
  assert.equal(res.ok, true, res.errors.join("; "));
});
// 921B als lagefrequentiemodulatiebron blijft een open architectuurvraag.
// Er staat hier bewust geen acceptatietest voor AUDIO -> CV zolang die beslissing ontbreekt.

// ---- Strict JSON-only contract: volledige patch vóór bytecontrole ----
test("strict JSON-only: undefined, functions, symbols en BigInt worden geweigerd", () => {
  const invalidValues = [undefined, () => {}, Symbol("x"), 1n];
  for (const value of invalidValues) {
    const patch = base([], [], { meta: { nested: [value] } });
    const res = validatePatchV1_2(patch);
    assert.equal(res.ok, false);
    assert.ok(has(res, "strict JSON-only violation"), res.errors.join("; "));
  }
});
test("strict JSON-only: niet-eindige getallen worden in de volledige patch geweigerd", () => {
  for (const value of [NaN, Infinity, -Infinity]) {
    const patch = base([], [], { meta: { nested: { value } } });
    const res = validatePatchV1_2(patch);
    assert.equal(res.ok, false);
    assert.ok(has(res, "strict JSON-only violation"), res.errors.join("; "));
  }
});
test("strict JSON-only: symbol-keys en non-enumerable properties worden geweigerd", () => {
  const symbolKeyPatch = base([], []);
  symbolKeyPatch.meta = { ok: true };
  symbolKeyPatch.meta[Symbol("hidden")] = "value";
  const symbolKeyResult = validatePatchV1_2(symbolKeyPatch);
  assert.equal(symbolKeyResult.ok, false);
  assert.ok(has(symbolKeyResult, "strict JSON-only violation"));

  const hiddenPatch = base([], []);
  Object.defineProperty(hiddenPatch, "hidden", { value: "not serialized", enumerable: false });
  const hiddenResult = validatePatchV1_2(hiddenPatch);
  assert.equal(hiddenResult.ok, false);
  assert.ok(has(hiddenResult, "strict JSON-only violation"));
});

test("strict JSON-only: eigen __proto__-data-property wordt veilig als JSON-data behandeld", () => {
  const meta = {};
  Object.defineProperty(meta, "__proto__", {
    value: { nested: "ok" }, enumerable: true, writable: true, configurable: true,
  });
  const patch = base([], [], { meta });
  const result = validatePatchV1_2(patch);
  assert.equal(result.ok, true, result.errors.join("; "));
  assert.equal(Object.getPrototypeOf(meta), Object.prototype);
  assert.equal(Object.hasOwn(meta, "__proto__"), true);

  const invalidMeta = {};
  Object.defineProperty(invalidMeta, "__proto__", {
    value: { nested: undefined }, enumerable: true, writable: true, configurable: true,
  });
  const invalid = validatePatchV1_2(base([], [], { meta: invalidMeta }));
  assert.equal(invalid.ok, false);
  assert.ok(has(invalid, "strict JSON-only violation"));
});

test("strict JSON-only: getters en setters worden geweigerd zonder ze uit te voeren", () => {
  let invoked = false;
  const patch = base([], []);
  Object.defineProperty(patch, "meta", {
    enumerable: true,
    get() { invoked = true; return {}; },
  });
  const res = validatePatchV1_2(patch);
  assert.equal(res.ok, false);
  assert.ok(has(res, "strict JSON-only violation"));
  assert.equal(invoked, false);
});
test("strict JSON-only: Date, Map, Set en class instances worden geweigerd", () => {
  class CustomMeta { constructor() { this.value = 1; } }
  for (const value of [new Date(0), new Map([["x", 1]]), new Set([1]), new CustomMeta()]) {
    const res = validatePatchV1_2(base([], [], { meta: value }));
    assert.equal(res.ok, false);
    assert.ok(has(res, "strict JSON-only violation"), res.errors.join("; "));
  }
});
test("strict JSON-only: sparse arrays en arrays met extra of symbol properties worden geweigerd", () => {
  const sparse = [];
  sparse.length = 1;
  const extra = [];
  extra.extra = true;
  const symbol = [];
  symbol[Symbol("extra")] = true;
  for (const value of [sparse, extra, symbol]) {
    const res = validatePatchV1_2(base([], [], { meta: { value } }));
    assert.equal(res.ok, false);
    assert.ok(has(res, "strict JSON-only violation"), res.errors.join("; "));
  }
});
test("strict JSON-only: circulaire verwijzingen worden geweigerd", () => {
  const meta = {};
  meta.self = meta;
  const res = validatePatchV1_2(base([], [], { meta }));
  assert.equal(res.ok, false);
  assert.ok(has(res, "strict JSON-only violation"));
});
test("strict JSON-only: geldige null-prototype objecten en dichte arrays blijven geldig", () => {
  const meta = Object.create(null);
  meta.flags = [null, true, 0, "ok"];
  const res = validatePatchV1_2(base([], [], { meta }));
  assert.equal(res.ok, true, res.errors.join("; "));
});


test("strict JSON-only: inherited fields cannot satisfy required own patch fields", () => {
  const keys = ["id", "name", "schemaVersion", "modules", "routes"];
  const previous = new Map(keys.map(key => [key, Object.getOwnPropertyDescriptor(Object.prototype, key)]));
  try {
    Object.defineProperties(Object.prototype, {
      id: { configurable: true, value: "inherited-id" },
      name: { configurable: true, value: "inherited-name" },
      schemaVersion: { configurable: true, value: 1 },
      modules: { configurable: true, value: [] },
      routes: { configurable: true, value: [] },
    });
    const result = validatePatchV1_2({});
    assert.equal(result.ok, false);
    assert.ok(result.errors.some(e => e.includes("patch.id is required")));
    assert.ok(result.errors.some(e => e.includes("patch.name is required")));
    assert.ok(result.errors.some(e => e.includes("modules and routes must be arrays")));
  } finally {
    for (const key of keys) {
      const descriptor = previous.get(key);
      if (descriptor) Object.defineProperty(Object.prototype, key, descriptor);
      else delete Object.prototype[key];
    }
  }
});

test("strict JSON-only: inherited Object.prototype.toJSON cannot alter canonical byte count", () => {
  const previous = Object.getOwnPropertyDescriptor(Object.prototype, "toJSON");
  try {
    Object.defineProperty(Object.prototype, "toJSON", {
      configurable: true,
      value() { return { id: "forged", name: "forged", schemaVersion: 1, modules: [], routes: [] }; },
    });
    const patch = base([], [], { meta: { marker: "preserved" } });
    const result = validatePatchV1_2(patch);
    assert.equal(result.ok, true, result.errors.join("; "));
  } finally {
    if (previous) Object.defineProperty(Object.prototype, "toJSON", previous);
    else delete Object.prototype.toJSON;
  }
});


test("strict JSON-only: inherited Array.prototype.toJSON cannot rewrite array data", () => {
  const previous = Object.getOwnPropertyDescriptor(Array.prototype, "toJSON");
  try {
    Object.defineProperty(Array.prototype, "toJSON", {
      configurable: true,
      value() { return ["forged"]; },
    });
    const patch = base([], [], { meta: { values: ["actual"] } });
    const result = validatePatchV1_2(patch);
    assert.equal(result.ok, true, result.errors.join("; "));
  } finally {
    if (previous) Object.defineProperty(Array.prototype, "toJSON", previous);
    else delete Array.prototype.toJSON;
  }
});

test("registry is deeply frozen, including module definitions and nested port targets", () => {
  assert.equal(Object.isFrozen(M55_V1_2_REGISTRY), true);
  assert.equal(Object.isFrozen(M55_V1_2_REGISTRY["921B_VCO"]), true);
  assert.equal(Object.isFrozen(M55_V1_2_REGISTRY["921B_VCO"].ports), true);
  assert.equal(Object.isFrozen(M55_V1_2_REGISTRY["921B_VCO"].ports.out_saw.engineTarget.instances), true);
});

test("neg: te veel waarden wordt vóór de volledige kopie geweigerd", () => {
  const wide = {};
  for (let i = 0; i < 20000; i++) wide["k" + i] = 1;
  let visited = false;
  // accessor after the oversized object would be reported if the copy walked past it
  const res = validatePatchV1_2({ wide, get later() { visited = true; return 1; } });
  assert.equal(res.ok, false);
  assert.match(res.errors[0], /value count exceeds/);
  assert.equal(visited, false);
});

test("neg: veel kleine objecten overschrijden het bytebudget tijdens preflight", () => {
  const res = validatePatchV1_2({ a: Array.from({ length: 200 }, () => Array(100).fill(0)) });
  assert.equal(res.ok, false);
  assert.match(res.errors[0], /patch size limit exceeded/);
});

test("neg: te diepe nesting wordt geweigerd zonder stack overflow", () => {
  let deep = 0;
  for (let i = 0; i < 100000; i++) deep = [deep];
  const res = validatePatchV1_2({ deep });
  assert.equal(res.ok, false);
  assert.match(res.errors[0], /nesting depth exceeds/);
});

test("strict JSON byte preflight: oversized string aborts before later getters are inspected", () => {
  let laterVisited = false;
  const patch = {};
  Object.defineProperty(patch, "huge", { enumerable: true, value: "x".repeat(M55_V1_2_LIMITS.maxPatchBytes + 1) });
  Object.defineProperty(patch, "later", {
    enumerable: true,
    get() { laterVisited = true; return true; },
  });
  const result = validatePatchV1_2(patch);
  assert.equal(result.ok, false);
  assert.match(result.errors[0], /patch size limit exceeded/);
  assert.equal(laterVisited, false);
});

test("strict JSON byte preflight: Unicode, escaped controls, and lone surrogates match JSON UTF-8 size", () => {
  const values = ["é", "漢字", "🎹", "\\n\\t\\r\\b\\f", "\\uD800", "\\uDC00", "\\uD83D\\uDE00"];
  for (const value of values) {
    const patch = base([], [], { meta: { value } });
    const serializedBytes = new TextEncoder().encode(JSON.stringify(patch)).byteLength;
    const exact = { ...patch, meta: { value: "x".repeat(M55_V1_2_LIMITS.maxPatchBytes - serializedBytes) + value } };
    const exactBytes = new TextEncoder().encode(JSON.stringify(exact)).byteLength;
    assert.equal(exactBytes, M55_V1_2_LIMITS.maxPatchBytes);
    assert.equal(validatePatchV1_2(exact).ok, true, value);
    exact.meta.value += "x";
    const tooLarge = validatePatchV1_2(exact);
    assert.equal(tooLarge.ok, false, value);
    assert.match(tooLarge.errors[0], /patch size limit exceeded/);
  }
});
