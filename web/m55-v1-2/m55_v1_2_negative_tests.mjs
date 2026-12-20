// Negatieve tests tegen de ECHTE validatePatchV1_2 (PR #118). Geen nepvalidator.
// Deel 1 pint gedrag vast dat nu al klopt. Deel 2 (todo) beschrijft gaten: ze mogen falen
// zonder de run te breken; zodra een gat gedicht is, slaagt de test en kan `todo` weg.
import test from "node:test";
import assert from "node:assert/strict";
import { validatePatchV1_2, M55_V1_2_LIMITS } from "./m55_v1_2_schema.mjs";

const base = (modules, routes, extra = {}) => ({ id: "neg", name: "neg", schemaVersion: 1, modules, routes, ...extra });
const cable = (id, srcMod, srcPort, dstMod, dstPort, extra = {}) => ({ id, routeClass: "PATCH_CABLE", srcMod, srcPort, dstMod, dstPort, ...extra });
const has = (res, text) => res.errors.some(e => e.includes(text));

// ---- Deel 1: wordt nu al afgedwongen (🟢 uitgevoerd) ----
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
test("neg: amount buiten -1..1 en NaN worden geweigerd", () => {
  for (const amount of [2, NaN]) {
    const res = validatePatchV1_2(base(
      [{ id: "e", type: "911_EG" }, { id: "a", type: "902_VCA" }],
      [cable("r1", "e", "out_cv", "a", "in_cv_ctl", { amount })]));
    assert.equal(res.ok, false, `amount=${amount}`); assert.ok(has(res, "amount out of range"));
  }
});

// ---- Deel 2: bekende gaten (todo; verwachte uitkomst is wat we WILLEN) ----
test("gat: prototype-sleutels als moduletype geven 'unknown module type'", { todo: "registry[m.type] raakt Object.prototype" }, () => {
  for (const type of ["constructor", "toString", "__proto__", "hasOwnProperty"]) {
    const res = validatePatchV1_2(base([{ id: "x", type }], []));
    assert.ok(has(res, "unknown module type"), `type=${type}: ${res.errors.join("; ")}`);
  }
});
test("gat: patch groter dan maxPatchBytes wordt geweigerd", { todo: "maxPatchBytes wordt nergens gecontroleerd" }, () => {
  const mods = [{ id: "e", type: "911_EG", params: { note: "x".repeat(M55_V1_2_LIMITS.maxPatchBytes * 4) } }];
  assert.equal(validatePatchV1_2(base(mods, [])).ok, false);
});
test("gat: niet-eindige parameterwaarde (NaN/Infinity) wordt geweigerd", { todo: "params-waarden worden niet gecontroleerd" }, () => {
  assert.equal(validatePatchV1_2(base([{ id: "e", type: "911_EG", params: { attack: NaN } }], [])).ok, false);
});
test("gat: coupling op een poort zonder coupling wordt geweigerd", { todo: "alleen dp.coupling met waarde wordt vergeleken" }, () => {
  const res = validatePatchV1_2(base(
    [{ id: "e", type: "911_EG" }, { id: "a", type: "902_VCA" }],
    [cable("r1", "e", "out_cv", "a", "in_cv_ctl", { coupling: "LINEAR_DC" })]));
  assert.equal(res.ok, false);
});
test("gat: switchId moet een bestaande schakelaar zijn", { todo: "registry kent geen schakelaars; alleen truthy-check" }, () => {
  const res = validatePatchV1_2(base(
    [{ id: "k", type: "951_KBD" }, { id: "e", type: "911_EG" }],
    [{ id: "r1", routeClass: "SWITCH_ROUTE", switchId: "bestaat_niet", srcMod: "k", srcPort: "out_gate", dstMod: "e", dstPort: "in_gate" }]));
  assert.equal(res.ok, false);
});
test("gat: een VCO als modulatiebron (audio-uitgang -> CV-ingang) kan niet gemodelleerd worden", { todo: "921B-uitgangen zijn alleen AUDIO getypeerd" }, () => {
  // Historisch bekend gebruik (VCO op lage frequentie als LFO) -> hoort hier geldig te kunnen zijn,
  // eventueel via een expliciet gemodelleerde uitzondering. Zie ook: aparte AUDIO->CV-regel.
  const res = validatePatchV1_2(base(
    [{ id: "v", type: "921B_VCO" }, { id: "f", type: "904A_VCF" }],
    [cable("r1", "v", "out_triangle", "f", "in_cv_cutoff", { coupling: "EXPONENTIAL" })]));
  assert.equal(res.ok, true, res.errors.join("; "));
});
