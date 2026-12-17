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
t('MASTER 14-bit CC7/CC39, pitch bend, other channel notes', () => {
  const st = {}; L.decode([0xb0, 7, 127], cfg(), st); const m = L.decode([0xb0, 39, 127], cfg(), st); assert(Math.abs(m.value - 1) < 1e-9);
  assert.strictEqual(L.decode([0xe0, 0, 64], cfg(), {}).value, 0); assert.strictEqual(L.decode([0x90, 60, 90], cfg(), {}).type, 'note');
});
console.log(`\n${pass} tests passed`);
