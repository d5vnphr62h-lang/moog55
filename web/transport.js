/* M55 transport: sequencer (960-style, 16 steps) and arpeggiator, scheduled against the AUDIO clock.
 * Pure logic: it needs a clock and three callbacks, so it runs in the browser (setInterval + AudioContext.currentTime)
 * and in Node (fake clock, tests/transport.test.js).
 *
 * Only one of SEQ / ARP produces notes at a time. Notes are sent as noteOn/noteOff with an explicit time;
 * the AudioWorklet applies them at that exact sample (see m55-worklet.js, message.f).
 */
'use strict';
const M55TRANSPORT = (() => {
  const RATE_BEATS = { '1/8': 0.5, '1/16': 0.25, '1/32': 0.125 };
  const LOOKAHEAD = 0.14;           /* seconds of audio scheduled ahead of the clock */

  /* the note list the arpeggiator walks through, for a given held-note set */
  function arpPattern(held, mode, octaves) {
    if (!held.length) return [];
    const base = (mode === 'ORDER' || mode === 'REPEAT') ? held.slice() : held.slice().sort((a, b) => a - b);
    const up = [];
    for (let o = 0; o < octaves; o++) for (const n of base) up.push(n + 12 * o);
    switch (mode) {
      case 'DOWN': return up.slice().reverse();
      case 'INCL': return up.length < 2 ? up : up.concat(up.slice().reverse());              /* 1 2 3 3 2 1 */
      case 'EXCL': return up.length < 3 ? up : up.concat(up.slice(1, -1).reverse());        /* 1 2 3 2     */
      case 'REPEAT': return up.flatMap(n => [n, n]);                                         /* each note twice (our reading of the manual) */
      default: return up;                                                                     /* UP, ORDER, RAND (random picks from this list) */
    }
  }

  class Transport {
    /* opts: now():s  noteOn(note,vel,when)  noteOff(note,when)  getHeld():[notes in press order]  getCfg():{seq,arp,transpose}
     *       onStep(info)  info={kind:'SEQ'|'ARP', index, when}    rand():[0,1) */
    constructor(opts) {
      this.o = opts; this.kind = null; this.running = false;
      this.idx = 0; this.next = 0; this.sounding = new Map(); this.latched = []; this.hadHeld = false;
    }
    start(kind) {
      this.stop();
      this.kind = kind; this.running = true; this.halting = false; this.haltAt = null; this.idx = 0; this.next = this.o.now() + 0.06; this.latched = []; this.hadHeld = false;
    }
    stop() {
      if (this.running) for (const [note] of this.sounding) this.o.noteOff(note, this.o.now(), 'transport:' + this.kind);
      this.sounding.clear(); this.running = false; this.kind = null;
    }
    /* call every ~25 ms */
    tick() {
      if (!this.running) return;
      const cfg = this.o.getCfg(), now = this.o.now();
      if (this.haltAt != null && now >= this.haltAt) { this.haltAt = null; this.stop(); if (this.o.onHalt) this.o.onHalt(); return; }
      if (this.halting) return;
      if (this.next < now - 0.25) this.next = now + 0.02;                  /* tab was throttled: do not play a burst of stale steps */
      let guard = 0;
      while (this.next < now + LOOKAHEAD && guard++ < 64 && !this.halting) {
        const t = this.next; let len;
        if (this.kind === 'S960') len = this.fire960(t, cfg.s960);
        else {
          const c = this.kind === 'SEQ' ? cfg.seq : cfg.arp;
          const stepDur = 60 / c.bpm * (RATE_BEATS[c.rate] || 0.25);        /* RATE_BEATS counts quarter-note beats */
          const sw = Math.min(0.75, Math.max(0.5, c.swing / 100)), pair = 2 * stepDur;
          len = this.idx % 2 === 0 ? pair * sw : pair * (1 - sw);           /* swing: first note of a pair gets pair*r */
          this.fire(t, Math.max(0.005, len * c.gate), cfg);
        }
        this.next += len; this.idx++;
      }
    }
    /* Moog 960 mode: 3 rows x 8 stages. Row 1 = pitch CV, rows 2/3 = external CVs, row 3 may scale the step time,
     * stage modes NORMAL/SKIP/STOP, 962-style chaining (chain 2/3 = 16/24 stages: row 1, then row 2, then row 3 feed the pitch). */
    fire960(t, c) {
      const n = 8 * c.chain; let k = 0;
      while (k < n && c.stage[(this.idx + k) % n % 8] === 1) k++;          /* SKIP stages take no time */
      if (k >= n) { this.halting = true; this.haltAt = t; return 1; }
      this.idx += k;
      const pos = this.idx % n, col = pos % 8, row = Math.floor(pos / 8);
      const v1 = c.rows[row][col], v2 = c.rows[1][col], v3 = c.rows[2][col];
      let dur = 1 / c.clock; if (c.r3t) dur *= Math.pow(2, 1 - 2 * (v3 / c.ranges[2]));
      const gateLen = Math.max(0.005, dur * c.gate), note = c.root + Math.round(12 * v1);
      if (this.o.ext) { this.o.ext(0, v2 / c.ranges[1], t); this.o.ext(1, v3 / c.ranges[2], t); }
      if (this.sounding.has(note)) this.o.noteOff(note, t, 'transport:' + this.kind);
      this.o.noteOn(note, 100, t, 'transport:' + this.kind); this.o.noteOff(note, t + gateLen, 'transport:' + this.kind); this.sounding.set(note, t + gateLen);
      for (const [nn, end] of this.sounding) if (end < t) this.sounding.delete(nn);
      this.o.onStep({ kind: 'S960', index: pos, col, row, when: t, note });
      if (c.stage[col] === 2) { this.halting = true; this.haltAt = t + gateLen; }   /* STOP: the stage plays, then the clock halts */
      return dur;
    }
    fire(t, gateLen, cfg) {
      let note = null, vel = 100, index = 0;
      if (this.kind === 'SEQ') {
        const s = cfg.seq, pt = s.patterns[s.pat], n = Math.max(1, Math.min(16, pt.len));
        index = this.idx % n; const st = pt.steps[index];
        if (st && st.g) { note = st.n + (cfg.transpose || 0); vel = st.a ? 127 : 90; }
      } else {
        const a = cfg.arp, held = this.o.getHeld();
        if (held.length) { if (!this.hadHeld) this.latched = []; for (const h of held) if (!this.latched.includes(h)) this.latched.push(h); this.hadHeld = true; } else this.hadHeld = false;
        const src = held.length ? held : (a.latch ? this.latched : []);
        const pat = arpPattern(src, a.mode, a.oct);
        if (pat.length) {
          index = a.mode === 'RAND' ? Math.floor(this.o.rand() * pat.length) : this.idx % pat.length;
          note = pat[index]; vel = (this.idx % 4 === 0) ? 112 : 96;
        }
      }
      if (note != null) {
        if (this.sounding.has(note)) this.o.noteOff(note, t, 'transport:' + this.kind);              /* same note again: close the old gate first */
        this.o.noteOn(note, vel, t, 'transport:' + this.kind); this.o.noteOff(note, t + gateLen, 'transport:' + this.kind);
        this.sounding.set(note, t + gateLen);
      }
      for (const [n, end] of this.sounding) if (end < t) this.sounding.delete(n);
      this.o.onStep({ kind: this.kind, index, when: t, note });
    }
  }
  return { Transport, arpPattern, RATE_BEATS, LOOKAHEAD };
})();
if (typeof module !== 'undefined' && module.exports) module.exports = M55TRANSPORT;
