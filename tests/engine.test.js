// Behaviour tests for the JS engine incl. the four deliberate deviations D1-D4 from the C reference.
const M = require('../web/m55-worklet.js'); const assert = require('assert'); const fs = require('node:fs'); const path = require('node:path');
const { SRC, DST, SIG, WAVE, ENV } = M;
function mk(fs = 48000, patch) { const e = new M.Engine(fs); const p = Object.assign(M.defaultPatch(), patch || {}); e.setPatch(p); return e; }
function run(e, n) { const o = new Float32Array(n); e.render(o, n); return o; }
let pass = 0; const t = (name, fn) => { fn(); pass++; console.log('ok  -', name); };

t('D1 filter stays inside clamp at fs=22050/32000/48000/96000, cutoff 18k, res 0.96', () => {
  for (const fs of [22050, 32000, 48000, 96000]) for (const res of [0, 0.5, 0.96]) {
    const e = mk(fs, { poly: false, cutoff: 18000, res, wave: [2, 2, 2], sustain: 1, cables: [] });
    e.noteOn(60, 127); let hits = 0, mx = 0;
    for (let b = 0; b < 200; b++) { run(e, 64); for (const x of e.voices[0].s) { mx = Math.max(mx, Math.abs(x)); if (Math.abs(x) >= 1.999) hits++; } }
    assert.strictEqual(hits, 0, `saturated at fs=${fs} res=${res} max=${mx}`);
  }
});
t('D2 steal prefers releasing voice over a held one', () => {
  const e = mk(48000, { poly: true, release: 2, cables: [] });
  for (let n = 50; n < 58; n++) { e.noteOn(n, 100); run(e, 1); }
  e.noteOff(57); run(e, 1); e.noteOn(90, 100); run(e, 1);
  assert.strictEqual(e.voices[7].note, 90, 'voice 7 (releasing) must be stolen');
  assert.strictEqual(e.voices[0].note, 50, 'held note 50 must survive');
});
t('D2 with all voices held: oldest held is stolen (wrap-safe ages)', () => {
  const e = mk(48000, { poly: true, cables: [] });
  for (let n = 50; n < 58; n++) { e.noteOn(n, 100); run(e, 1); }
  e.clock = 0xFFFFFFFE; e.voices.forEach((v, i) => v.age = (0xFFFFFFF5 + i) >>> 0);
  e.noteOn(81, 100); assert.strictEqual(e.voices[0].note, 81);
});
t('D3 steal/retrigger does not jump envelope level to 0', () => {
  const e = mk(48000, { poly: false, attack: 0.5, sustain: 0.8, cables: [] });
  e.noteOn(60, 100); run(e, 4800); const before = e.voices[0].envLevel; assert(before > 0.1);
  e.noteOn(64, 100); assert.ok(Math.abs(e.voices[0].envLevel - before) < 1e-9, 'level must continue');
});
t('D4 poly->mono and panic release all gates', () => {
  const e = mk(48000, { poly: true, cables: [] });
  e.noteOn(60, 100); e.noteOn(64, 100); e.noteOn(67, 100); run(e, 10);
  const q = M.defaultPatch(); q.poly = false; e.setPatch(q);
  assert(e.voices.every(v => !v.gate), 'gates still open after mode switch');
  e.noteOn(72, 100); e.panic(); assert(!e.voices[0].gate);
});
t('MIDI Note On/Off reaches every FM-1 key from F3 (53) through G5 (79)', () => {
  const e = mk(48000, { poly: false, cables: [] });
  for (let note = 53; note <= 79; note++) {
    e.noteOn(note, 100);
    assert(e.voices[0].gate, `Note On ${note} did not open the gate`);
    assert.strictEqual(e.voices[0].note, note, `Note On ${note} selected the wrong pitch`);
    e.noteOff(note);
    assert(!e.voices[0].gate, `Note Off ${note} did not close the gate`);
  }
});
t('output always finite and within [-1,1] with every legal cable at amount 1', () => {
  const cables = [];
  for (let s = 0; s < SRC.COUNT; s++) for (let d = 0; d < DST.COUNT; d++) { const ty = M.cableType(s, d); if (ty >= 0) cables.push({ src: s, dst: d, type: ty, amount: 1, enabled: true }); }
  assert(cables.length > 12);
  for (let k = 0; k + 12 <= cables.length + 11; k += 12) {
    const e = mk(48000, { poly: true, res: 0.96, cables: cables.slice(k, k + 12) }); e.setExt(0, 1); e.setExt(1, -1);
    for (let n = 40; n < 70; n += 5) e.noteOn(n, 127);
    const o = run(e, 48000); for (const x of o) assert(Number.isFinite(x) && Math.abs(x) <= 1);
  }
});
t('every legal cable has a measurable effect vs. no cable (same start state)', () => {
  const dead = [];
  for (let s = 0; s < SRC.COUNT; s++) for (let d = 0; d < DST.COUNT; d++) {
    const ty = M.cableType(s, d); if (ty < 0) continue;
    const base = { poly: false, wave: [3, 3, 3], fmIndex: [1, 1, 1], cables: [] }, wc = Object.assign({}, base, { cables: [{ src: s, dst: d, type: ty, amount: 0.8, enabled: true }] });
    const a = mk(48000, base), b = mk(48000, wc); a.setExt(0, 0.8); a.setExt(1, -0.6); b.setExt(0, 0.8); b.setExt(1, -0.6); a.noteOn(60, 100); b.noteOn(60, 100);
    const x = run(a, 6000), y = run(b, 6000); let diff = 0; for (let i = 0; i < 6000; i++) diff += (x[i] - y[i]) ** 2;
    if (Math.sqrt(diff / 6000) < 1e-6) dead.push(`${s}->${d}`);
    /* LFO_RATE changes only LFO phase, which is observable only through LFO-fed cables: check phase instead */
    if (d === DST.LFO_RATE && Math.abs(a.lfoPhase - b.lfoPhase) > 1e-6) dead.pop();
  }
  console.log('     routes without audible/measurable effect:', dead.length ? dead.join(', ') : 'none');
  assert.strictEqual(dead.length, 0);
});
t('CV patch cables modulate each oscillator pulse width in the JS renderer', () => {
  const base = { poly: false, wave: [3, 3, 3], pw: [0.5, 0.5, 0.5], attack: 0.001, sustain: 1, cables: [] };
  const mod = Object.assign({}, base, { cables: [{ src: SRC.LFO, dst: DST.VCO1_PWM, type: SIG.CV, amount: 0.8, enabled: true }] });
  assert(M.cableCompatible(SRC.LFO, DST.VCO1_PWM, SIG.CV));
  const a = mk(48000, base), b = mk(48000, mod); a.noteOn(60, 110); b.noteOn(60, 110);
  const x = run(a, 1024), y = run(b, 1024); let diff = 0;
  for (let i = 0; i < x.length; i++) diff += (x[i] - y[i]) ** 2;
  assert(Math.sqrt(diff / x.length) > 1e-6, 'LFO -> VCO1 PWM must change the rendered signal');
});
t('audio-rate linear FM patch cables modulate VCO3 in the JS renderer', () => {
  const base = { poly: false, wave: [0, 0, 2], mix: [0, 0, 1], fmIndex: [1, 1, 1], attack: 0.001, sustain: 1, cables: [] };
  const cable = { src: SRC.VCO1, dst: DST.VCO3_FM, type: SIG.AUDIO, amount: 1, enabled: true };
  assert(M.cableCompatible(SRC.VCO1, DST.VCO3_FM, SIG.AUDIO));
  const a = mk(48000, base), b = mk(48000, Object.assign({}, base, { cables: [cable] }));
  a.noteOn(60, 110); b.noteOn(60, 110);
  const x = run(a, 4096), y = run(b, 4096); let diff = 0;
  for (let i = 0; i < x.length; i++) diff += (x[i] - y[i]) ** 2;
  assert(Math.sqrt(diff / x.length) > 1e-6, 'VCO1 -> VCO3 linear FM must change the rendered signal');
});
t('stereo renderer spreads polyphonic pitches and preserves mono fold-down', () => {
  const patch = { poly: true, mix: [1, 0, 0], noiseMix: 0, wave: [2, 2, 2],
    attack: 0.001, decay: 0.001, sustain: 1, release: 0.05,
    cutoff: 300, res: 0.2, vcaGain: 1, vcaExp: false, master: 0.2, cables: [] };
  const mono = mk(48000, patch), stereo = mk(48000, patch);
  for (const e of [mono, stereo]) { e.noteOn(48, 100); e.noteOn(84, 100); }
  const m = new Float32Array(512), l = new Float32Array(512), r = new Float32Array(512);
  mono.render(m, 512); stereo.render(l, 512, 0, r);
  let sideDifference = 0;
  for (let i = 0; i < 512; i++) {
    assert(Number.isFinite(l[i]) && Number.isFinite(r[i]));
    assert(Math.abs(l[i]) <= 1 && Math.abs(r[i]) <= 1);
    assert(Math.abs((l[i] + r[i]) * 0.5 - m[i]) < 2e-5);
    sideDifference += Math.abs(l[i] - r[i]);
  }
  assert(sideDifference > 0.01, 'polyphonic pitches should create a measurable stereo difference');
});
t('stereo renderer keeps monophonic output centred', () => {
  const e = mk(48000, { poly: false, cables: [] });
  e.noteOn(60, 100);
  const l = new Float32Array(256), r = new Float32Array(256);
  e.render(l, 256, 0, r);
  for (let i = 0; i < 256; i++) assert(Math.abs(l[i] - r[i]) < 1e-7);
});
t('stereo side limiter preserves centre and bounds both channels', () => {
  for (const center of [-1, -0.95, -0.8, -0.25, 0, 0.25, 0.8, 0.95, 1]) {
    for (const side of [-4, -1, -0.25, 0, 0.25, 1, 4]) {
      const bounded = M.boundStereoSide(center, side);
      const left = center - bounded, right = center + bounded;
      assert(Number.isFinite(left) && Number.isFinite(right));
      assert(left >= -1 - 1e-12 && left <= 1 + 1e-12);
      assert(right >= -1 - 1e-12 && right <= 1 + 1e-12);
      assert(Math.abs((left + right) * 0.5 - center) < 1e-12);
    }
  }
  assert(Math.abs(M.boundStereoSide(0.8, 4) - 0.2) < 1e-12);
  assert(Math.abs(M.boundStereoSide(-0.8, -4) + 0.2) < 1e-12);
});
t('sample-rate guard', () => { for (const r of [NaN, Infinity, 0, 500, 1e6]) assert.strictEqual(new M.Engine(r).fs, 48000); });

