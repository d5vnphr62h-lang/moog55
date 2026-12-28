'use strict';
const fs = require('node:fs');
const M55 = require('../web/m55-worklet.js');

const SAMPLE_RATE = 48000;
const FRAME_COUNT = SAMPLE_RATE * 10;
const DT = Math.fround(1 / SAMPLE_RATE);
const egAParams = {
  delay: Math.fround(0.007), attack: Math.fround(0.120),
  decay: Math.fround(0.350), sustain: Math.fround(0.350),
  release: Math.fround(0.650),
};
const egBParams = {
  delay: 0, attack: Math.fround(0.025),
  decay: Math.fround(0.180), sustain: Math.fround(0.720),
  release: Math.fround(0.220),
};
function gateAt(frame) {
  return frame < 115200 ||
    (frame >= 153600 && frame < 312000) ||
    (frame >= 336000 && frame < 432000);
}
function triggerAt(frame) {
  return frame < 48 ||
    (frame >= 196800 && frame < 196848) ||
    (frame >= 350400 && frame < 350448);
}

const cLines = fs.readFileSync('build/911_dual_c.txt', 'utf8').trim().split('\n');
if (cLines.length !== FRAME_COUNT) throw new Error(`C trace has ${cLines.length} samples; expected ${FRAME_COUNT}`);

const a = M55.new911State();
const b = M55.new911State();
let maxA = 0, maxB = 0, sumSq = 0, count = 0, over5e5 = 0, maxSeparation = 0;
let lastA = 0, lastB = 0;
for (let frame = 0; frame < FRAME_COUNT; frame++) {
  const gate = gateAt(frame), trigger = triggerAt(frame);
  const ya = M55.process911(a, egAParams, gate, trigger, DT);
  const yb = M55.process911(b, egBParams, gate, trigger, DT);
  const fields = cLines[frame].trim().split(/\s+/);
  const ca = Number(fields[0]), cb = Number(fields[1]);
  if (!Number.isFinite(ca) || !Number.isFinite(cb)) throw new Error(`invalid C sample at ${frame}`);
  const da = Math.abs(ca - ya), db = Math.abs(cb - yb);
  if (da > maxA) maxA = da;
  if (db > maxB) maxB = db;
  const d = Math.max(da, db);
  sumSq += da * da + db * db;
  count += 2;
  if (d > 5e-5) over5e5++;
  const separation = Math.abs(ya - yb);
  if (separation > maxSeparation) maxSeparation = separation;
  lastA = ya; lastB = yb;
}
const rms = Math.sqrt(sumSq / count);
console.log(`dual 911 parity: samples=${FRAME_COUNT} per EG, maxA=${maxA.toExponential(3)}, maxB=${maxB.toExponential(3)}, RMS=${rms.toExponential(3)}, samples>5e-5=${over5e5}, max EG separation=${maxSeparation.toFixed(4)}`);
if (maxA > 1.5e-4 || maxB > 1.5e-4 || rms > 2e-5) {
  console.error('DUAL 911 PARITY MISMATCH: max error or RMS exceeded the float parity budget');
  process.exit(1);
}
if (maxSeparation < 0.2) throw new Error('EG-A and EG-B did not demonstrate independent contour timing');
if (lastA > 1e-6 || lastB > 1e-6) throw new Error('both contours should have completed release by the end of the 10-second trace');
/* Match the defensive DECAY -> RELEASE recovery case in the C module test. */
const edge = M55.new911State();
edge.level = 1;
edge.stage = M55.ENV911.DECAY;
edge.elapsed = Math.fround(0.0295);
const edgeParams = { delay: Math.fround(0), attack: Math.fround(0.01), decay: Math.fround(0.03), sustain: Math.fround(0.4), release: Math.fround(0.05) };
M55.process911(edge, edgeParams, false, false, Math.fround(0.001));
if (edge.stage !== M55.ENV911.RELEASE || Math.abs(edge.releaseStart - 0.4) > 1e-6) {
  throw new Error('911 DECAY -> RELEASE did not capture the sustain level');
}
const edgeRelease = M55.process911(edge, edgeParams, false, false, Math.fround(0.001));
if (!(edgeRelease > 0.38 && edgeRelease < 0.40)) {
  throw new Error('911 release did not descend smoothly from the captured sustain level');
}
console.log('DUAL 911 PARITY OK');
