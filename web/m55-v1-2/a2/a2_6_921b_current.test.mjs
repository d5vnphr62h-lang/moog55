// A2-6a: HUIDIG 921B-gedrag vastgepind (geen wijziging, geen uitzondering). Zie docs/GEMINI_921B_BRIEFING_2026-12-21.md.
import test from "node:test";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { fileURLToPath } from "node:url";
import { validatePatchV1_2, M55_V1_2_REGISTRY } from "../m55_v1_2_schema.mjs";

const P = (modules, routes) => ({ id: "p", name: "p", schemaVersion: 1, modules, routes });
const cable = (id, srcMod, srcPort, dstMod, dstPort, extra = {}) => ({ id, routeClass: "PATCH_CABLE", srcMod, srcPort, dstMod, dstPort, ...extra });
const vcoToCutoff = port => P([{ id: "v", type: "921B_VCO" }, { id: "f", type: "904A_VCF" }], [cable("r1", "v", port, "f", "in_cv_cutoff", { coupling: "EXPONENTIAL" })]);

test("A2-6a: alle drie de 921B-golfuitgangen zijn nu uitsluitend AUDIO getypeerd", () => {
  for (const n of ["out_saw", "out_pulse", "out_triangle"]) {
    const port = M55_V1_2_REGISTRY["921B_VCO"].ports[n];
    assert.equal(port.signal, "AUDIO"); assert.equal(port.alsoSignals, undefined);
  }
});
test("A2-6a: 921B-uitgang naar CV-ingang wordt nu geweigerd (voorlopig besluit eigenaar: regel blijft)", () => {
  for (const n of ["out_saw", "out_pulse", "out_triangle"]) {
    const res = validatePatchV1_2(vcoToCutoff(n));
    assert.equal(res.ok, false, n); assert.deepEqual(res.errors, ["signal mismatch on r1"], n);
  }
});
test("A2-6a: de registry kent geen 'out_sine' op de 921B (bron: vier golfvormen incl. sinus, zie briefing)", () => {
  assert.equal(M55_V1_2_REGISTRY["921B_VCO"].ports.out_sine, undefined);
});
test("A2-6a: de engine staat dit wel toe (feit uit engine-c/m55_dsp.c, geen historische bron)", () => {
  const c = readFileSync(fileURLToPath(new URL("../../../engine-c/m55_dsp.c", import.meta.url)), "utf8");
  const a = c.indexOf("case M55_SIG_AUDIO:"), b = c.indexOf("case M55_SIG_CV:"), e = c.indexOf("case M55_SIG_GATE:");
  assert.ok(a > 0 && b > a && e > b, "m55_cable_compatible niet gevonden");
  const audio = c.slice(a, b), cv = c.slice(b, e);
  for (const dstName of ["M55_DST_VCF_CUTOFF", "M55_DST_VCA_GAIN", "M55_DST_VCO1_LIN_FM"]) assert.ok(audio.includes(dstName), `AUDIO-kabel naar ${dstName}`);
  assert.ok(audio.includes("M55_SRC_VCO1_OUT") && cv.includes("M55_SRC_VCO1_OUT") && cv.includes("M55_DST_VCF_CUTOFF"), "VCO ook als CV-bron");
});
