/* M55 DSP – AudioWorklet engine v0.5 (JS port of dsp-c/m55_dsp.c, v0.3.1 semantics)
 *
 * Deviations from the C reference (all deliberate, all listed in review/FINDINGS.md):
 *   D1 ladder filter: cutoff is capped so the per-step coefficient g <= G_MAX (explicit
 *      integrator is not stable above that; C version saturates at fs = 22.05 kHz).
 *   D2 voice stealing: prefers voices already in RELEASE (oldest first) before held notes.
 *   D3 retrigger / steal: envelope restarts from its CURRENT level (no click to 0).
 *   D4 poly<->mono switch and 'panic' release all voices (no stuck gates).
 * Additions in v0.5 (not in C): lfoWave/lfoPitch(PMD)/lfoAmp(AMD) patch fields, pitch bend, timed events (message.f = target frame),
 *   EXT1/EXT2 external CV sources (960 rows 2/3),
 *   glide (portamento), mix[3] (per-VCO level), noiseMix (noise into the mixer). Defaults reproduce the C output exactly.
 * The same file runs in an AudioWorkletGlobalScope and in Node (module.exports) for tests.
 */
'use strict';

const M55 = (() => {
  const MAX_VOICES = 8, MAX_CABLES = 12;
  const LIN_FM_MAX_HZ = 240, VCF_MOD_OCTAVES = 4;
  const G_MAX = 0.7;
  const WAVE = { SINE: 0, TRIANGLE: 1, SAW: 2, RECT: 3, COUNT: 4 };
  const NOISE = { WHITE: 0, PINK: 1, COUNT: 2 };
  const ENV = { IDLE: 0, ATTACK: 1, DECAY: 2, SUSTAIN: 3, RELEASE: 4 };
  const SRC = { VCO1: 0, VCO2: 1, VCO3: 2, LFO: 3, EG1: 4, NOISE: 5, VCF: 6, TRIG1: 7, EXT1: 8, EXT2: 9, EG2: 10, COUNT: 11 };
  const ENV_MODEL = { LEGACY_ADSR: 0, DUAL_911: 1 };
  const DST = { VCO1_1V: 0, VCO1_FM: 1, VCO2_1V: 2, VCO2_FM: 3, VCO3_1V: 4, VCF_CUT: 5, VCA: 6, LFO_RATE: 7, VCO1_PWM: 8, VCO2_PWM: 9, VCO3_PWM: 10, VCO3_FM: 11, VCO2_SYNC: 12, VCO3_SYNC: 13, COUNT: 14 };
  const SIG = { AUDIO: 0, CV: 1, GATE: 2, TRIGGER: 3, COUNT: 4 };
  const TWO_PI = 2 * Math.PI;

  const isf = Number.isFinite;
  const clampF = (x, lo, hi, fb) => (!isf(x) ? fb : x < lo ? lo : x > hi ? hi : x);
  const boundStereoSide = (center, side) => {
    const c = clampF(center, -1, 1, 0);
    const limit = Math.max(0, 1 - Math.abs(c));
    return clampF(side, -limit, limit, 0);
  };
  const wrap = (x) => { if (!isf(x)) return 0; x = x - Math.floor(x); return x >= 1 ? 0 : x; };

  function polyBlep(t, dt) {
    if (!(dt > 1e-6) || !isf(dt)) return 0;
    if (t < dt) { t /= dt; return t + t - t * t - 1; }
    if (t > 1 - dt) { t = (t - 1) / dt; return t * t + t + t + 1; }
    return 0;
  }
  /* D6 (JS only, this.cal): 4-sample band-limiting (cubic B-spline kernel) instead of the 2-sample polyBLEP; BLAMP for the triangle.
     Residual for a unit step is r(x); returned value is 2*r (step height 2), same convention as polyBlep(). */
  let HQ = true;
  function blep4(t, dt) {
    if (!(dt > 1e-6) || dt > 0.24) return polyBlep(t, dt);
    let x, r;
    if (t < 2 * dt) { x = t / dt; r = x < 1 ? -(0.5 - 2 * x / 3 + x * x * x / 3 - x * x * x * x / 8) : -Math.pow(2 - x, 4) / 24; }
    else if (t > 1 - 2 * dt) { x = (t - 1) / dt; r = x > -1 ? 0.5 + 2 * x / 3 - x * x * x / 3 - x * x * x * x / 8 : Math.pow(x + 2, 4) / 24; }
    else return 0;
    return 2 * r;
  }
  function blamp4(t, dt) {                   /* residual of a unit-slope kink, in samples; even in x */
    let x;
    if (t < 2 * dt) x = t / dt; else if (t > 1 - 2 * dt) x = (1 - t) / dt; else return 0;
    if (x < 1) return 7 / 30 - x / 2 + x * x / 3 - x * x * x * x / 12 + x * x * x * x * x / 40;
    return 4 / 15 - 2 * x / 3 + 2 * x * x / 3 - x * x * x / 3 + x * x * x * x / 12 - x * x * x * x * x / 120;
  }
  function oscillator(phase, dt, wave, pulseWidth) {
    const p = wrap(phase);
    const d = clampF(dt, 0, 0.49, 0);
    const pw = clampF(pulseWidth, 0.05, 0.95, 0.5);
    switch (wave) {
      case WAVE.SINE: return Math.sin(TWO_PI * p);
      case WAVE.TRIANGLE: {
        let y = 1 - 4 * Math.abs(p - 0.5);
        if (HQ && d > 1e-6 && d <= 0.24) y += 8 * d * (blamp4(p, d) - blamp4(wrap(p + 0.5), d));
        return y;
      }
      case WAVE.SAW: return clampF(2 * p - 1 - (HQ ? blep4(p, d) : polyBlep(p, d)), -1.25, 1.25, 0);
      case WAVE.RECT: {
        const B = HQ ? blep4 : polyBlep;
        let y = p < pw ? 1 : -1;
        y += B(p, d);
        y -= B(wrap(p + 1 - pw), d);
        return clampF(y, -1.25, 1.25, 0);
      }
      default: return 0;
    }
  }

  function lfoShape(ph, w) {
    switch (w) { case 1: return 1 - 4 * Math.abs(ph - 0.5); case 2: return 2 * ph - 1; case 3: return ph < 0.5 ? 1 : -1; default: return Math.sin(TWO_PI * ph); }
  }

  function cableCompatible(src, dst, type) {
    if (!(src >= 0 && src < SRC.COUNT) || !(dst >= 0 && dst < DST.COUNT) || !(type >= 0 && type < SIG.COUNT)) return false;
    switch (type) {
      case SIG.AUDIO:
        return (src === SRC.VCO1 || src === SRC.VCO2 || src === SRC.VCO3 || src === SRC.NOISE || src === SRC.VCF) &&
               (dst === DST.VCO1_FM || dst === DST.VCO2_FM || dst === DST.VCO3_FM || dst === DST.VCF_CUT || dst === DST.VCA);
      case SIG.CV:
        if (dst === DST.LFO_RATE) return src === SRC.LFO || src === SRC.EG1 || src === SRC.VCF || src === SRC.TRIG1 || src === SRC.EXT1 || src === SRC.EXT2 ||
                                         src === SRC.VCO1 || src === SRC.VCO2 || src === SRC.VCO3;
        return (src === SRC.LFO || src === SRC.EG1 || src === SRC.EG2 || src === SRC.VCO1 || src === SRC.VCO2 || src === SRC.VCO3 || src === SRC.VCF || src === SRC.EXT1 || src === SRC.EXT2) &&
               (dst === DST.VCO1_1V || dst === DST.VCO2_1V || dst === DST.VCO3_1V || dst === DST.VCO1_PWM || dst === DST.VCO2_PWM || dst === DST.VCO3_PWM || dst === DST.VCF_CUT || dst === DST.VCA) &&
               (src !== SRC.EG2 || dst === DST.VCA);
      case SIG.GATE:
        return (src === SRC.LFO || src === SRC.EG1 || src === SRC.TRIG1) &&
               (dst === DST.VCF_CUT || dst === DST.VCA || dst === DST.LFO_RATE);
      case SIG.TRIGGER:
        if (dst === DST.VCO2_SYNC) return src === SRC.VCO1;
        if (dst === DST.VCO3_SYNC) return src === SRC.VCO1 || src === SRC.VCO2;
        return (src === SRC.LFO || src === SRC.EG1 || src === SRC.TRIG1) &&
               (dst === DST.VCF_CUT || dst === DST.VCA || dst === DST.LFO_RATE);
      default: return false;
    }
  }
  /* UI helper: first signal type that makes (src,dst) legal, or -1. */
  function cableType(src, dst) {
    for (const t of [SIG.CV, SIG.AUDIO, SIG.TRIGGER, SIG.GATE]) if (cableCompatible(src, dst, t)) return t;
    return -1;
  }

  /* 911 five-stage contour; state is caller-owned so EG-A and EG-B never share timing. */
  const ENV911 = { IDLE: 0, DELAY: 1, ATTACK: 2, DECAY: 3, SUSTAIN: 4, RELEASE: 5 };
  function new911State() {
    return { level: 0, segmentStart: 0, releaseStart: 0, elapsed: 0, stage: ENV911.IDLE, gatePrev: false, triggerPrev: false };
  }
  function process911(s, p, gate, trigger, dt) {
    if (!s || !p) return 0;
    const d = clampF(+p.delay, 0, 10, 0), a = clampF(+p.attack, 0, 10, 0);
    const dc = clampF(+p.decay, 0, 10, 0), sus = clampF(+p.sustain, 0, 1, 0);
    const r = clampF(+p.release, 0, 10, 0), step = clampF(+dt, 0, 0.01, 0);
    const gateRise = !!gate && !s.gatePrev, trigRise = !!trigger && !s.triggerPrev, gateFall = !gate && s.gatePrev;
    s.gatePrev = !!gate; s.triggerPrev = !!trigger;
    if (gateRise || (trigRise && gate)) { s.elapsed = 0; s.segmentStart = s.level; s.stage = d > 0 ? ENV911.DELAY : ENV911.ATTACK; }
    if (gateFall && s.stage === ENV911.DELAY && s.level <= 0.000001) {
      s.level = 0; s.elapsed = 0; s.stage = ENV911.IDLE;
    } else if (gateFall && s.stage !== ENV911.IDLE && s.stage !== ENV911.RELEASE) {
      s.releaseStart = s.level; s.elapsed = 0; s.stage = ENV911.RELEASE;
    }
    switch (s.stage) {
      case ENV911.DELAY:
        s.elapsed += step;
        if (s.elapsed >= d) { s.elapsed = 0; s.segmentStart = s.level; s.stage = ENV911.ATTACK; }
        break;
      case ENV911.ATTACK:
        if (a <= 0) { s.level = 1; s.elapsed = 0; s.stage = ENV911.DECAY; }
        else { const attackDuration = a * (1 - s.segmentStart); if (attackDuration <= 0) { s.level = 1; s.elapsed = 0; s.stage = ENV911.DECAY; } else { s.elapsed += step; const t = clampF(s.elapsed / attackDuration, 0, 1, 1); s.level = s.segmentStart + (1 - s.segmentStart) * t; if (t >= 1) { s.level = 1; s.elapsed = 0; s.stage = ENV911.DECAY; } } }
        break;
      case ENV911.DECAY:
        if (dc <= 0) { s.level = sus; s.stage = gate ? ENV911.SUSTAIN : ENV911.RELEASE; s.elapsed = 0; if (!gate) s.releaseStart = s.level; }
        else { s.elapsed += step; const t = clampF(s.elapsed / dc, 0, 1, 1); s.level = 1 + (sus - 1) * t; if (t >= 1) { s.level = sus; s.elapsed = 0; s.stage = gate ? ENV911.SUSTAIN : ENV911.RELEASE; } }
        break;
      case ENV911.SUSTAIN:
        if (gate) s.level = sus; else { s.releaseStart = s.level; s.elapsed = 0; s.stage = ENV911.RELEASE; }
        break;
      case ENV911.RELEASE:
        if (r <= 0) { s.level = 0; s.stage = ENV911.IDLE; s.elapsed = 0; }
        else { s.elapsed += step; const t = clampF(s.elapsed / r, 0, 1, 1); s.level = s.releaseStart * (1 - t); if (t >= 1 || s.level <= 0.000001) { s.level = 0; s.stage = ENV911.IDLE; s.elapsed = 0; } }
        break;
      default: s.level = 0; s.stage = ENV911.IDLE; s.elapsed = 0;
    }
    s.level = clampF(s.level, 0, 1, 0);
    return s.level;
  }

  /* System 55 module primitives; scalar arguments avoid per-sample allocations. */
  function mixer984(in1, in2, in3, in4) {
    const sum = (isf(in1) ? in1 : 0) + (isf(in2) ? in2 : 0) +
                (isf(in3) ? in3 : 0) + (isf(in4) ? in4 : 0);
    return isf(sum) ? sum : 0;
  }
  function vca902(baseGain, envelope, velocity, modulation, exponential) {
    let gain = clampF(baseGain * envelope * velocity + modulation, 0, 1.5, 0);
    if (exponential) gain *= gain;
    return gain;
  }

  function defaultPatch() {
    return sanitizePatch({
      name: 'M55_INIT', poly: true, octave: 0, master: 0.75,
      envModel: ENV_MODEL.LEGACY_ADSR,
      egA: { delay: 0, attack: 0.01, decay: 0.2, sustain: 0.7, release: 0.25 },
      egB: { delay: 0, attack: 0.01, decay: 0.2, sustain: 0.7, release: 0.25 },
      wave: [WAVE.SAW, WAVE.TRIANGLE, WAVE.SINE], baseHz: [440, 440, 440], fine: [0, 0, 0], pw: [0.5, 0.5, 0.5], fmIndex: [0.25, 0.25, 0.25],
      lfoHz: 4, noise: NOISE.WHITE, attack: 0.01, decay: 0.2, sustain: 0.7, release: 0.25,
      cutoff: 1800, res: 0.25, vcaExp: true, vcaGain: 0.8,
      lfoWave: 0, lfoPitch: 0, lfoAmp: 0,
      cables: [{ src: SRC.EG1, dst: DST.VCF_CUT, type: SIG.CV, amount: 0.45, enabled: true }],
    });
  }
  function sanitizePatch(s) {
    const p = {};
    p.name = String(s.name || 'PATCH').slice(0, 15);
    p.poly = !!s.poly;
    p.octave = Math.round(clampF(+s.octave, -4, 4, 0));
    p.master = clampF(+s.master, 0, 2, 0);
    p.lfoHz = clampF(+s.lfoHz, 0.01, 30, 4);
    p.noise = (s.noise === 0 || s.noise === 1) ? s.noise : NOISE.WHITE;
    p.attack = clampF(+s.attack, 0.0005, 10, 0.01);
    p.decay = clampF(+s.decay, 0.001, 10, 0.2);
    p.sustain = clampF(+s.sustain, 0, 1, 0);
    p.release = clampF(+s.release, 0.001, 10, 0.25);
    p.envModel = s.envModel === ENV_MODEL.DUAL_911 ? ENV_MODEL.DUAL_911 : ENV_MODEL.LEGACY_ADSR;
    const egA = s.egA || {}, egB = s.egB || {};
    p.egA = { delay: Math.fround(clampF(+egA.delay, 0, 10, 0)), attack: Math.fround(clampF(+egA.attack, 0, 10, p.attack)), decay: Math.fround(clampF(+egA.decay, 0, 10, p.decay)), sustain: Math.fround(clampF(+egA.sustain, 0, 1, p.sustain)), release: Math.fround(clampF(+egA.release, 0, 10, p.release)) };
    p.egB = { delay: Math.fround(clampF(+egB.delay, 0, 10, 0)), attack: Math.fround(clampF(+egB.attack, 0, 10, p.attack)), decay: Math.fround(clampF(+egB.decay, 0, 10, p.decay)), sustain: Math.fround(clampF(+egB.sustain, 0, 1, p.sustain)), release: Math.fround(clampF(+egB.release, 0, 10, p.release)) };
    p.cutoff = clampF(+s.cutoff, 20, 18000, 1000);
    p.res = clampF(+s.res, 0, 0.96, 0);
    p.vcaExp = !!s.vcaExp;
    p.vcaGain = clampF(+s.vcaGain, 0, 2, 0);
    p.lfoWave = Math.round(clampF(+s.lfoWave, 0, 3, 0));   /* 0 sine 1 tri 2 saw 3 square */
    p.lfoPitch = clampF(+s.lfoPitch, 0, 2, 0);              /* PMD: 1.0 = +-0.5 octave */
    p.lfoAmp = clampF(+s.lfoAmp, 0, 2, 0);                  /* AMD: 1.0 = full tremolo */
    p.glide = clampF(+s.glide, 0, 5, 0);                    /* portamento time in s (0 = off) */
    p.noiseMix = clampF(+s.noiseMix, 0, 2, 0);              /* noise level into the mixer */
    p.mix = [];
    p.wave = []; p.baseHz = []; p.fine = []; p.pw = []; p.fmIndex = [];
    for (let i = 0; i < 3; i++) {
      const w = s.wave && s.wave[i];
      p.wave[i] = (w >= 0 && w < WAVE.COUNT && Number.isInteger(w)) ? w : WAVE.SAW;
      p.baseHz[i] = clampF(s.baseHz && +s.baseHz[i], 1, 10000, 440);
      p.fine[i] = clampF(s.fine && +s.fine[i], -100, 100, 0);
      p.pw[i] = clampF(s.pw && +s.pw[i], 0.05, 0.95, 0.5);
      p.fmIndex[i] = clampF(s.fmIndex && +s.fmIndex[i], 0, 16, 0);
      p.mix[i] = clampF(s.mix && s.mix[i] !== undefined ? +s.mix[i] : 1, 0, 2, 1);
    }
    p.cables = [];
    for (const c of (s.cables || []).slice(0, MAX_CABLES)) {
      if (!c || !c.enabled || !cableCompatible(c.src, c.dst, c.type)) continue;
      p.cables.push({ src: c.src, dst: c.dst, type: c.type, amount: clampF(+c.amount, -1, 1, 0), enabled: true });
    }
    return p;
  }
  
  function noteToFreq(note, octave, cents, cvOct, baseHz) {
    const base = (isf(baseHz) && baseHz > 1 && baseHz < 10000) ? baseHz : 440;
    const semis = (note - 69) + clampF(octave, -4, 4, 0) * 12 + clampF(cents, -100, 100, 0);
    const hz = base * Math.pow(2, semis / 12 + clampF(cvOct, -8, 8, 0));
    return clampF(hz, 0.01, 20000, 440);
  }

  function newVoice() {
    return { phase: [0, 0, 0], prevOsc: [0, 0, 0], envLevel: 0, relStart: 0, stage: ENV.IDLE, note: 0, vel: 0, gate: false,
             trigRem: 0, age: 0, pitch: 0, pitchSet: false, s: [0, 0, 0, 0], fbPrev: 0, inPrev: 0, outPrev: 0,
             egAState: new911State(), egBState: new911State(), egALevel: 0, egBLevel: 0 };
  }
  function voiceIdle(v, p) {
    return !v.gate && (p.envModel === ENV_MODEL.DUAL_911
      ? v.egAState.stage === ENV911.IDLE && v.egBState.stage === ENV911.IDLE
      : v.stage === ENV.IDLE);
  }
  function ensureDual911(p) {
    if (p.envModel === ENV_MODEL.DUAL_911) return;
    p.envModel = ENV_MODEL.DUAL_911;
    p.egA = Object.assign({}, p.egA || { delay: 0 }, { attack: p.attack, decay: p.decay, sustain: p.sustain, release: p.release });
    p.egB = Object.assign({}, p.egB || { delay: 0 }, { attack: p.attack, decay: p.decay, sustain: p.sustain, release: p.release });
  }

  class Engine {
    constructor(sampleRate) {
      this.fs = (isf(sampleRate) && sampleRate > 1000 && sampleRate <= 192000) ? sampleRate : 48000;
      this.patch = defaultPatch();
      this.voices = Array.from({ length: MAX_VOICES }, newVoice);
      this.clock = 0; this.lfoPhase = 0; this.lfoPrev = 0;
      this.cal = true; this.kMax = 4.5; this.rng = 0x55921A04; this.pink = new Array(7).fill(0);
      this.lastPoly = this.patch.poly; this.bend = 0; this.ext = [0, 0];
    }
    setExt(i, v) { if (i === 0 || i === 1) this.ext[i] = clampF(+v, -1, 1, 0); }   /* external CV inputs (sequencer rows 2/3) */
    setBend(semitones) { this.bend = clampF(+semitones, -24, 24, 0); }
    setPatch(raw) {
      const np = sanitizePatch(raw);
      if (np.poly !== this.lastPoly) this.panic(); /* D4 */
      this.lastPoly = np.poly;
      this.patch = np;
    }
    panic() {
      for (const v of this.voices) { v.gate = false; if (v.stage !== ENV.IDLE && v.stage !== ENV.RELEASE) { v.relStart = clampF(v.envLevel, 0, 1, 0); v.stage = ENV.RELEASE; } }
    }
    noteOn(note, velocity) {
      const p = this.patch;
      if (!(note >= 0 && note <= 127) || !(velocity >= 1 && velocity <= 127)) return;
      let idx = 0;
      if (p.poly) {
        idx = -1;
        for (let i = 0; i < MAX_VOICES; i++) if (voiceIdle(this.voices[i], p)) { idx = i; break; }
        if (idx < 0) { /* D2: oldest releasing voice first, else oldest held */
          let best = -1;
          for (let i = 0; i < MAX_VOICES; i++) {
            const v = this.voices[i]; if (v.gate) continue;
            if (best < 0 || ageOlder(v.age, this.voices[best].age)) best = i;
          }
          if (best < 0) { best = 0; for (let i = 1; i < MAX_VOICES; i++) if (ageOlder(this.voices[i].age, this.voices[best].age)) best = i; }
          idx = best;
        }
      }
      const v = this.voices[idx];
      const wasIdle = voiceIdle(v, p);
      if (wasIdle) { v.s = [0, 0, 0, 0]; v.fbPrev = v.inPrev = v.outPrev = 0; v.phase = [0, 0, 0]; v.prevOsc = [0, 0, 0]; v.envLevel = 0; }
      /* D3: do not reset envLevel when stealing/retriggering */
      /* glide (portamento): mono glides from the last pitch, poly only when a voice is stolen */
      if (!(p.glide > 0) || !v.pitchSet || (p.poly && wasIdle)) v.pitch = note;
      v.pitchSet = true;
      v.note = note; v.vel = velocity / 127; v.gate = true; v.stage = ENV.ATTACK; v.relStart = 0;
      if (p.envModel === ENV_MODEL.DUAL_911 && wasIdle) { v.egAState = new911State(); v.egBState = new911State(); v.egALevel = v.egBLevel = 0; }
      if (p.envModel === ENV_MODEL.DUAL_911) { v.egAState.triggerPrev = false; v.egBState.triggerPrev = false; }
      v.trigRem = Math.max(1, Math.floor(0.001 * this.fs + 0.5));
      v.age = (++this.clock) >>> 0;
    }
    noteOff(note) {
      const count = this.patch.poly ? MAX_VOICES : 1;
      for (let i = 0; i < count; i++) {
        const v = this.voices[i];
        if (v.gate && v.note === note) {
          v.gate = false;
          if (v.stage !== ENV.IDLE && v.stage !== ENV.RELEASE) { v.relStart = clampF(v.envLevel, 0, 1, 0); v.stage = ENV.RELEASE; }
        }
      }
    }
    envStep(v, dt) {
      const p = this.patch, step = dt;
      if (!v.gate && v.stage !== ENV.IDLE && v.stage !== ENV.RELEASE) { v.relStart = clampF(v.envLevel, 0, 1, 0); v.stage = ENV.RELEASE; }
      switch (v.stage) {
        case ENV.ATTACK: v.envLevel += step / p.attack; if (v.envLevel >= 1) { v.envLevel = 1; v.stage = ENV.DECAY; } break;
        case ENV.DECAY: v.envLevel -= (1 - p.sustain) * step / p.decay; if (v.envLevel <= p.sustain) { v.envLevel = p.sustain; v.stage = ENV.SUSTAIN; } break;
        case ENV.SUSTAIN: v.envLevel = p.sustain; break;
        case ENV.RELEASE:
          v.envLevel -= v.relStart * step / p.release;
          if (v.envLevel <= 0.0001 || !isf(v.envLevel)) { v.envLevel = 0; v.relStart = 0; v.stage = ENV.IDLE; }
          break;
        default: v.envLevel = 0;
      }
      return clampF(v.envLevel, 0, 1, 0);
    }
    ladder(v, input, cutoff, res) {
      const ir = this.fs * 2;
      /* D5 (JS only): this.cal=true makes the nominal cutoff the real -6 dB/pole corner: the C reference uses
         g=tan(pi*fc/ir) in a forward-Euler stage, which puts the real corner about 1 octave under the label. */
      const cal = this.cal !== false;
      const fcMax = cal ? Math.min(0.45 * ir, -Math.log(1 - G_MAX) * ir / (2 * Math.PI)) : Math.min(0.45 * ir, (ir / Math.PI) * Math.atan(G_MAX)); /* D1 */
      const fc = clampF(cutoff, 20, fcMax, 1000);
      const g = cal ? 1 - Math.exp(-2 * Math.PI * fc / ir) : Math.tan(Math.PI * fc / ir);
      const k = clampF(res * (cal ? this.kMax : 3.85), 0, 4.6, 0);
      const xs = [0.5 * (v.inPrev + input), input], ys = [0, 0], s = v.s;
      for (let j = 0; j < 2; j++) {
        const u = Math.tanh(clampF(xs[j] - k * v.fbPrev, -4, 4, 0));
        let a = s[0] + g * (u - Math.tanh(s[0]));
        s[0] = clampF(a, -2, 2, 0);
        for (let i = 1; i < 4; i++) { a = s[i] + g * (Math.tanh(s[i - 1]) - Math.tanh(s[i])); s[i] = clampF(a, -2, 2, 0); }
        v.fbPrev = s[3]; ys[j] = s[3];
      }
      v.inPrev = input; v.outPrev = 0.5 * (ys[0] + ys[1]);
      return v.outPrev;
    }
    noise() {
      let x = this.rng || 0x55921A04;
      x ^= x << 13; x ^= x >>> 17; x ^= x << 5; x >>>= 0; this.rng = x;
      const white = (x & 0x00ffffff) / 8388608 - 1;
      if (this.patch.noise === NOISE.WHITE) return white;
      const b = this.pink;
      b[0] = 0.99886 * b[0] + white * 0.0555179; b[1] = 0.99332 * b[1] + white * 0.0750759;
      b[2] = 0.96900 * b[2] + white * 0.1538520; b[3] = 0.86650 * b[3] + white * 0.3104856;
      b[4] = 0.55000 * b[4] + white * 0.5329522; b[5] = -0.7616 * b[5] - white * 0.0168980;
      const y = (b[0] + b[1] + b[2] + b[3] + b[4] + b[5] + b[6] + white * 0.5362) * 0.11;
      b[6] = white * 0.115926;
      return clampF(y, -1.25, 1.25, 0);
    }
    render(out, n, off = 0, rightOut = null) {
      HQ = this.cal !== false;
      const p = this.patch, fs = this.fs, dt = 1 / fs, cables = p.cables;
      const vlimit = p.poly ? MAX_VOICES : 1;
      for (let f = 0; f < n; f++) {
        let lfoMod = 0;
        const v0 = this.voices[0];
        for (const c of cables) {
          if (c.dst !== DST.LFO_RATE) continue;
          let src = 0;
          switch (c.src) {
            case SRC.EG1: src = p.envModel === ENV_MODEL.DUAL_911 ? v0.egALevel : v0.envLevel; break;
            case SRC.EG2: src = v0.egBLevel; break;
            case SRC.LFO: src = this.lfoPrev; break;
            case SRC.VCF: src = v0.outPrev; break;
            case SRC.TRIG1: src = v0.trigRem ? 1 : 0; break;
            case SRC.EXT1: src = this.ext[0]; break; case SRC.EXT2: src = this.ext[1]; break;
            case SRC.VCO1: src = v0.prevOsc[0]; break;
            case SRC.VCO2: src = v0.prevOsc[1]; break;
            case SRC.VCO3: src = v0.prevOsc[2]; break;
          }
          lfoMod += clampF(src, -1.25, 1.25, 0) * clampF(c.amount, -1, 1, 0) * 4;
        }
        const lfoHz = clampF(p.lfoHz + lfoMod, 0.01, 30, 4);
        this.lfoPhase = wrap(this.lfoPhase + lfoHz * dt);
        const lfo = lfoShape(this.lfoPhase, p.lfoWave);
        this.lfoPrev = lfo;
        const noise = this.noise();
        let mix = 0, mixL = 0, mixR = 0, active = 0;
        for (let vi = 0; vi < vlimit; vi++) {
          const v = this.voices[vi];
          const trig = v.trigRem ? 1 : 0;
          if (v.trigRem) v.trigRem--;
          const dual911 = p.envModel === ENV_MODEL.DUAL_911;
          const env = dual911 ? 0 : this.envStep(v, dt);
          const egA = dual911 ? process911(v.egAState, p.egA, v.gate, trig > 0, Math.fround(dt)) : env;
          const egB = dual911 ? process911(v.egBState, p.egB, v.gate, trig > 0, Math.fround(dt)) : env;
          v.egALevel = egA; v.egBLevel = egB;
          if (dual911 ? (!v.gate && v.egAState.stage === ENV911.IDLE && v.egBState.stage === ENV911.IDLE) : (v.stage === ENV.IDLE && !v.gate)) continue;
          active++;
          let cv0 = 0, cv1 = 0, cv2 = 0, fm0 = 0, fm1 = 0, fm2 = 0, pw0 = 0, pw1 = 0, pw2 = 0, cutMod = 0, gainMod = 0;
          let syncVco2FromVco1 = false, syncVco3FromVco1 = false, syncVco3FromVco2 = false;
          for (const c of cables) {
            if (c.dst === DST.LFO_RATE) continue;
            if (c.type === SIG.TRIGGER && Math.abs(c.amount) > 1e-6) {
              if (c.dst === DST.VCO2_SYNC && c.src === SRC.VCO1) syncVco2FromVco1 = true;
              if (c.dst === DST.VCO3_SYNC && c.src === SRC.VCO1) syncVco3FromVco1 = true;
              if (c.dst === DST.VCO3_SYNC && c.src === SRC.VCO2) syncVco3FromVco2 = true;
              if (c.dst === DST.VCO2_SYNC || c.dst === DST.VCO3_SYNC) continue;
            }
            let src;
            switch (c.src) {
              case SRC.VCO1: src = v.prevOsc[0]; break; case SRC.VCO2: src = v.prevOsc[1]; break; case SRC.VCO3: src = v.prevOsc[2]; break;
              case SRC.LFO: src = lfo; break; case SRC.EG1: src = egA; break; case SRC.EG2: src = egB; break; case SRC.NOISE: src = noise; break;
              case SRC.VCF: src = v.outPrev; break; case SRC.TRIG1: src = trig; break;
              case SRC.EXT1: src = this.ext[0]; break; case SRC.EXT2: src = this.ext[1]; break; default: continue;
            }
            const val = src * c.amount;
            switch (c.dst) {
              case DST.VCO1_1V: cv0 += val; break; case DST.VCO2_1V: cv1 += val; break; case DST.VCO3_1V: cv2 += val; break;
              case DST.VCO1_FM: fm0 += val * p.fmIndex[0] * LIN_FM_MAX_HZ; break;
              case DST.VCO2_FM: fm1 += val * p.fmIndex[1] * LIN_FM_MAX_HZ; break;
              case DST.VCO3_FM: fm2 += val * p.fmIndex[2] * LIN_FM_MAX_HZ; break;
              case DST.VCO1_PWM: pw0 += val * 0.45; break;
              case DST.VCO2_PWM: pw1 += val * 0.45; break;
              case DST.VCO3_PWM: pw2 += val * 0.45; break;
              case DST.VCF_CUT: cutMod += val * VCF_MOD_OCTAVES; break;
              case DST.VCA: gainMod += val; break;
            }
          }
          if (p.glide > 0) v.pitch += (v.note - v.pitch) * (1 - Math.exp(-dt * 4 / p.glide)); else v.pitch = v.note;
          const pm = lfo * p.lfoPitch * 0.5;
          /* Keep this per-sample oscillator path allocation-free: no temporary
             arrays/iterators are created for phase steps or sync-wrap flags. */
          const pitch = v.pitch + this.bend;
          const step0 = clampF(noteToFreq(pitch, p.octave, p.fine[0], cv0 + pm, p.baseHz[0]) + fm0, 0.01, 0.45 * fs, 440) / fs;
          const step1 = clampF(noteToFreq(pitch, p.octave, p.fine[1], cv1 + pm, p.baseHz[1]) + fm1, 0.01, 0.45 * fs, 440) / fs;
          const step2 = clampF(noteToFreq(pitch, p.octave, p.fine[2], cv2 + pm, p.baseHz[2]) + fm2, 0.01, 0.45 * fs, 440) / fs;

          const phase0 = v.phase[0], next0 = phase0 + step0, wrap0 = next0 >= 1;
          const pulse0 = clampF(p.pw[0] + pw0, 0.05, 0.95, p.pw[0]);
          v.prevOsc[0] = oscillator(phase0, step0, p.wave[0], pulse0);
          v.phase[0] = wrap(next0);

          const phase1 = syncVco2FromVco1 && wrap0 ? 0 : v.phase[1];
          const next1 = phase1 + step1, wrap1 = next1 >= 1;
          const pulse1 = clampF(p.pw[1] + pw1, 0.05, 0.95, p.pw[1]);
          v.prevOsc[1] = oscillator(phase1, step1, p.wave[1], pulse1);
          v.phase[1] = wrap(next1);

          const syncVco3 = (syncVco3FromVco1 && wrap0) || (syncVco3FromVco2 && wrap1);
          const phase2 = syncVco3 ? 0 : v.phase[2];
          const next2 = phase2 + step2;
          const pulse2 = clampF(p.pw[2] + pw2, 0.05, 0.95, p.pw[2]);
          v.prevOsc[2] = oscillator(phase2, step2, p.wave[2], pulse2);
          v.phase[2] = wrap(next2);

          const sum = mixer984(v.prevOsc[0] * p.mix[0], v.prevOsc[1] * p.mix[1], v.prevOsc[2] * p.mix[2], noise * p.noiseMix) / 3;
          const cutoff = clampF(p.cutoff * Math.pow(2, clampF(cutMod, -8, 8, 0)), 20, 18000, 1000);
          const filtered = this.ladder(v, sum, cutoff, p.res);
          let gain = vca902(p.vcaGain, dual911 ? egB : env, v.vel, gainMod, p.vcaExp);
          if (p.lfoAmp > 0) gain *= 1 - p.lfoAmp * 0.5 * (1 + lfo);
          const voiceSample = filtered * gain;
          mix += voiceSample;
          if (rightOut) {
            /* Match the native renderer's conservative pitch-based poly spread. */
            const pan = p.poly ? clampF((v.note - 60) / 72, -0.5, 0.5, 0) : 0;
            mixL += voiceSample * (1 - pan);
            mixR += voiceSample * (1 + pan);
          }
        }
        const norm = active ? mix / Math.sqrt(active) : 0;
        const mono = clampF(norm * p.master, -1, 1, 0);
        if (rightOut) {
          const voiceNorm = active ? 1 / Math.sqrt(active) : 0;
          /* Do not clip L/R independently: that breaks the mono fold-down
           * when a polyphonic peak saturates only one side. */
          const dryL = clampF(mixL * voiceNorm * p.master, -8, 8, 0);
          const dryR = clampF(mixR * voiceNorm * p.master, -8, 8, 0);
          const side = 0.5 * (dryR - dryL);
          const boundedSide = boundStereoSide(mono, side);
          out[off + f] = mono - boundedSide;
          rightOut[off + f] = mono + boundedSide;
        } else out[off + f] = mono;
      }
    }
  }
  function ageOlder(a, b) { return a !== b && (((b - a) >>> 0) < 0x80000000); }

  return { Engine, defaultPatch, sanitizePatch, cableCompatible, cableType, noteToFreq, mixer984, vca902, new911State, process911, ENV911, boundStereoSide, ENV_MODEL, WAVE, NOISE, ENV, SRC, DST, SIG, MAX_VOICES, MAX_CABLES };
})();

