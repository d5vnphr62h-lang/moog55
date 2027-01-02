#!/usr/bin/env node
'use strict';
const assert = require('node:assert/strict');
const path = require('node:path');
const fs = require('node:fs');
const { spawnSync } = require('node:child_process');
const { validateRecord, collectCandidates, collectFactoryPatches, semanticDiagnostics } = require('../tools/m55-patch.js');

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


const ownerSuppliedSongCandidates = [
  ['moon-taurus-sub','MOON TAURUS SUB',73,[0,2,3,420,.20,.016,.540,.82,.680,.24,.44],"38,1,.92;38,0,0;38,0,0;38,0,0;38,0,0;38,0,0;43,1,.78;43,0,0;38,1,.88;38,0,0;38,0,0;38,0,0;41,1,.80;41,0,0;36,1,.76;36,0,0"],
  ['firestarter-grt','FIRESTARTER GRT',142,[2,3,11,2180,.64,.002,.190,.42,.150,.78,.16],"43,1,1;43,0,0;43,1,.86;46,1,.92;46,0,0;43,1,.80;48,1,.94;48,0,0;43,1,.98;42,1,.84;43,1,.90;43,0,0;46,1,.92;45,1,.82;43,1,.94;43,0,0"],
  ['whip-it-lib','WHIP IT LIB',158,[3,2,4,2420,.32,.001,.125,.10,.095,.34,.08],"54,1,.96;54,0,0;59,1,.88;59,0,0;61,1,.92;59,1,.78;54,1,.84;54,0,0;56,1,.94;56,0,0;59,1,.86;59,0,0;61,1,.92;64,1,.90;61,1,.80;61,0,0"],
  ['daft-mother-32','DAFT MOTHER 32',110,[2,1,3.5,1580,.28,.002,.165,.18,.140,.24,.22],"46,1,.94;46,0,0;58,1,.78;58,0,0;53,1,.86;53,0,0;56,1,.80;58,1,.82;46,1,.92;46,0,0;58,1,.78;58,0,0;53,1,.86;53,0,0;51,1,.80;51,0,0"],
  ['closer-mod-bass','CLOSER MOD BASS',90,[2,3,7.5,920,.52,.003,.220,.34,.170,.66,.16],"36,1,1;36,0,0;36,1,.78;36,0,0;39,1,.88;39,0,0;36,1,.82;43,1,.90;36,1,.98;36,0,0;41,1,.84;41,0,0;39,1,.86;38,1,.80;36,1,.92;36,0,0"],
  ['da-funk-ms20','DA FUNK MS20',111,[2,3,6.5,1820,.72,.002,.180,.28,.130,.74,.10],"41,1,1;41,0,0;44,1,.86;46,1,.90;46,0,0;41,1,.82;48,1,.96;48,0,0;46,1,.88;44,1,.80;44,0,0;41,1,.92;43,1,.84;44,1,.86;41,1,.94;41,0,0"],
  ['block-rockin','BLOCK ROCKIN',109,[2,2,12,1640,.78,.001,.160,.22,.115,.84,.12],"40,1,1;40,1,.82;40,0,0;43,1,.92;40,1,.88;40,0,0;45,1,.95;43,1,.84;40,1,.98;40,0,0;47,1,.94;45,1,.86;43,1,.90;43,0,0;40,1,.96;40,0,0"],
  ['glory-box-pad','GLORY BOX PAD',60,[1,2,8.5,880,.28,.065,.680,.64,.950,.32,.64],"51,1,.86;51,0,0;51,0,0;51,0,0;49,1,.80;49,0,0;49,0,0;49,0,0;47,1,.84;47,0,0;47,0,0;47,0,0;46,1,.82;46,0,0;46,0,0;46,0,0"],
  ['mad-world-six','MAD WORLD SIX',119,[2,1,7.5,1480,.22,.024,.420,.56,.620,.16,.52],"53,1,.88;53,0,0;60,1,.78;60,0,0;56,1,.82;56,0,0;63,1,.84;63,0,0;55,1,.86;55,0,0;62,1,.76;62,0,0;58,1,.82;58,0,0;60,1,.80;60,0,0"],
  ['dont-go-riff','DONT GO RIFF',126,[3,2,4.5,2520,.34,.002,.135,.14,.110,.30,.16],"67,1,.96;67,1,.72;70,1,.88;70,0,0;72,1,.92;70,1,.78;67,1,.84;67,0,0;65,1,.90;67,1,.74;70,1,.86;74,1,.94;72,1,.88;72,0,0;70,1,.82;70,0,0"],
  ['baba-oriley-seq','BABA ORILEY SEQ',117,[2,3,3.5,2180,.36,.002,.125,.16,.100,.22,.30],"65,1,.95;72,1,.72;65,1,.80;77,1,.90;72,1,.74;65,1,.82;72,1,.76;77,1,.92;65,1,.95;72,1,.72;65,1,.80;74,1,.88;70,1,.76;65,1,.82;72,1,.78;77,1,.90"],
  ['take-on-me-arp','TAKE ON ME ARP',169,[2,3,5,2950,.24,.002,.115,.18,.095,.14,.24],"66,1,.92;66,1,.78;62,1,.84;59,1,.88;59,0,0;59,1,.82;59,0,0;64,1,.90;64,0,0;64,1,.84;64,0,0;64,1,.80;68,1,.92;68,1,.80;69,1,.94;71,1,.96"],
  ['sweet-dreams-bs','SWEET DREAMS BS',125,[2,3,4,1680,.32,.002,.155,.22,.120,.26,.16],"48,1,.98;60,1,.80;48,1,.88;60,1,.78;51,1,.94;63,1,.82;48,1,.90;60,1,.78;44,1,.96;56,1,.80;44,1,.86;60,1,.76;43,1,.94;55,1,.82;43,1,.88;60,1,.80"],
  ['midnight-hook','MIDNIGHT HOOK',105,[2,2,13,2980,.56,.004,.280,.54,.360,.38,.58],"71,1,.96;71,0,0;75,1,.88;75,0,0;78,1,.94;78,0,0;76,1,.86;76,0,0;75,1,.90;75,0,0;73,1,.82;73,0,0;71,1,.94;71,0,0;71,0,0;71,0,0"],
  ['blade-swell','BLADE SWELL',68,[2,2,10.5,1150,.30,.420,.950,.84,1.600,.20,.78],"48,1,.88;48,0,0;48,0,0;48,0,0;48,0,0;48,0,0;48,0,0;48,0,0;55,1,.92;55,0,0;55,0,0;55,0,0;55,0,0;55,0,0;55,0,0;55,0,0"]
];
for (const [id,name,bpm,expected,encoded] of ownerSuppliedSongCandidates) {
  const found = candidates.find(x => x.patch.id === id);
  assert.ok(found, id + ' owner-supplied candidate must be present');
  const p = found.patch;
  assert.equal(validateRecord(p).status, 'SCHEMA_SHAPE_AND_WEBPLAYER_MODEL_VALID', id);
  assert.equal(p.name, name);
  assert.ok(p.name.length <= 15, id + ' LCD name length');
  assert.equal(p.params.name, name);
  assert.equal(p.seq.bpm, bpm);
  assert.equal(p.seq.rate, (id === 'moon-taurus-sub' || id === 'glory-box-pad') ? '1/16' : '1/8', id + ' source-mapped step subdivision');
  assert.equal(p.seq.swing, id === 'moon-taurus-sub' ? 67 : 50, id + ' source-mapped swing');
  const expectedSteps = encoded.split(';').map(row => row.split(',').map(Number));
  assert.deepEqual(p.seq.patterns[0].steps.map(s => [s.n,s.g,s.a]), expectedSteps, id + ' Pattern 1 must preserve owner-supplied steps');
  assert.equal(p.seq.patterns[0].len, 16);
  if (id === 'sweet-dreams-bs') {
    assert.deepEqual(p.seq.patterns[1].steps.map(s => [s.n,s.g,s.a]), [
      [60,1,.85],[60,1,.85],[60,1,.85],[60,1,.85],
      [63,1,.85],[63,1,.85],[60,1,.85],[60,1,.85],
      [56,1,.85],[56,1,.85],[56,1,.85],[60,1,.85],
      [55,1,.85],[55,1,.85],[55,1,.85],[60,1,.85]
    ], 'sweet-dreams-bs Pattern 2 must preserve the exact #232 supplied variation');
    assert.ok(p.seq.patterns.slice(2).every(pt => pt.steps.every(s => s.g === 0)),
      'sweet-dreams-bs Patterns 3–16 must remain placeholders');
  } else if (id === 'whip-it-lib') {
    const interlude = p.seq.patterns[1];
    assert.equal(interlude.len, 12, 'whip-it-lib Pattern 2 must represent the 12-slot 6/4 interlude');
    assert.deepEqual(interlude.steps.map(s => [s.n,s.g,s.a]), [
      [64,1,.85],[64,1,.85],[69,1,.85],[71,1,.85],[69,1,.85],
      [60,0,0],[60,0,0],[64,1,.85],[60,0,0],[64,1,.85],[67,1,.85],[66,1,.85],
      [60,0,0],[60,0,0],[60,0,0],[60,0,0]
    ], 'whip-it-lib Pattern 2 must preserve the supplied source-derived interlude adaptation');
    assert.ok(p.seq.patterns.slice(2).every(pt => pt.steps.every(s => s.g === 0)),
      'whip-it-lib Patterns 3–16 must remain placeholders');
  } else {
    assert.ok(p.seq.patterns.slice(1).every(pt => pt.steps.every(s => s.g === 0)), id + ' Patterns 2–16 must remain placeholders');
  }
  assert.deepEqual([p.params.wave[0],p.params.wave[1],p.params.fine[1],p.params.cutoff,p.params.res,p.params.attack,p.params.decay,p.params.sustain,p.params.release,p.fx.drive,p.fx.rev.mix], expected, id + ' source parameter mapping');
}
assert.equal(candidates.length, 42, 'all 42 reconciled candidate records must be discovered');
assert.equal(candidates.find(x => x.patch.id === 'mad-world-six').patch.macros[2], 'vco2.fine', 'ChorusDet is not a chorus effect; use the supported oscillator detune parameter only');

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
assert.equal(cli.status, 1, 'candidate CLI must fail while the two LCD-name blockers remain');
const report = JSON.parse(cli.stdout);
assert.equal(report.candidateCount, 42);
assert.equal(report.validCount, 40);
assert.equal(report.invalidCount, 2);
assert.deepEqual(report.results.filter(x => x.status === 'INVALID').map(x => x.id).sort(), ['prince-kiss-stabs','redemption-pluck']);
assert.equal(report.results[0].status, 'SCHEMA_SHAPE_AND_WEBPLAYER_MODEL_VALID');

