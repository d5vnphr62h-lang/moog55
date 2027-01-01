const { Transport, arpPattern } = require('../web/transport.js'); const assert = require('assert');
let pass = 0; const t = (n, f) => { f(); pass++; console.log('ok  -', n); };
function rig(cfg, held = []) {
  const ev = [], steps = []; let clock = 0;
  const tr = new Transport({ now: () => clock, noteOn: (n, v, w) => ev.push({ k: 'on', n, v, w }), noteOff: (n, w) => ev.push({ k: 'off', n, w }),
    getHeld: () => held, getCfg: () => cfg, onStep: (s) => steps.push(s), rand: () => 0.5 });
  const run = (secs) => { const end = clock + secs; while (clock < end) { clock += 0.025; tr.tick(); } };
  return { tr, ev, steps, run, held, clock: () => clock, jump: (d) => { clock += d; } };
}
const mkSeq = (o) => { o = o || {}; const len = o.len || 4; const pt = { len, steps: [60, 62, 64, 65, 67, 69, 71, 72, 60, 62, 64, 65, 67, 69, 71, 72].map(n => ({ n, g: 1, a: 0 })) };
  const s = Object.assign({ bpm: 120, rate: '1/16', gate: .5, swing: 50, pat: 0, patterns: [pt] }, o); delete s.len; Object.defineProperty(s, 'steps', { get: () => pt.steps }); return s; };
