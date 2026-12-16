// Metingen aan de JS-engine: wat doen de modules echt, vergeleken met wat een System 55-module doet.
// Alleen metingen (geen pass/fail op "klinkt als Moog"). Uitvoer wordt in docs/SYSTEM55_FIDELITY.md verwerkt.
const M = require('../web/m55-worklet.js'); const { SRC, DST, SIG } = M;
const FS = 48000;
const mk = (p) => { const e = new M.Engine(FS); e.setPatch(Object.assign(M.defaultPatch(), p)); return e; };
const run = (e, n) => { const o = new Float32Array(n); e.render(o, n); return o; };
const rms = (a, s = 0) => { let t = 0; for (let i = s; i < a.length; i++) t += a[i] * a[i]; return Math.sqrt(t / (a.length - s)); };
const goertzel = (a, f) => { const w = 2 * Math.PI * f / FS; let re = 0, im = 0; for (let i = 0; i < a.length; i++) { re += a[i] * Math.cos(w * i); im += a[i] * Math.sin(w * i); } return 2 * Math.hypot(re, im) / a.length; };
const flat = { poly: false, cables: [], attack: 0.0005, decay: 0.001, sustain: 1, release: 0.01, vcaExp: false, vcaGain: 1, master: 1, res: 0, cutoff: 18000, mix: [1, 0, 0], wave: [0, 0, 0] };
const out = {};
// 1 pitch tracking: 4 octaves, zero-crossing frequency
{ const r = []; for (const n of [45, 57, 69, 81, 93]) { const e = mk(flat); e.noteOn(n, 127); run(e, 4800); const o = run(e, FS); let z = 0; for (let i = 1; i < o.length; i++) if (o[i - 1] < 0 && o[i] >= 0) z++; const f = z, ex = 440 * 2 ** ((n - 69) / 12); r.push({ note: n, expected: +ex.toFixed(2), measured: f, cents: +(1200 * Math.log2(f / ex)).toFixed(2) }); } out.pitchTracking = r; }
// 2 ladder filter: slope and resonance, sine input swept through cutoff 1000 Hz
{ const gain = (f, res, cut = 1000) => { const e = mk(Object.assign({}, flat, { cutoff: cut, res, baseHz: [f, f, f] })); e.noteOn(69, 127); run(e, 9600); const o = run(e, 24000); return rms(o); };
  const ref = gain(100, 0); const db = (x) => +(20 * Math.log10(x / ref)).toFixed(2);
  out.filterSlope = [500, 1000, 2000, 4000, 8000].map(f => ({ hz: f, db: db(gain(f, 0)) }));
  out.filterRes = [0, 0.5, 0.8, 0.9, 0.96].map(r => ({ res: r, peakDbAtFc: db(gain(1000, r)) , passbandDb: db(gain(100, r)) })); }
// 3 selfoscillation: kick with noise burst then silence
{ const e = mk({ poly: false, cables: [], cutoff: 1000, res: 0.96, mix: [0, 0, 0], noiseMix: 0, attack: 0.0005, sustain: 1, release: 5, vcaExp: false, vcaGain: 1, master: 1 });
  e.noteOn(69, 127); const o = run(e, FS); out.selfOsc = { rmsLast500ms: +rms(o.subarray(FS / 2)).toExponential(2), note: 'zonder ingang, res 0.96' };
  const e2 = mk({ poly: false, cables: [], cutoff: 1000, res: 0.96, mix: [0, 0, 0], noiseMix: 1, attack: 0.0005, sustain: 1, release: 5, vcaExp: false, vcaGain: 1, master: 1 });
  e2.noteOn(69, 127); run(e2, 2400); const q = mk({}); e2.setPatch(Object.assign(M.defaultPatch(), { poly: false, cables: [], cutoff: 1000, res: 0.96, mix: [0, 0, 0], noiseMix: 0, attack: 0.0005, sustain: 1, release: 5, vcaExp: false, vcaGain: 1, master: 1 }));
  const o2 = run(e2, FS); out.selfOsc.afterNoiseBurstRmsLast500ms = +rms(o2.subarray(FS / 2)).toExponential(2); out.selfOsc.dominantHz = [800, 900, 1000, 1100, 1250].map(f => [f, +goertzel(o2.subarray(FS / 2), f).toExponential(2)]); }