if (typeof registerProcessor === 'function') {
  class M55Processor extends AudioWorkletProcessor {
    constructor() {
      super();
      this.engine = new M55.Engine(sampleRate);
      this.queue = [];                       /* events with a target frame {f, m}, kept sorted */
      this.scope = new Float32Array(256); this.scopePos = 0; this.sinceReport = 0;
      this.port.onmessage = (e) => {
        const m = e.data;
        if (typeof m.f === 'number') { this.queue.push({ f: m.f, m }); this.queue.sort((a, b) => a.f - b.f); }
        else this.apply(m);
      };
    }
    apply(m) {
      const en = this.engine;
      if (m.t === 'on') en.noteOn(m.note, m.vel);
      else if (m.t === 'off') en.noteOff(m.note);
      else if (m.t === 'patch') en.setPatch(m.patch);
      else if (m.t === 'bend') en.setBend(m.semis);
      else if (m.t === 'ext') en.setExt(m.i, m.v);
      else if (m.t === 'panic') { en.panic(); this.queue.length = 0; }
    }
    process(_in, outputs) {
      const out = outputs[0][0], right = outputs[0][1] || null, n = out.length, q = this.queue;
      let pos = 0;
      while (pos < n) {                      /* split the block at every due event: sample-accurate timing */
        while (q.length && q[0].f <= currentFrame + pos) this.apply(q.shift().m);
        const next = q.length ? Math.min(n, Math.max(pos + 1, q[0].f - currentFrame)) : n;
        this.engine.render(out, next - pos, pos, right); pos = next;
      }
      if (!right) for (let ch = 1; ch < outputs[0].length; ch++) outputs[0][ch].set(out);
      for (let i = 0; i < n; i += 2) { this.scope[this.scopePos] = out[i]; this.scopePos = (this.scopePos + 1) & 255; }
      this.sinceReport += n;
      if (this.sinceReport >= sampleRate / 30) {
        this.sinceReport = 0;
        const sc = new Float32Array(256);
        for (let i = 0; i < 256; i++) sc[i] = this.scope[(this.scopePos + i) & 255];
        const env = this.engine.voices.map(v => v.stage === M55.ENV.IDLE && !v.gate ? 0 : v.envLevel);
        this.port.postMessage({ t: 'meter', scope: sc, env, lfo: this.engine.lfoPrev }, [sc.buffer]);
      }
      return true;
    }
  }
  registerProcessor('m55-processor', M55Processor);
}
if (typeof module !== 'undefined' && module.exports) module.exports = M55;