t('glide: mono pitch moves gradually, glide=0 jumps', () => {
  const e = mk(48000, { poly: false, glide: 0.5, cables: [] });
  e.noteOn(60, 100); run(e, 4800); e.noteOff(60); run(e, 2400); e.noteOn(72, 100); run(e, 480);
  const mid = e.voices[0].pitch; assert(mid > 60.5 && mid < 71.5, 'mid-glide pitch ' + mid);
  run(e, 48000); assert(Math.abs(e.voices[0].pitch - 72) < 0.05);
  const f = mk(48000, { poly: false, glide: 0, cables: [] }); f.noteOn(60, 100); run(f, 100); f.noteOn(72, 100); run(f, 10);
  assert.strictEqual(f.voices[0].pitch, 72);
});
t('mix[] scales VCO level; noiseMix feeds noise through the filter', () => {
  const rms = (o) => Math.sqrt(o.reduce((a, x) => a + x * x, 0) / o.length);
  const a = mk(48000, { poly: false, cables: [], sustain: 1, mix: [1, 1, 1] }); a.noteOn(60, 100); run(a, 4800);
  const b = mk(48000, { poly: false, cables: [], sustain: 1, mix: [0.5, 0.5, 0.5] }); b.noteOn(60, 100); run(b, 4800);
  const ra = rms(run(a, 9600)), rb = rms(run(b, 9600)); assert(rb < ra * 0.8 && rb > ra * 0.3, `${ra} ${rb}`);
  const n = mk(48000, { poly: false, cables: [], sustain: 1, mix: [0, 0, 0], noiseMix: 1.5, cutoff: 8000 }); n.noteOn(60, 100); run(n, 4800);
  assert(rms(run(n, 9600)) > 0.01, 'noise must be audible with all VCOs at 0');
  const z = mk(48000, { poly: false, cables: [], sustain: 1, mix: [0, 0, 0], noiseMix: 0 }); z.noteOn(60, 100); run(z, 4800);
  assert(rms(run(z, 9600)) < 1e-6, 'silent when nothing is mixed');
});


