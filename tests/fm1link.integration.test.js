// Integration smoke tests for Web MIDI access, output-port scanning and state changes.
const assert = require('assert');
const FM1LINK = require('../web/fm1link.js');

(async () => {
  const priorNavigator = Object.getOwnPropertyDescriptor(global, 'navigator');
  const inputs = new Map();
  const outputs = new Map();
  const sent = [];
  const inputA = { name: 'FM-1 <svg onload=1>', state: 'connected', onmidimessage: null };
  const fm1Out = { name: 'FM-1 <svg onload=1>', state: 'connected', send: bytes => sent.push(['fm1', Array.from(bytes)]) };
  const otherOut = { name: '<img src=x onerror=1>', state: 'connected', send: bytes => sent.push(['other', Array.from(bytes)]) };
  inputs.set('in-a', inputA);
  outputs.set('out-a', fm1Out);
  outputs.set('out-b', otherOut);
  const access = { inputs, outputs, onstatechange: null };
  Object.defineProperty(global, 'navigator', {
    configurable: true,
    value: { userAgent: 'Node.js test', requestMIDIAccess: async () => access },
  });

  try {
    const result = await FM1LINK.connect();
    assert.strictEqual(result.ok, true, 'MIDI access should connect');
    assert.strictEqual(FM1LINK.state.ports.length, 1, 'initial input scan');
    assert.strictEqual(FM1LINK.state.outs.length, 2, 'initial output scan');
    assert.strictEqual(FM1LINK.state.outs[0].fm1, true, 'FM-1 output should be classified');
    assert.strictEqual(FM1LINK.state.ports[0].name, 'FM-1 &lt;svg onload=1&gt;', 'input port names are escaped');
    assert.strictEqual(FM1LINK.state.outs[1].name, '&lt;img src=x onerror=1&gt;', 'output port names are escaped');

    // Web MIDI delivers Uint8Array data; MIDI-learn must accept it through the real input callback.
    FM1LINK.learn('k1');
    inputA.onmidimessage({ data: new Uint8Array([0xb0, 74, 65]) });
    assert.strictEqual(FM1LINK.state.cfg.learned[0].name, 'k1', 'learned control should be stored');
    inputA.onmidimessage({ data: new Uint8Array([0x90, 60, 100]) });
    assert(FM1LINK.state.log.some(line => line.includes('FM-1 &lt;sv')), 'monitor log must not reintroduce raw port markup');

    assert.strictEqual(FM1LINK.noteOn(1, 60, 100), 1, 'default output should target one FM-1 port only');
    assert.deepStrictEqual(sent, [['fm1', [0x90, 60, 100]]], 'default output must not broadcast to unrelated ports or duplicate USB/BLE FM-1 ports');

    // A device appearing after permission grant must be visible after statechange.
    inputs.set('in-b', { name: '<b>Second Input</b>', state: 'connected', onmidimessage: null });
    outputs.set('out-c', { name: 'FM-1 BLE MIDI', state: 'connected', send: bytes => sent.push(['ble', Array.from(bytes)]) });
    access.onstatechange({});
    assert.strictEqual(FM1LINK.state.ports.length, 2, 'input list refreshes on statechange');
    assert.strictEqual(FM1LINK.state.ports[1].name, '&lt;b&gt;Second Input&lt;/b&gt;', 'new input names are escaped');
    assert.strictEqual(FM1LINK.state.outs.length, 3, 'output list refreshes on statechange');
    assert.strictEqual(FM1LINK.state.outs[2].fm1, true, 'new FM-1 BLE output is classified');

    Object.defineProperty(global, 'navigator', {
      configurable: true,
      value: { userAgent: 'Node.js test', requestMIDIAccess: async () => { throw new Error('denied'); } },
    });
    const denied = await FM1LINK.connect();
    assert.deepStrictEqual(denied, { ok: false, reason: 'denied' }, 'permission denial should be surfaced');

    Object.defineProperty(global, 'navigator', {
      configurable: true,
      value: { userAgent: 'Node.js test' },
    });
    const unsupported = await FM1LINK.connect();
    assert.deepStrictEqual(unsupported, { ok: false, reason: 'nomidi' }, 'missing Web MIDI should be surfaced');

    console.log('FM1LINK integration tests passed');
  } finally {
    if (priorNavigator) Object.defineProperty(global, 'navigator', priorNavigator);
    else delete global.navigator;
  }
})().catch(error => {
  console.error(error);
  process.exitCode = 1;
});
