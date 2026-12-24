'use strict';
const assert = require('assert');
const fs = require('fs');
const os = require('os');
const path = require('path');
const { spawnSync } = require('child_process');
const M = require('../web/m55-worklet.js');
const A = require('../web/m55-legacy-adapter.js');

const fixture = JSON.parse(fs.readFileSync(path.join(__dirname, 'fixtures', 'legacy_runtime_semantics_v1.json'), 'utf8'));
assert.strictEqual(fixture.schema, 'm55.legacy-runtime-semantics-fixture.v1');
assert.strictEqual(fixture.global_invariants.max_input_cables, M.MAX_CABLES, 'C/JS cable capacity contract');

const SRC = {
  'VCO1.OUT': M.SRC.VCO1, 'VCO2.OUT': M.SRC.VCO2, 'VCO3.OUT': M.SRC.VCO3,
  'LFO.OUT': M.SRC.LFO, 'EG1.OUT': M.SRC.EG1, 'NOISE.OUT': M.SRC.NOISE,
  'VCF.OUT': M.SRC.VCF, 'TRIG1': M.SRC.TRIG1, 'EXT1': M.SRC.EXT1, 'EXT2': M.SRC.EXT2
};
const DST = {
  'VCO1.1V/OCT': M.DST.VCO1_1V, 'VCO2.1V/OCT': M.DST.VCO2_1V, 'VCO3.1V/OCT': M.DST.VCO3_1V,
  'VCO1.LIN.FM': M.DST.VCO1_FM, 'VCO2.LIN.FM': M.DST.VCO2_FM,
  'VCO1.PWM': M.DST.VCO1_PWM, 'VCO2.PWM': M.DST.VCO2_PWM, 'VCO3.PWM': M.DST.VCO3_PWM,
  'VCF.CUTOFF': M.DST.VCF_CUT, 'VCA.GAIN': M.DST.VCA, 'LFO.RATE': M.DST.LFO_RATE
};
const SIG = { AUDIO: M.SIG.AUDIO, CV: M.SIG.CV, GATE: M.SIG.GATE, TRIGGER: M.SIG.TRIGGER };

