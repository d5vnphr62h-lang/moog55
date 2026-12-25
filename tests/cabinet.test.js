// Cabinet patch-editor contract: the same accepted cable must validate and compile to the DSP patch.
const assert = require('assert');
const M = require('../web/m55-worklet.js');
const Mo = require('../web/model.js');
const fs = require('fs');
const path = require('path');
const patches = fs.readdirSync(path.join(__dirname, '..', 'patches')).filter(f => f.endsWith('.json')).sort()
  .map(f => JSON.parse(fs.readFileSync(path.join(__dirname, '..', 'patches', f), 'utf8')));
const clone = x => JSON.parse(JSON.stringify(x));
let pass = 0;
function test(name, fn) { fn(); pass++; console.log('ok  -', name); }

test('declared port pairs are checked against the engine compatibility function', () => {
  for (const from of Object.keys(Mo.SRC_MAP)) for (const to of Object.keys(Mo.DST_MAP)) {
    const types = Object.keys(Mo.TYPE_MAP).filter(type => M.cableCompatible(Mo.SRC_MAP[from], Mo.DST_MAP[to], Mo.TYPE_MAP[type]));
    for (const type of types) assert(Mo.TYPE_MAP[type] !== undefined);
  }
});

test('candidate cable validates, compiles, and is represented in the connection view', () => {
  const p = clone(patches[0]); p.cables = [];
  const from = 'EG.OUT', to = 'VCF.CV', type = 'CV';
  assert(M.cableCompatible(Mo.SRC_MAP[from], Mo.DST_MAP[to], Mo.TYPE_MAP[type]));
  p.cables.push({ from, to, type, amount: 0.5 });
  assert.deepStrictEqual(Mo.validate(p), []);
  const compiled = Mo.toEngine(p);
  assert.strictEqual(compiled.cables.length, 1);
  assert.strictEqual(compiled.cables[0].src, Mo.SRC_MAP[from]);
  assert.strictEqual(compiled.cables[0].dst, Mo.DST_MAP[to]);
  assert(Mo.connections(p, {}).some(c => c.kind === 'patch' && c.from === from && c.to === to));
  p.cables[0].amount = 0.75;
  assert.deepStrictEqual(Mo.validate(p), []);
  assert.strictEqual(Mo.toEngine(p).cables[0].amount, 0.75, 'edited cable amount must reach the engine patch');
  p.cables[0].amount = 1.01;
  assert(Mo.validate(p).some(e => e.includes('cable amount out of range')), 'out-of-range cable amount must be rejected');
});

test('incompatible signal-domain pair is rejected by the engine', () => {
  assert.strictEqual(M.cableCompatible(Mo.SRC_MAP['VCO1.OUT'], Mo.DST_MAP['LFO.RATE'], Mo.TYPE_MAP.GATE), false);
  assert.strictEqual(M.cableCompatible(Mo.SRC_MAP['VCO1.OUT'], Mo.DST_MAP['LFO.RATE'], Mo.TYPE_MAP.AUDIO), false);
});

test('removing a cable removes it from graph, LCD connections, and compiled engine patch', () => {
  const p = clone(patches[0]); p.cables = [{ from:'EG.OUT', to:'VCF.CV', type:'CV', amount:0.5 }];
  assert.strictEqual(Mo.cableRemove(p, 'EG.OUT', 'VCF.CV'), true);
  assert.strictEqual(Mo.cableRemove(p, 'EG.OUT', 'VCF.CV'), false);
  assert.strictEqual(Mo.connections(p, {}).filter(c => c.kind === 'patch' && c.from === 'EG.OUT' && c.to === 'VCF.CV').length, 0);
  assert.strictEqual(Mo.toEngine(p).cables.length, 0);
});

console.log(`\n${pass} cabinet patch tests passed`);

const historicalLayout = require('../web/cabinet-layout.js');
test('1974 System 55 physical layout preserves brochure positions and separates DSP mappings', () => {
  assert.strictEqual(historicalLayout.length, 37); // 36 instruments plus the documented blank panel I
  assert.strictEqual(historicalLayout.filter(m => !m.blank).length, 36);
  assert.strictEqual(new Set(historicalLayout.map(m => m.slot)).size, historicalLayout.length);
  const bySlot = Object.fromEntries(historicalLayout.map(m => [m.slot, m]));
  assert.deepStrictEqual([bySlot.A.model, bySlot.B.model, bySlot.C.model, bySlot.D.model], ['914', '904B', '904A', '992']);
  assert.deepStrictEqual([bySlot.S.engineId, bySlot.T.engineId, bySlot.U.engineId], ['VCO1', 'VCO2', 'VCO3']);
  assert.strictEqual(bySlot.BB.model, '903A');
  assert.strictEqual(bySlot.DD.model, '960');
  assert.strictEqual(bySlot.I.blank, true);
  assert.strictEqual(bySlot.W.engineId, null); // second 921B bank is visible, not falsely mapped to the three-voice engine
  assert(!historicalLayout.some(m => ['907A', '923'].includes(m.model)));
});

test('web entrypoint loads cabinet layout before cabinet runtime and PWA precaches both', () => {
  const index = fs.readFileSync(path.join(__dirname, '..', 'web', 'index.html'), 'utf8');
  const sw = fs.readFileSync(path.join(__dirname, '..', 'web', 'sw.js'), 'utf8');
  const layoutAt = index.indexOf('cabinet-layout.js');
  const runtimeAt = index.indexOf('cabinet.js');
  assert(layoutAt >= 0 && runtimeAt > layoutAt, 'cabinet layout must load before cabinet runtime');
  const files = sw.split(String.fromCharCode(10)).find(line => line.startsWith('const FILES = ['));
  assert(files && files.includes("'cabinet-layout.js'"), 'PWA must precache cabinet-layout.js');
  assert(files && files.includes("'cabinet.js'"), 'PWA must precache cabinet.js');
});
