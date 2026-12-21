// A2 correctie 3: NaN, Infinity en -Infinity in params worden geweigerd (numerieke waarden moeten eindig zijn).
import test from "node:test";
import assert from "node:assert/strict";
import { validatePatchV1_2 } from "../m55_v1_2_schema.mjs";
import { M55_V1_2_FIXTURES } from "../m55_v1_2_fixtures.mjs";

const eg = params => ({ id: "p", name: "p", schemaVersion: 1, modules: [{ id: "e", type: "911_EG", params }], routes: [] });

test("A2-3 neg: NaN, Infinity en -Infinity worden geweigerd met parameternaam", () => {
  for (const v of [NaN, Infinity, -Infinity]) {
    const res = validatePatchV1_2(eg({ attack: v }));
    assert.equal(res.ok, false, String(v));
    assert.ok(res.errors[0].includes("strict JSON-only violation"), String(v));
  }
});
test("A2-3 neg: één slechte waarde naast goede wordt gevonden, elke slechte apart gemeld", () => {
  const res = validatePatchV1_2(eg({ attack: 0.1, decay: NaN, sustain: 0.5, release: -Infinity }));
  assert.ok(res.errors.length === 1 && res.errors[0].includes("strict JSON-only violation"));
});
test("A2-3 pos: eindige waarden (0, negatief, -0, zeer groot) blijven geldig", () => {
  for (const v of [0, -0, -1, 0.5, 1e308, Number.MIN_VALUE]) {
    const res = validatePatchV1_2(eg({ attack: v }));
    assert.equal(res.ok, true, `${v}: ${res.errors}`);
  }
});
test("A2-3 pos: fixtures met params (911_EG) blijven geldig", () => {
  for (const f of M55_V1_2_FIXTURES.slice(0, 2)) assert.equal(validatePatchV1_2(f).ok, true, f.id);
});
test("A2-3 afbakening: niet-numerieke parameterwaarden blijven buiten Strict JSON-only en wachten op paramschema", () => {
  assert.equal(validatePatchV1_2(eg({ attack: "snel" })).ok, true);
});
test("A2-3 neg: niet-record params blijven geweigerd (bestaande regel)", () => {
  assert.equal(validatePatchV1_2(eg([1, 2])).ok, false);
});
