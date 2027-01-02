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

const cli = spawnSync(process.execPath, [path.join(__dirname, '..', 'tools', 'm55-patch.js'), 'validate', '--id', 'boney-m-rasputin-bass'], { encoding: 'utf8' });
assert.equal(cli.status, 0, cli.stderr || cli.stdout);
const report = JSON.parse(cli.stdout);
assert.equal(report.candidateCount, 1);
assert.equal(report.validCount, 1);
assert.equal(report.results[0].status, 'SCHEMA_SHAPE_AND_WEBPLAYER_MODEL_VALID');
console.log('M55 patch framework Tier P tests: 8 assertions passed');
