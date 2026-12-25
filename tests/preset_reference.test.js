#!/usr/bin/env node
'use strict';
// Compares the renders from preset_baseline.js with the recorded hashes.
// Regression guard only; the hashes are not yet an approved golden baseline
// (docs/architecture/FACTORY_PRESET_BASELINE.md, section 5).
// Re-record after an intended sound change: node preset_baseline.js && node preset_reference.test.js --update
const fs = require('fs');
const path = require('path');
const REF = path.join(__dirname, 'reference', 'patch_audio_sha256.json');
const report = require('./build/preset_baseline.json');
const now = Object.fromEntries(report.patches.map(p => [p.file, p.render.renderSha256]));
if (process.argv.includes('--update')) fs.writeFileSync(REF, JSON.stringify(now, null, 2) + '\n');
const ref = JSON.parse(fs.readFileSync(REF, 'utf8'));
const diff = [...new Set([...Object.keys(ref), ...Object.keys(now)])].filter(k => ref[k] !== now[k]);
if (diff.length) throw new Error('patch audio changed: ' + diff.join(', '));
console.log(`${Object.keys(now).length} patch audio fingerprints match`);
