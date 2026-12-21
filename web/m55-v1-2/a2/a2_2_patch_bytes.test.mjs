// A2 correctie 2: maxPatchBytes wordt afgedwongen (UTF-8-bytes van de JSON-vorm).
import test from "node:test";
import assert from "node:assert/strict";
import { validatePatchV1_2, M55_V1_2_LIMITS } from "../m55_v1_2_schema.mjs";
import { M55_V1_2_FIXTURES } from "../m55_v1_2_fixtures.mjs";

const MAX = M55_V1_2_LIMITS.maxPatchBytes;
const size = p => new TextEncoder().encode(JSON.stringify(p)).length;
const withName = (ch, n) => ({ ...M55_V1_2_FIXTURES[0], name: ch.repeat(n) });
// Pad `name` met teken `ch` (bytes per teken = `w`) tot de patch precies `target` bytes is.
function padTo(target, ch = "a", w = 1) {
  const empty = size(withName(ch, 0));
  const need = target - empty;
  assert.equal(need % w, 0, "doelgrootte niet haalbaar met deze tekenbreedte");
  const p = withName(ch, need / w);
  assert.equal(size(p), target);
  return p;
}

test("A2-2 pos: de fixtures zitten ruim onder de limiet", () => {
  for (const f of M55_V1_2_FIXTURES) assert.ok(size(f) < MAX / 2, `${f.id}: ${size(f)}`);
});
test("A2-2 grens: precies maxPatchBytes is toegestaan", () => {
  const res = validatePatchV1_2(padTo(MAX));
  assert.equal(res.ok, true, res.errors.join("; "));
});
test("A2-2 grens: maxPatchBytes + 1 wordt geweigerd met gerichte melding", () => {
  const res = validatePatchV1_2(padTo(MAX + 1));
  assert.equal(res.ok, false);
  assert.deepEqual(res.errors, [`patch exceeds maxPatchBytes (${MAX + 1} > ${MAX})`]);
});
test("A2-2 grens: bytes, geen tekens (2-byte teken)", () => {
  const ok = padTo(MAX, "é", 2), over = padTo(MAX + 2, "é", 2);
  assert.ok(ok.name.length < MAX / 2 + 1);
  assert.equal(validatePatchV1_2(ok).ok, true);
  assert.equal(validatePatchV1_2(over).ok, false);
});
test("A2-2 neg: grote waarde in params wordt geweigerd", () => {
  const p = { ...M55_V1_2_FIXTURES[0], modules: [{ id: "e", type: "911_EG", params: { note: "x".repeat(MAX * 4) } }], routes: [] };
  assert.equal(validatePatchV1_2(p).ok, false);
});
test("A2-2 neg: niet-serialiseerbare patch (circulair, BigInt) wordt geweigerd zonder exception", () => {
  const circ = { ...M55_V1_2_FIXTURES[0] }; circ.self = circ;
  assert.deepEqual(validatePatchV1_2(circ).errors, ["patch is not JSON-serializable"]);
  const big = { ...M55_V1_2_FIXTURES[0], extra: 10n };
  assert.deepEqual(validatePatchV1_2(big).errors, ["patch is not JSON-serializable"]);
});
