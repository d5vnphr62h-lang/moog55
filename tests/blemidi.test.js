const B = require('../web/blemidi.js'), assert = require('assert'); let pass = 0; const t = (n, f) => { f(); pass++; console.log('ok  -', n); };
t('FM-1 V16 capture 2026-12-20: Note On ch1 note 65 vel 90', () => {
  assert.deepStrictEqual(B.parse([0x82, 0xDC, 0x90, 0x41, 0x5A]), [{ ts: 348, bytes: [0x90, 65, 90] }]);
});
t('FM-1 V16 capture: Note Off ch1 note 65 vel 100; timestamp difference 2870 ms matches the 2879 ms log within 10 ms', () => {
  const a = B.parse([0x82, 0xDC, 0x90, 0x41, 0x5A])[0], b = B.parse([0x99, 0x92, 0x80, 0x41, 0x64])[0];
  assert.deepStrictEqual(b, { ts: 3218, bytes: [0x80, 65, 100] });
  assert.strictEqual(((b.ts - a.ts) % 8192 + 8192) % 8192, 2870); assert(Math.abs(2870 - 2879) < 10);
});
t('two messages in one packet, each with its own timestamp byte', () => {
  assert.deepStrictEqual(B.parse([0x80, 0x81, 0x90, 60, 100, 0x82, 0x80, 60, 0]), [{ ts: 1, bytes: [0x90, 60, 100] }, { ts: 2, bytes: [0x80, 60, 0] }]);
});
t('running status: second note shares the status byte', () => {
  assert.deepStrictEqual(B.parse([0x80, 0x81, 0x90, 60, 100, 0x82, 62, 100]).map(m => m.bytes), [[0x90, 60, 100], [0x90, 62, 100]]);
});
t('control change and program change lengths', () => {
  assert.deepStrictEqual(B.parse([0x80, 0x81, 0xB0, 7, 100, 0x82, 0xC0, 5]).map(m => m.bytes), [[0xB0, 7, 100], [0xC0, 5]]);
});
t('truncated or garbage packets never throw and yield nothing', () => {
  for (const p of [[], [0x80], [0x00, 0x90, 60, 100], [0x80, 0x81, 0x90, 60], null]) assert.deepStrictEqual(B.parse(p), []);
});
t('sysex inside one packet is returned whole', () => {
  assert.deepStrictEqual(B.parse([0x80, 0x81, 0xF0, 1, 2, 0x82, 0xF7])[0].bytes, [0xF0, 1, 2, 0xF7]);
});
t('encode then parse round-trips', () => {
  const pkt = B.encode([[0x90, 65, 90], [0x80, 65, 0]], 3218); assert.strictEqual(pkt[0], 0x99);
  assert.deepStrictEqual(B.parse(pkt).map(m => m.bytes), [[0x90, 65, 90], [0x80, 65, 0]]);
});
t('connectWebBluetooth rejects cleanly without navigator.bluetooth (iOS Safari case)', async () => {
  await B.connectWebBluetooth(() => {}, {}).then(() => assert.fail('should reject'), e => assert.strictEqual(e.message, 'no-web-bluetooth'));
});
console.log(pass + ' tests passed');
