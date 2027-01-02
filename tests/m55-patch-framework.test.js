#!/usr/bin/env node
'use strict';
const assert = require('node:assert/strict');
const path = require('node:path');
const fs = require('node:fs');
const { spawnSync } = require('node:child_process');
const { validateRecord, collectCandidates } = require('../tools/m55-patch.js');

const candidates = collectCandidates();
const rasputin = candidates.find(x => x.patch.id === 'boney-m-rasputin-bass');
assert.ok(rasputin, 'Rasputin candidate must be present in shared candidate directory');
const billie = candidates.find(x => x.patch.id === 'billie-jean-bass');
assert.ok(billie, 'Billie Jean candidate must be present in shared candidate directory');

const suppliedCandidates = [
  ['david-bowie-ashes-riff',120,[60,60,67,67,65,65,63,63,60,60,60,58,55,55,55,55]],
  ['david-bowie-heroes-drone',114,[62,62,62,62,62,62,62,62,69,69,69,69,69,69,69,69]],
  ['queen-another-one-bass',110,[40,40,40,40,40,43,43,45,40,40,40,40,40,47,45,45]],
  ['queen-bohemian-riff',144,[47,47,47,54,59,59,57,55,54,54,52,50,49,49,47,47]],
  ['queen-bohemian-opera',132,[69,69,76,76,74,72,72,71,76,76,79,79,77,76,74,74]]
];
for (const [id,bpm,notes] of suppliedCandidates) {
  const found = candidates.find(x => x.patch.id === id);
  assert.ok(found, id + ' candidate must be present');
  const r = validateRecord(found.patch);
  assert.equal(r.status, 'SCHEMA_SHAPE_AND_WEBPLAYER_MODEL_VALID', r.errors.join('\\n'));
  assert.equal(found.patch.seq.bpm, bpm);
  assert.equal(found.patch.seq.patterns.length, 16);
  assert.deepEqual(found.patch.seq.patterns[0].steps.map(s => [s.n,s.g,s.a]), steps);
  assert.equal(found.patch.seq.patterns[0].steps.length, 16);
  assert.ok(found.patch.seq.patterns.slice(1).every(p => p.steps.every(s => s.g === 0)), id + ' remaining patterns must be silent placeholders');
}


const additionalSuppliedCandidates = [
  ['superstition-clav', 101, [[63,1,0.95],[63,0,0],[63,1,0.78],[66,1,0.85],[66,0,0],[68,1,0.82],[70,1,0.9],[70,0,0],[68,1,0.8],[66,1,0.76],[66,0,0],[63,1,0.92],[61,1,0.78],[61,0,0],[58,1,0.84],[58,0,0]]],
  ['fast-car-pluck', 104, [[60,1,0.88],[67,1,0.7],[72,1,0.82],[72,0,0],[67,1,0.74],[64,1,0.78],[64,0,0],[60,1,0.84],[59,1,0.86],[67,1,0.7],[71,1,0.8],[71,0,0],[67,1,0.74],[62,1,0.78],[62,0,0],[59,1,0.8]]],
  ['wonderwall-pad', 87, [[54,1,0.88],[54,0,0],[61,1,0.76],[61,0,0],[66,1,0.82],[66,0,0],[69,1,0.8],[69,0,0],[57,1,0.86],[57,0,0],[64,1,0.74],[64,0,0],[60,1,0.84],[60,0,0],[67,1,0.78],[67,0,0]]],
  ['flashlight-bass', 112, [[38,1,1],[38,0,0],[41,1,0.82],[41,0,0],[43,1,0.9],[43,1,0.72],[43,0,0],[46,1,0.88],[38,1,0.96],[38,0,0],[48,1,0.84],[48,0,0],[46,1,0.9],[43,1,0.78],[41,1,0.86],[41,0,0]]],
  ['flashlight-stab', 112, [[62,0,0],[62,0,0],[62,0,0],[65,1,0.86],[65,0,0],[65,0,0],[67,1,0.9],[67,0,0],[67,0,0],[67,0,0],[67,0,0],[70,1,0.88],[70,0,0],[67,1,0.8],[67,0,0],[67,0,0]]],
  ['chameleon-bass', 98, [[43,1,0.92],[43,0,0],[44,1,0.78],[44,0,0],[45,1,0.84],[45,0,0],[46,1,0.96],[46,0,0],[46,0,0],[58,1,0.82],[56,1,0.76],[56,0,0],[48,1,0.86],[48,0,0],[51,1,0.9],[51,0,0]]],
  ['friends-electric', 116, [[48,1,0.98],[48,0,0],[48,0,0],[48,0,0],[44,1,0.9],[44,0,0],[44,0,0],[44,0,0],[46,1,0.92],[46,0,0],[46,0,0],[43,1,0.84],[48,1,0.95],[48,0,0],[48,0,0],[48,0,0]]],
  ['blinded-lead', 138, [[67,1,0.94],[71,1,0.78],[74,1,0.88],[74,0,0],[76,1,0.92],[74,1,0.74],[71,1,0.82],[71,0,0],[72,1,0.86],[71,1,0.76],[69,1,0.84],[69,0,0],[67,1,0.9],[67,0,0],[74,1,0.8],[74,0,0]]],
  ['roundabout-lead', 132, [[64,1,0.95],[64,0,0],[67,1,0.82],[71,1,0.88],[76,1,0.96],[76,0,0],[74,1,0.8],[71,1,0.84],[69,1,0.9],[67,1,0.78],[66,1,0.82],[66,0,0],[64,1,0.94],[64,0,0],[59,1,0.82],[59,0,0]]],
  ['plantasia-warm', 92, [[60,1,0.84],[60,0,0],[64,1,0.78],[64,0,0],[67,1,0.86],[67,0,0],[71,1,0.82],[71,0,0],[72,1,0.9],[72,0,0],[71,1,0.78],[71,0,0],[67,1,0.84],[67,0,0],[64,1,0.76],[64,0,0]]],
  ['sun-moog-iiip', 129, [[69,1,0.88],[69,0,0],[73,1,0.8],[73,0,0],[76,1,0.9],[76,0,0],[74,1,0.78],[74,0,0],[73,1,0.84],[73,0,0],[71,1,0.78],[71,0,0],[69,1,0.92],[69,0,0],[69,0,0],[69,0,0]]]
];
for (const [id,bpm,steps] of additionalSuppliedCandidates) {
  const found = candidates.find(x => x.patch.id === id);
  assert.ok(found, id + ' candidate must be present');
  const r = validateRecord(found.patch);
  assert.equal(r.status, 'SCHEMA_SHAPE_AND_WEBPLAYER_MODEL_VALID', r.errors.join('\\n'));
  assert.equal(found.patch.seq.bpm, bpm);
  assert.equal(found.patch.seq.patterns.length, 16);
  assert.deepEqual(found.patch.seq.patterns[0].steps.map(s => [s.n,s.g,s.a]), steps);
  assert.equal(found.patch.seq.patterns[0].steps.length, 16);
}

