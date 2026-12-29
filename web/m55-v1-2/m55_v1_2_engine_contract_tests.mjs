import test from "node:test";
import assert from "node:assert/strict";
import {validatePatchV1_2,M55_V1_2_REGISTRY} from "./m55_v1_2_schema.mjs";
import "./m55_v1_2_c_compat_matrix.test.mjs";
const base=(modules,routes)=>({id:"engine-contract",name:"engine-contract",schemaVersion:1,modules,routes});
const cable=(id,srcMod,srcPort,dstMod,dstPort,extra={})=>({id,routeClass:"PATCH_CABLE",srcMod,srcPort,dstMod,dstPort,...extra});
test("921B AC linear FM uses AUDIO and validates oscillator-to-FM cable",()=>{const p=M55_V1_2_REGISTRY["921B_VCO"].ports.in_fm_lin_ac;assert.equal(p.signal,"AUDIO");assert.equal(p.coupling,"LINEAR_AC");assert.deepEqual(p.engineTarget,{dst:"M55_DST_VCO{n}_LIN_FM",instances:[1,2],note:"VCO3 has no linear-FM destination in the engine"});const r=validatePatchV1_2(base([{id:"vco1",type:"921B_VCO"},{id:"vco2",type:"921B_VCO"}],[cable("r1","vco1","out_saw","vco2","in_fm_lin_ac",{coupling:"LINEAR_AC"})]));assert.equal(r.ok,true,r.errors.join("; "));});
test("exponential FM and pitch CV share engine destination",()=>{const p=M55_V1_2_REGISTRY["921B_VCO"].ports;assert.equal(p.in_fm_exp.engineTarget.dst,p.in_pitch_cv.engineTarget.dst);assert.deepEqual(p.in_fm_exp.engineTarget.instances,p.in_pitch_cv.engineTarget.instances);});
test("VCO3 has no registry target for linear FM",()=>{const t=M55_V1_2_REGISTRY["921B_VCO"].ports.in_fm_lin_ac.engineTarget;assert.deepEqual(t.instances,[1,2]);assert.match(t.note,/VCO3 has no linear-FM destination/);});
test("three waveform ports alias one selected VCO source",()=>{const p=M55_V1_2_REGISTRY["921B_VCO"].ports;for(const k of ["src","instances"]){assert.deepEqual(p.out_saw.engineTarget[k],p.out_pulse.engineTarget[k]);assert.deepEqual(p.out_saw.engineTarget[k],p.out_triangle.engineTarget[k]);}assert.match(p.out_saw.engineTarget.note,/one selected waveform per VCO/);});
test("white and pink noise ports alias one selected source",()=>{const p=M55_V1_2_REGISTRY["903A_NOISE"].ports;assert.deepEqual(p.out_white.engineTarget,p.out_pink.engineTarget);});
test("unknown non-empty SWITCH_ROUTE switchId remains a documented gap",()=>{const r=validatePatchV1_2(base([{id:"kbd",type:"951_KBD"},{id:"eg",type:"911_EG"}],[{id:"sw1",routeClass:"SWITCH_ROUTE",switchId:"not-registered",srcMod:"kbd",srcPort:"out_gate",dstMod:"eg",dstPort:"in_gate"}]));assert.equal(r.ok,true,r.errors.join("; "));});

test("921B sync is a planned phase-lock input fed by an oscillator waveform",()=>{
  const p=M55_V1_2_REGISTRY["921B_VCO"].ports.in_sync;
  assert.equal(p.signal,"AUDIO");assert.equal(p.coupling,"PHASE_LOCK_SYNC");assert.equal(p.capability,"planned");
  const mods=[{id:"vco1",type:"921B_VCO"},{id:"vco2",type:"921B_VCO"},{id:"k",type:"951_KBD"}];
  const ok=validatePatchV1_2(base(mods,[cable("r1","vco1","out_saw","vco2","in_sync",{coupling:"PHASE_LOCK_SYNC"})]));
  assert.equal(ok.ok,true,ok.errors.join("; "));
  const bad=validatePatchV1_2(base(mods,[cable("r1","k","out_trigger","vco2","in_sync",{coupling:"PHASE_LOCK_SYNC"})]));
  assert.equal(bad.ok,false);
});

test("984_MIXER is labelled as an internal software summing stage",()=>{
  assert.match(M55_V1_2_REGISTRY["984_MIXER"].note,/internal software summing stage/);
});