t('dual 911 Engine drives EG-A filter CV and EG-B VCA independently', () => {
  const p = Object.assign(M.defaultPatch(), {
    poly: false, envModel: M.ENV_MODEL.DUAL_911,
    egA: { delay: 0.030, attack: 0.120, decay: 0.250, sustain: 0.25, release: 0.40 },
    egB: { delay: 0, attack: 0.005, decay: 0.020, sustain: 0.80, release: 0.050 },
    cables: [
      { src: SRC.EG1, dst: DST.VCF_CUT, type: SIG.CV, amount: 0.75, enabled: true },
      { src: SRC.EG2, dst: DST.VCA, type: SIG.CV, amount: 0.65, enabled: true },
    ],
  });
  const e = mk(48000, p);
  e.noteOn(60, 100);
  run(e, 480);
  const v = e.voices[0];
  assert.strictEqual(v.egAState.stage, M.ENV911.DELAY);
  assert.strictEqual(v.egALevel, 0);
  assert(v.egBLevel > 0.9 && v.egBLevel <= 1.0);
  assert.notStrictEqual(v.egALevel, v.egBLevel);
  assert.strictEqual(e.patch.envModel, M.ENV_MODEL.DUAL_911);
});

t('dual 911 EG2 cable is restricted to VCA and invalid routes are discarded', () => {
  assert(M.cableCompatible(SRC.EG2, DST.VCA, SIG.CV));
  assert(!M.cableCompatible(SRC.EG2, DST.VCF_CUT, SIG.CV));
  const p = Object.assign(M.defaultPatch(), {
    envModel: M.ENV_MODEL.DUAL_911,
    cables: [
      { src: SRC.EG2, dst: DST.VCA, type: SIG.CV, amount: 0.5, enabled: true },
      { src: SRC.EG2, dst: DST.VCF_CUT, type: SIG.CV, amount: 0.5, enabled: true },
    ],
  });
  const e = mk(48000, p);
  assert.strictEqual(e.patch.cables.length, 1);
  assert.strictEqual(e.patch.cables[0].dst, DST.VCA);
});

