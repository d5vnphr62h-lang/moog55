import test from "node:test";
import assert from "node:assert/strict";
import { pathToFileURL } from "node:url";

const schemaPath = process.env.M55_SCHEMA_PATH;
if (!schemaPath) throw new Error("Set M55_SCHEMA_PATH to the patched temporary schema file");
const { M55_V1_2_REGISTRY: registry } = await import(pathToFileURL(schemaPath).href);
const vco = registry["921B_VCO"];

test("candidate contract exposes all four historical 921B waveform outputs as AUDIO", () => {
  const outputs = Object.entries(vco.ports)
    .filter(([name]) => name.startsWith("out_"))
    .map(([name, port]) => [name, port.dir, port.signal])
    .sort(([a], [b]) => a.localeCompare(b));
  assert.deepEqual(outputs, [
    ["out_pulse", "out", "AUDIO"],
    ["out_saw", "out", "AUDIO"],
    ["out_sine", "out", "AUDIO"],
    ["out_triangle", "out", "AUDIO"],
  ]);
});

test("candidate contract models both documented linear FM inputs as CV", () => {
  assert.deepEqual(
    [vco.ports.in_fm_lin_ac.signal, vco.ports.in_fm_lin_ac.coupling],
    ["CV", "LINEAR_AC"],
  );
  assert.deepEqual(
    [vco.ports.in_fm_lin_dc.signal, vco.ports.in_fm_lin_dc.coupling],
    ["CV", "LINEAR_DC"],
  );
  assert.equal(vco.ports.in_fm_lin_dc.capability, "implemented");
});

test("candidate contract keeps exponential frequency control off the 921B panel", () => {
  assert.equal(vco.ports.in_fm_exp, undefined);
});

test("candidate contract treats sync input as an oscillator waveform, not a generic trigger", () => {
  assert.equal(vco.ports.in_sync.signal, "AUDIO");
  assert.equal(vco.ports.in_sync.semantic, "PHASE_LOCK_REFERENCE");
});

test("candidate contract preserves the two documented 921A driver outputs", async () => {
  const { M55_V1_2_REGISTRY: fullRegistry } = await import(pathToFileURL(schemaPath).href);
  const driver = fullRegistry["921A_DRV"];
  assert.deepEqual(
    Object.keys(driver.ports).filter(name => name.startsWith("out_")).sort(),
    ["out_master_cv", "out_pwm_cv"],
  );
});
