'use strict';

const M = require('./m55-worklet.js');

const STATUS = Object.freeze({ DISABLED: 'DISABLED', INCOMPATIBLE: 'INCOMPATIBLE', ACTIVE: 'ACTIVE' });
const SCOPE = Object.freeze({ NONE: 'NONE', GLOBAL: 'GLOBAL', PER_VOICE: 'PER_VOICE' });
const TRANSFORM = Object.freeze({
  NONE: 'NONE',
  CV_OCTAVES: 'CV_OCTAVES',
  LIN_FM_HZ: 'LIN_FM_HZ',
  PWM_DELTA: 'PWM_DELTA',
  VCF_CUTOFF_OCTAVES: 'VCF_CUTOFF_OCTAVES',
  VCA_GAIN_ADD: 'VCA_GAIN_ADD',
  LFO_RATE_HZ: 'LFO_RATE_HZ'
});

function sanitizeAmount(value) {
  const amount = Math.fround(Number(value));
  if (!Number.isFinite(amount)) return 0;
  return Math.max(-1, Math.min(1, amount));
}

function sourceIsVoice(src) {
  return src === M.SRC.VCO1 || src === M.SRC.VCO2 || src === M.SRC.VCO3 ||
    src === M.SRC.EG1 || src === M.SRC.VCF || src === M.SRC.TRIG1;
}

function sourceTapFor(src, dst) {
  if (dst === M.DST.LFO_RATE) {
    switch (src) {
      case M.SRC.VCO1:
      case M.SRC.VCO2:
      case M.SRC.VCO3: return 'GLOBAL_VOICE0_PREVIOUS_OSCILLATOR_SAMPLE';
      case M.SRC.LFO: return 'GLOBAL_PREVIOUS_FRAME_LFO';
      case M.SRC.EG1: return 'GLOBAL_VOICE0_PRE_UPDATE_ENVELOPE';
      case M.SRC.VCF: return 'GLOBAL_VOICE0_PREVIOUS_VCF_SAMPLE';
      case M.SRC.TRIG1: return 'GLOBAL_VOICE0_TRIGGER_BEFORE_DECREMENT';
      case M.SRC.EXT1:
      case M.SRC.EXT2: return 'GLOBAL_EXTERNAL_INPUT';
      default: return 'NONE';
    }
  }
  switch (src) {
    case M.SRC.VCO1:
    case M.SRC.VCO2:
    case M.SRC.VCO3: return 'PER_VOICE_PREVIOUS_OSCILLATOR_SAMPLE';
    case M.SRC.LFO: return 'GLOBAL_CURRENT_FRAME_LFO';
    case M.SRC.EG1: return 'PER_VOICE_CURRENT_ENVELOPE';
    case M.SRC.NOISE: return 'GLOBAL_SHARED_CURRENT_FRAME_NOISE';
    case M.SRC.VCF: return 'PER_VOICE_PREVIOUS_VCF_SAMPLE';
    case M.SRC.TRIG1: return 'PER_VOICE_TRIGGER_0_OR_1';
    case M.SRC.EXT1:
    case M.SRC.EXT2: return 'GLOBAL_EXTERNAL_INPUT';
    default: return 'NONE';
  }
}

function transformFor(dst) {
  if (dst === M.DST.VCO1_1V || dst === M.DST.VCO2_1V || dst === M.DST.VCO3_1V) return TRANSFORM.CV_OCTAVES;
  if (dst === M.DST.VCO1_FM || dst === M.DST.VCO2_FM) return TRANSFORM.LIN_FM_HZ;
  if (dst === M.DST.VCO1_PWM || dst === M.DST.VCO2_PWM || dst === M.DST.VCO3_PWM) return TRANSFORM.PWM_DELTA;
  if (dst === M.DST.VCF_CUT) return TRANSFORM.VCF_CUTOFF_OCTAVES;
  if (dst === M.DST.VCA) return TRANSFORM.VCA_GAIN_ADD;
  if (dst === M.DST.LFO_RATE) return TRANSFORM.LFO_RATE_HZ;
  return TRANSFORM.NONE;
}

