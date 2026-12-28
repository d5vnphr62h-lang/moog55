#!/usr/bin/env node
'use strict';
// Deterministic dry-DSP fingerprints for all protected factory patches.
// Output is a CI artifact; this does not capture post-FX audio or physical FM-1 output.
const fs = require('fs');
const path = require('path');
const crypto = require('crypto');
const M = require('../web/m55-worklet.js');
const Mo = require('../web/model.js');

const ROOT = path.join(__dirname, '..');
const PATCH_DIR = path.join(ROOT, 'patches');
const OUT_DIR = path.join(__dirname, 'build');
const SAMPLE_RATE = 48000;
const BLOCK = 128;
const TOTAL_FRAMES = SAMPLE_RATE * 3;
const NOTE_OFF_FRAME = SAMPLE_RATE * 2;
const EXT = [0.7, 0.5];
const sha256 = (b) => crypto.createHash('sha256').update(b).digest('hex');
const rms = (sumSq, n) => Math.sqrt(sumSq / Math.max(1, n));

function renderPatch(patch) {
  const engine = new M.Engine(SAMPLE_RATE);
  engine.setPatch(Mo.toEngine(patch));
  engine.setExt(0, EXT[0]);
  engine.setExt(1, EXT[1]);

  const notes = patch.params.poly ? [48, 55, 64] : [55];
  for (const note of notes) engine.noteOn(note, 100);

  const samples = new Float32Array(TOTAL_FRAMES);
  const block = new Float32Array(BLOCK);
  for (let frame = 0; frame < TOTAL_FRAMES; frame += BLOCK) {
    if (frame === NOTE_OFF_FRAME) for (const note of notes) engine.noteOff(note);
    const n = Math.min(BLOCK, TOTAL_FRAMES - frame);
    engine.render(block, n);
    samples.set(block.subarray(0, n), frame);
  }

  const bytes = Buffer.allocUnsafe(samples.length * 4);
  const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  let sumSq = 0, peak = 0, nonFinite = 0, overOne = 0;
  let attackSq = 0, releaseSq = 0;
  for (let i = 0; i < samples.length; i++) {
    const x = samples[i];
    view.setFloat32(i * 4, x, true);
    if (!Number.isFinite(x)) { nonFinite++; continue; }
    const a = Math.abs(x);
    if (a > peak) peak = a;
    if (a > 1) overOne++;
    sumSq += x * x;
    if (i < SAMPLE_RATE / 2) attackSq += x * x;
    if (i >= SAMPLE_RATE * 2.5) releaseSq += x * x;
  }
  return {
    renderSha256: sha256(bytes),
    frames: TOTAL_FRAMES,
    sampleRate: SAMPLE_RATE,
    blockFrames: BLOCK,
    notes,
    noteOffFrame: NOTE_OFF_FRAME,
    externalCv: EXT,
    metrics: {
      rms: rms(sumSq, samples.length),
      peak,
      first500msRms: rms(attackSq, SAMPLE_RATE / 2),
      last500msRms: rms(releaseSq, SAMPLE_RATE / 2),
      nonFiniteSamples: nonFinite,
      samplesAboveAbs1: overOne
    }
  };
}

const files = fs.readdirSync(PATCH_DIR).filter(f => f.endsWith('.json')).sort();
if (files.length !== 13) throw new Error(`Expected exactly 13 protected factory patches; found ${files.length}`);
const patches = files.map(file => {
  const raw = fs.readFileSync(path.join(PATCH_DIR, file));
  const patch = JSON.parse(raw.toString('utf8'));
  const validation = Mo.validate(patch);
  if (validation.length) throw new Error(`${file}: ${validation.join('; ')}`);
  const rendered = renderPatch(patch);
  if (rendered.metrics.nonFiniteSamples !== 0) throw new Error(`${file}: non-finite render samples`);
  return {
    file,
    patchId: patch.id,
    slot: patch.index,
    name: patch.name,
    schema: patch.schema,
    originStatus: patch.origin && patch.origin.status,
    patchBlobSha256: sha256(raw),
    modules: patch.modules,
    cables: patch.cables,
    parameters: patch.params,
    fxConfiguration: patch.fx,
    render: rendered
  };
});

const report = {
  format: 'm55-protected-preset-dry-dsp-baseline-v1',
  generatedAt: new Date().toISOString(),
  gitCommit: process.env.GITHUB_SHA || null,
  scope: 'Engine-only dry DSP output before the separate FX/output chain; not physical FM-1 audio.',
  method: {
    sampleRate: SAMPLE_RATE,
    totalFrames: TOTAL_FRAMES,
    renderBlockFrames: BLOCK,
    noteOffFrame: NOTE_OFF_FRAME,
    notes: 'poly patches: simultaneous MIDI notes 48,55,64; mono patches: note 55; velocity 100',
    externalCv: EXT,
    floatEncoding: 'IEEE-754 float32 little-endian',
    hash: 'SHA-256 over all rendered float32 samples'
  },
  sourceHashes: {
    worklet: sha256(fs.readFileSync(path.join(ROOT, 'web/m55-worklet.js'))),
    model: sha256(fs.readFileSync(path.join(ROOT, 'web/model.js')))
  },
  patches
};

fs.mkdirSync(OUT_DIR, { recursive: true });
const out = path.join(OUT_DIR, 'preset_baseline.json');
fs.writeFileSync(out, JSON.stringify(report, null, 2) + '\n');
console.log(`PRESET BASELINE OK: ${patches.length} patches -> ${path.relative(ROOT, out)}`);
for (const p of patches) {
  console.log(`${String(p.slot).padStart(2, '0')} ${p.name}: sha256=${p.render.renderSha256} rms=${p.render.metrics.rms.toFixed(7)} peak=${p.render.metrics.peak.toFixed(7)}`);
}
