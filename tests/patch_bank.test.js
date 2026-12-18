const assert = require('assert');
const fs = require('fs');
const path = require('path');
const Bank = require('../web/patch-bank.js');
const patches = fs.readdirSync(path.join(__dirname, '..', 'patches'))
  .filter(f => f.endsWith('.json')).sort()
  .map(f => JSON.parse(fs.readFileSync(path.join(__dirname, '..', 'patches', f), 'utf8')));
const data = new Map();
const storage = {
  getItem(key) { return data.has(key) ? data.get(key) : null; },
  setItem(key, value) { data.set(key, String(value)); }
};
const bank = Bank.create(patches, storage, p => !!p && typeof p.id === 'string');
let passed = 0;
function test(name, fn) { fn(); passed++; console.log('ok  -', name); }

test('bank has 12 factory patches, four user slots and a separate INIT workbuffer', () => {
  assert.strictEqual(bank.factoryCount, 12);
  assert.strictEqual(bank.userSlotCount, 4);
  assert.strictEqual(bank.count, 17);
  assert.strictEqual(bank.initIndex, 16);
  assert.strictEqual(bank.getEntry(bank.initIndex).kind, 'init');
  assert.strictEqual(bank.getEntry(0).kind, 'factory');
  assert.notStrictEqual(bank.getEntry(0).patch.id, 'init');
});

test('user slots begin empty and are initialized from a separate INIT copy', () => {
  for (let slot = 1; slot <= 4; slot++) {
    const entry = bank.getEntry(11 + slot);
    assert.strictEqual(entry.kind, 'user');
    assert.strictEqual(entry.slot, slot);
    assert.strictEqual(entry.empty, true);
    assert.strictEqual(entry.patch.id, 'user-slot-' + slot);
    assert.strictEqual(entry.patch.name, 'USER ' + slot + ' EMPTY');
  }
  assert.strictEqual(bank.getEntry(bank.initIndex).patch.name, 'M55 INIT');
});

test('saving a factory patch copies it to the first free user slot without changing factory data', () => {
  const factory = bank.getEntry(0).patch;
  const originalName = factory.name;
  const result = bank.save(0, factory);
  assert.strictEqual(result.ok, true);
  assert.strictEqual(result.slot, 1);
  assert.strictEqual(result.patch.id, 'user-slot-1');
  assert.strictEqual(bank.getEntry(0).patch.name, originalName);
  assert.strictEqual(bank.getEntry(12).patch.name, originalName);
});

test('saving while a user slot is selected overwrites only that slot', () => {
  const p = bank.getEntry(13).patch;
  p.name = 'MY USER PATCH';
  const result = bank.save(13, p);
  assert.strictEqual(result.ok, true);
  assert.strictEqual(result.slot, 2);
  assert.strictEqual(bank.getEntry(13).patch.name, 'MY USER PATCH');
  assert.strictEqual(bank.getEntry(12).patch.name, patches[0].name);
});

test('full user bank refuses to overwrite factory or existing user patches', () => {
  for (let slot = 3; slot <= 4; slot++) {
    const p = bank.getEntry(11 + slot).patch;
    p.name = 'USER ' + slot + ' FILLED';
    assert.strictEqual(bank.save(11 + slot, p).ok, true);
  }
  const before = bank.getEntry(0).patch.name;
  const result = bank.save(bank.initIndex, bank.getEntry(bank.initIndex).patch);
  assert.deepStrictEqual(result, { ok: false, reason: 'full' });
  assert.strictEqual(bank.getEntry(0).patch.name, before);
});

test('corrupt saved user data is not silently treated as an empty slot', () => {
  data.set('m55.user.slot.1', '{broken');
  const corruptBank = Bank.create(patches, storage, p => !!p && typeof p.id === 'string');
  assert.strictEqual(corruptBank.getEntry(12).corrupt, true);
  assert.deepStrictEqual(corruptBank.save(12, patches[0]), { ok: false, reason: 'corrupt', slot: 1 });
});

console.log(passed + ' patch bank tests passed');