function buildLegacyRoutePlan(cables) {
  const input = Array.isArray(cables) ? cables.slice(0, M.MAX_CABLES) : [];
  const records = input.map((cable, index) => {
    const record = {
      original_cable_index: index,
      src: cable && Number.isInteger(cable.src) ? cable.src : 255,
      dst: cable && Number.isInteger(cable.dst) ? cable.dst : 255,
      sig_type: cable && Number.isInteger(cable.type) ? cable.type : 255,
      amount: sanitizeAmount(cable && cable.amount),
      enabled: !!(cable && cable.enabled),
      status: STATUS.DISABLED,
      source_scope: SCOPE.NONE,
      evaluation_scope: SCOPE.NONE,
      source_tap: 'NONE',
      destination_transform: TRANSFORM.NONE
    };
    if (!record.enabled) return record;
    if (!M.cableCompatible(record.src, record.dst, record.sig_type)) {
      record.status = STATUS.INCOMPATIBLE;
      return record;
    }
    record.status = STATUS.ACTIVE;
    record.evaluation_scope = record.dst === M.DST.LFO_RATE ? SCOPE.GLOBAL : SCOPE.PER_VOICE;
    record.source_scope = record.dst === M.DST.LFO_RATE || !sourceIsVoice(record.src)
      ? SCOPE.GLOBAL : SCOPE.PER_VOICE;
    record.source_tap = sourceTapFor(record.src, record.dst);
    record.destination_transform = transformFor(record.dst);
    return record;
  });
  return {
    record_count: records.length,
    active_count: records.filter(x => x.status === STATUS.ACTIVE).length,
    records
  };
}

function addScalar(accumulator, key, contribution) {
  accumulator[key] = Math.fround(Math.fround(accumulator[key] || 0) + Math.fround(contribution));
}
function addArray(accumulator, key, index, contribution) {
  accumulator[key][index] = Math.fround(Math.fround(accumulator[key][index] || 0) + Math.fround(contribution));
}
function createLegacyAccumulator() {
  return {
    cv_octaves: [0, 0, 0], fm_hz: [0, 0, 0], pwm_delta: [0, 0, 0],
    cutoff_mod_octaves: 0, gain_mod: 0, lfo_rate_mod_hz: 0
  };
}
function accumulateLegacyRoute(route, sourceSample, fmIndex, accumulator) {
  if (!route || !accumulator || route.status !== STATUS.ACTIVE) return false;
  const source = Math.fround(sourceSample);
  const amount = Math.fround(sanitizeAmount(route.amount));
  const value = Math.fround(source * amount);
  const dst = route.dst;
  switch (route.destination_transform) {
    case TRANSFORM.CV_OCTAVES: {
      const i = dst === M.DST.VCO1_1V ? 0 : dst === M.DST.VCO2_1V ? 1 : dst === M.DST.VCO3_1V ? 2 : -1;
      if (i < 0) return false;
      addArray(accumulator, 'cv_octaves', i, value);
      return true;
    }
    case TRANSFORM.LIN_FM_HZ: {
      const i = dst === M.DST.VCO1_FM ? 0 : dst === M.DST.VCO2_FM ? 1 : -1;
      if (i < 0 || !Array.isArray(fmIndex)) return false;
      const scaled = Math.fround(Math.fround(value * Math.fround(fmIndex[i])) * Math.fround(240));
      addArray(accumulator, 'fm_hz', i, scaled);
      return true;
    }
    case TRANSFORM.PWM_DELTA: {
      const i = dst === M.DST.VCO1_PWM ? 0 : dst === M.DST.VCO2_PWM ? 1 : dst === M.DST.VCO3_PWM ? 2 : -1;
      if (i < 0) return false;
      addArray(accumulator, 'pwm_delta', i, Math.fround(value * Math.fround(0.45)));
      return true;
    }
    case TRANSFORM.VCF_CUTOFF_OCTAVES:
      if (dst !== M.DST.VCF_CUT) return false;
      addScalar(accumulator, 'cutoff_mod_octaves', Math.fround(value * Math.fround(4)));
      return true;
    case TRANSFORM.VCA_GAIN_ADD:
      if (dst !== M.DST.VCA) return false;
      addScalar(accumulator, 'gain_mod', value);
      return true;
    case TRANSFORM.LFO_RATE_HZ: {
      if (dst !== M.DST.LFO_RATE) return false;
      const lfoSource = Number.isFinite(source) ? Math.max(-1.25, Math.min(1.25, source)) : 0;
      const contribution = Math.fround(Math.fround(Math.fround(lfoSource) * amount) * Math.fround(4));
      addScalar(accumulator, 'lfo_rate_mod_hz', contribution);
      return true;
    }
    default: return false;
  }
}

module.exports = {
  buildLegacyRoutePlan, accumulateLegacyRoute, createLegacyAccumulator,
  STATUS, SCOPE, TRANSFORM
};
