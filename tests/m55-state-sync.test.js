'use strict';
const assert = require('node:assert/strict');
const S = require('../web/m55-state-sync.js');

const state = {
  cutoffHz: 8200, resonance: 0.61, vcaGain: 1.4, lfoHz: 7.5,
  vcoHz: [110, 440, 1760], masterGain: 1.2,
  pulseWidth: [0.25, 0.5, 0.75], noiseMix: 0.8, mix: [0.4, 1.0, 1.8]
};
const close = (a, b, eps = 150) => assert.ok(Math.abs(a - b) <= eps, `${a} != ${b}`);

assert.equal(S.PARAMETER_CCS.length, 15);
assert.deepEqual(S.PARAMETER_CCS, Array.from({length:15}, (_,i)=>40+i));
const encoded = S.encodeParameters(state);
assert.equal(encoded.length, 15);
assert.ok(encoded.every(v => Number.isInteger(v) && v >= 0 && v <= 127));
const decoded = S.decodeParameters(encoded);
close(decoded.cutoffHz, state.cutoffHz);
close(decoded.vcoHz[0], state.vcoHz[0]);
close(decoded.vcoHz[1], state.vcoHz[1]);
close(decoded.vcoHz[2], state.vcoHz[2]);
close(decoded.lfoHz, state.lfoHz, 0.5);
close(decoded.masterGain, state.masterGain, 0.02);
close(decoded.vcaGain, state.vcaGain, 0.02);
close(decoded.pulseWidth[0], state.pulseWidth[0], 0.01);
close(decoded.mix[2], state.mix[2], 0.02);

const wire = S.encodeSnapshot(state, 0x1234);
assert.equal(wire.length, 19);
assert.deepEqual(wire.slice(0,3).map(x=>[x.cc,x.value]), [[55,1],[56,0x24],[57,0x34]]);
assert.deepEqual(wire.slice(-1)[0], {status:0xBF,cc:58,value:1});
assert.deepEqual(S.encodeRequest(), {status:0xBF,cc:59,value:1});

const rx = new S.SnapshotAssembler({channel:15});
let result = {status:'ignored'};
wire.forEach((m,i)=>{ result = rx.push({...m,status:0xBE}, i*5); });
assert.equal(result.status, 'accepted');
assert.equal(result.generation, 0x1234);
close(result.state.cutoffHz, state.cutoffHz);

const duplicateWire = S.encodeSnapshot(state, 0x1234, 15);
duplicateWire.forEach((m,i)=>{ result = rx.push(m, 200+i); });
assert.equal(result.status, 'duplicate');
const staleWire = S.encodeSnapshot(state, 0x1233, 15);
staleWire.forEach((m,i)=>{ result = rx.push(m, 400+i); });
assert.equal(result.status, 'stale');

const wrap = new S.SnapshotAssembler({channel:15,generation:0x3fff});
const wrapped = S.encodeSnapshot(state, 0, 15);
wrapped.forEach((m,i)=>{ result = wrap.push(m, i); });
assert.equal(result.status, 'accepted');
assert.equal(result.generation, 0);

const incomplete = new S.SnapshotAssembler({channel:15});
const partial = S.encodeSnapshot(state, 4, 15).filter(m=>m.cc!==48);
partial.forEach((m,i)=>{ result = incomplete.push(m,i); });
assert.equal(result.status, 'incomplete');

const timeout = new S.SnapshotAssembler({channel:15,timeoutMs:100});
assert.equal(timeout.push({status:0xBE,cc:55,value:1},0).status,'started');
assert.equal(timeout.expire(101),true);
assert.equal(timeout.push({status:0xBE,cc:56,value:0},102).status,'ignored');

const wrongChannel = new S.SnapshotAssembler({channel:15});
assert.equal(wrongChannel.push({status:0xBF,cc:55,value:1},0).status,'ignored');

assert.equal(S.isNewerGeneration(0,0x3fff),true);
assert.equal(S.isNewerGeneration(7,7),false);
assert.equal(S.isNewerGeneration(0x2000,0),false);
assert.equal(S.nextGeneration(0x3fff),0);

// Independent assemblers remain isolated when USB and BLE snapshots interleave.
const usbRx = new S.SnapshotAssembler({channel:15});
const bleRx = new S.SnapshotAssembler({channel:15});
const usbWire = S.encodeSnapshot(state, 20, 15);
const bleWire = S.encodeSnapshot(state, 21, 15);
let usbResult, bleResult;
for (let i = 0; i < usbWire.length; i++) {
  usbResult = usbRx.push(usbWire[i], i * 2);
  bleResult = bleRx.push(bleWire[i], i * 2 + 1);
}
assert.equal(usbResult.status, 'accepted');
assert.equal(usbResult.generation, 20);
assert.equal(bleResult.status, 'accepted');
assert.equal(bleResult.generation, 21);

const ack = new S.GenerationAckAssembler({channel:15});
assert.equal(ack.push({status:0xBE,cc:56,value:0}).status,'staging');
assert.equal(ack.push({status:0xBE,cc:57,value:100}).status,'staging');
assert.deepEqual(ack.push({status:0xBE,cc:58,value:2}),{status:'acknowledged',generation:100});
console.log('M55 StateSync v1 tests passed');