function numericCable(c) {
  return {
    src: SRC[c.src] === undefined ? 255 : SRC[c.src], dst: DST[c.dst] === undefined ? 255 : DST[c.dst],
    type: SIG[c.signal_type] === undefined ? 255 : SIG[c.signal_type],
    amount: c.amount, enabled: c.enabled
  };
}
function runC(exe, cables) {
  const input = [String(cables.length), ...cables.map(c =>
    [c.src, c.dst, c.type, c.amount, c.enabled ? 1 : 0].join(' ')
  )].join('\n') + '\n';
  const r = spawnSync(exe, [], { input, encoding: 'utf8' });
  assert.strictEqual(r.status, 0, 'C adapter probe failed: ' + r.stderr);
  const lines = r.stdout.trim().split(/\r?\n/);
  const [recordCount, activeCount] = lines[0].split(/\s+/).map(Number);
  const records = lines.slice(1).map(line => {
    const [original_cable_index, src, dst, sig_type, amount, enabled, status,
      source_scope, evaluation_scope, source_tap, destination_transform] = line.split(/\s+/);
    return {
      original_cable_index: Number(original_cable_index), src: Number(src), dst: Number(dst),
      sig_type: Number(sig_type), amount: Math.fround(Number(amount)), enabled: enabled === '1',
      status, source_scope, evaluation_scope, source_tap, destination_transform
    };
  });
  return { record_count: recordCount, active_count: activeCount, records };
}
function close(actual, expected, label) {
  assert.ok(Math.abs(actual - expected) <= 2e-7 * Math.max(1, Math.abs(expected)),
    label + ': expected ' + expected + ', got ' + actual);
}
function sourceSampleFor(c) {
  const x = c.context;
  switch (c.id) {
    case 'lfo_rate_uses_voice0_pre_update_eg': return x.voice0_env_level_before_envelope_step;
    case 'lfo_rate_uses_previous_frame_lfo_sample': return x.lfo_previous_frame_sample;
    case 'per_voice_eg_to_vcf_cutoff': return x.voice_env_level_after_envelope_step;
    case 'vco_previous_sample_to_linear_fm': return x.voice_prev_oscillator_sample;
    case 'lfo_to_pwm': return x.current_lfo_sample;
    case 'trigger_declared_gate_is_numeric_vca_modulation': return x.voice_trigger_sample;
    case 'global_noise_sample_is_shared_across_voices': return x.one_noise_sample_for_frame;
    case 'external_cv_to_one_volt_per_octave': return x.ext1_value;
    default: throw new Error('No source sample for ' + c.id);
  }
}
function verifyExpectedValue(c) {
  const x = c.context, e = c.expected;
  let actual;
  switch (c.id) {
    case 'lfo_rate_uses_voice0_pre_update_eg':
      actual = { source_sample: x.voice0_env_level_before_envelope_step,
        contribution_hz: x.voice0_env_level_before_envelope_step * c.cable.amount * 4,
        final_lfo_rate_hz: x.base_lfo_rate_hz + x.voice0_env_level_before_envelope_step * c.cable.amount * 4 };
      break;
    case 'lfo_rate_uses_previous_frame_lfo_sample':
      actual = { source_sample: x.lfo_previous_frame_sample,
        contribution_hz: x.lfo_previous_frame_sample * c.cable.amount * 4,
        final_lfo_rate_hz: x.base_lfo_rate_hz + x.lfo_previous_frame_sample * c.cable.amount * 4 };
      break;
    case 'per_voice_eg_to_vcf_cutoff': {
      const mod = x.voice_env_level_after_envelope_step * c.cable.amount * 4;
      actual = { source_sample: x.voice_env_level_after_envelope_step,
        destination_modulation_octaves: mod,
        final_cutoff_hz: x.base_cutoff_hz * Math.pow(2, mod) };
      break;
    }
    case 'vco_previous_sample_to_linear_fm': {
      const contribution = x.voice_prev_oscillator_sample * c.cable.amount * x.vco1_fm_index * x.linear_fm_max_hz;
      actual = { source_sample: x.voice_prev_oscillator_sample,
        frequency_contribution_hz: contribution,
        frequency_before_final_clamp_hz: x.unmodulated_frequency_hz + contribution };
      break;
    }
    case 'lfo_to_pwm': {
      const contribution = x.current_lfo_sample * c.cable.amount * x.pwm_scale;
      actual = { source_sample: x.current_lfo_sample,
        pulse_width_contribution: contribution,
        pulse_width_before_clamp: x.base_pulse_width + contribution };
      break;
    }
    case 'trigger_declared_gate_is_numeric_vca_modulation': {
      const modulation = x.voice_trigger_sample * c.cable.amount;
      const before = x.base_gain * x.envelope * x.velocity + modulation;
      const clamped = Math.max(0, Math.min(1.5, before));
      actual = { source_sample: x.voice_trigger_sample, gain_modulation: modulation,
        gain_before_exponential: clamped, final_gain: x.exponential ? clamped * clamped : clamped };
      break;
    }
    case 'global_noise_sample_is_shared_across_voices': {
      const mod = x.one_noise_sample_for_frame * c.cable.amount * x.vcf_mod_octaves_scale;
      actual = { source_sample_for_each_voice: Array(x.active_voice_count).fill(x.one_noise_sample_for_frame),
        destination_modulation_octaves_per_voice: mod,
        final_cutoff_hz_per_voice: Array(x.active_voice_count).fill(x.base_cutoff_hz * Math.pow(2, mod)) };
      break;
    }
    case 'external_cv_to_one_volt_per_octave': {
      const cv = x.ext1_value * c.cable.amount;
      actual = { source_sample: x.ext1_value, cv_octaves: cv, frequency_ratio: Math.pow(2, cv),
        frequency_before_other_pitch_terms_hz: 440 * Math.pow(2, cv) };
      break;
    }
    default: throw new Error('No expected-value evaluator for ' + c.id);
  }
  for (const [key, expected] of Object.entries(e)) {
    if (['source_tap', 'source_scope', 'evaluation_scope', 'destination_transform', 'accumulator'].includes(key)) continue;
    if (typeof expected === 'number') close(actual[key], expected, c.id + '.' + key);
    else if (Array.isArray(expected)) {
      assert.strictEqual(actual[key].length, expected.length, c.id + '.' + key + ' length');
      actual[key].forEach((v, i) => close(v, expected[i], c.id + '.' + key + '[' + i + ']'));
    } else assert.strictEqual(actual[key], expected, c.id + '.' + key);
  }
}

