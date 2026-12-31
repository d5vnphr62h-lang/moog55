// Integration smoke tests for Web MIDI access, output-port scanning and state changes.
const assert = require('assert');
const FM1LINK = require('../web/fm1link.js');

(async () => {
  const priorNavigator = Object.getOwnPropertyDescriptor(global, 'navigator');
  const inputs = new Map();
  const outputs = new Map();
  const sent = [];
  const inputA = { id: 'in-a', name: 'FM-1 <svg onload=1>', state: 'connected', onmidimessage: null };
  const fm1Out = { id: 'out-a', name: 'FM-1 USB MIDI <svg onload=1>', state: 'connected', send: bytes => sent.push(['fm1', Array.from(bytes)]) };
  const otherOut = { id: 'out-b', name: '<img src=x onerror=1>', state: 'connected', send: bytes => sent.push(['other', Array.from(bytes)]) };
  inputs.set('in-a', inputA);
  outputs.set('out-a', fm1Out);
  outputs.set('out-b', otherOut);
  const access = { inputs, outputs, onstatechange: null };

  let disconnectCount = 0, outputDisconnectCount = 0, outputReconnectCount = 0;
  FM1LINK.state.onDisconnect = () => { disconnectCount++; };
  FM1LINK.state.onOutputDisconnect = () => { outputDisconnectCount++; };
  FM1LINK.state.onOutputReconnect = () => { outputReconnectCount++; };

  try {
    Object.defineProperty(global, 'navigator', {
      configurable: true,
      value: { userAgent: 'Node.js test', requestMIDIAccess: async () => { const e = new Error('denied'); e.name = 'NotAllowedError'; throw e; } },
    });
    const denied = await FM1LINK.connect();
    assert.strictEqual(denied.ok, false); assert.strictEqual(denied.reason, 'denied', 'permission denial should be surfaced');

    Object.defineProperty(global, 'navigator', {
      configurable: true,
      value: { userAgent: 'Node.js test' },
    });
    const unsupported = await FM1LINK.connect();
    assert.strictEqual(unsupported.ok, false, 'missing Web MIDI should be surfaced');
    assert.strictEqual(unsupported.reason, 'nomidi');
    assert.strictEqual(unsupported.platform.engine, 'unknown', 'missing Web MIDI must not infer the browser engine');

    Object.defineProperty(global, 'navigator', {
      configurable: true,
      value: { userAgent: 'Node.js test', requestMIDIAccess: async () => access },
    });
    const result = await FM1LINK.connect();
    assert.strictEqual(result.ok, true, 'MIDI access should connect');
    assert.strictEqual(FM1LINK.state.rxCount, 0, 'RX counter starts at zero');
    assert.strictEqual(FM1LINK.state.txCount, 0, 'TX counter starts at zero');
    assert.strictEqual(FM1LINK.state.ports.length, 1, 'initial input scan');
    assert.strictEqual(FM1LINK.state.outs.length, 2, 'initial output scan');
    assert.strictEqual(FM1LINK.state.outs[0].fm1, true, 'FM-1 output should be classified');
    assert.strictEqual(FM1LINK.state.ports[0].name, 'FM-1 <svg onload=1>', 'input port names remain raw data until rendering');
    assert.strictEqual(FM1LINK.state.cfg.inputId, 'in-a', 'the single unambiguous FM-1 input is selected automatically');
    assert.strictEqual(typeof inputA.onmidimessage, 'function', 'the single unambiguous FM-1 input is bound automatically');
    assert.strictEqual(FM1LINK.state.outs[1].name, '<img src=x onerror=1>', 'output port names remain raw data until rendering');
    assert.strictEqual(FM1LINK.selectOutput('out-a'), true, 'explicit FM-1 output selection succeeds');
    assert.strictEqual(FM1LINK.selectOutput('out-b'), true, 'other outputs can be selected explicitly');
    assert.strictEqual(FM1LINK.noteOn(1, 60, 100, true), 0, 'FM-1-only test note refuses a non-FM-1 selected output');
    assert.strictEqual(FM1LINK.noteOn(1, 60, 100, false), 1, 'generic MIDI note output can target the explicitly selected non-FM-1 port');
    sent.length = 0;
    assert.strictEqual(FM1LINK.selectOutput('out-a'), true, 'select FM-1 output for test note');
    const reconnectCountBeforeDisconnect = outputReconnectCount;

    // Web MIDI delivers Uint8Array data; MIDI-learn must accept it through the real input callback.
    FM1LINK.learn('k1');
    inputA.onmidimessage({ data: new Uint8Array([0xb0, 74, 65]) });
    assert.strictEqual(FM1LINK.state.rxCount, 1, 'every received MIDI message increments RX once');
    assert(FM1LINK.state.events.some(e => e.category === 'IN' && e.detail.includes('b0 4a 41')), 'raw inbound MIDI bytes are captured');
    assert.strictEqual(FM1LINK.state.cfg.learned[0].name, 'k1', 'learned control should be stored');
    inputA.onmidimessage({ data: new Uint8Array([0x90, 60, 100]) });
    assert(FM1LINK.state.log.some(line => line.includes('FM-1 &lt;sv')), 'monitor log must not reintroduce raw port markup');

    const txBefore = FM1LINK.state.txCount;
    assert.strictEqual(FM1LINK.noteOn(1, 60, 100, true), 1, 'test note should target one FM-1 output');
    assert.strictEqual(FM1LINK.state.txCount, txBefore + 1, 'successful output increments TX once per destination');
    assert(FM1LINK.state.events.some(e => e.category === 'OUT' && e.detail.includes('90 3c 64')), 'successful outbound MIDI bytes are captured');
    assert.deepStrictEqual(sent, [['fm1', [0x90, 60, 100]]], 'test note must not reach unrelated MIDI outputs');

    // A device appearing after permission grant must be visible after statechange.
    const inputB = { id: 'in-b', name: '<b>Second Input</b>', state: 'connected', onmidimessage: null };
    inputs.set('in-b', inputB);
    outputs.set('out-c', { id: 'out-c', name: 'FM-1 BLE MIDI', state: 'connected', send: bytes => sent.push(['ble', Array.from(bytes)]) });
    access.onstatechange({});
    assert.strictEqual(FM1LINK.state.ports.length, 2, 'input list refreshes on statechange');
    assert.strictEqual(FM1LINK.state.ports[1].name, '<b>Second Input</b>', 'new input names remain raw data until rendering');
    assert.strictEqual(FM1LINK.state.outs.length, 3, 'output list refreshes on statechange');
    assert.strictEqual(FM1LINK.state.outs[2].fm1, true, 'new FM-1 BLE output is classified');
    assert.strictEqual(inputB.onmidimessage, null, 'a second simultaneous input is not attached automatically');
    assert.strictEqual(FM1LINK.selectInput('in-b'), true, 'switching input is explicit');
    assert.strictEqual(disconnectCount, 1, 'switching selected input releases the old source');
    assert.strictEqual(inputA.onmidimessage, null, 'previous input is detached when selection changes');
    assert.strictEqual(typeof inputB.onmidimessage, 'function', 'only newly selected input is attached');
    assert.strictEqual(FM1LINK.selectOutput('out-c'), true, 'BLE output can be selected explicitly');
    sent.length = 0;
    assert.strictEqual(FM1LINK.noteOn(1, 62, 90, true), 1, 'FM-1-only note is sent to selected BLE port');
    assert.deepStrictEqual(sent, [['ble', [0x90, 62, 90]]], 'selected BLE receives one note, not USB and BLE duplicates');
    const selectedInputId = FM1LINK.state.cfg.inputId;
    inputs.delete('in-b'); access.onstatechange({});
    assert.strictEqual(inputB.onmidimessage, null, 'disconnected selected input is detached');
    assert.strictEqual(FM1LINK.state.cfg.inputId, selectedInputId, 'selection is retained for reconnect without silently switching to USB');
    assert.strictEqual(disconnectCount, 2, 'disconnecting selected input triggers release callback');

    // A selected output reconnects under the same ID; the adapter signals the UI to clear stale notes/LEDs.
    outputs.delete('out-c'); access.onstatechange({});
    assert.strictEqual(outputDisconnectCount, 1, 'selected output disconnect is surfaced so stale route ownership can be cleared');
    outputs.set('out-c', { id: 'out-c', name: 'FM-1 BLE MIDI', state: 'connected', send: bytes => sent.push(['ble', Array.from(bytes)]) });
    access.onstatechange({});
    assert.strictEqual(outputReconnectCount, reconnectCountBeforeDisconnect + 1, 'selected output reconnect is surfaced after the initial auto-selection');

    console.log('FM1LINK integration tests passed');
  } finally {
    if (priorNavigator) Object.defineProperty(global, 'navigator', priorNavigator);
    else delete global.navigator;
  }
})().catch(error => {
  console.error(error);
  process.exitCode = 1;
});