const result = validateRecord(rasputin.patch);
assert.equal(result.status, 'SCHEMA_SHAPE_AND_WEBPLAYER_MODEL_VALID', result.errors.join('\n'));
assert.equal(rasputin.patch.seq.patterns.length, 16);
for (const [i, pattern] of rasputin.patch.seq.patterns.entries()) {
  assert.equal(pattern.steps.length, 16, 'pattern ' + i);
  for (const step of pattern.steps) {
    assert.ok(step.n >= 24 && step.n <= 96, 'WebPlayer model MIDI note range');
    assert.ok(step.g >= 0 && step.g <= 1);
    assert.ok(step.a >= 0 && step.a <= 1);
  }
}
const billieResult = validateRecord(billie.patch);
assert.equal(billieResult.status, 'SCHEMA_SHAPE_AND_WEBPLAYER_MODEL_VALID', billieResult.errors.join('\\n'));
assert.equal(billie.patch.seq.bpm, 117);
assert.equal(billie.patch.seq.patterns.length, 16);
assert.deepEqual(billie.patch.seq.patterns[0].steps.map(s => [s.n,s.g,s.a]), [[42,1,0.95],[42,0,0],[49,1,0.78],[49,0,0],[54,1,0.86],[54,0,0],[52,1,0.82],[52,0,0],[49,1,0.9],[49,0,0],[47,1,0.76],[47,0,0],[45,1,0.84],[45,0,0],[44,1,0.78],[44,0,0]]);
assert.equal(billie.patch.params.wave[0], 3);
assert.equal(billie.patch.params.wave[1], 1);
assert.equal(billie.patch.params.cutoff, 1180);
assert.equal(billie.patch.params.res, .26);
assert.equal(billie.patch.params.attack, .002);
assert.equal(billie.patch.params.decay, .175);
assert.equal(billie.patch.params.sustain, .22);
assert.equal(billie.patch.params.release, .12);
assert.equal(billie.patch.fx.drive, .34);
assert.equal(billie.patch.fx.rev.mix, .12);
assert.equal(result.checks.bankSlot, null, 'validation itself must not allocate a bank slot');
assert.match(result.checks.firmware, /^NEEDS_REVIEW/);

const badName = structuredClone(rasputin.patch);
badName.name = 'THIS NAME IS TOO LONG';
assert.ok(validateRecord(badName).errors.some(x => x.includes('name missing or longer than 15 chars')));

const badMacro = structuredClone(rasputin.patch);
badMacro.macros[0] = 'fx.chorus.mix';
assert.ok(validateRecord(badMacro).errors.some(x => x.includes('macro fx.chorus.mix unknown')));

const badPattern = structuredClone(rasputin.patch);
badPattern.seq.patterns[4].steps.pop();
assert.ok(validateRecord(badPattern).errors.some(x => x.includes('pattern 4 must contain exactly 16 steps')));

const cli = spawnSync(process.execPath, [path.join(__dirname, '..', 'tools', 'm55-patch.js'), 'validate', '--all'], { encoding: 'utf8' });
assert.equal(cli.status, 0, cli.stderr || cli.stdout);
const report = JSON.parse(cli.stdout);
assert.equal(report.candidateCount, 18);
assert.equal(report.validCount, 18);
assert.equal(report.results[0].status, 'SCHEMA_SHAPE_AND_WEBPLAYER_MODEL_VALID');
console.log('M55 patch framework Tier P tests: eighteen candidate checks passed');