const temp = fs.mkdtempSync(path.join(os.tmpdir(), 'm55-legacy-runtime-'));
const exe = path.join(temp, 'legacy_runtime_adapter_c_probe');
const root = path.resolve(__dirname, '..');
const compile = spawnSync(process.env.CC || 'cc', [
  '-std=c11', '-O2', '-Wall', '-Wextra', '-Wpedantic', '-Werror',
  '-I', path.join(root, 'engine-c'),
  path.join(root, 'tests', 'legacy_runtime_adapter_c_probe.c'),
  path.join(root, 'engine-c', 'm55_legacy_adapter.c'),
  path.join(root, 'engine-c', 'm55_dsp.c'),
  path.join(root, 'engine-c', 'modules', 'm55_984.c'),
  path.join(root, 'engine-c', 'modules', 'm55_902.c'),
  '-lm', '-o', exe
], { encoding: 'utf8' });
assert.strictEqual(compile.status, 0, 'C adapter probe compile failed:\n' + compile.stderr);

const accumulatorExe = path.join(temp, 'legacy_runtime_accumulate_c_probe');
const accumulatorCompile = spawnSync(process.env.CC || 'cc', [
  '-std=c11', '-O2', '-Wall', '-Wextra', '-Wpedantic', '-Werror',
  '-I', path.join(root, 'engine-c'),
  path.join(root, 'tests', 'legacy_runtime_accumulate_c_probe.c'),
  path.join(root, 'engine-c', 'm55_legacy_adapter.c'),
  path.join(root, 'engine-c', 'm55_dsp.c'),
  path.join(root, 'engine-c', 'modules', 'm55_984.c'),
  path.join(root, 'engine-c', 'modules', 'm55_902.c'),
  '-lm', '-o', accumulatorExe
], { encoding: 'utf8' });
assert.strictEqual(accumulatorCompile.status, 0, 'C accumulator probe compile failed:\n' + accumulatorCompile.stderr);

function runAccumulatorC(items) {
  const input = [String(items.length), ...items.map(item => {
    const cable = numericCable(item.cable);
    const fm = item.fm_index || [0.25, 0.25, 0.25];
    return [
      cable.src, cable.dst, cable.type, cable.amount, cable.enabled ? 1 : 0,
      item.source_sample, fm[0], fm[1], fm[2]
    ].join(' ');
  })].join('\n') + '\n';
  const r = spawnSync(accumulatorExe, [], { input, encoding: 'utf8' });
  assert.strictEqual(r.status, 0, 'C accumulator probe failed: ' + r.stderr);
  const values = r.stdout.trim().split(/\s+/).map(Number);
  assert.strictEqual(values.length, 14, 'C accumulator output field count');
  return {
    active_count: values[0],
    applied_count: values[1],
    accumulator: {
      cv_octaves: values.slice(2, 5).map(Math.fround),
      fm_hz: values.slice(5, 8).map(Math.fround),
      pwm_delta: values.slice(8, 11).map(Math.fround),
      cutoff_mod_octaves: Math.fround(values[11]),
      gain_mod: Math.fround(values[12]),
      lfo_rate_mod_hz: Math.fround(values[13])
    }
  };
}

