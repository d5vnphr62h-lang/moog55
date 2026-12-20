// Negatieve tests tegen de ECHTE validatePatchV1_2 (PR #118). Geen nepvalidator.
// Bestaand gedrag, vier aangescherpte validatorregels en twee expliciet gescheiden open punten.
// Alleen de switchId-registrykoppeling blijft als todo staan; 921B volgt de aparte domeinbeslissing.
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

// ---- Vier validatorregels die in deze branch worden afgedwongen ----
test("neg: prototype-sleutels als moduletype geven 'unknown module type'", () => {
  for (const type of ["constructor", "toString", "__proto__", "hasOwnProperty"]) {
    const res = validatePatchV1_2(base([{ id: "x", type }], []));
    assert.ok(has(res, "unknown module type"), `type=${type}: ${res.errors.join("; ")}`);
  }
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
test("neg: niet-eindige parameterwaarde (NaN/Infinity) wordt geweigerd", () => {
  for (const value of [NaN, Infinity, -Infinity]) {
    const res = validatePatchV1_2(base([{ id: "e", type: "911_EG", params: { attack: value } }], []));
    assert.equal(res.ok, false, `attack=${value}`); assert.ok(has(res, "non-finite param value"));
  }
});
test("neg: coupling op een poort zonder coupling wordt geweigerd", () => {
  const res = validatePatchV1_2(base(
    [{ id: "e", type: "911_EG" }, { id: "a", type: "902_VCA" }],
    [cable("r1", "e", "out_cv", "a", "in_cv_ctl", { coupling: "LINEAR_DC" })]));
  assert.equal(res.ok, false); assert.ok(has(res, "coupling not supported by destination port"));
});
test("gat: switchId moet een bestaande schakelaar zijn", { todo: "registry kent geen schakelaars; alleen truthy-check" }, () => {
  const res = validatePatchV1_2(base(
    [{ id: "k", type: "951_KBD" }, { id: "e", type: "911_EG" }],
    [{ id: "r1", routeClass: "SWITCH_ROUTE", switchId: "bestaat_niet", srcMod: "k", srcPort: "out_gate", dstMod: "e", dstPort: "in_gate" }]));
  assert.equal(res.ok, false);
});
test("neg: 921B-audio-uitgang krijgt geen impliciete AUDIO -> CV-uitzondering", () => {
  // De 921B/LFO-semantiek blijft een afzonderlijk ontwerpbesluit; de huidige domeinregel blijft gelden.
  const res = validatePatchV1_2(base(
    [{ id: "v", type: "921B_VCO" }, { id: "f", type: "904A_VCF" }],
    [cable("r1", "v", "out_triangle", "f", "in_cv_cutoff", { coupling: "EXPONENTIAL" })]));
  assert.equal(res.ok, false); assert.ok(has(res, "signal mismatch"));
});
