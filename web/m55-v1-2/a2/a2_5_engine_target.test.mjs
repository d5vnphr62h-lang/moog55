// A2-5: capability-woordenschat en engineTarget per poort, gecontroleerd tegen de ECHTE engine-c/m55_dsp.h.
import test from "node:test";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { fileURLToPath } from "node:url";
import { validatePatchV1_2, M55_V1_2_REGISTRY, M55_CAPABILITIES } from "../m55_v1_2_schema.mjs";
import { M55_V1_2_FIXTURES } from "../m55_v1_2_fixtures.mjs";

const header = readFileSync(fileURLToPath(new URL("../../../engine-c/m55_dsp.h", import.meta.url)), "utf8");
const enumBody = typedef => {
  const m = header.match(new RegExp(`typedef enum \\{([^}]*)\\} ${typedef};`));
  assert.ok(m, `enum ${typedef} niet gevonden in m55_dsp.h`);
  return new Set(m[1].replace(/\/\*.*?\*\//g, "").split(",").map(x => x.trim().split(/\s|=/)[0]).filter(Boolean));
};
const SRC = enumBody("m55_src_t"), DST = enumBody("m55_dst_t");
const ports = [];
for (const [mod, def] of Object.entries(M55_V1_2_REGISTRY)) for (const [name, p] of Object.entries(def.ports)) ports.push({ mod, name, def, p });

test("A2-5: de enginelijsten zijn echt gelezen (niet leeg)", () => {
  assert.ok(SRC.has("M55_SRC_VCO1_OUT") && SRC.has("M55_SRC_NOISE") && SRC.size >= 10, [...SRC].join());
  assert.ok(DST.has("M55_DST_VCF_CUTOFF") && DST.size >= 8, [...DST].join());
});
test("A2-5: elke module- en poortcapability zit in de woordenschat", () => {
  for (const [mod, def] of Object.entries(M55_V1_2_REGISTRY)) assert.ok(M55_CAPABILITIES.includes(def.capability), `${mod}: ${def.capability}`);
  for (const { mod, name, p } of ports) assert.ok(M55_CAPABILITIES.includes(p.capability), `${mod}.${name}: ${p.capability}`);
});
test("A2-5: 'integrated' heeft een engineTarget; 'isolated' en 'planned' hebben null", () => {
  for (const { mod, name, p } of ports) {
    if (p.capability === "integrated") assert.ok(p.engineTarget && typeof p.engineTarget === "object", `${mod}.${name} mist engineTarget`);
    else assert.equal(p.engineTarget, null, `${mod}.${name}: ${p.capability} hoort geen engineTarget te hebben`);
  }
});
test("A2-5: src/dst-namen bestaan in m55_dsp.h, richting klopt, instances kloppen", () => {
  for (const { mod, name, p } of ports) {
    const t = p.engineTarget; if (!t) continue;
    const kinds = ["src", "dst", "fixed"].filter(k => t[k] !== undefined);
    assert.equal(kinds.length, 1, `${mod}.${name}: precies één van src/dst/fixed`);
    if (t.fixed !== undefined) { assert.equal(typeof t.fixed, "string"); assert.equal(t.instances, undefined); continue; }
    const template = t.src ?? t.dst, table = t.src ? SRC : DST;
    assert.equal(p.dir, t.src ? "out" : "in", `${mod}.${name}: src hoort op een uitgang, dst op een ingang`);
    if (t.instances) {
      assert.ok(template.includes("{n}"), `${mod}.${name}: instances zonder {n}`);
      for (const n of t.instances) assert.ok(table.has(template.replace("{n}", n)), `${mod}.${name}: ${template.replace("{n}", n)} ontbreekt in m55_dsp.h`);
    } else {
      assert.ok(!template.includes("{n}"));
      assert.ok(table.has(template), `${mod}.${name}: ${template} ontbreekt in m55_dsp.h`);
    }
  }
});
test("A2-5: engine heeft géén lineaire-FM-bestemming voor VCO3; registry claimt dat ook niet", () => {
  assert.ok(!DST.has("M55_DST_VCO3_LIN_FM"));
  assert.deepEqual(M55_V1_2_REGISTRY["921B_VCO"].ports.in_fm_lin_ac.engineTarget.instances, [1, 2]);
});
test("A2-5: 911_EG is 'isolated' en dus niet strict-speelbaar; Classic Lead blijft structureel geldig", () => {
  assert.equal(M55_V1_2_REGISTRY["911_EG"].capability, "isolated");
  const classic = M55_V1_2_FIXTURES[0];
  assert.equal(validatePatchV1_2(classic).ok, true);
  const strict = validatePatchV1_2(classic, undefined, { strictCapability: true });
  assert.equal(strict.ok, false);
  assert.ok(strict.errors.some(e => e.includes("module eg1 (911_EG) is not implemented")), strict.errors.join("; "));
});
test("A2-5 pos: een patch uit alleen geïntegreerde onderdelen is strict-geldig", () => {
  const p = { id: "s", name: "s", schemaVersion: 1,
    modules: [{ id: "k", type: "951_KBD" }, { id: "v", type: "921B_VCO" }, { id: "f", type: "904A_VCF" }, { id: "a", type: "902_VCA" }, { id: "o", type: "OUT_BUS" }],
    routes: [
      { id: "r1", routeClass: "PATCH_CABLE", srcMod: "k", srcPort: "out_pitch_cv", dstMod: "v", dstPort: "in_pitch_cv" },
      { id: "r2", routeClass: "PATCH_CABLE", srcMod: "v", srcPort: "out_saw", dstMod: "f", dstPort: "in_audio" },
      { id: "r3", routeClass: "PATCH_CABLE", srcMod: "f", srcPort: "out_audio", dstMod: "a", dstPort: "in_audio" },
      { id: "r4", routeClass: "PATCH_CABLE", srcMod: "a", srcPort: "out_audio", dstMod: "o", dstPort: "in_audio" },
    ] };
  const res = validatePatchV1_2(p, undefined, { strictCapability: true });
  assert.equal(res.ok, true, res.errors.join("; "));
});
test("A2-5 neg: een planned poort blijft strict geweigerd (921B in_sync)", () => {
  const p = { id: "s", name: "s", schemaVersion: 1, modules: [{ id: "a", type: "921B_VCO" }, { id: "v", type: "921B_VCO" }],
    routes: [{ id: "r1", routeClass: "PATCH_CABLE", srcMod: "a", srcPort: "out_saw", dstMod: "v", dstPort: "in_sync", coupling: "PHASE_LOCK_SYNC" }] };
  assert.equal(validatePatchV1_2(p).ok, true);
  assert.equal(validatePatchV1_2(p, undefined, { strictCapability: true }).ok, false);
});
