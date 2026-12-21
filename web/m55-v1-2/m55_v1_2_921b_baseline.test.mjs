import test from "node:test";
import assert from "node:assert/strict";
import { M55_V1_2_REGISTRY as registry, validatePatchV1_2 } from "./m55_v1_2_schema.mjs";

const vco = registry["921B_VCO"];

test("baseline pins the current 921B waveform output inventory", () => {
  assert.deepEqual(
    Object.keys(vco.ports).filter(name => name.startsWith("out_")).sort(),
    ["out_pulse", "out_saw", "out_triangle"],
  );
  for (const name of ["out_saw", "out_pulse", "out_triangle"]) {
    assert.equal(vco.ports[name].dir, "out");
    assert.equal(vco.ports[name].signal, "AUDIO");
  }
  assert.equal(vco.ports.out_sine, undefined);
});

test("baseline pins current 921B modulation and sync classifications", () => {
  assert.deepEqual(
    {
      ac: [vco.ports.in_fm_lin_ac.signal, vco.ports.in_fm_lin_ac.capability, vco.ports.in_fm_lin_ac.coupling],
      dc: [vco.ports.in_fm_lin_dc.signal, vco.ports.in_fm_lin_dc.capability, vco.ports.in_fm_lin_dc.coupling],
      exponential: [vco.ports.in_fm_exp.signal, vco.ports.in_fm_exp.capability, vco.ports.in_fm_exp.coupling],
      sync: [vco.ports.in_sync.signal, vco.ports.in_sync.capability, vco.ports.in_sync.coupling],
    },
    {
      ac: ["CV", "implemented", "LINEAR_AC"],
      dc: ["CV", "planned", "LINEAR_DC"],
      exponential: ["CV", "implemented", "EXPONENTIAL"],
      sync: ["TRIGGER", "planned", "SYNC_TRIGGER"],
    },
  );
});

test("validator rejects AUDIO output connected to a CV input", () => {
  const patch = {
    id: "baseline-audio-to-cv", name: "Baseline mismatch", schemaVersion: 1,
    modules: [
      { id: "noise", type: "903A_NOISE" },
      { id: "vco", type: "921B_VCO" },
    ],
    routes: [{
      id: "bad-audio-cv", routeClass: "PATCH_CABLE",
      srcMod: "noise", srcPort: "out_white",
      dstMod: "vco", dstPort: "in_pitch_cv",
    }],
  };
  const result = validatePatchV1_2(patch);
  assert.equal(result.ok, false);
  assert.ok(result.errors.some(message => message.includes("signal mismatch")));
});

test("validator rejects CV output connected to an AUDIO input", () => {
  const patch = {
    id: "baseline-cv-to-audio", name: "Baseline mismatch", schemaVersion: 1,
    modules: [
      { id: "keyboard", type: "951_KBD" },
      { id: "filter", type: "904A_VCF" },
    ],
    routes: [{
      id: "bad-cv-audio", routeClass: "PATCH_CABLE",
      srcMod: "keyboard", srcPort: "out_pitch_cv",
      dstMod: "filter", dstPort: "in_audio",
    }],
  };
  const result = validatePatchV1_2(patch);
  assert.equal(result.ok, false);
  assert.ok(result.errors.some(message => message.includes("signal mismatch")));
});
