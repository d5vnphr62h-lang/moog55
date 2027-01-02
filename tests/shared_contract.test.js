'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const M = require('../web/m55-worklet.js');
const Mo = require('../web/model.js');
const root = path.join(__dirname, '..');
const read = p => JSON.parse(fs.readFileSync(path.join(root, p), 'utf8'));
const factoryDir = path.join(root, 'shared/patches/factory');
const files = fs.readdirSync(factoryDir).filter(x => x.endsWith('.json')).sort();
const factory = files.map(f => JSON.parse(fs.readFileSync(path.join(factoryDir, f), 'utf8'))).sort((a,b)=>a.index-b.index);
const init = read('shared/patches/working/13-init.json');
const modules = read('shared/contracts/module-ids.json').ids;
const patchSchema = read('shared/contracts/patch.schema.json');
const seqSchema = read('shared/contracts/sequencer-pattern.schema.json');
const s960Schema = read('shared/contracts/moog-960.schema.json');
const ports = read('shared/contracts/port-registry.json').webplayer;
const parameterRegistry = read('shared/contracts/parameter-registry.json');
const params = parameterRegistry.parameters;
const aliases = read('shared/contracts/preset-aliases.json').aliases;

assert.equal(factory.length, 35);
assert.deepEqual(factory.map(p=>p.index), [1,2,3,4,5,6,7,8,9,10,11,12,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36]);
assert.equal(init.id, 'init');
assert.equal(init.index, 13);
assert.equal(new Set([...factory,init].map(p=>p.id)).size, 36);
assert.equal(patchSchema.properties.index.maximum, 36);
assert.equal(factory.find(p=>p.id==='cars').macros[2], 'vcf.res');
assert(factory.find(p=>p.id==='cars').origin.reconstructed.some(s=>s.includes('VCF resonance as a clearly limited placeholder')));
assert.equal(Mo.PRESET_BANK.schema, 3);
assert.equal(Mo.PRESET_BANK.factoryCount, 35);
assert.equal(Mo.PRESET_BANK.initIndex, 35);
assert.equal(Mo.PRESET_BANK.userSlotCount, 8);
assert.equal(Mo.PRESET_BANK.totalCount, 44);
assert.equal(Mo.PRESET_BANK.migrateIndex(14, 1), 35); // v1 INIT -> v3 INIT
assert.equal(Mo.PRESET_BANK.migrateIndex(15, 1), 36); // v1 USER 1 -> v3 USER 1
assert.equal(Mo.PRESET_BANK.migrateIndex(18, 1), 39); // v1 USER 4 -> v3 USER 4
assert.equal(Mo.PRESET_BANK.migrateIndex(32, 2), 35); // v2 INIT -> v3 INIT
assert.equal(Mo.PRESET_BANK.migrateIndex(33, 2), 36); // v2 USER 1 -> v3 USER 1
assert.equal(Mo.PRESET_BANK.migrateIndex(40, 2), 43); // v2 USER 8 -> v3 USER 8
assert.equal(Mo.PRESET_BANK.migrateIndex(43, 3), 43); // v3 indices remain stable
assert.equal(patchSchema.properties.schema.const, 1);
assert.equal(seqSchema.properties.len.minimum, 1);
assert.equal(seqSchema.properties.len.maximum, 16);
assert.equal(s960Schema.properties.rows.minItems, 3);

const shine = factory.find(p=>p.id==='shine-on-you-crazy-diamond');
assert.equal(shine.index,34);
assert.deepEqual(shine.params.wave,[2,1,0]);
assert.equal(shine.params.fine[1],8.5);
assert.equal(shine.params.cutoff,1450);
assert.equal(shine.params.res,0.22);
assert.equal(shine.params.attack,0.18);
assert.equal(shine.params.decay,0.65);
assert.equal(shine.params.sustain,0.85);
assert.equal(shine.params.release,0.9);
assert.equal(shine.fx.rev.mix,0.65);
assert.equal(shine.cables.find(c=>c.from==='EG.OUT'&&c.to==='VCF.CV').amount,0.40);

const autobahn = factory.find(p=>p.id==='autobahn');
assert.equal(autobahn.index,35);
assert.deepEqual(autobahn.params.wave,[2,3,0]);
assert.equal(autobahn.params.pw[1],0.5);
assert.equal(autobahn.params.fine[1],3.5);
assert.equal(autobahn.params.cutoff,1650);
assert.equal(autobahn.params.res,0.34);
assert.equal(autobahn.params.attack,0.003);
assert.equal(autobahn.params.decay,0.17);
assert.equal(autobahn.params.sustain,0.30);
assert.equal(autobahn.params.release,0.095);
assert.equal(autobahn.fx.drive,0.22);
assert.equal(autobahn.fx.dly.time,0.188);
assert.equal(autobahn.fx.dly.mix,0.28);
assert.equal(autobahn.fx.dly.fb,0.25);
assert.equal(autobahn.fx.rev.mix,0.20);
assert.equal(autobahn.macros[3],'fx.dly.time');