t('dual 911 retrigger, note-off release and poly voice lifecycle use independent contour states', () => {
  const e = mk(48000, {
    poly: true, envModel: M.ENV_MODEL.DUAL_911,
    egA: { delay: 0, attack: 0.2, decay: 0.1, sustain: 0.5, release: 0.08 },
    egB: { delay: 0, attack: 0.01, decay: 0.02, sustain: 0.9, release: 0.03 },
    cables: [],
  });
  e.noteOn(60, 100); run(e, 1200);
  const first = e.voices[0];
  assert(first.egALevel > 0 && first.egBLevel > first.egALevel);
  const before = first.egALevel;
  e.noteOn(60, 100); run(e, 48);
  assert(first.egAState.stage === M.ENV911.ATTACK || first.egAState.stage === M.ENV911.DELAY);
  assert(first.egALevel >= before - 0.02);
  e.noteOff(60); run(e, 4800);
  assert.strictEqual(first.egAState.stage, M.ENV911.IDLE);
  assert.strictEqual(first.egBState.stage, M.ENV911.IDLE);
  e.noteOn(64, 100); run(e, 1);
  assert.strictEqual(e.voices[0].note, 64);
  assert.strictEqual(e.voices[0].egAState.stage, M.ENV911.ATTACK);
});

t('dual 911 note-on retriggers inside the active 1 ms trigger pulse', () => {
  const e = mk(48000, {
    poly: false, envModel: M.ENV_MODEL.DUAL_911,
    egA: { delay: 0.05, attack: 0.1, decay: 0.1, sustain: 0.5, release: 0.05 },
    egB: { delay: 0.05, attack: 0.1, decay: 0.1, sustain: 0.5, release: 0.05 },
    cables: [],
  });
  e.noteOn(60, 100); run(e, 12);
  const v = e.voices[0];
  assert(v.trigRem > 0, 'first 1 ms trigger pulse should still be active');
  const before = v.egAState.elapsed;
  assert(before > 10 / 48000, 'first contour should have advanced');
  e.noteOn(62, 100); run(e, 1);
  assert(v.trigRem > 0, 'second 1 ms trigger pulse should be active');
  assert(v.egAState.elapsed <= 1.01 / 48000, 'EG-A must restart its delay on the second note-on');
  assert(v.egBState.elapsed <= 1.01 / 48000, 'EG-B must restart its delay on the second note-on');
  assert(v.egAState.elapsed < before / 4, 'second trigger edge must not be swallowed by the previous pulse');
});

