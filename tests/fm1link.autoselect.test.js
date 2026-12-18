const assert = require('node:assert/strict');
async function run(ports, expected) {
  delete require.cache[require.resolve('../web/fm1link.js')];
  const FM1LINK = require('../web/fm1link.js');
  const inputs = new Map(ports.inputs.map(p => [p.id, p]));
  const outputs = new Map(ports.outputs.map(p => [p.id, p]));
  const access = { inputs, outputs, onstatechange: null };
  const old = Object.getOwnPropertyDescriptor(global, 'navigator');
  Object.defineProperty(global, 'navigator', { configurable: true, value: { userAgent: 'Desktop Chrome', requestMIDIAccess: async () => access } });
  try {
    const result = await FM1LINK.connect();
    assert.equal(result.ok, true);
    assert.equal(result.autoSelected, expected);
    if (expected) {
      assert.equal(FM1LINK.state.cfg.inputId, ports.inputs[0].id);
      assert.equal(FM1LINK.state.cfg.outputId, ports.outputs[0].id);
      assert.equal(typeof ports.inputs[0].onmidimessage, 'function');
    } else {
      assert.equal(FM1LINK.state.cfg.inputId || '', '');
      assert.equal(FM1LINK.state.cfg.outputId || '', '');
      assert.equal(ports.inputs[0].onmidimessage, null);
    }
  } finally { if (old) Object.defineProperty(global, 'navigator', old); else delete global.navigator; }
}
(async () => {
  const make = (id,name,manufacturer='JieLi') => ({id,name,manufacturer,state:'connected',onmidimessage:null,send(){}});
  await run({inputs:[make('usb-in','M-VAVE FM-1 MIDI')],outputs:[make('usb-out','M-VAVE FM-1 MIDI')]},true);
  await run({inputs:[make('usb-in','M-VAVE FM-1 USB'),make('ble-in','M-VAVE FM-1 BLE')],outputs:[make('usb-out','M-VAVE FM-1 USB'),make('ble-out','M-VAVE FM-1 BLE')]},false);
  await run({inputs:[make('usb-in','M-VAVE FM-1 USB')],outputs:[make('ble-out','M-VAVE FM-1 BLE')]},false);
  console.log('FM1LINK auto-select tests passed');
})().catch(e=>{console.error(e);process.exitCode=1;});