const cars = factory.find(p=>p.id==='cars');
assert.equal(cars.index,36);
assert.deepEqual(cars.params.wave,[2,3,0]);
assert.equal(cars.params.pw[1],0.45);
assert.equal(cars.params.fine[1],6.5);
assert.equal(cars.params.cutoff,2400);
assert.equal(cars.params.res,0.25);
assert.equal(cars.params.attack,0.004);
assert.equal(cars.params.decay,0.22);
assert.equal(cars.params.sustain,0.60);
assert.equal(cars.params.release,0.14);
assert.equal(cars.fx.rev.mix,0.24);
assert.equal(cars.cables.find(c=>c.from==='EG.OUT'&&c.to==='VCF.CV').amount,0.42);
assert.equal(cars.macros[2],'vcf.res');
assert(shine.origin.reconstructed.some(s=>s.includes('not emulated')));
assert(cars.origin.reconstructed.some(s=>s.includes('VCF resonance as a clearly limited placeholder')));


for (const patch of [...factory, init]) {
  for (const key of patchSchema.required) assert.ok(Object.hasOwn(patch,key), patch.id + ': missing ' + key);
  assert.ok(patch.modules.every(m=>modules.includes(m)), patch.id + ': unknown module');
  assert.equal(patch.seq.patterns.length,16,patch.id + ': pattern bank count');
  for (const pattern of patch.seq.patterns) {
    assert.ok(pattern.len>=1 && pattern.len<=16,patch.id + ': pattern length');
    assert.equal(pattern.steps.length,16,patch.id + ': pattern step storage');
  }
  assert.equal(patch.s960.rows.length,3,patch.id + ': 960 row count');
  assert.ok(patch.s960.rows.every(r=>r.length===8),patch.id + ': 960 stage count');
  assert.equal(patch.s960.stage.length,8,patch.id + ': 960 state count');
  for (const cable of patch.cables) {
    assert.ok(Object.hasOwn(Mo.SRC_MAP,cable.from),patch.id + ': unknown source ' + cable.from);
    assert.ok(Object.hasOwn(Mo.DST_MAP,cable.to),patch.id + ': unknown destination ' + cable.to);
    assert.ok(Object.hasOwn(Mo.TYPE_MAP,cable.type),patch.id + ': unknown cable type ' + cable.type);
    assert.ok(M.cableCompatible(Mo.SRC_MAP[cable.from],Mo.DST_MAP[cable.to],Mo.TYPE_MAP[cable.type]),patch.id + ': incompatible cable');
  }
}
const sourceIds = ports.sources.map(p=>p.id).sort();
const destinationIds = ports.destinations.map(p=>p.id).sort();
assert.deepEqual(sourceIds,Object.keys(Mo.SRC_MAP).sort());
assert.deepEqual(destinationIds,Object.keys(Mo.DST_MAP).sort());
assert.equal(ports.maxPatchCables,M.MAX_CABLES);
const compatibility = ports.compatibility;
for (const type of ['AUDIO','CV','GATE','TRIGGER']) {
  for (const from of sourceIds) for (const to of destinationIds) {
    const listed = (compatibility[type]?.[to] || []).includes(from);
    const legal = M.cableCompatible(Mo.SRC_MAP[from],Mo.DST_MAP[to],Mo.TYPE_MAP[type]);
    assert.equal(listed,legal,type+' '+from+' -> '+to+' registry/runtime mismatch');
  }
}
assert.equal(new Set(params.map(p=>p.id)).size,params.length,'parameter IDs must be unique');
for (const id of ['vco1.fine','vco2.fine','vco3.fine']) {
  const entry = params.find(p=>p.id===id);
  assert.ok(entry, 'missing fine-tune parameter '+id);
  assert.equal(entry.webplayerProposed.kind, 'linear', id+' must preserve the WebPlayer continuous descriptor');
  assert.equal(entry.webplayerProposed.step, 1, id+' must retain one-cent control step');
}
for (const [id,alias] of Object.entries(aliases)) {
  const patch = factory.find(p=>p.id===id);
  assert.ok(patch,'alias patch missing '+id);
  assert.ok(alias.webplayerDisplayName && alias.firmwareNameCandidate,'alias metadata incomplete '+id);
}
const patchParams = params.filter(p=>p.scope==='patch');
for (const entry of patchParams) {
  const descriptor = Mo.PARAMS[entry.id];
  assert.ok(descriptor, 'missing WebPlayer parameter '+entry.id);
  const proposed = entry.webplayerProposed;
  const kind = proposed.kind==='linear'?'lin':proposed.kind;
  assert.equal(descriptor.kind,kind,entry.id+' kind mismatch');
  assert.equal(descriptor.min,proposed.min,entry.id+' min mismatch');
  assert.equal(descriptor.max,proposed.max,entry.id+' max mismatch');
  if (proposed.step !== undefined) assert.equal(descriptor.step,proposed.step,entry.id+' step mismatch');
  if (proposed.labels) assert.deepEqual(descriptor.labels,proposed.labels,entry.id+' enum mismatch');
}
console.log('PASS: shared patch data, module IDs, parameter ranges, port matrix and sequencer structures conform to WebPlayer runtime');