const classificationFixture = JSON.parse(fs.readFileSync(
  path.join(__dirname, 'fixtures', 'legacy_adapter_v1.json'), 'utf8'));
const classificationCases = [
  ...classificationFixture.legal_tuples.map(x => ({ ...x, active: true })),
  ...classificationFixture.negative_tuples.map(x => ({ ...x, active: false }))
];
let classificationActive = 0, classificationRejected = 0;
for (let offset = 0; offset < classificationCases.length; offset += M.MAX_CABLES) {
  const batch = classificationCases.slice(offset, offset + M.MAX_CABLES).map(x => ({
    src: x.src, dst: x.dst, type: x.signal_type, amount: 0.25, enabled: true
  }));
  const cPlan = runC(exe, batch);
  const jsPlan = A.buildLegacyRoutePlan(batch);
  assert.deepStrictEqual(cPlan, jsPlan, 'exhaustive legacy route C/JS metadata parity at ' + offset);
  batch.forEach((c, i) => {
    const expectedActive = classificationCases[offset + i].active;
    assert.strictEqual(jsPlan.records[i].status, expectedActive ? 'ACTIVE' : 'INCOMPATIBLE',
      'legacy route classification at case ' + (offset + i));
    if (expectedActive) {
      assert.notStrictEqual(jsPlan.records[i].source_tap, 'NONE', 'legal route has a source tap');
      assert.notStrictEqual(jsPlan.records[i].destination_transform, 'NONE', 'legal route has a destination transform');
      classificationActive++;
    } else classificationRejected++;
  });
}
assert.strictEqual(classificationActive, 111);
assert.strictEqual(classificationRejected, 332);

for (const c of fixture.cases) {
  const cable = numericCable(c.cable);
  const jsPlan = A.buildLegacyRoutePlan([cable]);
  const cPlan = runC(exe, [cable]);
  assert.deepStrictEqual(cPlan, jsPlan, c.id + ' C/JS adapter metadata parity');
  assert.strictEqual(jsPlan.active_count, 1, c.id + ' should be an active legacy route');
  assert.strictEqual(jsPlan.records[0].source_tap, c.expected.source_tap, c.id + ' source tap');
  assert.strictEqual(jsPlan.records[0].source_scope, c.expected.source_scope, c.id + ' source scope');
  assert.strictEqual(jsPlan.records[0].evaluation_scope, c.expected.evaluation_scope, c.id + ' evaluation scope');
  assert.strictEqual(jsPlan.records[0].destination_transform, c.expected.destination_transform, c.id + ' destination transform');
  assert.strictEqual(jsPlan.records[0].status, 'ACTIVE', c.id + ' status');
  verifyExpectedValue(c);
  const fmIndex = c.context.vco1_fm_index === undefined
    ? [0.25, 0.25, 0.25] : [c.context.vco1_fm_index, 0.25, 0.25];
  const jsAccumulator = A.createLegacyAccumulator();
  assert.strictEqual(A.accumulateLegacyRoute(jsPlan.records[0], sourceSampleFor(c), fmIndex, jsAccumulator),
    true, c.id + ' JS accumulation accepted');
  const cAccumulation = runAccumulatorC([{ cable: c.cable, source_sample: sourceSampleFor(c), fm_index: fmIndex }]);
  assert.strictEqual(cAccumulation.active_count, 1, c.id + ' C active route count');
  assert.strictEqual(cAccumulation.applied_count, 1, c.id + ' C accumulation accepted');
  assert.deepStrictEqual(cAccumulation.accumulator, jsAccumulator, c.id + ' C/JS accumulator parity');
  for (const [key, expected] of Object.entries(c.expected.accumulator)) {
    if (Array.isArray(expected)) {
      expected.forEach((v, i) => close(jsAccumulator[key][i], v, c.id + '.accumulator.' + key + '[' + i + ']'));
    } else close(jsAccumulator[key], expected, c.id + '.accumulator.' + key);
  }
}

