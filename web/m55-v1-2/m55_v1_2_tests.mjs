import test from "node:test";
import assert from "node:assert/strict";
import { validatePatchV1_2 } from "./m55_v1_2_schema.mjs";
import { M55_V1_2_FIXTURES } from "./m55_v1_2_fixtures.mjs";

test("Classic Lead fixture is structurally valid", () => {
  const result = validatePatchV1_2(M55_V1_2_FIXTURES[0]);
  assert.equal(result.ok, true, result.errors.join("; "));
});

test("Popcorn Study uses explicit mixer inputs", () => {
  const patch = M55_V1_2_FIXTURES[1];
  const result = validatePatchV1_2(patch);
  assert.equal(result.ok, true, result.errors.join("; "));
  assert.ok(patch.routes.some(r => r.dstMod === "mix" && r.dstPort === "in_1"));
  assert.ok(patch.routes.some(r => r.dstMod === "mix" && r.dstPort === "in_2"));
});

test("Lucky Man sequence is valid structurally but not strict-capability valid", () => {
  const patch = M55_V1_2_FIXTURES[2];
  assert.equal(validatePatchV1_2(patch).ok, true);
  assert.equal(validatePatchV1_2(patch, undefined, { strictCapability: true }).ok, false);
});

test("duplicate route IDs are rejected", () => {
  const patch = structuredClone(M55_V1_2_FIXTURES[0]);
  patch.routes[1].id = patch.routes[0].id;
  assert.equal(validatePatchV1_2(patch).ok, false);
});

test("multiple sources cannot silently share a single-input port", () => {
  const patch = structuredClone(M55_V1_2_FIXTURES[0]);
  patch.routes.push({ ...patch.routes[2], id: "extra", srcPort: "out_triangle" });
  assert.equal(validatePatchV1_2(patch).ok, false);
});

test("SWITCH_ROUTE requires an explicit switchId", () => {
  const patch = structuredClone(M55_V1_2_FIXTURES[0]);
  patch.routes[0].routeClass = "SWITCH_ROUTE";
  assert.equal(validatePatchV1_2(patch).ok, false);
});

test("invalid amount is rejected", () => {
  const patch = structuredClone(M55_V1_2_FIXTURES[0]);
  patch.routes[0].amount = 2;
  assert.equal(validatePatchV1_2(patch).ok, false);
});
