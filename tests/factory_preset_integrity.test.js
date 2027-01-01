#!/usr/bin/env node
'use strict';

// Protect the exact factory-preset source files inventoried from the approved
// main baseline. This is intentionally separate from rendered-audio hashes.
const fs = require('fs');
const path = require('path');
const crypto = require('crypto');
const assert = require('assert');

const ROOT = path.join(__dirname, '..');
const PATCH_DIR = path.join(ROOT, 'patches');
const MANIFEST_PATH = path.join(__dirname, 'reference', 'factory_preset_source_sha1.json');
const manifest = JSON.parse(fs.readFileSync(MANIFEST_PATH, 'utf8'));

function gitBlobSha1(bytes) {
  const header = Buffer.from('blob ' + bytes.length + '\0', 'utf8');
  return crypto.createHash('sha1').update(header).update(bytes).digest('hex');
}

const expected = manifest.presets;
assert.strictEqual(manifest.format, 'm55-protected-factory-preset-source-manifest-v1');
assert.strictEqual(manifest.baselineCommit, '1d26a9df839d86fc3f7d576098d504b62ca99c76');
assert.strictEqual(expected.length, 13, 'manifest must contain exactly 13 protected factory presets');

const actualFiles = fs.readdirSync(PATCH_DIR).filter(name => name.endsWith('.json')).sort();
const expectedFiles = expected.map(p => p.file).sort();
assert.deepStrictEqual(actualFiles, expectedFiles,
  'factory preset file set changed (added, removed or renamed JSON file)');

const errors = [];
for (const item of expected) {
  const filePath = path.join(PATCH_DIR, item.file);
  const bytes = fs.readFileSync(filePath);
  const actualSha = gitBlobSha1(bytes);
  if (actualSha !== item.gitBlobSha1) {
    errors.push(item.file + ': Git blob SHA-1 mismatch; expected ' + item.gitBlobSha1 + ', got ' + actualSha);
  }

  let patch;
  try {
    patch = JSON.parse(bytes.toString('utf8'));
  } catch (error) {
    errors.push(item.file + ': invalid JSON (' + error.message + ')');
    continue;
  }

  for (const [field, expectedValue] of [['id', item.id], ['index', item.slot], ['name', item.name]]) {
    if (patch[field] !== expectedValue) {
      errors.push(item.file + ': ' + field + ' mismatch; expected ' +
        JSON.stringify(expectedValue) + ', got ' + JSON.stringify(patch[field]));
    }
  }
}

assert.deepStrictEqual(errors, [], errors.join('\n'));
console.log('FACTORY PRESET SOURCE INTEGRITY OK: 13/13 files match baseline ' + manifest.baselineCommit.slice(0, 7));
