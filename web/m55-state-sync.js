/* M55 StateSync v1: transactional snapshot codec for the existing CC40-54 map.
 * Transport adapter owns port identity and invokes one assembler per input port.
 * This module performs no MIDI I/O and has no browser or platform dependencies. */
(function (root) {
  'use strict';

  const PARAMETER_CCS = Object.freeze(Array.from({ length: 15 }, (_, i) => 40 + i));
  const CC_BEGIN = 55;
  const CC_GENERATION_MSB = 56;
  const CC_GENERATION_LSB = 57;
  const CC_COMMIT = 58;
  const CC_REQUEST = 59;
  const GENERATION_MODULUS = 0x4000;
  const GENERATION_HALF_RANGE = 0x2000;
  const DEFAULT_TIMEOUT_MS = 500;

  const clamp = (v, lo, hi) => Math.min(hi, Math.max(lo, Number.isFinite(v) ? v : lo));
  const quantize = v => Math.round(clamp(v, 0, 1) * 127);
  const statusForChannel = channel => 0xB0 | (channel - 1);

  function encodeParameters(state) {
    if (!state || !Array.isArray(state.vcoHz) || state.vcoHz.length !== 3 ||
        !Array.isArray(state.pulseWidth) || state.pulseWidth.length !== 3 ||
        !Array.isArray(state.mix) || state.mix.length !== 3) {
      throw new TypeError('StateSync v1 requires vcoHz, pulseWidth and mix arrays of length 3');
    }
    const cutoff = quantize(Math.sqrt(clamp((state.cutoffHz - 20) / 17980, 0, 1)));
    const lfo = quantize(Math.sqrt(clamp((state.lfoHz - 0.01) / 29.99, 0, 1)));
    const vco = state.vcoHz.map(v => quantize(Math.sqrt(clamp((v - 20) / 1980, 0, 1))));
    const pw = state.pulseWidth.map(v => quantize((v - 0.05) / 0.90));
    return [
      cutoff,
      quantize(state.resonance / 0.96),
      quantize(state.vcaGain / 2),
      lfo,
      ...vco,
      quantize(state.masterGain / 1.5),
      ...pw,
      quantize(state.noiseMix / 2),
      ...state.mix.map(v => quantize(v / 2))
    ];
  }

  function decodeParameters(values) {
    if (!Array.isArray(values) || values.length !== 15 ||
        values.some(v => !Number.isInteger(v) || v < 0 || v > 127)) {
      throw new TypeError('StateSync v1 requires exactly 15 seven-bit parameter values');
    }
    const n = values.map(v => v / 127);
    const hz = x => 20 + 1980 * x * x;
    return {
      cutoffHz: 20 + 17980 * n[0] * n[0],
      resonance: 0.96 * n[1],
      vcaGain: 2 * n[2],
      lfoHz: 0.01 + 29.99 * n[3] * n[3],
      vcoHz: [hz(n[4]), hz(n[5]), hz(n[6])],
      masterGain: 1.5 * n[7],
      pulseWidth: [0.05 + 0.90 * n[8], 0.05 + 0.90 * n[9], 0.05 + 0.90 * n[10]],
      noiseMix: 2 * n[11],
      mix: [2 * n[12], 2 * n[13], 2 * n[14]]
    };
  }

  function encodeSnapshot(state, generation, channel) {
    const gen = Number(generation);
    const ch = channel === undefined ? 16 : channel;
    if (!Number.isInteger(gen) || gen < 0 || gen >= GENERATION_MODULUS)
      throw new RangeError('generation must be a 14-bit unsigned integer');
    if (!Number.isInteger(ch) || ch < 1 || ch > 16)
      throw new RangeError('MIDI channel must be 1..16');
    const status = statusForChannel(ch);
    const values = encodeParameters(state);
    const messages = [
      { status, cc: CC_BEGIN, value: 1 },
      { status, cc: CC_GENERATION_MSB, value: (gen >> 7) & 0x7f },
      { status, cc: CC_GENERATION_LSB, value: gen & 0x7f }
    ];
    for (let i = 0; i < PARAMETER_CCS.length; i++)
      messages.push({ status, cc: PARAMETER_CCS[i], value: values[i] });
    messages.push({ status, cc: CC_COMMIT, value: 1 });
    return messages;
  }

  function encodeRequest(channel) {
    const ch = channel === undefined ? 16 : channel;
    if (!Number.isInteger(ch) || ch < 1 || ch > 16)
      throw new RangeError('MIDI channel must be 1..16');
    return { status: statusForChannel(ch), cc: CC_REQUEST, value: 1 };
  }

  function isNewerGeneration(candidate, current) {
    if (current === null || current === undefined) return true;
    const delta = (candidate - current + GENERATION_MODULUS) % GENERATION_MODULUS;
    return delta > 0 && delta < GENERATION_HALF_RANGE;
  }

  function nextGeneration(current) {
    return current === null || current === undefined ? 0 : (current + 1) % GENERATION_MODULUS;
  }

  class SnapshotAssembler {
    constructor(options) {
      const o = options || {};
      this.channel = o.channel === undefined ? 15 : o.channel;
      this.timeoutMs = o.timeoutMs === undefined ? DEFAULT_TIMEOUT_MS : o.timeoutMs;
      this.generation = o.generation === undefined ? null : o.generation;
      this.reset();
    }

    reset() {
      this.startedAt = null;
      this.generationMsb = null;
      this.generationLsb = null;
      this.values = new Array(15);
      this.mask = 0;
    }

    push(message, now) {
      const t = Number.isFinite(now) ? now : 0;
      if (!message || message.status !== statusForChannel(this.channel) ||
          !Number.isInteger(message.cc) || !Number.isInteger(message.value) ||
          message.value < 0 || message.value > 127) return { status: 'ignored' };

      if (this.startedAt !== null && t - this.startedAt > this.timeoutMs)
        this.reset();

      if (message.cc === CC_BEGIN) {
        if (message.value !== 1) { this.reset(); return { status: 'invalid' }; }
        this.reset();
        this.startedAt = t;
        return { status: 'started' };
      }
      if (this.startedAt === null) return { status: 'ignored' };

      if (message.cc === CC_GENERATION_MSB) {
        this.generationMsb = message.value;
        return { status: 'staging' };
      }
      if (message.cc === CC_GENERATION_LSB) {
        this.generationLsb = message.value;
        return { status: 'staging' };
      }
      if (message.cc >= 40 && message.cc <= 54) {
        const index = message.cc - 40;
        this.values[index] = message.value;
        this.mask |= (1 << index);
        return { status: 'staging' };
      }
      if (message.cc === CC_COMMIT) {
        const completeMask = (1 << 15) - 1;
        if (message.value !== 1 || this.mask !== completeMask ||
            this.generationMsb === null || this.generationLsb === null) {
          this.reset();
          return { status: 'incomplete' };
        }
        const generation = (this.generationMsb << 7) | this.generationLsb;
        const values = this.values.slice();
        this.reset();
        const state = decodeParameters(values);
        if (generation === this.generation)
          return { status: 'duplicate', generation, state };
        if (!isNewerGeneration(generation, this.generation))
          return { status: 'stale', generation };
        this.generation = generation;
        return { status: 'accepted', generation, state };
      }
      return { status: 'ignored' };
    }

    expire(now) {
      if (this.startedAt !== null && now - this.startedAt > this.timeoutMs) {
        this.reset();
        return true;
      }
      return false;
    }
  }

  class GenerationAckAssembler {
    constructor(options) {
      const o = options || {};
      this.channel = o.channel === undefined ? 15 : o.channel;
      this.reset();
    }

    reset() {
      this.generationMsb = null;
      this.generationLsb = null;
    }

    push(message) {
      if (!message || message.status !== statusForChannel(this.channel) ||
          !Number.isInteger(message.cc) || !Number.isInteger(message.value) ||
          message.value < 0 || message.value > 127) return { status: 'ignored' };
      if (message.cc === CC_GENERATION_MSB) {
        this.generationMsb = message.value;
        return { status: 'staging' };
      }
      if (message.cc === CC_GENERATION_LSB) {
        this.generationLsb = message.value;
        return { status: 'staging' };
      }
      if (message.cc === CC_COMMIT && message.value === 2) {
        if (this.generationMsb === null || this.generationLsb === null) {
          this.reset();
          return { status: 'incomplete' };
        }
        const generation = (this.generationMsb << 7) | this.generationLsb;
        this.reset();
        return { status: 'acknowledged', generation };
      }
      return { status: 'ignored' };
    }
  }

  const api = Object.freeze({
    PARAMETER_CCS, CC_BEGIN, CC_GENERATION_MSB, CC_GENERATION_LSB,
    CC_COMMIT, CC_REQUEST, GENERATION_MODULUS, encodeParameters,
    decodeParameters, encodeSnapshot, encodeRequest, isNewerGeneration,
    nextGeneration, SnapshotAssembler, GenerationAckAssembler
  });
  root.M55STATESYNC = api;
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
})(typeof globalThis !== 'undefined' ? globalThis : this);
