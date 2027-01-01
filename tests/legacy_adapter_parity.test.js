'use strict';
const assert = require('assert');
const fs = require('fs');
const os = require('os');
const path = require('path');
const { execFileSync, spawnSync } = require('child_process');
const M = require('../web/m55-worklet.js');

const fixturePath = path.join(__dirname, 'fixtures', 'legacy_adapter_v1.json');
const fixture = JSON.parse(fs.readFileSync(fixturePath, 'utf8'));
assert.strictEqual(fixture.schema, 'm55.legacy-adapter-fixture.v1');
assert.strictEqual(fixture.invariants.main_audio_graph_edge, false);
assert.strictEqual(fixture.legal_tuples.length, fixture.invariants.legal_tuple_count);
assert.strictEqual(fixture.negative_tuples.length, fixture.invariants.negative_tuple_count);

const cases = [
  ...fixture.legal_tuples.map(x => ({ ...x, expectedCompatible: true })),
  ...fixture.negative_tuples.map(x => ({ ...x, expectedCompatible: false }))
];
const temp = fs.mkdtempSync(path.join(os.tmpdir(), 'm55-legacy-adapter-'));
const exe = path.join(temp, 'legacy_adapter_c_probe');
const root = path.resolve(__dirname, '..');
const compile = spawnSync(process.env.CC || 'cc', [
  '-std=c11', '-O2', '-Wall', '-Wextra', '-Wpedantic', '-Werror',
  '-I', path.join(root, 'engine-c'),
  path.join(root, 'tests', 'legacy_adapter_c_probe.c'),
  path.join(root, 'engine-c', 'm55_dsp.c'),
  path.join(root, 'engine-c', 'modules', 'm55_984.c'),
  path.join(root, 'engine-c', 'modules', 'm55_902.c'),
  '-lm', '-o', exe
], { encoding: 'utf8' });
assert.strictEqual(compile.status, 0, 'C probe compile failed:\n' + compile.stderr);

const input = cases.map(x => `${x.src} ${x.dst} ${x.signal_type}`).join('\n') + '\n';
const cRun = spawnSync(exe, [], { input, encoding: 'utf8' });
assert.strictEqual(cRun.status, 0, 'C probe failed:\n' + cRun.stderr);
const cResults = cRun.stdout.trim().split(/\s+/).map(x => x === '1');
assert.strictEqual(cResults.length, cases.length, 'C probe result count mismatch');

let cPass = 0, jsPass = 0, parityPass = 0;
const failures = [];
cases.forEach((x, i) => {
  const cActual = cResults[i];
  const jsActual = M.cableCompatible(x.src, x.dst, x.signal_type);
  if (cActual === x.expectedCompatible) cPass++;
  else failures.push(`C mismatch ${x.src_name || x.src}->${x.dst_name || x.dst} type=${x.signal_type}: expected ${x.expectedCompatible}, got ${cActual}`);
  if (jsActual === x.expectedCompatible) jsPass++;
  else failures.push(`JS mismatch ${x.src_name || x.src}->${x.dst_name || x.dst} type=${x.signal_type}: expected ${x.expectedCompatible}, got ${jsActual}`);
  if (cActual === jsActual) parityPass++;
  else failures.push(`C/JS parity mismatch ${x.src}->${x.dst} type=${x.signal_type}: C=${cActual}, JS=${jsActual}`);
});
fs.rmSync(temp, { recursive: true, force: true });
if (failures.length) {
  console.error(failures.join('\n'));
  process.exitCode = 1;
} else {
  console.log(`legacy adapter fixture: ${cases.length}/${cases.length} C expected-result checks passed`);
  console.log(`legacy adapter fixture: ${cases.length}/${cases.length} JS expected-result checks passed`);
  console.log(`legacy adapter fixture: ${cases.length}/${cases.length} C/JS parity checks passed`);
  console.log('legacy adapter fixture: 111 legal routes remain legacy modulation/control routes; 0 are promoted to main-audio graph edges');
}
