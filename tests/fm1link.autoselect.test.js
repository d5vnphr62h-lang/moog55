// First-use input auto-selection and platform detection (follow-up to PR #38 review).
const assert = require('assert');
const priorStorage = Object.getOwnPropertyDescriptor(global, 'localStorage');
Object.defineProperty(global, 'localStorage', { configurable: true, value: { getItem: () => JSON.stringify({ inputId: 42, inputChosen: 'false' }), setItem: () => {} } });
const FM1LINK = require('../web/fm1link.js');
if (priorStorage) Object.defineProperty(global, 'localStorage', priorStorage); else delete global.localStorage;
const mkPort = (id, name, state) => ({ id, name, state: state || 'connected', onmidimessage: null, send() {} });
const mkAccess = (ins, outs) => ({ inputs: new Map(ins.map(p => [p.id, p])), outputs: new Map((outs || []).map(p => [p.id, p])), onstatechange: null });
let n = 0; const ok = (name) => { n++; console.log('ok  -', name); };
assert.strictEqual(FM1LINK.state.cfg.inputChosen, false, 'invalid persisted inputChosen string is normalized to boolean false');
assert.strictEqual(FM1LINK.state.cfg.inputId, '', 'non-string persisted inputId is normalized to empty');
ok('persisted inputChosen and inputId are type-validated');

