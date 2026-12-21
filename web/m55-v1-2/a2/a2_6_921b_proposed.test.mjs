// A2-6b: VOORLOPIG VOORSTEL 921B (niet toegepast op de registry). De patch wordt in een tijdelijke kopie toegepast.
// Zie web/m55-v1-2/proposals/921b_dual_role.proposed.patch en docs/GEMINI_921B_BRIEFING_2026-12-21.md.
import test, { before } from "node:test";
import assert from "node:assert/strict";
import { mkdtempSync, mkdirSync, copyFileSync } from "node:fs";
import { execFileSync } from "node:child_process";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { fileURLToPath, pathToFileURL } from "node:url";
import { M55_V1_2_FIXTURES } from "../m55_v1_2_fixtures.mjs";

const here = p => fileURLToPath(new URL(p, import.meta.url));
let v, R;
before(async () => {
  const dir = mkdtempSync(join(tmpdir(), "m55-921b-"));
  mkdirSync(join(dir, "web/m55-v1-2"), { recursive: true });
  copyFileSync(here("../m55_v1_2_schema.mjs"), join(dir, "web/m55-v1-2/m55_v1_2_schema.mjs"));
  execFileSync("git", ["apply", here("../proposals/921b_dual_role.proposed.patch")], { cwd: dir });   // faalt luid als het schema is gedrift
  const m = await import(pathToFileURL(join(dir, "web/m55-v1-2/m55_v1_2_schema.mjs")).href);
  v = m.validatePatchV1_2; R = m.M55_V1_2_REGISTRY;
});
const P = (modules, routes) => ({ id: "p", name: "p", schemaVersion: 1, modules, routes });
const cable = (id, srcMod, srcPort, dstMod, dstPort, extra = {}) => ({ id, routeClass: "PATCH_CABLE", srcMod, srcPort, dstMod, dstPort, ...extra });

test("A2-6b: de patch past schoon op het huidige schema en voegt alsoSignals alleen aan 921B-golfuitgangen toe", () => {
  const withAlso = Object.entries(R).flatMap(([m, d]) => Object.entries(d.ports).filter(([, p]) => p.alsoSignals).map(([n]) => `${m}.${n}`));
  assert.deepEqual(withAlso.sort(), ["921B_VCO.out_pulse", "921B_VCO.out_saw", "921B_VCO.out_triangle"]);
});
test("A2-6b pos: 921B-uitgang -> VCF-cutoff (audio-rate modulatie) wordt geldig", () => {
  const res = v(P([{ id: "x", type: "921B_VCO" }, { id: "f", type: "904A_VCF" }], [cable("r1", "x", "out_saw", "f", "in_cv_cutoff", { coupling: "EXPONENTIAL" })]));
  assert.equal(res.ok, true, res.errors.join("; "));
});
test("A2-6b pos: 921B als LFO: driehoek -> AC-FM-ingang van een tweede 921B is geldig", () => {
  const res = v(P([{ id: "lfo", type: "921B_VCO" }, { id: "v", type: "921B_VCO" }], [cable("r1", "lfo", "out_triangle", "v", "in_fm_lin_ac", { coupling: "LINEAR_AC", amount: 0.3 })]));
  assert.equal(res.ok, true, res.errors.join("; "));
});
test("A2-6b neg: andere AUDIO-bronnen blijven geweigerd naar CV (noise, VCF, 984)", () => {
  const cases = [["903A_NOISE", "out_white"], ["904A_VCF", "out_audio"], ["984_MIXER", "out_audio"]];
  for (const [type, port] of cases) {
    const res = v(P([{ id: "s", type }, { id: "f", type: "904A_VCF" }], [cable("r1", "s", port, "f", "in_cv_cutoff", { coupling: "EXPONENTIAL" })]));
    assert.equal(res.ok, false, type); assert.deepEqual(res.errors, ["signal mismatch on r1"], type);
  }
});
test("A2-6b neg: 921B-uitgang naar GATE/TRIGGER blijft geweigerd (alleen AUDIO en CV)", () => {
  const res = v(P([{ id: "x", type: "921B_VCO" }, { id: "e", type: "911_EG" }], [cable("r1", "x", "out_pulse", "e", "in_gate")]));
  assert.equal(res.ok, false);
});
test("A2-6b neg: aggregatielimiet blijft: twee 921B-bronnen op één cutoff-ingang geweigerd", () => {
  const res = v(P([{ id: "a", type: "921B_VCO" }, { id: "b", type: "921B_VCO" }, { id: "f", type: "904A_VCF" }],
    [cable("r1", "a", "out_saw", "f", "in_cv_cutoff", { coupling: "EXPONENTIAL" }), cable("r2", "b", "out_saw", "f", "in_cv_cutoff", { coupling: "EXPONENTIAL" })]));
  assert.equal(res.ok, false); assert.ok(res.errors.some(e => e.includes("input aggregation limit exceeded")));
});
test("A2-6b neg: coupling-regels blijven: 921B-uitgang naar CV-ingang zonder coupling-ondersteuning met coupling geweigerd", () => {
  const res = v(P([{ id: "x", type: "921B_VCO" }, { id: "a", type: "902_VCA" }], [cable("r1", "x", "out_saw", "a", "in_cv_ctl", { coupling: "LINEAR_DC" })]));
  assert.equal(res.ok, false); assert.ok(res.errors.some(e => e.includes("not supported by")));
});
test("A2-6b pos: de drie fixtures geven met de patch hetzelfde resultaat als zonder", async () => {
  const base = await import("../m55_v1_2_schema.mjs");
  for (const f of M55_V1_2_FIXTURES) {
    const a = base.validatePatchV1_2(f), b = v(f);
    assert.deepEqual(b, a, f.id);
    const sa = base.validatePatchV1_2(f, undefined, { strictCapability: true }), sb = v(f, undefined, { strictCapability: true });
    assert.deepEqual(sb, sa, `${f.id} strict`);
  }
});