// 4 envelope times
{ const t90 = (patch) => { const e = mk(patch); e.noteOn(69, 127); let n = 0; for (; n < FS * 12; n += 16) { run(e, 16); if (e.voices[0].envLevel >= 0.9) break; } return n / FS; };
  out.envAttack = [0.01, 0.1, 0.5, 2].map(a => ({ set: a, t90: +t90(Object.assign({}, flat, { attack: a, sustain: 1 })).toFixed(3) }));
  const rel = (r) => { const e = mk(Object.assign({}, flat, { attack: 0.0005, release: r })); e.noteOn(69, 127); run(e, 2400); e.noteOff(69); let n = 0; for (; n < FS * 15; n += 16) { run(e, 16); if (e.voices[0].envLevel <= 0.001) break; } return n / FS; };
  out.envRelease = [0.05, 0.5, 2].map(r => ({ set: r, to_minus60dB: +rel(r).toFixed(3) }));
  const dec = (d) => { const e = mk(Object.assign({}, flat, { attack: 0.0005, decay: d, sustain: 0.3 })); e.noteOn(69, 127); let n = 0; for (; n < FS * 15; n += 16) { run(e, 16); if (e.voices[0].envLevel <= 0.31) break; } return n / FS; };
  out.envDecay = [0.1, 1].map(d => ({ set: d, to_sustain_plus1pct: +dec(d).toFixed(3) })); }
// 5 oscillator spectra (harmonic amplitude relative to fundamental) at 440 Hz, and aliasing at 5 kHz
{ const spec = (w, f0, hs) => { const e = mk(Object.assign({}, flat, { wave: [w, 0, 0], baseHz: [f0, 440, 440] })); e.noteOn(69, 127); run(e, 9600); const o = run(e, FS); const a1 = goertzel(o, f0); return hs.map(h => +(goertzel(o, f0 * h) / a1).toFixed(3)); };
  out.waveNames = ['sine?', 'tri?', 'saw?', 'square?', 'pulse?']; out.harm = {}; for (let w = 0; w < M.WAVE.COUNT; w++) out.harm['wave' + w] = spec(w, 440, [2, 3, 4, 5]);
  const alias = (w) => { const f0 = 5000; const e = mk(Object.assign({}, flat, { wave: [w, 0, 0], baseHz: [f0, 440, 440] })); e.noteOn(69, 127); run(e, 9600); const o = run(e, FS); const a1 = goertzel(o, f0); return +(20 * Math.log10(goertzel(o, 48000 - 5 * f0 + 0) / a1 + 1e-9)).toFixed(1); };
  const gz2 = goertzel; const aliasDb = (w, f0, cal) => { const e = mk(Object.assign({}, flat, { wave: [w, 0, 0], baseHz: [f0, 440, 440] })); e.cal = cal; e.noteOn(69, 127); run(e, 9600); const a = run(e, FS); let tot = 0; for (const x of a) tot += x * x; tot /= a.length; let h = 0; for (let k = 1; k * f0 < FS / 2; k++) { const m = gz2(a, k * f0); h += m * m / 2; } return +(10 * Math.log10(Math.max(tot - h, 1e-12) / tot)).toFixed(1); };
  out.aliasDb_priemfrequenties = {}; for (const f0 of [443, 997, 1999, 4999]) { out.aliasDb_priemfrequenties[f0] = {}; for (let w = 1; w < M.WAVE.COUNT; w++) out.aliasDb_priemfrequenties[f0]['wave' + w] = { v06_2punts: aliasDb(w, f0, false), v07_4punts: aliasDb(w, f0, true) }; } }
// 6 LFO range and cutoff modulation scale
{ out.lfoRangeHz = [0.05, 40]; const e = mk({ cables: [], poly: false }); out.vcoRangeHz = [1, 10000]; out.cutoffRangeHz = [20, 18000]; out.fmCableEffect = 'exp (volt/oct) via amount: see engine'; }
console.log(JSON.stringify(out, null, 1));
