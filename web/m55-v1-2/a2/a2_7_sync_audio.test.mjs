// A2-7: 921B SYNCH IN is een oscillatorsignaal (AUDIO), geen trigger. Bron: 1974 Moog 921A/921B technical sheet
// p2 ("applying the reference oscillator signal to the SYNCH IN jack") en p4 ("Nominal Input Level: -4dBm (output of another oscillator)").
import test from "node:test";
import assert from "node:assert/strict";
import { validatePatchV1_2, M55_V1_2_REGISTRY, M55_FM_COUPLINGS } from "../m55_v1_2_schema.mjs";
import { M55_V1_2_FIXTURES } from "../m55_v1_2_fixtures.mjs";

const P = (modules, routes) => ({ id: "p", name: "p", schemaVersion: 1, modules, routes });
const osc = id => ({ id, type: "921B_VCO" });
const sync = (src, srcPort, extra = {}, srcType = "921B_VCO") =>
  P([{ id: "a", type: srcType }, osc("b")], [{ id: "r1", routeClass: "PATCH_CABLE", srcMod: "a", srcPort, dstMod: "b", dstPort: "in_sync", ...extra }]);
const withCoupling = { coupling: "PHASE_LOCK_SYNC" };

test("A2-7: registry: in_sync is AUDIO, planned, PHASE_LOCK_SYNC, geen engineTarget; SYNC_TRIGGER bestaat niet meer", () => {
  const p = M55_V1_2_REGISTRY["921B_VCO"].ports.in_sync;
  assert.deepEqual({ dir: p.dir, signal: p.signal, capability: p.capability, coupling: p.coupling, engineTarget: p.engineTarget },
    { dir: "in", signal: "AUDIO", capability: "planned", coupling: "PHASE_LOCK_SYNC", engineTarget: null });
  assert.ok(M55_FM_COUPLINGS.includes("PHASE_LOCK_SYNC")); assert.ok(!M55_FM_COUPLINGS.includes("SYNC_TRIGGER"));
});
test("A2-7 pos: elke 921B-golfuitgang naar een andere 921B in_sync is structureel geldig", () => {
  for (const port of ["out_saw", "out_pulse", "out_triangle"]) {
    const res = validatePatchV1_2(sync("a", port, withCoupling));
    assert.equal(res.ok, true, `${port}: ${res.errors}`);
  }
});
test("A2-7 neg: TRIGGER-, GATE- en CV-bronnen worden geweigerd (signal mismatch)", () => {
  const cases = [["951_KBD", "out_trigger"], ["951_KBD", "out_gate"], ["951_KBD", "out_pitch_cv"], ["911_EG", "out_cv"]];
  for (const [type, port] of cases) {
    const res = validatePatchV1_2(sync("a", port, withCoupling, type));
    assert.equal(res.ok, false, `${type}.${port}`); assert.deepEqual(res.errors, ["signal mismatch on r1"], `${type}.${port}`);
  }
});
test("A2-7 neg: ruis en filteruitgang (AUDIO maar geen oscillator) worden hier nog NIET geweigerd (bekend open punt)", () => {
  // De bron zegt "output of another oscillator"; het register kent geen 'oscillator-only'-klasse. Dit pint het huidige gedrag.
  assert.equal(validatePatchV1_2(sync("a", "out_white", withCoupling, "903A_NOISE")).ok, true);
});
test("A2-7 neg: coupling ontbreekt, is fout of heeft de oude naam", () => {
  const none = validatePatchV1_2(sync("a", "out_saw"));
  assert.ok(none.errors.some(e => e.includes("coupling mismatch")), none.errors.join("; "));
  const wrong = validatePatchV1_2(sync("a", "out_saw", { coupling: "EXPONENTIAL" }));
  assert.ok(wrong.errors.some(e => e.includes("coupling mismatch")), wrong.errors.join("; "));
  assert.deepEqual(validatePatchV1_2(sync("a", "out_saw", { coupling: "SYNC_TRIGGER" })).errors,
    ["unknown coupling on r1", "coupling mismatch on r1: expected PHASE_LOCK_SYNC"]);
});
test("A2-7 neg: strict-modus weigert de route (in_sync is planned)", () => {
  const res = validatePatchV1_2(sync("a", "out_saw", withCoupling), undefined, { strictCapability: true });
  assert.equal(res.ok, false); assert.ok(res.errors.some(e => e.includes("port capability not implemented")), res.errors.join("; "));
});
test("A2-7 neg: één bron per sync-ingang; een oscillator synchroniseert niet op zichzelf", () => {
  const two = validatePatchV1_2(P([osc("a"), osc("c"), osc("b")], [
    { id: "r1", routeClass: "PATCH_CABLE", srcMod: "a", srcPort: "out_saw", dstMod: "b", dstPort: "in_sync", ...withCoupling },
    { id: "r2", routeClass: "PATCH_CABLE", srcMod: "c", srcPort: "out_saw", dstMod: "b", dstPort: "in_sync", ...withCoupling }]));
  assert.ok(two.errors.some(e => e.includes("input aggregation limit exceeded")));
  const self = validatePatchV1_2(P([osc("a")], [{ id: "r1", routeClass: "PATCH_CABLE", srcMod: "a", srcPort: "out_saw", dstMod: "a", dstPort: "in_sync", ...withCoupling }]));
  assert.ok(self.errors.some(e => e.includes("AUDIO self-loop forbidden")));
});
test("A2-7 karakterisering: twee oscillatoren die wederzijds syncen geven 'AUDIO feedback cycle' (validatorvereenvoudiging, historisch ❓)", () => {
  const res = validatePatchV1_2(P([osc("a"), osc("b")], [
    { id: "r1", routeClass: "PATCH_CABLE", srcMod: "a", srcPort: "out_saw", dstMod: "b", dstPort: "in_sync", ...withCoupling },
    { id: "r2", routeClass: "PATCH_CABLE", srcMod: "b", srcPort: "out_saw", dstMod: "a", dstPort: "in_sync", ...withCoupling }]));
  assert.ok(res.errors.some(e => e.includes("AUDIO feedback cycle forbidden")));
});
test("A2-7 pos: de fixtures zijn ongewijzigd structureel geldig", () => {
  for (const f of M55_V1_2_FIXTURES.slice(0, 2)) assert.equal(validatePatchV1_2(f).ok, true, f.id);
});
