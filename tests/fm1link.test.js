// Decoder of the FM-1 hardware messages (map from RemoteFM1 notes; NOT verified on hardware)
const L = require('../web/fm1link.js'), assert = require('assert'); let pass = 0; const t = (n, f) => { f(); pass++; console.log('ok  -', n); };
const cfg = () => ({ encoders: ['select', 'algorithm', 'presets', 'k1', 'k2', 'k3', 'k4'], mode: 'abs', keyBase: 53 });
t('keys: channel 16, note 53 = key 0 (F3), 79 = key 26; 80 rejected', () => {
  assert.deepStrictEqual(L.decode([0x9f, 53, 100], cfg(), {}), { type: 'key', on: true, note: 53, vel: 100, k: 0 });
  assert.strictEqual(L.decode([0x8f, 79, 0], cfg(), {}).on, false); assert.strictEqual(L.decode([0x9f, 80, 100], cfg(), {}).type, 'unknown');
  assert.strictEqual(L.decode([0x9f, 60, 0], cfg(), {}).on, false, 'velocity 0 = off');
});
t('all 27 FM-1 notes decode Note On and Note Off on channel 16', () => {
  for (let note = 53; note <= 79; note++) {
    const key = note - 53;
    const on = L.decode([0x9f, note, 100], cfg(), {});
    assert.deepStrictEqual(on, { type: 'key', on: true, note, vel: 100, k: key });
    const off = L.decode([0x8f, note, 0], cfg(), {});
    assert.strictEqual(off.type, 'key', `Note Off ${note} was not decoded as a key`);
    assert.strictEqual(off.on, false, `Note Off ${note} remained on`);
    assert.strictEqual(off.k, key, `Note Off ${note} selected the wrong key`);
  }
});
t('buttons: channel 15, all 14 ids', () => { L.BUTTONS.forEach((n, i) => assert.strictEqual(L.decode([0x9e, i, 127], cfg(), {}).name, n)); assert.strictEqual(L.decode([0x9e, 14, 127], cfg(), {}).type, 'unknown'); });
t('encoders absolute: first value = no delta, then differences; relative: two\'s complement', () => {
  const st = {}; assert.strictEqual(L.decode([0xbf, 19, 60], cfg(), st).delta, 0); assert.strictEqual(L.decode([0xbf, 19, 63], cfg(), st).delta, 3);
  assert.strictEqual(L.decode([0xbf, 19, 61], cfg(), st).delta, -2); assert.strictEqual(L.decode([0xbf, 19, 61], cfg(), st).name, 'k1');
  const c = cfg(); c.mode = 'rel'; assert.strictEqual(L.decode([0xbf, 16, 2], c, {}).delta, 2); assert.strictEqual(L.decode([0xbf, 16, 126], c, {}).delta, -2);
});
t('encoders RemoteFM1 rel64: value 64+d, e=0..6, default config', () => {
  const c = cfg(); c.mode = 'rel64';
  assert.strictEqual(L.decode([0xbe, 16, 65], c, {}).delta, 1); assert.strictEqual(L.decode([0xbe, 18, 60], c, {}).delta, -4);
  assert.strictEqual(L.decode([0xbe, 18, 60], c, {}).name, 'presets'); assert.strictEqual(L.decode([0xbe, 17, 64 + 63], c, {}).name, 'algorithm');
});
t('MIDI learn: cc -> encoder (abs), note -> button, learned entry wins over the RemoteFM1 map, relearn replaces', () => {
  const c = cfg(); assert.strictEqual(L.learnFrom([0xb0, 74, 10], 'k1').name, 'k1'); assert.strictEqual(L.learnFrom([0x80, 60, 0], 'ARP'), null, 'note off is not learnable');
  assert.strictEqual(L.learnFrom([0xf8], 'k1'), null); assert.strictEqual(L.learnFrom([0xb0, 1, 5], 'nope'), null);
  L.addLearned(c, L.learnFrom([0xb0, 74, 10], 'k1')); L.addLearned(c, L.learnFrom([0x90, 36, 100], 'ARP'));
  const st = {}; assert.strictEqual(L.decode([0xb0, 74, 60], c, st).delta, 0); const e = L.decode([0xb0, 74, 63], c, st);
  assert.deepStrictEqual([e.type, e.name, e.delta, e.learned], ['enc', 'k1', 3, true]);
  assert.deepStrictEqual(L.decode([0x90, 36, 100], c, st), { type: 'btn', name: 'ARP', on: true, learned: true }); assert.strictEqual(L.decode([0x80, 36, 0], c, st).on, false);
  L.addLearned(c, L.learnFrom([0xb0, 71, 0], 'k1')); assert.strictEqual(c.learned.filter(m => m.name === 'k1').length, 1, 'one entry per control'); assert.strictEqual(L.decode([0xb0, 74, 5], c, {}).type, 'other', 'old number no longer mapped');
  const k = cfg(); L.addLearned(k, { src: 'cc', ch: 16, num: 17, name: 'k2', mode: 'rel64' }); assert.strictEqual(L.decode([0xbf, 17, 66], k, {}).name, 'k2', 'learned wins on a channel that normally carries other messages');
});
const mkPort = (id, name, extra) => Object.assign({ id, name, state: 'connected', sent: [], send(b) { this.sent.push(Array.from(b)); } }, extra);
const mkAccess = (ins, outs) => ({ inputs: new Map(ins.map(p => [p.id, p])), outputs: new Map(outs.map(p => [p.id, p])), onstatechange: null });
const mkNav = (access, ua) => ({ userAgent: ua || 'Mozilla/5.0 (Linux; Android 14) Chrome/130', maxTouchPoints: 5, requestMIDIAccess: async () => access });
const run = async (f) => f();
let asyncTests = [];
const ta = (n, f) => asyncTests.push([n, f]);
t('MIDI output bytes; no port selected = nothing sent (no silent broadcast)', () => {
  assert.deepStrictEqual(L.bytesFor('on', 1, 60, 100), [0x90, 60, 100]); assert.deepStrictEqual(L.bytesFor('cc', 16, 7, 127), [0xbf, 7, 127]); assert.deepStrictEqual(L.bytesFor('pc', 3, 5), [0xc2, 5]);
  const S = L.state; S.outs = []; S.outSel = null; assert.strictEqual(L.send([0x90, 60, 100]), 0);
  const a = mkPort('a', 'FM-1'), b = mkPort('b', 'IAC Bus 1'); S.outs = [{ id: 'a', name: 'FM-1', fm1: true, state: 'connected', port: a }, { id: 'b', name: 'IAC', fm1: false, state: 'connected', port: b }];
  assert.strictEqual(L.send([0xb0, 7, 9]), 0, 'nothing selected -> 0 ports'); assert.deepStrictEqual([a.sent, b.sent], [[], []]);
  assert.strictEqual(L.selectOut('zzz'), false); assert.strictEqual(L.selectOut('a'), true); assert.strictEqual(L.send([0xb0, 7, 9]), 1); assert.deepStrictEqual([a.sent.length, b.sent.length], [1, 0]);
  assert.strictEqual(L.sendAll([0xb0, 7, 1]), 2, 'broadcast only through the explicit sendAll');
  S.outs = []; S.outSel = null;
});
t('TEST-NOTE: only the selected FM-1 output; refuses a non-FM-1 selection and no selection', () => {
  const S = L.state, a = mkPort('a', 'FM-1'), b = mkPort('b', 'IAC Bus 1'); S.outs = [{ id: 'a', name: 'FM-1', fm1: true, state: 'connected', port: a }, { id: 'b', name: 'IAC Bus 1', fm1: false, state: 'connected', port: b }];
  S.outSel = null; assert.strictEqual(L.testNote(), 0); S.outSel = 'b'; assert.strictEqual(L.testNote(), 0); assert.deepStrictEqual([a.sent, b.sent], [[], []]);
  S.outSel = 'a'; assert.strictEqual(L.testNote(), 1); assert.deepStrictEqual(a.sent[0], [0x90, 60, 100]); assert.strictEqual(b.sent.length, 0); S.outs = []; S.outSel = null;
});
t('learn(): only names from the whitelist; HTML in a target is rejected; esc() neutralises markup in names and log lines', () => {
  const S = L.state; assert.strictEqual(L.learn('<img src=x onerror=alert(1)>'), false); assert.strictEqual(S.learnTarget, null);
  assert.strictEqual(L.learn('K1'), false, 'unknown case'); assert.strictEqual(L.learn('k1'), true); assert.strictEqual(S.learnTarget, 'k1'); assert.strictEqual(L.learn('ARP'), true); L.learn(null); assert.strictEqual(S.learnTarget, null);
  const bad = '<img src=x onerror=alert(1)>"\'`&'; const e = L.esc(bad); assert(!/[<>"'`]/.test(e.replace(/&(amp|lt|gt|quot|#39|#96);/g, '')), e); assert.strictEqual(L.esc(null), '');
});
t('platformInfo: every iOS browser is WebKit-only (Safari, Chrome CriOS, Firefox, Edge, iPadOS desktop UA); Android Chrome and desktop are not', () => {
  const P = (ua, tp) => L.platformInfo(ua, tp);
  assert.deepStrictEqual([P('Mozilla/5.0 (iPhone; CPU iPhone OS 18_0 like Mac OS X) AppleWebKit Version/18 Mobile Safari/604.1').browser, P('Mozilla/5.0 (iPhone) CriOS/130 Mobile Safari').browser, P('Mozilla/5.0 (iPhone) FxiOS/130').browser, P('Mozilla/5.0 (iPhone) EdgiOS/130').browser], ['safari-ios', 'chrome-ios', 'firefox-ios', 'edge-ios']);
  assert.strictEqual(P('Mozilla/5.0 (iPhone) CriOS/130').webkitOnly, true); assert.strictEqual(P('Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit Version/18 Safari/605', 5).os, 'ios', 'iPad with desktop UA');
  assert.strictEqual(P('Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit Version/18 Safari/605', 0).os, 'desktop');
  assert.deepStrictEqual([P('Mozilla/5.0 (Linux; Android 14) Chrome/130 Mobile').browser, P('Mozilla/5.0 (Windows NT 10.0) Chrome/130 Safari/537').browser], ['chrome-android', 'chrome']); assert.strictEqual(P('Mozilla/5.0 (Linux; Android 14) Chrome/130').webkitOnly, false);
});
ta('connect(): no Web MIDI -> reason ios (Chrome on iOS too) or nomidi; permission denied -> denied', async () => {
  let r = await L.connect({ userAgent: 'Mozilla/5.0 (iPhone) CriOS/130 Mobile Safari', maxTouchPoints: 5 }); assert.deepStrictEqual([r.ok, r.reason, r.platform.browser], [false, 'ios', 'chrome-ios']);
  r = await L.connect({ userAgent: 'Mozilla/5.0 (X11; Linux) Firefox/130', maxTouchPoints: 0 }); assert.deepStrictEqual([r.ok, r.reason], [false, 'nomidi']);
  r = await L.connect({ userAgent: 'x', requestMIDIAccess: async () => { const e = new Error('no'); e.name = 'SecurityError'; throw e; } }); assert.deepStrictEqual([r.ok, r.reason, r.error], [false, 'denied', 'SecurityError']);
});
ta('connect(): USB + BLE ports scanned; FM-1 output auto-selected only when unique; inputs deliver events; statechange rescans and keeps/clears the selection', async () => {
  const usbIn = mkPort('i1', 'FM-1 USB'), bleIn = mkPort('i2', 'FM-1 Bluetooth'), usbOut = mkPort('o1', 'FM-1 USB'), other = mkPort('o2', 'IAC Driver Bus 1');
  const acc = mkAccess([usbIn, bleIn], [usbOut, other]); const S = L.state; S.outSel = null; S.last = {}; const evs = []; S.onEvent = (ev) => evs.push(ev);
  const r = await L.connect(mkNav(acc)); assert.strictEqual(r.ok, true); assert.deepStrictEqual(S.ports.map(p => p.fm1), [true, true]); assert.strictEqual(S.outSel, 'o1', 'the only FM-1 output is chosen, the IAC bus is not');
  usbIn.onmidimessage({ data: [0x9f, 60, 100] }); assert.deepStrictEqual(evs.map(e => [e.type, e.k]), [['key', 7]]);
  assert.strictEqual(L.testNote(), 1); assert.deepStrictEqual([usbOut.sent.length, other.sent.length], [1, 0]);
  /* a second FM-1 output (BLE) appears: ambiguous -> selection kept if still valid; after the chosen one disappears, selection is cleared (no guessing) */
  const bleOut = mkPort('o3', 'FM-1 Bluetooth'); acc.outputs.set('o3', bleOut); acc.onstatechange(); assert.strictEqual(S.outSel, 'o1');
  const extra = mkPort('o4', 'FM-1 Extra'); acc.outputs.set('o4', extra); acc.outputs.delete('o1'); acc.onstatechange(); assert.strictEqual(S.outSel, null, 'selected port gone and two FM-1 candidates (o3, o4): no auto choice'); assert.strictEqual(L.testNote(), 0);
  acc.outputs.delete('o2'); acc.outputs.delete('o4'); acc.onstatechange(); assert.strictEqual(S.outSel, 'o3', 'exactly one FM-1 output left');
  bleOut.state = 'disconnected'; acc.onstatechange(); assert.strictEqual(L.send([0x90, 60, 1]), 0, 'disconnected port is not written'); assert.strictEqual(bleOut.sent.length, 0);
  S.onEvent = () => {};
});
ta('USB and BLE connected at once: the same message from another port within the dedupe window is delivered once; a repeat from the SAME port is not dropped', async () => {
  const S = L.state, usbIn = mkPort('i1', 'FM-1 USB'), bleIn = mkPort('i2', 'FM-1 Bluetooth'); await L.connect(mkNav(mkAccess([usbIn, bleIn], []))); S.last = {}; const evs = []; S.onEvent = (ev) => evs.push(ev); const d0 = S.dup || 0;
  usbIn.onmidimessage({ data: [0x9f, 61, 100] }); bleIn.onmidimessage({ data: [0x9f, 61, 100] }); assert.strictEqual(evs.length, 1); assert.strictEqual(S.dup - d0, 1);
  usbIn.onmidimessage({ data: [0x9f, 61, 100] }); assert.strictEqual(evs.length, 2, 'same port twice is two real events'); S.onEvent = () => {};
});
t('MASTER 14-bit CC7/CC39, pitch bend, other channel notes', () => {
  const st = {}; L.decode([0xb0, 7, 127], cfg(), st); const m = L.decode([0xb0, 39, 127], cfg(), st); assert(Math.abs(m.value - 1) < 1e-9);
  assert.strictEqual(L.decode([0xe0, 0, 64], cfg(), {}).value, 0); assert.strictEqual(L.decode([0x90, 60, 90], cfg(), {}).type, 'note');
});
(async () => { for (const [n, f] of asyncTests) { await f(); pass++; console.log('ok  -', n); } console.log(`\n${pass} tests passed`); })().catch(e => { console.error(e); process.exit(1); });
