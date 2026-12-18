/* M55 LCD: draws the 240x240 FM-1 screen from ONE view object.
 * The module diagram is drawn from M55MODEL.connections(patch) - the same data the engine runs - so every cable
 * on screen is a real connection. Live values (envelope, LFO, gate, sequencer step) come from the worklet meter. */
'use strict';
const LCD = (() => {
  const C = { bg: '#07080a', fg: '#eef1f4', orange: '#e87d1e', orangeHi: '#ff9d3b', ochre: '#d99b43', ochreDark: '#2b1d10',
              dim: '#5c4328', dim2: '#2b1d10', box: '#120e0b', hi: '#ff9d3b',
              AUDIO: '#e87d1e', CV: '#e5a93c', GATE: '#c7b8a1', TRIGGER: '#b87324', warn: '#ff6b5e' };
  /* Moog-era LCD palette: warm signal colors remain keyed to AUDIO, CV, GATE and TRIGGER. */
  const F = (px, b) => `${b ? 'bold ' : ''}${px}px ui-monospace, Menlo, Consolas, monospace`;
  const COLX = [5, 52, 99, 146, 193], BOXW = 38;
  const Mo = () => M55MODEL;

  function geom(mod, mini) {
    const m = Mo().MODULES[mod];
    return mini ? { x: COLX[m.col], y: 19 + m.row * 15, w: BOXW, h: 12 } : { x: COLX[m.col], y: 22 + m.row * 34.5, w: BOXW, h: 27 };
  }
  const PORTY = { 'KBD.CV': .3, 'SEQ.CV': .3, 'ARP.CV': .3, 'KBD.GATE': .7, 'SEQ.TRIG': .7, 'ARP.TRIG': .7 };
  function srcPt(c, g, mini) {
    const b = g(c.from.split('.')[0]), [mod, port] = c.from.split('.');
    if (mod === 'VCA' || mod === 'FX') return { x: b.x + b.w / 2, y: b.y + b.h, side: 'B' };
    return { x: b.x + b.w, y: b.y + b.h * (PORTY[c.from] || .5), side: 'R' };
  }
  function route(c, g, lanes, slots, top) {
    const [dm, dp] = c.to.split('.'), [sm] = c.from.split('.');
    const d = g(dm), s = srcPt(c, g), M = Mo().MODULES, sc = M[sm].col, dc = M[dm].col;
    const lane = (gap) => { lanes[gap] = (lanes[gap] || 0) + 1; return gap * 47 + 5 + 38 + 2 + ((lanes[gap] * 2) % 7); };
    if (dp === 'IN' && (dm === 'FX' || dm === 'OUT')) return [[s.x, s.y], [s.x, d.y]];
    if (dm === 'VCF' && dp === 'CV' && (sm === 'EG' || sm === 'EG-A' || sm === 'LFO')) {
      const k = (slots['VCF.CV'] = (slots['VCF.CV'] || 0) + 1), x = d.x + 6 + (k % 4) * 8, sg = g(sm);
      return (sm === 'EG' || sm === 'EG-A') ? [[x, sg.y], [x, d.y + d.h]] : [[x, sg.y + sg.h], [x, d.y]];
    }
    if (dp === 'FM') { const lx = lane(dc); const dy = d.y + d.h * .8; return [[s.x, s.y], [lx, s.y], [lx, dy], [d.x + d.w, dy]]; }
    const key = c.to; const k = (slots[key] = (slots[key] || 0) + 1);
    const base = dp === 'IN' ? (dm === 'MIX' ? .2 + (k % 4) * .2 : .3) : dp === 'GATE' ? .5 : dm === 'VCF' ? .8 : dp === 'RATE' ? .6 : .7;
    const dy = d.y + d.h * base, lx = lane(dc - 1);
    if (sc < dc) return [[s.x, s.y], [lx, s.y], [lx, dy], [d.x, dy]];
    const by = top - 2 - (lanes.bus = (lanes.bus || 0) + 1) * 2;            /* backward cable: over the top of the diagram */
    return [[b0(sm, g).x + b0(sm, g).w / 2 + (lanes.bus % 3) * 5 - 5, b0(sm, g).y], [b0(sm, g).x + b0(sm, g).w / 2 + (lanes.bus % 3) * 5 - 5, by], [lx, by], [lx, dy], [d.x, dy]];
  }
  function b0(m, g) { return g(m); }

  function box(ctx, mod, gm, st) {
    const m = Mo().MODULES[mod], g = gm(mod), on = st.hl.has(mod), dim = st.hl.size && !on;
    ctx.globalAlpha = dim ? 0.62 : 1;
    ctx.fillStyle = on ? C.orange : C.box; ctx.strokeStyle = on ? C.orangeHi : C.dim; ctx.lineWidth = on ? 1.5 : 1;
    ctx.beginPath(); ctx.roundRect(g.x, g.y, g.w, g.h, 3); ctx.fill(); ctx.stroke();
    ctx.fillStyle = on ? '#1a1008' : C.fg; ctx.textAlign = 'center'; ctx.textBaseline = 'middle';
    if (st.mini) { ctx.font = F(8, 1); ctx.fillText(mod, g.x + g.w / 2, g.y + g.h / 2 + 0.5); }
    else {
      ctx.font = F(9, 1); ctx.fillText(mod, g.x + g.w / 2, g.y + 8);
      ctx.font = F(7); ctx.fillStyle = on ? '#3b2512' : C.ochre; ctx.fillText(m.type, g.x + g.w / 2, g.y + 17);
    }
    /* live read-outs inside the box */
    const L = st.live;
    if (mod === 'EG') { ctx.fillStyle = C.CV; ctx.fillRect(g.x + 2, g.y + g.h - 3, (g.w - 4) * L.env, 2); }
    if (mod === 'EG-A') { ctx.fillStyle = C.CV; ctx.fillRect(g.x + 2, g.y + g.h - 3, (g.w - 4) * L.envA, 2); }
    if (mod === 'EG-B') { ctx.fillStyle = C.CV; ctx.fillRect(g.x + 2, g.y + g.h - 3, (g.w - 4) * L.envB, 2); }
    if (mod === 'LFO') { ctx.fillStyle = C.CV; ctx.fillRect(g.x + 2 + (g.w - 6) * (L.lfo + 1) / 2, g.y + g.h - 3, 2, 2); }
    if (mod === 'KBD' && L.gate) { ctx.fillStyle = C.GATE; ctx.fillRect(g.x + g.w - 5, g.y + 2, 3, 3); }
    if ((mod === 'SEQ' || mod === 'ARP' || mod === 'S960') && L.step >= 0 && st.ctl[mod]) { ctx.fillStyle = C.TRIGGER; ctx.fillRect(g.x + 2, g.y + g.h - 3, 3, 2); }
    ctx.globalAlpha = 1; ctx.textBaseline = 'alphabetic';
  }

  function diagram(ctx, v, mini) {
    const gm = (m) => geom(m, mini), mods = Mo().activeModules(v.patch, v.ctl), conns = Mo().connections(v.patch, v.ctl);
    const lanes = {}, slots = {}, top = mini ? 18 : 21;
    const st = { hl: v.hl, live: v.live, ctl: v.ctl, mini };
    for (const c of conns) {
      if (!mods.includes(c.from.split('.')[0]) || !mods.includes(c.to.split('.')[0])) continue;
      const pts = route(c, gm, lanes, slots, top);
      const touched = v.hl.has(c.from.split('.')[0]) || v.hl.has(c.to.split('.')[0]);
      const lv = Math.min(1, Math.abs(v.live[c.live] === undefined ? 0 : v.live[c.live]) * Math.min(1, Math.abs(c.amount) * 1.2));
      const sel = v.cableSel && v.cableSel.from === c.from && v.cableSel.to === c.to;
      ctx.globalAlpha = sel ? 1 : (v.hl.size && !touched ? 0.28 : 0.45 + 0.55 * lv);
      ctx.strokeStyle = sel ? C.orangeHi : C[c.type]; ctx.lineWidth = sel ? 2.4 : (c.kind === 'normal' || c.kind === 'ctl' ? 0.9 : 1.4) + 1.2 * lv;
      ctx.setLineDash(c.kind === 'ctl' ? [2, 2] : c.kind === 'depth' ? [4, 2] : []);
      ctx.beginPath(); pts.forEach((p, i) => i ? ctx.lineTo(p[0], p[1]) : ctx.moveTo(p[0], p[1])); ctx.stroke(); ctx.setLineDash([]);
      const e = pts[pts.length - 1]; ctx.fillStyle = sel ? C.orangeHi : C[c.type]; ctx.beginPath(); ctx.arc(e[0], e[1], mini ? 1.4 : 2, 0, 7); ctx.fill();
      ctx.globalAlpha = 1;
    }
    for (const m of mods) box(ctx, m, gm, st);
  }

  /* ---------- small graphs ---------- */
  function waveShape(kind, ph, pw) {
    switch (kind) { case 0: return Math.sin(2 * Math.PI * ph); case 1: return 4 * Math.abs(ph - 0.5) - 1; case 2: return 2 * ph - 1; default: return ph < pw ? 1 : -1; }
  }
  function gWave(ctx, kind, pw, x, y, w, h, cycles, lvl) {
    ctx.strokeStyle = C.orange; ctx.lineWidth = 1.5; ctx.beginPath();
    for (let i = 0; i <= w; i++) { const ph = ((i / w) * cycles) % 1, yy = y + h / 2 - waveShape(kind, ph, pw) * (h / 2 - 3) * (lvl == null ? 1 : lvl); i ? ctx.lineTo(x + i, yy) : ctx.moveTo(x, yy); }
    ctx.stroke();
  }
  function gAdsr(ctx, p, x, y, w, h, env) {
    const A = Math.log10(p.attack * 1000) / 4, D = Math.log10(p.decay * 1000) / 4, R = Math.log10(p.release * 1000) / 4;
    const tot = A + D + 0.35 + R, sx = (w - 8) / tot, y0 = y + h - 4, ys = y0 - p.sustain * (h - 10), yt = y + 4;
    const pts = [[x + 4, y0], [x + 4 + A * sx, yt], [x + 4 + (A + D) * sx, ys], [x + 4 + (A + D + .35) * sx, ys], [x + 4 + tot * sx, y0]];
    ctx.strokeStyle = C.orange; ctx.lineWidth = 1.6; ctx.beginPath(); pts.forEach((q, i) => i ? ctx.lineTo(q[0], q[1]) : ctx.moveTo(q[0], q[1])); ctx.stroke();
    ctx.setLineDash([2, 2]); ctx.strokeStyle = C.dim; ctx.beginPath(); ctx.moveTo(x + 4, ys); ctx.lineTo(x + w - 4, ys); ctx.stroke(); ctx.setLineDash([]);
    ctx.fillStyle = C.CV; ctx.fillRect(x + w - 6, y0 - env * (h - 8), 3, env * (h - 8) + 1);
    ctx.fillStyle = C.fg; ctx.font = F(7); ctx.textAlign = 'left'; ctx.fillText('A', pts[1][0] - 2, yt + 9); ctx.fillText('D', pts[2][0] - 2, ys - 3); ctx.fillText('R', pts[4][0] - 8, y0 - 3);
  }
  function g911(ctx, p, x, y, w, h, level) {
    const d = Math.max(0, p.delay || 0), a = Math.max(0.01, p.attack || 0), dc = Math.max(0.01, p.decay || 0);
    const r = Math.max(0.01, p.release || 0), hold = 0.35, total = d + a + dc + hold + r;
    const sx = (w - 8) / total, y0 = y + h - 4, yt = y + 4, ys = y0 - p.sustain * (h - 10);
    const pts = [[x + 4, y0], [x + 4 + d * sx, y0], [x + 4 + (d + a) * sx, yt],
      [x + 4 + (d + a + dc) * sx, ys], [x + 4 + (d + a + dc + hold) * sx, ys], [x + 4 + total * sx, y0]];
    ctx.strokeStyle = C.orange; ctx.lineWidth = 1.6; ctx.beginPath(); pts.forEach((q, i) => i ? ctx.lineTo(q[0], q[1]) : ctx.moveTo(q[0], q[1])); ctx.stroke();
    ctx.fillStyle = C.CV; ctx.fillRect(x + w - 6, y0 - level * (h - 8), 3, level * (h - 8) + 1);
    ctx.fillStyle = C.fg; ctx.font = F(7); ctx.textAlign = 'left'; ctx.fillText('DELAY / T1 / T2 / ESUS / T3', x + 5, y + 9);
  }
  function gFilter(ctx, p, x, y, w, h) {
    ctx.strokeStyle = C.orange; ctx.lineWidth = 1.6; ctx.beginPath();
    const k = p.res * 4.5;               /* same scale as the engine (D5): linear 4-pole ladder with feedback k */
    for (let i = 0; i <= w; i++) {
      const f = 20 * Math.pow(900, i / w), r = f / p.cutoff;
      let re = 1, im = 0; for (let j = 0; j < 4; j++) { const nr = re - im * r, ni = re * r + im; re = nr; im = ni; }   /* (1+jr)^4 */
      re += k; const mag = 1 / Math.hypot(re, im), db = 20 * Math.log10(mag + 1e-6);
      const yy = y + h - 4 - Math.min(1, Math.max(0, (db + 48) / 66)) * (h - 8); i ? ctx.lineTo(x + i, yy) : ctx.moveTo(x + i, yy);
    }
    ctx.stroke(); ctx.fillStyle = C.dim; ctx.font = F(7); ctx.textAlign = 'right'; ctx.fillText('lineair model, 24 dB/oct', x + w - 2, y + 8);
  }
  function gBars(ctx, items, x, y, w, h) {
    const bw = w / items.length;
    items.forEach((it, i) => {
      const bx = x + i * bw + 4, bh = (h - 20) * it.v;
      ctx.fillStyle = C.dim2; ctx.fillRect(bx, y + 4, bw - 8, h - 20); ctx.fillStyle = it.c || C.orange; ctx.fillRect(bx, y + 4 + (h - 20) - bh, bw - 8, bh);
      ctx.fillStyle = C.fg; ctx.font = F(7); ctx.textAlign = 'center'; ctx.fillText(it.l, bx + (bw - 8) / 2, y + h - 6);
    });
  }
  function gSeq(ctx, v, x, y, w, h) {
    const sq = v.patch.seq, s = sq.patterns[sq.pat], cw = (w - 8) / 16;
    for (let i = 0; i < 16; i++) {
      const st = s.steps[i], bx = x + 4 + i * cw, inLen = i < s.len, play = v.live.stepIdx === i && v.live.stepKind === 'SEQ' && v.ctl.SEQ, cur = v.cursor === i;
      const bh = st.g ? 6 + (st.n - 24) / 72 * (h - 26) : 3;
      ctx.globalAlpha = inLen ? 1 : 0.3;
      ctx.fillStyle = play ? C.TRIGGER : st.g ? (st.a ? C.GATE : C.orange) : C.dim; ctx.fillRect(bx + 1, y + h - 12 - bh, cw - 2, bh);
      if (cur) { ctx.strokeStyle = C.orangeHi; ctx.lineWidth = 1.3; ctx.strokeRect(bx, y + 1, cw, h - 11); }
      ctx.globalAlpha = 1; ctx.fillStyle = C.fg; ctx.font = F(6); ctx.textAlign = 'center'; ctx.fillText(String(i + 1), bx + cw / 2, y + h - 3);
    }
    ctx.textAlign = 'left'; ctx.font = F(8, 1); ctx.fillStyle = C.orangeHi;
    const st = s.steps[v.cursor]; ctx.fillText(`P${String(sq.pat + 1).padStart(2, '0')} STEP ${v.cursor + 1}  ${st.g ? Mo().noteName(st.n) : 'REST'}${st.a ? ' ACC' : ''}${v.rec ? '  ●REC' : ''}`, x + 4, y + 8);
  }
  function gS960(ctx, v, x, y, w, h) {
    const c = v.patch.s960, cw = (w - 26) / 8, L = v.live, run = v.ctl.S960 && L.stepKind === 'S960' && L.stepIdx >= 0;
    const pos = run ? L.stepIdx : -1, pcol = pos % 8, prow = Math.floor(pos / 8);
    ctx.textAlign = 'left'; ctx.font = F(8, 1); ctx.fillStyle = C.orangeHi;
    ctx.fillText(`960  CHAIN ${8 * c.chain}  ${c.clock.toFixed(1)}Hz  0V=${Mo().noteName(c.root)}${c.r3t ? '  R3=TIME' : ''}`, x + 4, y + 9);
    for (let r = 0; r < 3; r++) {
      const ry = y + 14 + r * 19; ctx.fillStyle = C.fg; ctx.font = F(7); ctx.fillText(`${r + 1}·${c.ranges[r]}V`, x + 3, ry + 11);
      for (let k = 0; k < 8; k++) {
        const bx = x + 24 + k * cw, hgt = 3 + c.rows[r][k] / c.ranges[r] * 13, st = c.stage[k];
        ctx.fillStyle = C.dim2; ctx.fillRect(bx, ry, cw - 2, 16);
        const playing = run && pcol === k && (c.chain === 1 || r === (c.chain > 1 ? prow : 0) || r > 0);
        ctx.fillStyle = st === 1 ? C.dim : playing ? C.TRIGGER : r === 0 ? C.orange : r === 1 ? C.CV : C.GATE; ctx.fillRect(bx, ry + 16 - hgt, cw - 2, hgt);
        if (v.row === r && v.cursor % 8 === k) { ctx.strokeStyle = C.orangeHi; ctx.lineWidth = 1.3; ctx.strokeRect(bx - .5, ry - .5, cw - 1, 17); }
      }
    }
    ctx.font = F(7); ctx.fillStyle = C.fg; ctx.textAlign = 'center';
    for (let k = 0; k < 8; k++) ctx.fillText('NSX'[c.stage[k]] + (k + 1), x + 24 + k * cw + (cw - 2) / 2, y + h - 3);
  }
  function gArp(ctx, v, x, y, w, h) {
    const a = v.patch.arp, TR = M55TRANSPORT, held = v.held;
    const pat = TR.arpPattern(held, a.mode, a.oct);
    ctx.textAlign = 'left'; ctx.font = F(9, 1); ctx.fillStyle = a.on ? C.orangeHi : C.dim; ctx.fillText(`${a.on ? 'ARP ON' : 'ARP OFF'}  ${a.mode}  x${a.oct}oct  ${a.rate}`, x + 4, y + 12);
    ctx.font = F(8); ctx.fillStyle = C.fg; ctx.fillText(held.length ? 'held: ' + held.map(Mo().noteName).join(' ') : 'houd toetsen vast', x + 4, y + 26);
    const per = Math.min(10, pat.length), px = x + 4;
    for (let i = 0; i < Math.min(pat.length, 24); i++) {
      const bx = px + i * ((w - 8) / Math.min(24, Math.max(8, pat.length))), by = y + h - 8 - ((pat[i] - Math.min(...pat)) / Math.max(12, Math.max(...pat) - Math.min(...pat))) * (h - 44);
      const play = v.ctl.ARP && v.live.stepKind === 'ARP' && (v.live.stepIdx % pat.length) === i;
      ctx.fillStyle = play ? C.TRIGGER : C.orange; ctx.fillRect(bx, by, Math.max(3, (w - 8) / Math.max(8, pat.length) - 2), 4);
    }
  }
  function gScope(ctx, sc, x, y, w, h) {
    ctx.strokeStyle = C.orange; ctx.lineWidth = 1.2; ctx.beginPath();
    for (let i = 0; i < 256; i++) { const xx = x + i / 255 * w, yy = y + h / 2 - sc[i] * h * 1.4; i ? ctx.lineTo(xx, yy) : ctx.moveTo(xx, yy); }
    ctx.stroke();
  }
  function graphFor(ctx, v, x, y, w, h) {
    const p = v.patch.params, mod = v.focus, L = v.live;
    ctx.fillStyle = C.box; ctx.fillRect(x, y, w, h); ctx.strokeStyle = C.dim2; ctx.strokeRect(x + .5, y + .5, w - 1, h - 1);
    if (/^VCO/.test(mod)) { const n = +mod[3] - 1; gWave(ctx, p.wave[n], p.pw[n], x + 4, y + 4, w - 8, h - 8, 3, p.mix[n]); }
    else if (mod === 'EG') gAdsr(ctx, p, x, y, w, h, L.env);
    else if (mod === 'EG-A') g911(ctx, p.egA, x, y, w, h, L.envA);
    else if (mod === 'EG-B') g911(ctx, p.egB, x, y, w, h, L.envB);
    else if (mod === 'LFO') { gWave(ctx, p.lfoWave, .5, x + 4, y + 4, w - 8, h - 8, 2); ctx.fillStyle = C.CV; ctx.fillRect(x + w - 7, y + h / 2 - L.lfo * (h / 2 - 4) - 1, 4, 3); }
    else if (mod === 'VCF') gFilter(ctx, p, x + 2, y, w - 4, h);
    else if (mod === 'SEQ') gSeq(ctx, v, x, y, w, h);
    else if (mod === 'ARP') gArp(ctx, v, x, y, w, h);
    else if (mod === 'S960') gS960(ctx, v, x, y, w, h);
    else if (mod === 'FX') gBars(ctx, [{ l: 'DRIVE', v: v.patch.fx.drive }, { l: 'DLY', v: v.patch.fx.dly.mix }, { l: 'REV', v: v.patch.fx.rev.mix }], x, y, w, h);
    else if (mod === 'MIX') gBars(ctx, [...p.mix.map((m, i) => ({ l: 'VCO' + (i + 1), v: m })), { l: 'NOISE', v: Math.min(1, p.noiseMix / 2) }], x, y, w, h);
    else if (mod === 'VCA') { ctx.strokeStyle = C.orange; ctx.lineWidth = 1.5; ctx.beginPath(); for (let i = 0; i <= 60; i++) { const u = i / 60, g = (p.vcaExp ? u * u : u) * p.vcaGain; const xx = x + 10 + u * (w - 20), yy = y + h - 8 - g * (h - 16); i ? ctx.lineTo(xx, yy) : ctx.moveTo(xx, yy); } ctx.stroke(); ctx.fillStyle = C.fg; ctx.font = F(7); ctx.textAlign = 'left'; ctx.fillText('EG -> gain (' + (p.vcaExp ? 'EXP' : 'LIN') + ')', x + 6, y + 9); }
    else gScope(ctx, L.scope, x + 2, y, w - 4, h);
  }

  /* ---------- screen ---------- */
  function topBar(ctx, v) {
    ctx.fillStyle = C.box; ctx.fillRect(0, 0, 240, 16); ctx.strokeStyle = C.dim; ctx.strokeRect(0.5, 0.5, 239, 15); ctx.fillStyle = C.orangeHi; ctx.font = F(10, 1); ctx.textAlign = 'left';
    ctx.fillText(`${typeof v.no === 'number' ? String(v.no).padStart(3, '0') : String(v.no)} ${v.patch.name}`, 4, 12);
    ctx.textAlign = 'right'; ctx.fillText(v.patch.origin.status[0], 200, 12);
    ctx.strokeStyle = C.ochreDark; ctx.lineWidth = 1; ctx.strokeRect(208.5, 4.5, 20, 8); ctx.fillRect(229, 7, 2, 3); ctx.fillRect(210, 6, 14, 5);
  }
  function bottomBar(ctx, v) {
    ctx.fillStyle = C.dim2; ctx.fillRect(0, 224, 240, 16); ctx.fillStyle = C.orange; ctx.font = F(9, 1); ctx.textAlign = 'left';
    ctx.fillText(`${v.mode}${v.pages > 1 ? ` ${v.page + 1}/${v.pages}` : ''}`, 4, 235);
    ctx.fillStyle = v.msg ? C.GATE : C.fg; ctx.font = F(8); ctx.textAlign = 'center'; ctx.fillText(v.msg || '', 120, 235);
    ctx.textAlign = 'right'; ctx.fillStyle = C.ochre; ctx.font = F(9, 1);
    ctx.fillText(`${v.patch.params.poly ? 'POLY' : 'MONO'}${v.ctl.SEQ ? ' ▶SEQ' : v.ctl.S960 ? ' ▶960' : v.ctl.ARP ? ' ▶ARP' : ''}${v.rec ? ' ●' : ''}`, 236, 235);
  }
  function strip(ctx, v) {
    const y = 166, cw = 60;
    for (let i = 0; i < 4; i++) {
      const k = v.knobs[i], x = 1 + i * cw; ctx.fillStyle = (v.touched === i) ? C.ochreDark : C.box; ctx.fillRect(x + 1, y, cw - 2, 56);
      ctx.strokeStyle = v.touched === i ? C.orangeHi : C.dim; ctx.strokeRect(x + 1.5, y + .5, cw - 3, 55);
      ctx.textAlign = 'left';
      if (!k) { ctx.fillStyle = C.dim; ctx.font = F(8); ctx.fillText('K' + (i + 1), x + 5, y + 12); ctx.fillText('—', x + 5, y + 34); continue; }
      ctx.fillStyle = C.ochre; ctx.font = F(7); ctx.fillText(k.mod, x + 5, y + 10);
      ctx.fillStyle = C.fg; ctx.font = F(8, 1); ctx.fillText(k.label.slice(0, 8), x + 5, y + 21);
      ctx.fillStyle = C.orangeHi; ctx.font = F(k.text.length > 6 ? 10 : 13, 1); ctx.fillText(k.text, x + 5, y + 38);
      ctx.fillStyle = C.ochreDark; ctx.fillRect(x + 5, y + 46, cw - 12, 4); ctx.fillStyle = C.orange; ctx.fillRect(x + 5, y + 46, (cw - 12) * Math.min(1, Math.max(0, k.norm)), 4);
    }
  }
  function patchEditor(ctx, v) {
    ctx.fillStyle = C.fg; ctx.textAlign = 'left'; ctx.font = F(9, 1);
    ctx.fillText('PATCH GRAPH EDITOR', 6, 32);
    ctx.fillStyle = C.CV; ctx.font = F(7); ctx.fillText('SELECT = SOURCE     ALGORITHM = DEST', 6, 45);
    ctx.fillStyle = C.orangeHi; ctx.font = F(8, 1); ctx.fillText('FROM', 7, 67);
    ctx.fillStyle = C.fg; ctx.font = F(10, 1); ctx.fillText(String(v.graphFrom || '—').slice(0, 27), 7, 80);
    ctx.fillStyle = C.orangeHi; ctx.font = F(8, 1); ctx.fillText('TO', 7, 101);
    ctx.fillStyle = C.fg; ctx.font = F(10, 1); ctx.fillText(String(v.graphTo || '—').slice(0, 27), 7, 114);
    ctx.fillStyle = v.graphType ? C.GATE : C.orange; ctx.font = F(8, 1); ctx.fillText('TYPE  ' + (v.graphType || 'INCOMPATIBLE'), 7, 132);
    ctx.fillStyle = C.fg; ctx.fillText('AMOUNT  ' + Math.round((v.graphAmount || 0) * 100) + '%', 7, 145);
    ctx.fillStyle = C.dim; ctx.font = F(6);
    ctx.fillText('PLAY = ADD   REC = REMOVE SELECTED PATCH CABLE', 6, 157);
    ctx.textAlign = 'right'; ctx.fillText('CABLES ' + v.graphCableCount + '/' + v.graphCableLimit, 235, 32);
    ctx.textAlign = 'left';
  }
  function templateEditor(ctx, v) {
    ctx.fillStyle = C.fg; ctx.textAlign = 'left'; ctx.font = F(9, 1);
    ctx.fillText('DESIGN TEMPLATE IMPORT', 6, 32);
    ctx.fillStyle = C.orangeHi; ctx.font = F(11, 1); ctx.fillText(String(v.templateName || 'NO TEMPLATE').slice(0, 27), 7, 57);
    ctx.fillStyle = C.CV; ctx.font = F(8); ctx.fillText('TARGET  USER ' + v.templateSlot + '     ' + v.templateIndex + '/' + v.templateCount, 7, 76);
    ctx.fillStyle = C.fg; ctx.font = F(7);
    const words = String(v.templatePlay || '').split(/\\s+/); let line = '', y = 96;
    for (const word of words) { const next = line ? line + ' ' + word : word; if (ctx.measureText(next).width > 220 && line) { ctx.fillText(line, 7, y); y += 11; line = word; } else line = next; if (y > 135) break; }
    if (line && y <= 146) ctx.fillText(line, 7, y);
    ctx.fillStyle = C.dim; ctx.font = F(6);
    ctx.fillText('PRESETS / SELECT = TEMPLATE', 6, 153);
    ctx.fillText('ALGORITHM = USER SLOT', 6, 163);
    ctx.fillText('PLAY = IMPORT   REC = CANCEL   SEL = EXIT', 6, 173);
    ctx.textAlign = 'left';
  }
  function list(ctx, v) {
    const cs = v.connsList, first = Math.max(0, Math.min(v.cableIdx - 5, Math.max(0, cs.length - 12)));
    ctx.font = F(8); ctx.textAlign = 'left';
    for (let i = 0; i < 12; i++) {
      const c = cs[first + i]; if (!c) break; const y = 29 + i * 11, sel = first + i === v.cableIdx;
      if (sel) { ctx.fillStyle = C.dim2; ctx.fillRect(2, y - 8, 236, 10); }
      ctx.fillStyle = C[c.type]; ctx.fillText(`${c.from}>${c.to}`, 5, y); ctx.fillStyle = C.fg; ctx.textAlign = 'right';
      ctx.fillText(`${c.type.slice(0, 5)} ${c.kind === 'ctl' || c.kind === 'normal' ? c.kind.slice(0, 4) : (c.amount >= 0 ? '+' : '') + Math.round(c.amount * 100) + '%'}`, 236, y); ctx.textAlign = 'left';
    }
  }
  function draw(ctx, v) {
    ctx.fillStyle = C.bg; ctx.fillRect(0, 0, 240, 240); ctx.lineCap = 'round'; ctx.lineJoin = 'round';
    topBar(ctx, v);
    if (v.view === 'template') templateEditor(ctx, v);
    else if (v.view === 'patch') patchEditor(ctx, v);
    else if (v.view === 'list') list(ctx, v);
    else if (v.view === 'diagram') {
      diagram(ctx, v, false);
      ctx.fillStyle = C.fg; ctx.font = F(7); ctx.textAlign = 'left';
      ctx.fillText(v.caption || '', 4, 163);
    } else { diagram(ctx, v, true); graphFor(ctx, v, 3, 84, 234, 76); }
    strip(ctx, v); bottomBar(ctx, v);
  }
  return { draw, C };
})();
