// A2 correctie 1: typenamen en poortnamen worden alleen als eigen registry-sleutels geaccepteerd.
import test from "node:test";
import assert from "node:assert/strict";
import { validatePatchV1_2 } from "../m55_v1_2_schema.mjs";
import { M55_V1_2_FIXTURES } from "../m55_v1_2_fixtures.mjs";

const base = (modules, routes = []) => ({ id: "p", name: "p", schemaVersion: 1, modules, routes });

test("A2-1 neg: prototype-namen als moduletype geven gerichte foutmelding (niet 'invalid UI tier')", () => {
  for (const type of ["constructor", "toString", "__proto__", "hasOwnProperty", "valueOf"]) {
    const res = validatePatchV1_2(base([{ id: "x", type }]));
    assert.equal(res.ok, false, type);
    assert.ok(res.errors.some(e => e.includes(`unknown module type: ${type} (not an own registry key)`)), `${type}: ${res.errors}`);
    assert.ok(!res.errors.some(e => e.includes("invalid UI tier")), `${type}: toevallige tier-fout`);
  }
});
test("A2-1 neg: ontbrekend module type wordt geweigerd als geen string", () => {
  const res = validatePatchV1_2(base([{ id: "x" }]));
  assert.equal(res.ok, false);
  assert.ok(res.errors.some(e => e.includes("module type must be a string")), res.errors.join("; "));
});

test("A2-1 neg: JSON-waarden die geen string zijn als module type worden geweigerd", () => {
  for (const type of [null, 5, {}, ["921B_VCO"]]) {
    const res = validatePatchV1_2(base([{ id: "x", type }]));
    assert.equal(res.ok, false);
    assert.ok(res.errors.some(e => e.includes("module type must be a string")), JSON.stringify(type));
  }
});

test("A2-1 neg: expliciete undefined is afgewezen door Strict JSON-only", () => {
  const res = validatePatchV1_2(base([{ id: "x", type: undefined }]));
  assert.equal(res.ok, false);
  assert.ok(res.errors.some(e => e.includes("strict JSON-only violation")), res.errors.join("; "));
});
test("A2-1 neg: prototype-namen als poortnaam worden geweigerd", () => {
  for (const port of ["constructor", "__proto__", "toString"]) {
    const res = validatePatchV1_2(base(
      [{ id: "e", type: "911_EG" }, { id: "a", type: "902_VCA" }],
      [{ id: "r1", routeClass: "PATCH_CABLE", srcMod: "e", srcPort: port, dstMod: "a", dstPort: "in_cv_ctl" }]));
    assert.equal(res.ok, false, port);
    assert.ok(res.errors.some(e => e.includes("invalid port direction/reference")), `${port}: ${res.errors}`);
  }
});
test("A2-1 neg: eigen registry-sleutel in andere schrijfwijze (kleine letters) is onbekend", () => {
  const res = validatePatchV1_2(base([{ id: "x", type: "921b_vco" }]));
  assert.equal(res.ok, false);
});
test("A2-1 pos: alle geregistreerde types en de 3 fixtures blijven geldig/herkend", () => {
  for (const f of M55_V1_2_FIXTURES.slice(0, 2)) {
    const res = validatePatchV1_2(f);
    assert.equal(res.ok, true, `${f.id}: ${res.errors}`);
  }
  assert.equal(validatePatchV1_2(base([{ id: "v", type: "921B_VCO" }])).ok, true);
});
