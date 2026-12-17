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
  const lostInputs = [], readyOutputs = [];

  try {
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

    Object.defineProperty(global, 'navigator', {
      configurable: true,
      value: { userAgent: 'Node.js test', requestMIDIAccess: async () => access },
    });
    const result = await FM1LINK.connect();
    assert.strictEqual(result.ok, true, 'MIDI access should connect');
    FM1LINK.state.onInputLost = port => lostInputs.push(port.id);
    FM1LINK.state.onOutputReady = port => readyOutputs.push(port.id);
    assert.strictEqual(FM1LINK.state.ports.length, 1, 'initial input scan');
    assert.strictEqual(FM1LINK.state.outs.length, 2, 'initial output scan');
    assert.strictEqual(FM1LINK.state.outs[0].fm1, true, 'FM-1 output should be classified');
    assert.strictEqual(FM1LINK.state.ports[0].name, 'FM-1 &lt;svg onload=1&gt;', 'input port names are escaped');
    assert.strictEqual(inputA.onmidimessage, null, 'no input is consumed until the user selects it');
    assert.strictEqual(FM1LINK.selectInput('in-a'), true, 'explicit input selection succeeds');
    assert.strictEqual(typeof inputA.onmidimessage, 'function', 'selected input is bound');
    assert.strictEqual(FM1LINK.state.outs[1].name, '&lt;img src=x onerror=1&gt;', 'output port names are escaped');
    assert.strictEqual(FM1LINK.selectOutput('out-a'), true, 'explicit FM-1 output selection succeeds');
    assert.strictEqual(FM1LINK.selectOutput('out-b'), true, 'other outputs can be selected explicitly');
    assert.strictEqual(FM1LINK.noteOn(1, 60, 100, true), 0, 'FM-1-only test note refuses a non-FM-1 selected output');
    assert.strictEqual(FM1LINK.selectOutput('out-a'), true, 'select FM-1 output for test note');

    // Web MIDI delivers Uint8Array data; MIDI-learn must accept it through the real input callback.
    FM1LINK.learn('k1');
    inputA.onmidimessage({ data: new Uint8Array([0xb0, 74, 65]) });
    assert.strictEqual(FM1LINK.state.cfg.learned[0].name, 'k1', 'learned control should be stored');
    inputA.onmidimessage({ data: new Uint8Array([0x90, 60, 100]) });
    assert(FM1LINK.state.log.some(line => line.includes('FM-1 &lt;sv')), 'monitor log must not reintroduce raw port markup');

    assert.strictEqual(FM1LINK.noteOn(1, 60, 100, true), 1, 'test note should target one FM-1 output');
    assert.deepStrictEqual(sent, [['fm1', [0x90, 60, 100]]], 'test note must not reach unrelated MIDI outputs');

    // A device appearing after permission grant must be visible after statechange.
    const inputB = { id: 'in-b', name: '<b>Second Input</b>', state: 'connected', onmidimessage: null };
    inputs.set('in-b', inputB);
    const bleOut = { id: 'out-c', name: 'FM-1 BLE MIDI', state: 'connected', send: bytes => sent.push(['ble', Array.from(bytes)]) };
    outputs.set('out-c', bleOut);
    access.onstatechange({});
    assert.strictEqual(FM1LINK.state.ports.length, 2, 'input list refreshes on statechange');
    assert.strictEqual(FM1LINK.state.ports[1].name, '&lt;b&gt;Second Input&lt;/b&gt;', 'new input names are escaped');
    assert.strictEqual(FM1LINK.state.outs.length, 3, 'output list refreshes on statechange');
    assert.strictEqual(FM1LINK.state.outs[2].fm1, true, 'new FM-1 BLE output is classified');
    assert.strictEqual(inputB.onmidimessage, null, 'a second simultaneous input is not attached automatically');
    assert.strictEqual(FM1LINK.selectInput('in-b'), true, 'switching input is explicit');
    assert.deepStrictEqual(lostInputs, ['in-a'], 'switching selected input notifies UI to release held notes');
    assert.strictEqual(inputA.onmidimessage, null, 'previous input is detached when selection changes');
    assert.strictEqual(inputLostCount, 1, 'input-loss callback fires when the selected input changes');
    assert.strictEqual(typeof inputB.onmidimessage, 'function', 'only newly selected input is attached');
    assert.strictEqual(FM1LINK.selectOutput('out-c'), true, 'BLE output can be selected explicitly');
    sent.length = 0;
    assert.strictEqual(FM1LINK.noteOn(1, 62, 90, true), 1, 'FM-1-only note is sent to selected BLE port');
    assert.deepStrictEqual(sent, [['ble', [0x90, 62, 90]]], 'selected BLE receives one note, not USB and BLE duplicates');
    FM1LINK.selectOutput('out-a');
    assert.strictEqual(FM1LINK.noteOff(1, 62, true, 'out-c'), 1, 'Note Off remains pinned to the original output after selection changes');
    assert.deepStrictEqual(sent[1], ['ble', [0x80, 62, 0]], 'Note Off is delivered to the same BLE port as Note On');
    const selectedInputId = FM1LINK.state.cfg.inputId;
    inputs.delete('in-b'); access.onstatechange({});
    assert.strictEqual(inputB.onmidimessage, null, 'disconnected selected input is detached');
    assert.strictEqual(FM1LINK.state.cfg.inputId, selectedInputId, 'selection is retained for reconnect without silently switching to USB');
    assert.strictEqual(inputLostCount, 2, 'input-loss callback fires when the selected input disconnects');
    bleOut.state = 'disconnected'; access.onstatechange({});
    assert.strictEqual(outputReadyCount, 0, 'output-ready callback does not fire while selected output is disconnected');
    bleOut.state = 'connected'; access.onstatechange({});
    assert.strictEqual(outputReadyCount, 1, 'output-ready callback fires when the selected output reconnects');
    assert.deepStrictEqual(lostInputs, ['in-a', 'in-b'], 'disconnecting selected input notifies UI to release held notes');
    FM1LINK.selectOutput('out-c'); bleOut.state = 'disconnected'; access.onstatechange({});
    bleOut.state = 'connected'; access.onstatechange({});
    assert(readyOutputs.includes('out-c'), 'selected output reconnect notifies UI to clear stuck notes/LEDs');

    console.log('FM1LINK integration tests passed');
  } finally {
    if (priorNavigator) Object.defineProperty(global, 'navigator', priorNavigator);
    else delete global.navigator;
  }
})().catch(error => {
  console.error(error);
  process.exitCode = 1;
});