t('SEQ: notes land exactly on the step grid (120 BPM 1/16 = 125 ms), independent of tick jitter', () => {
  const r = rig({ seq: mkSeq(), arp: {} }); r.tr.start('SEQ'); r.run(2);
  const ons = r.ev.filter(e => e.k === 'on'); assert(ons.length >= 14);
  for (let i = 1; i < ons.length; i++) assert(Math.abs((ons[i].w - ons[i - 1].w) - 0.125) < 1e-9, `gap ${ons[i].w - ons[i - 1].w}`);
  assert.deepStrictEqual(ons.slice(0, 5).map(e => e.n), [60, 62, 64, 65, 60], 'len=4 wraps');
});
t('SEQ: gate length, rests, accents, swing 66% gives long-short pairs', () => {
  const s = mkSeq({ swing: 66, gate: .5, len: 4 }); s.steps[1].g = 0; s.steps[2].a = 1;
  const r = rig({ seq: s, arp: {} }); r.tr.start('SEQ'); r.run(1.2);
  const ons = r.ev.filter(e => e.k === 'on'); assert(!ons.some(e => e.n === 62), 'rest must not sound');
  assert.strictEqual(ons.find(e => e.n === 64).v, 127);
  s.steps[3].a = 0.5; const r2 = rig({ seq: s, arp: {} }); r2.tr.start('SEQ'); r2.run(0.7);
  assert.strictEqual(r2.ev.find(e => e.k === 'on' && e.n === 65).v, 109, 'fractional accent must map to firmware velocity');
  const times = r.steps.map(x => x.when); const d01 = times[1] - times[0], d12 = times[2] - times[1];
  assert(Math.abs(d01 - 0.25 * 0.66) < 1e-9 && Math.abs(d12 - 0.25 * 0.34) < 1e-9, `${d01} ${d12}`);
  const off0 = r.ev.find(e => e.k === 'off' && e.n === 60); assert(Math.abs(off0.w - (times[0] + d01 * .5)) < 1e-9);
});
t('SEQ: stop closes gates; restart begins at step 1; throttled tab does not burst', () => {
  const r = rig({ seq: mkSeq(), arp: {} }); r.tr.start('SEQ'); r.run(.5); r.tr.stop();
  assert(r.ev.filter(e => e.k === 'off').length >= 1); const n = r.ev.length; r.run(.5); assert.strictEqual(r.ev.length, n, 'nothing after stop');
  const k = r.steps.length; r.tr.start('SEQ'); r.run(.2); assert.strictEqual(r.steps[k].index, 0);
  const r2 = rig({ seq: mkSeq(), arp: {} }); r2.tr.start('SEQ'); r2.run(.2);
  const before = r2.steps.length; r2.jump(3); r2.tr.tick();
  assert(r2.steps.length - before <= 2, 'stale steps must be skipped, got ' + (r2.steps.length - before));
});
t('arpPattern: UP DOWN INCL EXCL ORDER REPEAT + octaves', () => {
  assert.deepStrictEqual(arpPattern([64, 60, 67], 'UP', 1), [60, 64, 67]);
  assert.deepStrictEqual(arpPattern([64, 60, 67], 'DOWN', 1), [67, 64, 60]);
  assert.deepStrictEqual(arpPattern([60, 64, 67], 'INCL', 1), [60, 64, 67, 67, 64, 60]);
  assert.deepStrictEqual(arpPattern([60, 64, 67], 'EXCL', 1), [60, 64, 67, 64]);
  assert.deepStrictEqual(arpPattern([64, 60, 67], 'ORDER', 1), [64, 60, 67]);
  assert.deepStrictEqual(arpPattern([60, 64], 'REPEAT', 1), [60, 60, 64, 64]);
  assert.deepStrictEqual(arpPattern([60, 64], 'UP', 2), [60, 64, 72, 76]);
  assert.deepStrictEqual(arpPattern([], 'UP', 2), []);
});
t('ARP: follows held keys, silent when none, LATCH keeps the chord after release', () => {
  const arp = { mode: 'UP', oct: 1, rate: '1/16', gate: .5, swing: 50, bpm: 120, latch: false }; const held = [60, 64, 67];
  const r = rig({ seq: mkSeq(), arp }, held); r.tr.start('ARP'); r.run(.8);
  assert.deepStrictEqual(r.ev.filter(e => e.k === 'on').slice(0, 4).map(e => e.n), [60, 64, 67, 60]);
  held.length = 0; const n = r.ev.filter(e => e.k === 'on').length; r.run(.6);
  assert.strictEqual(r.ev.filter(e => e.k === 'on').length, n, 'no latch -> silence after release');
  arp.latch = true; held.push(62, 65); r.run(.3); held.length = 0; const m = r.ev.filter(e => e.k === 'on').length; r.run(.5);
  assert(r.ev.filter(e => e.k === 'on').length > m, 'latch keeps playing');
  assert(new Set(r.ev.filter(e => e.k === 'on').slice(m).map(e => e.n)).size <= 2);
});
t('SEQ: 16 patterns, switching pattern changes the notes on the next step', () => {
  const s = mkSeq({ len: 2 }); s.patterns.push({ len: 2, steps: [{ n: 80, g: 1, a: 0 }, { n: 82, g: 1, a: 0 }, ...Array(14).fill({ n: 60, g: 0, a: 0 })] });
  const r = rig({ seq: s, arp: {} }); r.tr.start('SEQ'); r.run(.3); s.pat = 1; const k = r.ev.length; r.run(.5);
  const ns = r.ev.slice(k).filter(e => e.k === 'on').map(e => e.n); assert(ns.length >= 2 && ns.every(n => n === 80 || n === 82), ns.join());
});
const mk960 = (o) => Object.assign({ rows: [[0, 1, 2, 3, 4, 5, 6, 7].map(x => x / 12), [0, .5, 1, 1.5, 2, 2.5, 3, 3.5], [2, 2, 2, 2, 2, 2, 2, 2]], ranges: [4, 4, 4], stage: [0, 0, 0, 0, 0, 0, 0, 0], chain: 1, clock: 4, gate: .5, root: 48, r3t: false }, o);
function rig960(c) {
  const r = rig({ seq: {}, arp: {}, s960: c }); const ext = []; r.tr.o.ext = (i, v, w) => ext.push({ i, v, w }); let halted = 0; r.tr.o.onHalt = () => halted++; return Object.assign(r, { ext, halted: () => halted });
}
t('960: pitch from row 1 (1 V/oct), row 2/3 as external CV, clock 4 Hz = 250 ms, gate length', () => {
  const r = rig960(mk960()); r.tr.start('S960'); r.run(1.2);
  const ons = r.ev.filter(e => e.k === 'on'); assert.deepStrictEqual(ons.slice(0, 4).map(e => e.n), [48, 49, 50, 51]);
  for (let i = 1; i < ons.length; i++) assert(Math.abs(ons[i].w - ons[i - 1].w - 0.25) < 1e-9);
  assert(Math.abs(r.ev.find(e => e.k === 'off' && e.n === 48).w - (ons[0].w + 0.125)) < 1e-9);
  const e0 = r.ext.filter(x => x.i === 0)[1]; assert(Math.abs(e0.v - 0.5 / 4) < 1e-9);
});
t('960: SKIP takes no time; STOP plays the stage then halts the clock', () => {
  const r = rig960(mk960({ stage: [0, 1, 0, 2, 0, 0, 0, 0] })); r.tr.start('S960'); r.run(2);
  assert.deepStrictEqual(r.ev.filter(e => e.k === 'on').map(e => e.n), [48, 50, 51], 'stage 2 skipped, stage 4 = STOP');
  assert.strictEqual(r.halted(), 1); assert.strictEqual(r.tr.running, false);
  const ons = r.ev.filter(e => e.k === 'on'); assert(Math.abs(ons[1].w - ons[0].w - 0.25) < 1e-9, 'skip must not add time');
});
t('960: REST stages advance the clock and CV rows without emitting a note', () => {
  const r = rig960(mk960({ stage: [0, 3, 0, 0, 0, 0, 0, 0] })); r.tr.start('S960'); r.run(.9);
  assert.deepStrictEqual(r.ev.filter(e => e.k === 'on').map(e => e.n), [48, 50, 51]);
  assert.deepStrictEqual(r.steps.slice(0, 3).map(s => s.index), [0, 1, 2]);
  assert(r.ext.some(e => e.i === 0 && e.w > 0.3), 'row CV must continue during REST');
});
t('960: row 3 timing scales step duration; 962 chain of 24 walks rows 1,2,3 for pitch', () => {
  const r = rig960(mk960({ r3t: true, rows: [[0, 0, 0, 0, 0, 0, 0, 0], [0, 0, 0, 0, 0, 0, 0, 0], [0, 4, 2, 2, 2, 2, 2, 2]] })); r.tr.start('S960'); r.run(1);
  const ons = r.ev.filter(e => e.k === 'on'); assert(Math.abs(ons[1].w - ons[0].w - 0.5) < 1e-9, 'v3=0 -> twice as long'); assert(Math.abs(ons[2].w - ons[1].w - 0.125) < 1e-9, 'v3=range -> half');
  const c = mk960({ chain: 3, rows: [Array(8).fill(0), Array(8).fill(1), Array(8).fill(2)], clock: 20 }); const q = rig960(c); q.tr.start('S960'); q.run(1.7);
  const ns = q.ev.filter(e => e.k === 'on').map(e => e.n); assert.deepStrictEqual([ns[0], ns[8], ns[16], ns[24]], [48, 60, 72, 48]);
});
console.log(`\n${pass} tests passed`);
