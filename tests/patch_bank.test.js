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

test('factory and INIT are not save targets; a user slot must be selected explicitly', () => {
  const factory = bank.getEntry(0).patch;
  const originalName = factory.name;
  assert.deepStrictEqual(bank.save(0, factory), { ok: false, reason: 'target' });
  assert.deepStrictEqual(bank.save(bank.initIndex, bank.getEntry(bank.initIndex).patch), { ok: false, reason: 'target' });
  const result = bank.save(12, factory);
  assert.strictEqual(result.ok, true);
  assert.strictEqual(result.slot, 1);
  assert.strictEqual(result.patch.id, 'user-slot-1');
  assert.strictEqual(bank.getEntry(0).patch.name, originalName);
  assert.strictEqual(bank.getEntry(12).patch.name, originalName);
});

test('overwriting an occupied user slot requires explicit confirmation', () => {
  const p = bank.getEntry(13).patch;
  p.name = 'MY USER PATCH';
  const first = bank.save(13, p);
  assert.strictEqual(first.ok, true);
  assert.strictEqual(first.slot, 2);
  const changed = JSON.parse(JSON.stringify(p)); changed.name = 'REPLACEMENT';
  assert.deepStrictEqual(bank.save(13, changed), { ok: false, reason: 'confirm', slot: 2 });
  const result = bank.save(13, changed, { confirmOverwrite: true });
  assert.strictEqual(result.ok, true);
  assert.strictEqual(result.overwrote, true);
  assert.strictEqual(bank.getEntry(13).patch.name, 'REPLACEMENT');
  assert.strictEqual(bank.getEntry(12).patch.name, patches[0].name);
});

test('schema-2 design templates can be imported only into an explicit user slot', () => {
  const template = JSON.parse(fs.readFileSync(path.join(__dirname, 'fixtures', 'dual911.schema2.json'), 'utf8'));
  assert.deepStrictEqual(bank.importTemplate(0, template), { ok: false, reason: 'target' });
  const imported = bank.importTemplate(14, template);
  assert.strictEqual(imported.ok, true);
  assert.strictEqual(imported.slot, 3);
  assert.strictEqual(bank.getEntry(14).patch.schema, 2);
  assert.deepStrictEqual(bank.importTemplate(15, patches[0]), { ok: false, reason: 'invalid' });
});

test('corrupt saved user data is not silently treated as an empty slot', () => {
  data.set('m55.user.slot.1', '{broken');
  const corruptBank = Bank.create(patches, storage, p => !!p && typeof p.id === 'string');
  assert.strictEqual(corruptBank.getEntry(12).corrupt, true);
  assert.deepStrictEqual(corruptBank.save(12, patches[0]), { ok: false, reason: 'corrupt', slot: 1 });
});

console.log(passed + ' patch bank tests passed');