const factory = collectFactoryPatches();
assert.equal(factory.length, 13, 'all canonical patches/*.json records must be included');
for (const {file,patch} of factory) {
  const r = validateRecord(patch);
  assert.equal(r.status, 'SCHEMA_SHAPE_AND_WEBPLAYER_MODEL_VALID', file + ': ' + r.errors.join('\\n'));
}
const karn = factory.find(x => x.patch.id === 'karn-evil-9').patch;
const td = factory.find(x => x.patch.id === 'tangerine-schulze').patch;
assert.equal(karn.seq.kind, '960');
assert.ok(karn.cables.some(c => c.from === 'S960.CV2' && c.to === 'VCF.CV'));
assert.ok(semanticDiagnostics(karn).some(d => d.code === 'M55-960-ROW-UNROUTED' && d.path === '/s960/rows/2'));
assert.equal(td.seq.kind, '960');
assert.ok(!td.modules.includes('S960'), 'TD Schulze currently relies on WebPlayer implicit S960 activation');
assert.ok(semanticDiagnostics(td).some(d => d.code === 'M55-960-MODULE-IMPLICIT'));
const legacyPatternWith960 = { ...td, modules: [...td.modules, 'S960'], seq: { ...td.seq, kind: 'pattern' } };
assert.ok(semanticDiagnostics(legacyPatternWith960).some(d => d.code === 'M55-960-MODULE-INACTIVE'),
  'legacy pattern alias must normalize to FM1 and report a dormant S960 module');