t('legacy ADSR remains selected by default and ignores stored dual contour values', () => {
  const e = mk(48000, { poly: false, cables: [], attack: 0.1, sustain: 0.8 });
  assert.strictEqual(e.patch.envModel, M.ENV_MODEL.LEGACY_ADSR);
  e.noteOn(60, 100); run(e, 480);
  assert(e.voices[0].envLevel > 0.09);
  assert.strictEqual(e.voices[0].egALevel, e.voices[0].envLevel);
});


t('921B hard sync uses VCO1 wrap events to reset VCO2 phase', () => {
  assert(M.cableCompatible(SRC.VCO1, DST.VCO2_SYNC, SIG.TRIGGER));
  assert(M.cableCompatible(SRC.VCO1, DST.VCO3_SYNC, SIG.TRIGGER));
  assert(M.cableCompatible(SRC.VCO2, DST.VCO3_SYNC, SIG.TRIGGER));
  assert(!M.cableCompatible(SRC.VCO2, DST.VCO2_SYNC, SIG.TRIGGER));
  assert(!M.cableCompatible(SRC.VCO3, DST.VCO3_SYNC, SIG.TRIGGER));
  assert.strictEqual(M.cableType(SRC.VCO1, DST.VCO2_SYNC), SIG.TRIGGER);

  const basePatch = {
    poly: false, wave: [WAVE.SINE, WAVE.SINE, WAVE.SINE],
    baseHz: [110, 165, 440], mix: [0, 1, 0], noiseMix: 0,
    attack: 0.001, sustain: 1, release: 0.05,
    vcaGain: 1, vcaExp: false, master: 1, cutoff: 18000, res: 0,
    cables: [],
  };
  const syncedPatch = Object.assign({}, basePatch, {
    cables: [{ src: SRC.VCO1, dst: DST.VCO2_SYNC, type: SIG.TRIGGER, amount: 1, enabled: true }],
  });
  const a = mk(48000, basePatch), b = mk(48000, syncedPatch);
  a.noteOn(60, 127); b.noteOn(60, 127);
  const x = run(a, 4096), y = run(b, 4096);
  let diff = 0;
  for (let i = 0; i < x.length; i++) diff += (x[i] - y[i]) ** 2;
  assert(Math.sqrt(diff / x.length) > 1e-5, 'VCO1 wrap must reset VCO2 phase and change the slave waveform');
});

t('canonical DSP parameter ranges and effective LFO frequency match the FM-1 engine', () => {
  const e = mk(48000, {
    master: 2, vcaGain: 2, lfoHz: 0.01, lfoPitch: 2, lfoAmp: 2,
    glide: 5, noiseMix: 2, mix: [2, 2, 2], fmIndex: [16, 16, 16], cables: [],
  });
  assert.strictEqual(e.patch.master, 2);
  assert.strictEqual(e.patch.vcaGain, 2);
  assert.strictEqual(e.patch.lfoPitch, 2);
  assert.strictEqual(e.patch.lfoAmp, 2);
  assert.strictEqual(e.patch.glide, 5);
  assert.deepStrictEqual(e.patch.mix, [2, 2, 2]);
  assert.deepStrictEqual(e.patch.fmIndex, [16, 16, 16]);
  let before = e.lfoPhase;
  run(e, 1);
  assert(Math.abs((e.lfoPhase - before) - (0.01 / 48000)) < 1e-10, 'effective LFO lower limit');
  e.setPatch(Object.assign({}, e.patch, { lfoHz: 30 }));
  before = e.lfoPhase;
  run(e, 1);
  assert(Math.abs((e.lfoPhase - before) - (30 / 48000)) < 1e-10, 'effective LFO upper limit');
});