for (const batch of fixture.multi_route_cases || []) {
  const cables = batch.cables.map(numericCable);
  const jsPlan = A.buildLegacyRoutePlan(cables);
  const cPlan = runC(exe, cables);
  assert.deepStrictEqual(cPlan, jsPlan, batch.id + ' route-plan C/JS parity');
  const jsAccumulator = A.createLegacyAccumulator();
  for (let i = 0; i < jsPlan.record_count; i++) {
    assert.strictEqual(A.accumulateLegacyRoute(jsPlan.records[i], batch.source_samples[i],
      batch.fm_index, jsAccumulator), true, batch.id + ' route ' + i);
  }
  const cItems = batch.cables.map((cable, i) => ({
    cable, source_sample: batch.source_samples[i], fm_index: batch.fm_index
  }));
  const cAccumulation = runAccumulatorC(cItems);
  assert.strictEqual(cAccumulation.active_count, batch.expected.active_count, batch.id + ' active count');
  assert.strictEqual(cAccumulation.applied_count, batch.expected.applied_count, batch.id + ' applied count');
  assert.deepStrictEqual(cAccumulation.accumulator, jsAccumulator, batch.id + ' C/JS additive accumulation parity');
  assert.deepStrictEqual(jsPlan.records.map(x => x.original_cable_index),
    batch.expected.original_cable_indices, batch.id + ' stable original route order');
  for (const [key, expected] of Object.entries(batch.expected.accumulator || {})) {
    if (Array.isArray(expected)) {
      expected.forEach((v, i) => close(jsAccumulator[key][i], v,
        batch.id + ' additive accumulator ' + key + '[' + i + ']'));
    } else {
      close(jsAccumulator[key], expected, batch.id + ' additive accumulator ' + key);
    }
  }
}

const identityCables = fixture.identity_case.input_cables.map(numericCable);
const identityJs = A.buildLegacyRoutePlan(identityCables);
const identityC = runC(exe, identityCables);
assert.deepStrictEqual(identityC, identityJs, 'identity C/JS metadata parity');
assert.deepStrictEqual(identityJs.records.filter(x => x.status === 'ACTIVE').map(x => x.original_cable_index),
  fixture.identity_case.expected_accepted_original_indices, 'original cable indices survive filtering');
assert.strictEqual(identityJs.record_count, identityCables.length);
assert.strictEqual(identityJs.active_count, 4);
identityJs.records.filter(x => x.status === 'ACTIVE').forEach((x, i) =>
  close(x.amount, fixture.identity_case.expected_sanitized_amounts[i], 'amount clamp/fallback parity ' + i));

const overLimit = Array.from({ length: M.MAX_CABLES + 1 }, () => numericCable(fixture.cases[0].cable));
const overLimitC = runC(exe, overLimit);
const overLimitJs = A.buildLegacyRoutePlan(overLimit);
assert.deepStrictEqual(overLimitC, overLimitJs, 'cable-bound C/JS parity');
assert.strictEqual(overLimitJs.record_count, M.MAX_CABLES, 'twelve-cable input bound');
assert.strictEqual(overLimitJs.active_count, M.MAX_CABLES);

fs.rmSync(temp, { recursive: true, force: true });
console.log('legacy runtime adapter: 443/443 exhaustive C/JS route classification and metadata checks passed');
console.log('legacy runtime adapter: 8/8 source-tap and destination-transform C/JS metadata cases passed');
console.log('legacy runtime adapter: 8/8 source-derived numeric expected-value cases passed');
console.log('legacy runtime adapter: 8/8 C/JS destination accumulator scaling cases passed');
console.log('legacy runtime adapter: additive multi-route accumulation and order passed');
console.log('legacy runtime adapter: original indices and stable order preserved across disabled/incompatible records');
console.log('legacy runtime adapter: C/JS twelve-cable input bound parity passed');
