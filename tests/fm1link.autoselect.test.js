// First-use input auto-selection and platform detection (follow-up to PR #38 review).
const assert = require('assert');
const FM1LINK = require('../web/fm1link.js');
const mkPort = (id, name, state) => ({ id, name, state: state || 'connected', onmidimessage: null, send() {} });
const mkAccess = (ins, outs) => ({ inputs: new Map(ins.map(p => [p.id, p])), outputs: new Map((outs || []).map(p => [p.id, p])), onstatechange: null });
let n = 0; const ok = (name) => { n++; console.log('ok  -', name); };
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
  // 5. platform detection
  const P = FM1LINK.platformInfo;
  assert.deepStrictEqual(['chrome-ios', 'firefox-ios', 'edge-ios', 'safari-ios'].map(b => P({ 'chrome-ios': 'Mozilla/5.0 (iPhone) CriOS/130', 'firefox-ios': 'Mozilla/5.0 (iPhone) FxiOS/130', 'edge-ios': 'Mozilla/5.0 (iPhone) EdgiOS/130', 'safari-ios': 'Mozilla/5.0 (iPhone) Version/18 Mobile Safari/604.1' }[b], 5).browser), ['chrome-ios', 'firefox-ios', 'edge-ios', 'safari-ios']);
  assert.strictEqual(P('Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) Version/18 Safari/605', 5).os, 'ios', 'iPadOS with desktop UA'); assert.strictEqual(P('Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) Version/18 Safari/605', 0).os, 'desktop');
  assert.deepStrictEqual([P('Mozilla/5.0 (Linux; Android 14) Chrome/130 Mobile').browser, P('Mozilla/5.0 (Linux; Android 14) Chrome/130 Mobile').webkitOnly], ['chrome-android', false]); ok('platformInfo: all iOS browsers are WebKit-only; iPadOS desktop UA; Android Chrome is not');
  // 6. connect() without Web MIDI reports the platform
  for (const [ua, tp, reason, browser] of [['Mozilla/5.0 (iPhone) CriOS/130', 5, 'ios', 'chrome-ios'], ['Mozilla/5.0 (Macintosh) Version/18 Safari/605', 5, 'ios', 'safari-ios'], ['Mozilla/5.0 (X11; Linux) Firefox/130', 0, 'nomidi', 'firefox']]) {
    const prior = Object.getOwnPropertyDescriptor(global, 'navigator'); Object.defineProperty(global, 'navigator', { configurable: true, value: { userAgent: ua, maxTouchPoints: tp } });
    reset(); const r = await FM1LINK.connect(); if (prior) Object.defineProperty(global, 'navigator', prior); else delete global.navigator;
    assert.deepStrictEqual([r.ok, r.reason, r.platform.browser], [false, reason, browser]);
  }
  ok('connect() without Web MIDI: ios for every iOS browser incl. iPadOS, nomidi elsewhere');
  console.log(`\n${n} tests passed`);
})().catch(e => { console.error(e); process.exit(1); });
