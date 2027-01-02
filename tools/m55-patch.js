#!/usr/bin/env node
'use strict';

/*
 * M55 Patch Framework — first executable Tier P slice.
 * This intentionally validates candidate records only. It does not generate
 * WebPlayer/firmware banks or claim firmware compatibility.
 */
const fs = require('node:fs');
const path = require('node:path');
const M = require('../web/model.js');

const ROOT = path.join(__dirname, '..');
const CANDIDATE_DIR = path.join(ROOT, 'shared', 'patches', 'candidates');

function shapeErrors(p) {
  const errors = [];
  const need = ['schema','id','name','index','origin','play','modules','params','cables','fx','macros','seq','arp','s960'];
  for (const key of need) if (!Object.prototype.hasOwnProperty.call(p, key)) errors.push('missing required field: ' + key);
  if (p.schema !== 1) errors.push('schema must be 1');
  if (typeof p.id !== 'string' || !/^[a-z0-9][a-z0-9-]*$/.test(p.id)) errors.push('id must be a stable lowercase slug');
  if (!Number.isInteger(p.index) || p.index < 1 || p.index > 36) errors.push('index must be an integer in 1..36');
  if (!p.origin || typeof p.origin !== 'object') errors.push('origin must be an object');
  else {
    for (const key of ['status','translation','sources','stated','reconstructed'])
      if (!Object.prototype.hasOwnProperty.call(p.origin, key)) errors.push('origin missing ' + key);
    if (!Array.isArray(p.origin.sources) || !Array.isArray(p.origin.stated) || !Array.isArray(p.origin.reconstructed))
      errors.push('origin sources/stated/reconstructed must be arrays');
    else for (const [i, source] of p.origin.sources.entries()) {
      if (!source || typeof source.title !== 'string' || typeof source.note !== 'string')
        errors.push('origin.sources[' + i + '] requires title and note strings');
    }
  }
  if (!Array.isArray(p.modules) || new Set(p.modules).size !== p.modules.length) errors.push('modules must be a unique array');
  if (!p.params || typeof p.params !== 'object' || Array.isArray(p.params)) errors.push('params must be an object');
  if (!Array.isArray(p.cables)) errors.push('cables must be an array');
  if (!p.fx || typeof p.fx !== 'object' || !p.fx.rev || !p.fx.dly) errors.push('fx.rev and fx.dly are required');
  if (!Array.isArray(p.macros) || p.macros.length !== 4 || p.macros.some(x => typeof x !== 'string'))
    errors.push('macros must contain exactly four parameter-ID strings');
  const q = p.seq;
  if (!q || typeof q !== 'object') errors.push('seq must be an object');
  else {
    for (const key of ['bpm','rate','gate','swing','pat','patterns','kind'])
      if (!Object.prototype.hasOwnProperty.call(q, key)) errors.push('seq missing ' + key);
    if (!Array.isArray(q.patterns) || q.patterns.length !== 16) errors.push('seq.patterns must contain exactly 16 patterns');
    else q.patterns.forEach((pattern, pi) => {
      if (!pattern || !Array.isArray(pattern.steps) || pattern.steps.length !== 16) {
        errors.push('pattern ' + pi + ' must contain exactly 16 steps');
        return;
      }
      if (!Number.isInteger(pattern.len) || pattern.len < 1 || pattern.len > 16)
        errors.push('pattern ' + pi + ' len must be an integer in 1..16');
      pattern.steps.forEach((step, si) => {
        if (!step || !Number.isInteger(step.n) || step.n < 0 || step.n > 127)
          errors.push('pattern ' + pi + ' step ' + si + ' note must be MIDI 0..127');
        for (const k of ['g','a']) if (!step || typeof step[k] !== 'number' || !Number.isFinite(step[k]) || step[k] < 0 || step[k] > 1)
          errors.push('pattern ' + pi + ' step ' + si + ' ' + k + ' must be 0..1');
      });
    });
  }
  if (!p.arp || typeof p.arp !== 'object') errors.push('arp must be an object');
  if (!p.s960 || typeof p.s960 !== 'object') errors.push('s960 must be an object');
  return errors;
}

function validateRecord(p) {
  const errors = shapeErrors(p);
  if (!errors.length) {
    try { errors.push(...M.validate(p)); }
    catch (err) { errors.push('WebPlayer model validation threw: ' + err.message); }
  }
  return {
    id: p && p.id || null,
    name: p && p.name || null,
    tier: 'P',
    status: errors.length ? 'INVALID' : 'SCHEMA_SHAPE_AND_WEBPLAYER_MODEL_VALID',
    checks: {
      jsonRecordShape: errors.length === 0,
      webplayerModel: errors.length === 0,
      firmware: 'NEEDS_REVIEW — no normative FM-1 capability manifest or firmware harness is connected yet',
      bankSlot: null
    },
    errors
  };
}

function collectCandidates() {
  if (!fs.existsSync(CANDIDATE_DIR)) return [];
  return fs.readdirSync(CANDIDATE_DIR).filter(f => f.endsWith('.json')).sort().map(file => {
    const full = path.join(CANDIDATE_DIR, file);
    return { file, patch: JSON.parse(fs.readFileSync(full, 'utf8')) };
  });
}

function main(argv) {
  const command = argv[2];
  const selector = argv[3];
  if (command !== 'validate' || !['--all','--id'].includes(selector)) {
    console.error('Usage: node tools/m55-patch.js validate --all | --id <stable-id>');
    process.exitCode = 2; return;
  }
  let candidates;
  try { candidates = collectCandidates(); }
  catch (err) {
    console.error('Candidate JSON parse/read failure: ' + err.message);
    process.exitCode = 1; return;
  }
  if (selector === '--id') {
    const id = argv[4];
    if (!id) { console.error('--id requires a stable patch ID'); process.exitCode = 2; return; }
    candidates = candidates.filter(x => x.patch.id === id);
  }
  const idCounts = new Map();
  for (const x of candidates) idCounts.set(x.patch.id, (idCounts.get(x.patch.id) || 0) + 1);
  const results = candidates.map(({file,patch}) => {
    const result = validateRecord(patch);
    result.file = file;
    if (idCounts.get(patch.id) > 1) {
      result.errors.push('duplicate stable ID in candidate directory');
      result.status = 'INVALID';
    }
    // Candidate index is legacy interchange metadata only, never a bank-slot allocation.
    result.checks.bankSlot = 'NOT_ASSIGNED — candidate index is not a persistent bank slot';
    return result;
  });
  const report = {
    framework: 'M55 Patch Authoring & Integration Framework',
    tier: 'P',
    scope: 'shared/patches/candidates/*.json',
    candidateCount: results.length,
    validCount: results.filter(x => x.status !== 'INVALID').length,
    invalidCount: results.filter(x => x.status === 'INVALID').length,
    firmwareStatus: 'NEEDS_REVIEW',
    results
  };
  process.stdout.write(JSON.stringify(report, null, 2) + '\n');
  if (!results.length || results.some(x => x.status === 'INVALID')) process.exitCode = 1;
}

if (require.main === module) main(process.argv);
module.exports = { shapeErrors, validateRecord, collectCandidates };
