'use strict';
const fs = require('fs');
const M = require('../web/m55-worklet.js');
const e = new M.Engine(48000);
const p = M.defaultPatch();
p.poly = false; p.envModel = '911'; p.cables = [];
p.egA = { delay: 0.003, attack: 0.05, decay: 0.10, sustain: 0.70, release: 0.08 };
p.egB = { delay: 0.0, attack: 0.20, decay: 0.10, sustain: 0.35, release: 0.15 };
e.setPatch(p);
const out = new Float32Array(1), actual = [];
function emit() {
  e.render(out, 1);
  const v = e.voices[0];
  actual.push([v.egALevel, v.egBLevel, v.egAState.stage, v.egBState.stage, v.gate ? 1 : 0]);
}
emit();
e.noteOn(60, 100, 'parity-owner');
for (let i=0;i<16000;i++) emit();
e.noteOff(60, 'parity-owner');
for (let i=0;i<7200;i++) emit();
const expected = fs.readFileSync('build/c_911.txt', 'utf8').trim().split(/\r?\n/).map(line => line.trim().split(/\s+/).map(Number));
if (expected.length !== actual.length) throw new Error('sample count differs: C=' + expected.length + ' JS=' + actual.length);
let maxError = 0;
for (let i=0;i<actual.length;i++) {
  for (let k=0;k<2;k++) maxError = Math.max(maxError, Math.abs(expected[i][k] - actual[i][k]));
  if (expected[i][2] !== actual[i][2] || expected[i][3] !== actual[i][3] || expected[i][4] !== actual[i][4]) {
    throw new Error('state mismatch at sample ' + i + ': C=' + expected[i].join(',') + ' JS=' + actual[i].join(','));
  }
}
if (maxError > 0.00002) throw new Error('level parity error too large: ' + maxError);
console.log('dual 911 C/JS parity: ' + actual.length + ' samples; max level error ' + maxError.toExponential(3));
