// A2 correctie 4: een coupling mag alleen op een poort die die coupling ondersteunt.
import test from "node:test";
import assert from "node:assert/strict";
import { validatePatchV1_2, M55_FM_COUPLINGS } from "../m55_v1_2_schema.mjs";
import { M55_V1_2_FIXTURES } from "../m55_v1_2_fixtures.mjs";

const patch = (modules, routes) => ({ id: "p", name: "p", schemaVersion: 1, modules, routes });
const cable = (srcMod, srcPort, dstMod, dstPort, extra = {}) => ({ id: "r1", routeClass: "PATCH_CABLE", srcMod, srcPort, dstMod, dstPort, ...extra });
const egToVca = extra => patch([{ id: "e", type: "911_EG" }, { id: "a", type: "902_VCA" }], [cable("e", "out_cv", "a", "in_cv_ctl", extra)]);
const kbdToDcFm = extra => patch([{ id: "k", type: "951_KBD" }, { id: "v", type: "921B_VCO" }], [cable("k", "out_pitch_cv", "v", "in_fm_lin_dc", extra)]);

test("A2-4 neg: LINEAR_DC op poort zonder coupling (902 in_cv_ctl) wordt geweigerd", () => {
  const res = validatePatchV1_2(egToVca({ coupling: "LINEAR_DC" }));
  assert.equal(res.ok, false);
  assert.deepEqual(res.errors, ["coupling LINEAR_DC not supported by a.in_cv_ctl on r1"]);
});
test("A2-4 neg: elke bekende coupling wordt op een poort zonder coupling geweigerd", () => {
  for (const c of M55_FM_COUPLINGS) {
    const res = validatePatchV1_2(egToVca({ coupling: c }));
    assert.equal(res.ok, false, c);
    assert.ok(res.errors.some(e => e.includes("not supported by")), c);
  }
});
test("A2-4 neg: onbekende couplingnaam geeft alleen 'unknown coupling' (geen dubbele melding)", () => {
  const res = validatePatchV1_2(egToVca({ coupling: "WARP" }));
  assert.deepEqual(res.errors, ["unknown coupling on r1"]);
});
test("A2-4 pos: poort zonder coupling zonder coupling op de route blijft geldig", () => {
  assert.equal(validatePatchV1_2(egToVca({})).ok, true);
});
test("A2-4 pos: LINEAR_DC op de poort die het ondersteunt (921B in_fm_lin_dc) is geldig, strict niet (planned)", () => {
  assert.equal(validatePatchV1_2(kbdToDcFm({ coupling: "LINEAR_DC" })).ok, true);
  const strict = validatePatchV1_2(kbdToDcFm({ coupling: "LINEAR_DC" }), undefined, { strictCapability: true });
  assert.equal(strict.ok, false);
  assert.ok(strict.errors.some(e => e.includes("port capability not implemented")));
});
test("A2-4 neg: verkeerde coupling op een poort mét coupling blijft 'coupling mismatch' (bestaande regel)", () => {
  const res = validatePatchV1_2(kbdToDcFm({ coupling: "EXPONENTIAL" }));
  assert.ok(res.errors.some(e => e.includes("coupling mismatch")), res.errors.join("; "));
});
test("A2-4 pos: Popcorn Study (EXPONENTIAL op 904A in_cv_cutoff) en Classic Lead blijven geldig", () => {
  for (const f of M55_V1_2_FIXTURES.slice(0, 2)) assert.equal(validatePatchV1_2(f).ok, true, f.id);
});