// Backward compatibility: older builds stored inputId:'' when the user explicitly chose "none".
const migration = require('child_process').spawnSync(process.execPath, ['-e', `
  const assert = require('assert');
  Object.defineProperty(global, 'localStorage', { configurable: true, value: { getItem: () => JSON.stringify({ inputId: '' }), setItem: () => {} } });
  const FM = require('../web/fm1link.js');
  const port = { id: 'legacy-fm1', name: 'FM-1 USB', state: 'connected', onmidimessage: null };
  Object.defineProperty(global, 'navigator', { configurable: true, value: {
    userAgent: 'test', requestMIDIAccess: async () => ({ inputs: new Map([[port.id, port]]), outputs: new Map(), onstatechange: null })
  }});
  FM.connect().then(() => {
    assert.strictEqual(FM.state.cfg.inputChosen, true);
    assert.strictEqual(FM.state.cfg.inputId, '');
    assert.strictEqual(port.onmidimessage, null, 'legacy explicit none must not be auto-selected');
  }).catch(e => { console.error(e); process.exitCode = 1; });
`], { encoding: 'utf8' });
assert.strictEqual(migration.status, 0, migration.stderr || migration.stdout);
ok('legacy saved explicit-none choice survives first-use auto-selection migration');
const reset = () => { FM1LINK.state.cfg.inputId = ''; delete FM1LINK.state.cfg.inputChosen; FM1LINK.state.access = null; FM1LINK.state.boundInput = null; FM1LINK.state.boundHandler = null; };
const withNav = async (acc, f) => {
  const prior = Object.getOwnPropertyDescriptor(global, 'navigator');
  Object.defineProperty(global, 'navigator', { configurable: true, value: { userAgent: 'x', maxTouchPoints: 0, requestMIDIAccess: async () => acc } });
  try { await f(); } finally { if (prior) Object.defineProperty(global, 'navigator', prior); else delete global.navigator; }
};
(async () => {
  // 1. exactly one FM-1 input and no earlier choice -> selected and bound
  reset(); let fm1 = mkPort('a', 'FM-1 USB'), other = mkPort('b', 'IAC Bus 1'), acc = mkAccess([fm1, other]);
  await withNav(acc, async () => { await FM1LINK.connect(); });
  assert.strictEqual(FM1LINK.state.cfg.inputId, 'a'); assert.strictEqual(typeof fm1.onmidimessage, 'function'); assert.strictEqual(other.onmidimessage, null, 'a non-FM-1 port is never auto-bound'); ok('exactly one FM-1 input is chosen on first use');
  const later = mkPort('c', 'FM-1 Bluetooth'); acc.inputs.set(later.id, later); acc.onstatechange();
  assert.strictEqual(FM1LINK.state.cfg.inputId, 'a', 'later port discovery must not replace the first selection');
  assert.strictEqual(typeof fm1.onmidimessage, 'function', 'the original input remains bound');
  assert.strictEqual(later.onmidimessage, null, 'the second input is not bound'); ok('a later second FM-1 input does not replace or duplicate the selected input');
  // 2. two FM-1 inputs (USB + BLE) -> no guess
  reset(); const usb = mkPort('u', 'FM-1 USB'), ble = mkPort('l', 'FM-1 Bluetooth'); acc = mkAccess([usb, ble]);
  await withNav(acc, async () => { await FM1LINK.connect(); });
  assert.strictEqual(FM1LINK.state.cfg.inputId, ''); assert.strictEqual(usb.onmidimessage, null); assert.strictEqual(ble.onmidimessage, null); ok('two FM-1 inputs: nothing is chosen for the user');
  // 3. a deliberate "none" is never overridden
  reset(); fm1 = mkPort('a', 'FM-1 USB'); acc = mkAccess([fm1]);
  await withNav(acc, async () => { await FM1LINK.connect(); FM1LINK.selectInput(''); acc.onstatechange(); });
  assert.strictEqual(FM1LINK.state.cfg.inputId, ''); assert.strictEqual(fm1.onmidimessage, null); ok('after a deliberate "none" no auto-selection happens again');
  // 4. an existing choice is kept; a disconnected FM-1 input is not auto-chosen
  reset(); const off = mkPort('z', 'FM-1 USB', 'disconnected'); acc = mkAccess([off]);
  await withNav(acc, async () => { await FM1LINK.connect(); }); assert.strictEqual(FM1LINK.state.cfg.inputId, ''); ok('a disconnected FM-1 input is not chosen');
  // 5. an auto-selected input disconnects without failing over to another FM-1 input;
  //    the same device ID can reconnect, and only the selected input emits events.
  reset();
  let primary = mkPort('auto-usb', 'FM-1 USB');
  const standby = mkPort('standby-ble', 'FM-1 Bluetooth');
  acc = mkAccess([primary]);
  let disconnects = 0, received = 0;
  FM1LINK.state.onDisconnect = () => { disconnects++; };
  FM1LINK.state.onEvent = ev => { if (ev && ev.type === 'note') received++; };
  await withNav(acc, async () => {
    await FM1LINK.connect();
    assert.strictEqual(FM1LINK.state.cfg.inputId, 'auto-usb');
    acc.inputs.set(standby.id, standby);
    acc.onstatechange();
    assert.strictEqual(typeof primary.onmidimessage, 'function');
    assert.strictEqual(standby.onmidimessage, null, 'second input must remain unbound');
    primary.onmidimessage({ data: new Uint8Array([0x90, 60, 100]) });
    assert.strictEqual(received, 1, 'one selected input produces one event');

    acc.inputs.delete(primary.id);
    acc.onstatechange();
    assert.strictEqual(primary.onmidimessage, null, 'disconnected input is detached');
    assert.strictEqual(standby.onmidimessage, null, 'disconnect must not silently fail over to BLE');
    assert.strictEqual(FM1LINK.state.cfg.inputId, 'auto-usb', 'selected ID is retained across disconnect');
    assert.strictEqual(disconnects, 1, 'disconnect callback is invoked to release input-owned notes');

    primary = mkPort('auto-usb', 'FM-1 USB');
    acc.inputs.set(primary.id, primary);
    acc.onstatechange();
    assert.strictEqual(typeof primary.onmidimessage, 'function', 'same selected ID rebinds on reconnect');
    assert.strictEqual(standby.onmidimessage, null, 'reconnect does not bind the standby input');
    primary.onmidimessage({ data: new Uint8Array([0x90, 61, 100]) });
    assert.strictEqual(received, 2, 'reconnected selected input is handled once');

    assert.strictEqual(FM1LINK.selectInput('standby-ble'), true, 'switching to standby requires explicit user selection');
    assert.strictEqual(primary.onmidimessage, null, 'previous input is detached after explicit switch');
    assert.strictEqual(typeof standby.onmidimessage, 'function', 'explicitly selected standby is bound');
    standby.onmidimessage({ data: new Uint8Array([0x90, 62, 100]) });
    assert.strictEqual(received, 3, 'explicitly selected input is handled once');
  });
  ok('auto-selected input disconnect/reconnect: no failover, stable ID, single-source event delivery');

  // 6. platform detection
  const P = FM1LINK.platformInfo;
  assert.deepStrictEqual(['chrome-ios', 'firefox-ios', 'edge-ios', 'safari-ios'].map(b => P({ 'chrome-ios': 'Mozilla/5.0 (iPhone) CriOS/130', 'firefox-ios': 'Mozilla/5.0 (iPhone) FxiOS/130', 'edge-ios': 'Mozilla/5.0 (iPhone) EdgiOS/130', 'safari-ios': 'Mozilla/5.0 (iPhone) Version/18 Mobile Safari/604.1' }[b], 5).browser), ['chrome-ios', 'firefox-ios', 'edge-ios', 'safari-ios']);
  assert.strictEqual(P('Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) Version/18 Safari/605', 5).os, 'ios', 'iPadOS with desktop UA'); assert.strictEqual(P('Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) Version/18 Safari/605', 0).os, 'desktop');
  assert.deepStrictEqual([P('Mozilla/5.0 (Linux; Android 14) Chrome/130 Mobile').browser, P('Mozilla/5.0 (Linux; Android 14) Chrome/130 Mobile').engine], ['chrome-android', 'unknown']);
  assert.strictEqual(P('Mozilla/5.0 (iPhone) Gecko/160').engine, 'unknown', 'engine must not be inferred from an iOS user agent'); ok('platformInfo identifies platform/browser family without asserting the browser engine');
  // 6. connect() without Web MIDI reports the platform
  for (const [ua, tp, reason, browser] of [['Mozilla/5.0 (iPhone) CriOS/130', 5, 'ios', 'chrome-ios'], ['Mozilla/5.0 (Macintosh) Version/18 Safari/605', 5, 'ios', 'safari-ios'], ['Mozilla/5.0 (X11; Linux) Firefox/130', 0, 'nomidi', 'firefox']]) {
    const prior = Object.getOwnPropertyDescriptor(global, 'navigator'); Object.defineProperty(global, 'navigator', { configurable: true, value: { userAgent: ua, maxTouchPoints: tp } });
    reset(); const r = await FM1LINK.connect(); if (prior) Object.defineProperty(global, 'navigator', prior); else delete global.navigator;
    assert.deepStrictEqual([r.ok, r.reason, r.platform.browser], [false, reason, browser]);
  }
  ok('connect() without Web MIDI: ios for every iOS browser incl. iPadOS, nomidi elsewhere');
  console.log(`\n${n} tests passed`);
})().catch(e => { console.error(e); process.exit(1); });