console.log(`\n${pass} tests passed`);

// D5 calibration: nominal cutoff = real corner of a 4-pole ladder; resonance can self-oscillate
(function () {
  const rms = (a) => { let t = 0; for (const x of a) t += x * x; return Math.sqrt(t / a.length); };
  const flat = { poly: false, cables: [], attack: 0.0005, decay: 0.001, sustain: 1, release: 0.01, vcaExp: false, vcaGain: 1, master: 1, cutoff: 1000, mix: [1, 0, 0], wave: [0, 0, 0] };
  const gain = (f, res) => { const e = mk(48000, Object.assign({}, flat, { res, baseHz: [f, f, f] })); e.noteOn(69, 127); run(e, 9600); return rms(run(e, 24000)); };
  t('D5 filter: -12 dB (+-1.5) at the nominal cutoff, 24 dB/oct above it', () => {
    const r = gain(100, 0), at = 20 * Math.log10(gain(1000, 0) / r), up = 20 * Math.log10(gain(4000, 0) / gain(2000, 0));
    assert(Math.abs(at + 12) < 1.5, 'corner ' + at); assert(Math.abs(up + 24) < 3, 'slope ' + up);
  });
  t('D5 filter: res 0.96 self-oscillates near the cutoff after a noise burst, res 0 does not', () => {
    const ring = (res) => { const p = Object.assign({}, flat, { res, mix: [0, 0, 0], noiseMix: 1, release: 5 }); const e = mk(48000, p); e.noteOn(69, 127); run(e, 2400); p.noiseMix = 0; e.setPatch(Object.assign(M.defaultPatch(), p)); const o = run(e, 48000); return rms(o.subarray(24000)); };
    assert(ring(0.96) > 0.005, 'no self-oscillation'); assert(ring(0) < 1e-6);
  });
})();
console.log(pass + ' tests passed (incl. D5, D6)');

// D6: band-limiting must beat the 2-point polyBLEP (cal=false) at 2 kHz, for every non-sine wave
(function () {
  const FS = 48000, flat = { poly: false, cables: [], attack: 0.0005, decay: 0.001, sustain: 1, release: 0.01, vcaExp: false, vcaGain: 1, master: 1, cutoff: 18000, res: 0, mix: [1, 0, 0] };
  const gz = (a, f) => { const w = 2 * Math.PI * f / FS; let re = 0, im = 0; for (let i = 0; i < a.length; i++) { re += a[i] * Math.cos(w * i); im += a[i] * Math.sin(w * i); } return 2 * Math.hypot(re, im) / a.length; };
  const alias = (w, f0, cal) => { const e = new M.Engine(FS); e.cal = cal; e.setPatch(Object.assign(M.defaultPatch(), flat, { wave: [w, 0, 0], baseHz: [f0, 440, 440] })); e.noteOn(69, 127); run(e, 9600); const a = run(e, FS); let tot = 0; for (const x of a) tot += x * x; tot /= a.length; let h = 0; for (let k = 1; k * f0 < FS / 2; k++) { const m = gz(a, k * f0); h += m * m / 2; } return 10 * Math.log10(Math.max(tot - h, 1e-12) / tot); };
  for (const [w, nm, need] of [[1, 'triangle', 20], [2, 'saw', 6], [3, 'rect', 6]])
    t(`D6 ${nm}: aliasing at 1999 Hz at least ${need} dB lower than the 2-point version`, () => { const a = alias(w, 1999, true), b = alias(w, 1999, false); assert(b - a >= need, `${nm}: new ${a.toFixed(1)} old ${b.toFixed(1)}`); });
})();

// System 55 module primitives: 984 four-input summing stage and 902 gain law.
t('984 mixer sums four independently levelled inputs and ignores non-finite inputs', () => {
  assert(Math.abs(M.mixer984(0.1, 0.2, -0.3, 0.4) - 0.4) < 1e-12);
  assert(Math.abs(M.mixer984(NaN, 0.2, 0.3, 0.4) - 0.9) < 1e-12);
});
t('902 VCA preserves linear/exponential laws, modulation order and gain ceiling', () => {
  assert(Math.abs(M.vca902(0.8, 0.5, 1, 0, false) - 0.4) < 1e-12);
  assert(Math.abs(M.vca902(0.8, 0.5, 1, 0, true) - 0.16) < 1e-12);
  assert.strictEqual(M.vca902(1, 1, 1, 0.75, false), 1.5);
  assert.strictEqual(M.vca902(NaN, 1, 1, 0, false), 0);
});

