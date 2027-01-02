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
  assert.deepEqual(found.patch.seq.patterns[0].steps.map(s => s.n), notes);
  assert.equal(found.patch.seq.patterns[0].steps.length, 16);
  assert.ok(found.patch.seq.patterns.slice(1).every(p => p.steps.every(s => s.g === 0)), id + ' remaining patterns must be silent placeholders');
}


const additionalSuppliedCandidates = [
  ['superstition-clav',101,[63,63,63,66,66,68,70,70,68,66,66,63,61,61,58,58]],
  ['fast-car-pluck',104,[60,67,72,72,67,64,64,60,59,67,71,71,67,62,62,59]],
  ['wonderwall-pad',87,[54,54,61,61,66,66,69,69,57,57,64,64,60,60,67,67]],
  ['flashlight-bass',112,[38,38,41,41,43,43,43,46,38,38,48,48,46,43,41,41]],
  ['flashlight-stab',112,[62,62,62,65,65,65,67,67,67,67,67,70,70,67,67,67]],
  ['chameleon-bass',98,[43,43,44,44,45,45,46,46,46,58,56,56,48,48,51,51]],
  ['friends-electric',116,[48,48,48,48,44,44,44,44,46,46,46,43,48,48,48,48]],
  ['blinded-lead',138,[67,71,74,74,76,74,71,71,72,71,69,69,67,67,74,74]],
  ['roundabout-lead',132,[64,64,67,71,76,76,74,71,69,67,66,66,64,64,59,59]],
  ['plantasia-warm',92,[60,60,64,64,67,67,71,71,72,72,71,71,67,67,64,64]],
  ['sun-moog-iiip',129,[69,69,73,73,76,76,74,74,73,73,71,71,69,69,69,69]]
];
for (const [id,bpm,notes] of additionalSuppliedCandidates) {
  const found = candidates.find(x => x.patch.id === id);
  assert.ok(found, id + ' candidate must be present');
  const r = validateRecord(found.patch);
  assert.equal(r.status, 'SCHEMA_SHAPE_AND_WEBPLAYER_MODEL_VALID', r.errors.join('\\n'));
  assert.equal(found.patch.seq.bpm, bpm);
  assert.equal(found.patch.seq.patterns.length, 16);
  assert.deepEqual(found.patch.seq.patterns[0].steps.map(s => s.n), notes);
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
assert.equal(report.candidateCount, 17);
assert.equal(report.validCount, 17);
assert.equal(report.results[0].status, 'SCHEMA_SHAPE_AND_WEBPLAYER_MODEL_VALID');
console.log('M55 patch framework Tier P tests: seventeen candidate checks passed');
