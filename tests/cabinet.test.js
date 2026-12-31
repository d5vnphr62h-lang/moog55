// WebPlayer Cabinet / patch-editor contract tests.
'use strict';
const assert = require('assert');
const M = require('../web/m55-worklet.js');
const Mo = require('../web/model.js');
const fs = require('fs');
const path = require('path');
const files = fs.readdirSync(path.join(__dirname, '..', 'patches')).filter(f => f.endsWith('.json')).sort();
const patches = [...files.filter(f => f !== '13-init.json'), ...files.filter(f => f === '13-init.json')]
  .map(f => JSON.parse(fs.readFileSync(path.join(__dirname, '..', 'patches', f), 'utf8')));
const clone = x => JSON.parse(JSON.stringify(x));
let pass = 0;
function test(name, fn) { fn(); pass++; console.log('ok  -', name); }

test('every displayed output and input is backed by an engine port', () => {
  for (const id of Mo.sourceEndpoints(patches[0], { seqKind: '960' })) assert(Object.prototype.hasOwnProperty.call(Mo.SRC_MAP, id));
  for (const id of Mo.destinationEndpoints()) assert(Object.prototype.hasOwnProperty.call(Mo.DST_MAP, id));
  assert(!Mo.sourceEndpoints(patches[0], { seqKind: 'pattern' }).some(id => id.startsWith('S960.')));
});

test('patch editor accepts compatible cables and compiles the same route to DSP', () => {
  const p = clone(patches[0]); p.cables = [];
  const result = Mo.addCable(p, 'EG.OUT', 'VCF.CV', 0.5);
  assert.strictEqual(result.ok, true);
  assert.deepStrictEqual(Mo.validate(p), []);
  const compiled = Mo.toEngine(p);
  assert.strictEqual(compiled.cables.length, 1);
  assert.strictEqual(compiled.cables[0].src, Mo.SRC_MAP['EG.OUT']);
  assert.strictEqual(compiled.cables[0].dst, Mo.DST_MAP['VCF.CV']);
  assert(Mo.connections(p, {}).some(c => c.kind === 'patch' && c.from === 'EG.OUT' && c.to === 'VCF.CV'));
});

test('incompatible and duplicate cable routes are rejected without changing the graph', () => {
  const p = clone(patches[0]); p.cables = [];
  /* VCO1.OUT -> VCF.CV is a legal CV route in the canonical DSP
   * contract; use a genuinely unsupported source/destination pair here. */
  const beforeRejectedRoute = JSON.stringify(p.cables);
  const rejected = Mo.addCable(p, 'NOISE.OUT', 'LFO.RATE', 0.5);
  assert.deepStrictEqual(rejected, { ok: false, reason: 'incompatible' });
  assert.strictEqual(JSON.stringify(p.cables), beforeRejectedRoute);
  assert.strictEqual(Mo.addCable(p, 'EG.OUT', 'VCF.CV', 0.5).ok, true);
  const snapshot = JSON.stringify(p.cables);
  assert.strictEqual(Mo.addCable(p, 'EG.OUT', 'VCF.CV', 0.5).reason, 'exists');
  assert.strictEqual(JSON.stringify(p.cables), snapshot);
});

test('cable amount is bounded and removal affects only patch cables', () => {
  const p = clone(patches[0]); p.cables = [];
  const added = Mo.addCable(p, 'LFO.OUT', 'VCO1.PW', 1.5);
  assert.strictEqual(added.cable.amount, 1);
  assert.strictEqual(Mo.removePatchCable(p, { kind: 'normal', from: 'LFO.OUT', to: 'VCO1.PW' }), false);
  assert.strictEqual(Mo.removePatchCable(p, { kind: 'patch', from: 'LFO.OUT', to: 'VCO1.PW' }), true);
  assert.strictEqual(p.cables.length, 0);
});

test('cabinet inventory keeps physical panels separate from DSP mappings', () => {
  const layout = require('../web/cabinet-layout.js');
  assert.strictEqual(layout.length, 37);
  assert.strictEqual(layout.filter(m => !m.blank).length, 36);
  assert.strictEqual(new Set(layout.map(m => m.slot)).size, layout.length);
  const bySlot = Object.fromEntries(layout.map(m => [m.slot, m]));
  assert.strictEqual(bySlot.I.blank, true);
  assert.strictEqual(bySlot.S.engineId, 'VCO1');
  assert.strictEqual(bySlot.W.engineId, null);
  assert.strictEqual(bySlot.DD.engineId, 'S960');
});

test('web entrypoint loads cabinet layout before runtime and PWA precaches both', () => {
  const index = fs.readFileSync(path.join(__dirname, '..', 'web', 'index.html'), 'utf8');
  const sw = fs.readFileSync(path.join(__dirname, '..', 'web', 'sw.js'), 'utf8');
  assert(index.includes('id="btn-cabinet"'));
  assert(index.indexOf('cabinet-layout.js') >= 0 && index.indexOf('cabinet.js') > index.indexOf('cabinet-layout.js'));
  const filesLine = sw.split('\n').find(line => line.startsWith('const FILES = ['));
  assert(filesLine && filesLine.includes("'cabinet-layout.js'") && filesLine.includes("'cabinet.js'"));
});


test('matrix view is wired to compatible DSP routes and exposes a separate cabinet toggle', () => {
  const source = fs.readFileSync(path.join(__dirname, '..', 'web', 'cabinet.js'), 'utf8');
  const style = fs.readFileSync(path.join(__dirname, '..', 'web', 'style.css'), 'utf8');
  assert(source.includes('id="cabinet-view"'));
  assert(source.includes('id="cabinet-matrix"'));
  assert(source.includes('data-matrix-from='));
  assert(source.includes('function toggleMatrixCable'));
  assert(source.includes('const types = compatible(source.id, destination.id)'));
  assert(source.includes('body.hidden = matrixView'));
  assert(style.includes('.matrix-cell.active'));
});


test('Cabinet module quick-edit opens the existing module parameter page', () => {
  const cabinet = fs.readFileSync(path.join(__dirname, '..', 'web', 'cabinet.js'), 'utf8');
  const ui = fs.readFileSync(path.join(__dirname, '..', 'web', 'ui.js'), 'utf8');
  assert(cabinet.includes('data-edit-module='));
  assert(cabinet.includes('window.M55APP.focusModule(moduleId)'));
  assert(ui.includes('function focusModule(moduleId)'));
  assert(ui.includes('focusModule, pressNote'));
});

test('UI declares distinct single-element and multi-element selector helpers', () => {
  const source = fs.readFileSync(path.join(__dirname, '..', 'web', 'ui.js'), 'utf8');
  assert(source.includes('querySelector(s), $$ ='));
  assert(!source.includes('querySelector(s), $ = Array.from'));
});

console.log(`\n${pass} cabinet patch tests passed`);