const legacyPatternWithoutSeq = { ...td, modules: td.modules.filter(m => m !== 'SEQ'), seq: { ...td.seq, kind: 'pattern' } };
assert.ok(semanticDiagnostics(legacyPatternWithoutSeq).some(d => d.code === 'M55-PATTERN-WITHOUT-SEQ'),
  'legacy pattern alias must not bypass the missing SEQ diagnostic');
assert.ok(semanticDiagnostics(td).filter(d => d.code === 'M55-960-ROW-UNROUTED').length >= 2,
  'TD Schulze non-zero CV2/CV3 rows currently have no explicit cable or row-3 timing role');
const factoryCli = spawnSync(process.execPath, [path.join(__dirname, '..', 'tools', 'm55-patch.js'), 'validate', '--factory'], { encoding: 'utf8' });
assert.equal(factoryCli.status, 0, factoryCli.stderr || factoryCli.stdout);
const factoryReport = JSON.parse(factoryCli.stdout);
assert.equal(factoryReport.factoryCount, 13);
assert.equal(factoryReport.validCount, 13);
assert.ok(factoryReport.warningCount >= 3, 'semantic warnings must be visible without invalidating structurally valid legacy records');

console.log('M55 patch framework Tier P tests: thirty-three candidate checks and thirteen factory records passed');