t('911 contour: delay, attack, decay, sustain and release stages', () => {
  const p = { delay: 0.010, attack: 0.020, decay: 0.030, sustain: 0.4, release: 0.050 };
  const a = M.new911State();
  for (let i = 0; i < 5; i++) M.process911(a, p, true, false, 0.001);
  assert.strictEqual(a.stage, M.ENV911.DELAY); assert.strictEqual(a.level, 0);
  for (let i = 0; i < 5; i++) M.process911(a, p, true, false, 0.001);
  assert.strictEqual(a.stage, M.ENV911.ATTACK);
  for (let i = 0; i < 10; i++) M.process911(a, p, true, false, 0.001);
  assert(a.level > 0 && a.level < 1);
  for (let i = 0; i < 10; i++) M.process911(a, p, true, false, 0.001);
  assert.strictEqual(a.stage, M.ENV911.DECAY); assert(Math.abs(a.level - 1) < 1e-9);
  for (let i = 0; i < 30; i++) M.process911(a, p, true, false, 0.001);
  assert.strictEqual(a.stage, M.ENV911.SUSTAIN); assert(Math.abs(a.level - 0.4) < 1e-9);
  M.process911(a, p, false, false, 0.001);
  assert.strictEqual(a.stage, M.ENV911.RELEASE);
  for (let i = 0; i < 55; i++) M.process911(a, p, false, false, 0.001);
  assert.strictEqual(a.stage, M.ENV911.IDLE); assert.strictEqual(a.level, 0);
});
t('911 contour instances are independent and trigger edges retrigger once', () => {
  const a = M.new911State(), b = M.new911State();
  const pa = { delay: 0, attack: 0.005, decay: 0.005, sustain: 0.8, release: 0.01 };
  const pb = { delay: 0.01, attack: 0.02, decay: 0.03, sustain: 0.4, release: 0.05 };
  for (let i = 0; i < 8; i++) { M.process911(a, pa, true, false, 0.001); M.process911(b, pb, true, false, 0.001); }
  assert(a.level > b.level);
  M.process911(b, pb, true, true, 0.001);
  assert.strictEqual(b.stage, M.ENV911.DELAY);
  for (let i = 0; i < 4; i++) M.process911(b, pb, true, true, 0.001);
  assert.strictEqual(b.stage, M.ENV911.DELAY);
});

t('911 cancels an empty delay on gate-off and shortens retrigger attack from current level', () => {
  const p = { delay: 0.01, attack: 0.02, decay: 0.01, sustain: 0.5, release: 0.01 };
  const s = M.new911State();
  for (let i = 0; i < 3; i++) M.process911(s, p, true, false, 0.001);
  M.process911(s, p, false, false, 0.001);
  assert.strictEqual(s.stage, M.ENV911.IDLE);
  const q = { delay: 0, attack: 0.02, decay: 0.01, sustain: 0.5, release: 0.01 };
  const x = M.new911State();
  for (let i = 0; i < 5; i++) M.process911(x, q, true, false, 0.001);
  assert(Math.abs(x.level - 0.25) < 1e-9);
  M.process911(x, q, true, true, 0.001);
  for (let i = 0; i < 13; i++) M.process911(x, q, true, true, 0.001);
  assert.strictEqual(x.stage, M.ENV911.ATTACK);
  M.process911(x, q, true, false, 0.001);
  assert.strictEqual(x.stage, M.ENV911.DECAY);
});


t('standalone bundle embeds the current dual 911 retrigger worklet twice', () => {
  const dist = fs.readFileSync(path.join(__dirname, '../dist/m55-pocket.html'), 'utf8');
  const current = 'if (p.envModel === ENV_MODEL.DUAL_911) { v.egAState.triggerPrev = false; v.egBState.triggerPrev = false; }';
  assert.strictEqual(dist.split(current).length - 1, 2, 'both embedded worklet copies must match the source fix');
});
