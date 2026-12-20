'use strict';
const assert = require('node:assert/strict');
const FM1LINK = require('../web/fm1link.js');
const Sync = require('../web/m55-state-sync.js');

const state = {
  cutoffHz: 6400, resonance: 0.4, vcaGain: 1.1, lfoHz: 5.2,
  vcoHz: [110, 440, 880], masterGain: 0.9,
  pulseWidth: [0.2, 0.5, 0.8], noiseMix: 0.4, mix: [0.5, 1, 1.5]
};
const sent = [];
const input = { id: 'm55-in', name: 'FM-1 custom', state: 'connected', onmidimessage: null };
const output = { id: 'm55-out', name: 'FM-1 custom', state: 'connected', send(bytes) { sent.push(Array.from(bytes)); } };
const L = FM1LINK.state;
L.cfg.profile = 'remotefm1';
L.cfg.inputId = input.id;
L.cfg.outputId = output.id;
L.cfg.learned = [];
L.onChange = () => {};
L.onEvent = () => {};
L.onStateSync = () => {};
L.onDisconnect = () => {};
L.onOutputDisconnect = () => {};
L.onOutputReconnect = () => {};
L.access = { inputs: new Map([[input.id, input]]), outputs: new Map([[output.id, output]]) };

FM1LINK.refreshPorts();
assert.deepEqual(sent[0], [0xBF, Sync.CC_REQUEST, 1], 'binding the selected M55 input requests state on channel 16');
assert.equal(L.stateSync.status, 'requesting');

assert.equal(typeof input.onmidimessage, 'function');
assert.ok(L.syncAssembler instanceof Sync.SnapshotAssembler);
function receive(message) {
  return input.onmidimessage({ data: new Uint8Array([message.status, message.cc, message.value]) });
}
L.learnTarget = 'test-learn-target';
const snapshotEvents = Sync.encodeSnapshot(state, 100, 15).map(receive);
assert.equal(snapshotEvents[snapshotEvents.length - 1].type, 'state-sync');
assert.equal(L.learnTarget, 'test-learn-target', 'StateSync frames bypass MIDI-learn capture');
L.learnTarget = null;
assert.equal(L.stateSync.status, 'synced');
assert.equal(L.stateSync.generation, 100);
assert.ok(Math.abs(L.stateSync.state.cutoffHz - state.cutoffHz) < 200);

const changedState = Object.assign({}, state, { cutoffHz: 9000 });
const beforeSend = sent.length;
assert.equal(FM1LINK.sendStateSnapshot(changedState, 101), true);
assert.equal(sent.length - beforeSend, 19, 'host update is a complete transactional snapshot');
assert.ok(sent.slice(beforeSend).every(m => m[0] === 0xBF), 'host snapshot uses channel 16');
receive({ status: 0xBE, cc: 56, value: 0 });
receive({ status: 0xBE, cc: 57, value: 101 });
receive({ status: 0xBE, cc: 58, value: 2 });
assert.equal(L.stateSync.status, 'acknowledged');
assert.equal(L.stateSync.generation, 101);

const beforeRemoteChange = sent.length;
receive({ status: 0xBE, cc: 56, value: 0 });
receive({ status: 0xBE, cc: 57, value: 102 });
receive({ status: 0xBE, cc: 58, value: 2 });
assert.equal(L.stateSync.status, 'requesting', 'a newer firmware generation triggers a state request');
assert.equal(L.stateSync.generation, 102);
assert.deepEqual(sent[beforeRemoteChange], [0xBF, Sync.CC_REQUEST, 1]);
Sync.encodeSnapshot(changedState, 102, 15).forEach(receive);
assert.equal(L.stateSync.status, 'synced', 'equal-generation response is accepted as reconnect duplicate');
assert.equal(L.stateSync.generation, 102);
assert.ok(Math.abs(L.stateSync.state.cutoffHz - changedState.cutoffHz) < 200);

const beforeManualSync = sent.length;
assert.equal(FM1LINK.requestState(true), true);
assert.equal(sent.length, beforeManualSync + 1);
assert.deepEqual(sent[beforeManualSync], [0xBF, Sync.CC_REQUEST, 1]);
Sync.encodeSnapshot(changedState, 102, 15).forEach(receive);
assert.equal(L.stateSync.status, 'synced');

input.state = 'disconnected';
FM1LINK.refreshPorts();
assert.equal(L.stateSync.status, 'disconnected');
assert.equal(L.stateSync.generation, null, 'disconnect starts a new device generation session');
assert.equal(L.syncAssembler, null);
input.state = 'connected';
FM1LINK.refreshPorts();
assert.equal(L.stateSync.status, 'requesting');
assert.equal(L.stateSync.generation, null);
Sync.encodeSnapshot(state, 0, 15).forEach(receive);
assert.equal(L.stateSync.status, 'synced');
assert.equal(L.stateSync.generation, 0, 'a rebooted device may restart its RAM generation counter');
FM1LINK.setProfile('stock');
const beforeStockMessage = sent.length;
const stockEvent = FM1LINK.handle(new Uint8Array([0xBE, 55, 1]), 'FM-1 custom');
assert.equal(L.stateSync.status, 'disabled');
assert.equal(L.stateSync.generation, null, 'disabling the custom profile clears the old generation');
assert.equal(L.stateSync.inputId, '');
assert.equal(L.stateSync.outputId, '');
assert.equal(stockEvent.type, 'other');
assert.equal(sent.length, beforeStockMessage, 'stock profile does not issue StateSync traffic');
FM1LINK.setProfile('remotefm1');
assert.equal(L.stateSync.status, 'requesting', 're-enabling the custom profile starts a fresh handshake');
assert.equal(L.stateSync.generation, null);
assert.deepEqual(sent[sent.length - 1], [0xBF, Sync.CC_REQUEST, 1]);
console.log('M55 FM1LINK StateSync integration tests passed');
