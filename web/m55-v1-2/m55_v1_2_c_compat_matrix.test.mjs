import test, { after } from "node:test";
import assert from "node:assert/strict";
import { spawnSync } from "node:child_process";
import fs from "node:fs";
import os from "node:os";
import path from "node:path";
import { fileURLToPath } from "node:url";
import { M55_V1_2_REGISTRY } from "./m55_v1_2_schema.mjs";
const repoRoot=fileURLToPath(new URL("../..",import.meta.url));
const tempDir=fs.mkdtempSync(path.join(os.tmpdir(),"m55-c-compat-"));
const executable=path.join(tempDir,"compat-matrix");
after(()=>fs.rmSync(tempDir,{recursive:true,force:true}));
const build=spawnSync(process.env.CC||"cc",["-std=c11","-O2","-Wall","-Wextra","-Wpedantic","-Werror","-I",path.join(repoRoot,"engine-c"),path.join(repoRoot,"engine-c/m55_dsp.c"),path.join(repoRoot,"engine-c/modules/m55_984.c"),path.join(repoRoot,"engine-c/modules/m55_902.c"),path.join(repoRoot,"engine-c/test_m55_compat_matrix.c"),"-lm","-o",executable],{cwd:repoRoot,encoding:"utf8"});
let matrix;
if(build.status===0){const run=spawnSync(executable,[],{cwd:repoRoot,encoding:"utf8"});assert.equal(run.status,0,"C probe failed:\n"+run.stderr);matrix=JSON.parse(run.stdout);}
test("C matrix strict C11 and ABI bounds",()=>{assert.equal(build.status,0,"compile failed:\n"+build.stdout+"\n"+build.stderr);for(const k of ["max_cables","src_count","dst_count","sig_count"])assert.ok(Number.isInteger(matrix.enum[k])&&matrix.enum[k]>0,k);assert.equal(matrix.entries.length,matrix.enum.src_count*matrix.enum.dst_count*matrix.enum.sig_count);});
test("921B linear AC FM is AUDIO and matches native C compatibility",()=>{const {symbols,entries}=matrix;const ok=(s,d,t)=>entries.find(e=>e.src===s&&e.dst===d&&e.sig===t)?.compat===1;const p=M55_V1_2_REGISTRY["921B_VCO"].ports.in_fm_lin_ac;assert.equal(p.signal,"AUDIO");assert.equal(p.coupling,"LINEAR_AC");assert.equal(ok(symbols.src_vco1,symbols.dst_vco1_lin_fm,symbols.sig_cv),false);assert.equal(ok(symbols.src_vco2,symbols.dst_vco2_lin_fm,symbols.sig_cv),false);assert.equal(ok(symbols.src_vco1,symbols.dst_vco1_lin_fm,symbols.sig_audio),true);assert.equal(ok(symbols.src_vco2,symbols.dst_vco2_lin_fm,symbols.sig_audio),true);assert.equal(ok(symbols.src_vcf,symbols.dst_vco1_lin_fm,symbols.sig_audio),true);assert.equal(ok(symbols.src_noise,symbols.dst_vco2_lin_fm,symbols.sig_audio),true);});
test("VCO3 has no linear-FM destination",()=>{const {symbols,entries}=matrix;const ok=(s,d,t)=>entries.find(e=>e.src===s&&e.dst===d&&e.sig===t)?.compat===1;const target=M55_V1_2_REGISTRY["921B_VCO"].ports.in_fm_lin_ac.engineTarget;assert.deepEqual(target.instances,[1,2]);assert.equal(ok(symbols.src_vco3,symbols.dst_vco1_lin_fm,symbols.sig_audio),true);assert.equal(ok(symbols.src_vco3,symbols.dst_vco2_lin_fm,symbols.sig_audio),true);assert.equal(Object.hasOwn(symbols,"dst_vco3_lin_fm"),false);assert.ok(Number.isInteger(symbols.dst_vco3_1v_oct)&&symbols.dst_vco3_1v_oct<matrix.enum.dst_count);});
test("invalid enum bounds rejected",()=>{assert.ok(matrix.invalid.length>=9);for(const e of matrix.invalid)assert.equal(e.compat,0,JSON.stringify(e));});
