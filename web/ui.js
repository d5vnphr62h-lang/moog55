/* M55 Pocket UI: FM-1 front panel -> state -> (engine, LCD). No key is used as a menu: the 27 keys always play notes.
 * Navigation uses the real FM-1 controls: mode buttons, SELECT / PRESETS / ALGORITHM encoders, KNOB1-4. */
'use strict';
(() => {
  const Mo = M55MODEL, PATCHES = window.M55_PATCHES, PATCH_BANK = M55PATCHBANK.create(window.M55_PATCHES, { getItem: k => localStorage.getItem(k), setItem: (k, v) => localStorage.setItem(k, v) }, p => Mo.validate(p).length === 0), TR = M55TRANSPORT;
  const $ = (s, r) => (r || document).querySelector(s), $$ = (s, r) => Array.from((r || document).querySelectorAll(s));
  const clamp = (x, a, b) => Math.min(b, Math.max(a, x));
  const clone = (o) => JSON.parse(JSON.stringify(o));
  const lsGet = (k) => { try { return localStorage.getItem(k); } catch (e) { return null; } };
  const lsSet = (k, v) => { try { localStorage.setItem(k, v); } catch (e) { /* private mode */ } };

  /* GLO extras that are not part of a patch */
  Mo.PARAMS['glo.bend'] = { key: 'glo.bend', label: 'BEND', mod: 'KBD', kind: 'int', min: 1, max: 24, step: 1, get: s => s.g.bend, set: (s, v) => { s.g.bend = v; }, fmt: v => '±' + v + 'st' };
  Mo.PARAMS['glo.ch'] = { key: 'glo.ch', label: 'MIDI CH', mod: 'KBD', kind: 'int', min: 0, max: 16, step: 1, get: s => s.g.ch, set: (s, v) => { s.g.ch = v; }, fmt: v => v ? String(v) : 'OMNI' };

  const S = {
    idx: 16, no: 'INIT', patch: null, g: { bend: 2, ch: 0 }, mode: 'HOME', page: 0, modIdx: 0, oct: 0, cursor: 0, step: 0, envFocus: 'EG-A', graphEdit: false, graphFrom: 0, graphTo: 0, graphAmount: 0.5, templateMode: false, templateIdx: 0, templateSlot: 1,
    ctl: { SEQ: false, ARP: false, S960: false }, row: 0, held: [], rec: false, list: false, cableIdx: 0, cableSel: null, homeFocus: null,
    acc: [{}, {}, {}, {}], touched: -1, touchedAt: 0, msg: '', msgUntil: 0, started: false, midiOut: false,
    live: { env: 0, envA: 0, envB: 0, lfo: 0, gate: 0, step: 0, stepIdx: -1, stepKind: '', scope: new Float32Array(256) }, stepQ: [], lastStepAt: 0,
  };
  const keyDown = new Map();                      /* pointerId|'kb:x'|'midi:n' -> {sent, phys} */
  const flash = (m, ms) => { S.msg = m; S.msgUntil = performance.now() + (ms || 1400); };

  /* ---------- engine glue ---------- */
  function commit() {
    A.setPatch(Mo.toEngine(S.patch)); A.setFx(S.patch.fx);
  }
  function loadPatch(i) {
    const entry = PATCH_BANK.getEntry(i); stopTransport(); S.ctl.ARP = false;
    const p = clone(entry.patch);
    S.patch = p; S.idx = entry.index;
    S.no = entry.kind === 'factory' ? entry.number : entry.kind === 'user' ? 'U' + entry.slot : 'INIT';
    S.cursor = 0; S.cableSel = null; S.cableIdx = 0; S.homeFocus = null; S.acc = [{}, {}, {}, {}];
    S.patch.arp.on = false; S.page = 0; S.modIdx = 0;
    if (A.ready) { A.panic(); commit(); }
    flash(entry.corrupt ? 'USER ' + entry.slot + ' DATA ERROR' : entry.empty ? 'USER ' + entry.slot + ' EMPTY' : p.origin.status);
  }
  function savePatch() {
    const entry = PATCH_BANK.getEntry(S.idx);
    if (entry.kind !== 'user') { flash('SELECT USER 1-4'); return; }
    if (entry.corrupt) { flash('USER SLOT DATA ERROR'); return; }
    if (!entry.empty && !window.confirm('Replace USER ' + entry.slot + '?')) { flash('SAVE CANCELLED'); return; }
    const result = PATCH_BANK.save(S.idx, S.patch, { confirmOverwrite: !entry.empty });
    if (!result.ok) {
      flash(result.reason === 'confirm' ? 'CONFIRM OVERWRITE' : result.reason === 'corrupt' ? 'USER SLOT DATA ERROR' : result.reason === 'target' ? 'SELECT USER 1-4' : 'SAVE FAILED');
      return;
    }
    S.patch = result.patch; S.idx = result.index; S.no = 'U' + result.slot;
    flash('SAVED USER ' + result.slot);
  }
  function selectedFm1OutputId() {
    const c = FM1LINK.state.cfg;
    return c.outputId && FM1LINK.state.outs.some(o => o.id === c.outputId && o.fm1 && o.state !== 'disconnected') ? c.outputId : null;
  }
  /* Pair every successful sequencer Note On with the exact output/channel that accepted it. */
  const midiOutSeqNotes = new Map();
  const tr = new TR.Transport({
    now: () => A.now(),
    noteOn: (n, v, w, owner) => {
      A.noteOn(n, v, w, owner || 'transport:' + S.mode);
      if (!S.midiOut) return;
      const outputId = selectedFm1OutputId(), channel = FM1LINK.state.cfg.noteChannel;
      if (outputId && FM1LINK.noteOn(channel, n, v, true, outputId)) {
        const q = midiOutSeqNotes.get(n) || [];
        q.push({ channel, outputId });
        midiOutSeqNotes.set(n, q);
      }
    },
    noteOff: (n, w, owner) => {
      A.noteOff(n, w, owner || 'transport:' + S.mode);
      const q = midiOutSeqNotes.get(n);
      if (!q || !q.length) return;
      const route = q.shift();
      FM1LINK.noteOff(route.channel, n, true, route.outputId);
      if (!q.length) midiOutSeqNotes.delete(n);
    },
    getHeld: () => S.held.map(h => h.note), getCfg: () => ({ seq: S.patch.seq, arp: S.patch.arp, s960: S.patch.s960, transpose: S.oct * 12 }),
    ext: (i, v, w) => A.ext(i, v, w), onHalt: () => { S.ctl.S960 = false; S.ctl.SEQ = false; flash('STOP (960)'); },
    onStep: (st) => S.stepQ.push(st), rand: Math.random,
  });
  function stopTransport() { tr.stop(); S.ctl.SEQ = false; S.ctl.S960 = false; S.ctl.ARP = false; if (S.patch) S.patch.arp.on = false; S.stepQ.length = 0; S.live.stepIdx = -1; }
  function setArp(on) {
    if (!A.ready) return;
    if (on) { if (S.ctl.SEQ || S.ctl.S960) { tr.stop(); S.ctl.SEQ = false; S.ctl.S960 = false; } S.patch.arp.on = true; S.ctl.ARP = true; tr.start('ARP'); A.panic(); commit(); }
    else { if (S.ctl.ARP) tr.stop(); S.ctl.ARP = false; S.patch.arp.on = false; }
  }
  function toggleSeq() {
    if (!A.ready) return;
    if (S.ctl.SEQ || S.ctl.S960) { tr.stop(); S.ctl.SEQ = false; S.ctl.S960 = false; flash('STOP'); return; }
    if (S.ctl.ARP) { tr.stop(); S.ctl.ARP = false; S.patch.arp.on = false; }
    if (S.patch.seq.kind === '960') { S.ctl.S960 = true; tr.start('S960'); flash('PLAY 960'); }
    else { S.ctl.SEQ = true; tr.start('SEQ'); flash('PLAY'); }
  }
  setInterval(() => tr.tick(), 25);

  /* ---------- keys: always notes ---------- */
  const WHITE = [53, 55, 57, 59, 60, 62, 64, 65, 67, 69, 71, 72, 74, 76, 77, 79];   /* F3 .. G5 = the FM-1's 27 keys */
  const BLACK = [[54, 6.25, 'OP1'], [56, 12.5, 'OP2'], [58, 18.75, 'OP3'], [61, 31.25, 'OP4'], [63, 37.5, 'OP5'], [66, 50, 'OP6'],
                 [68, 56.25, 'PIT'], [70, 62.5, 'GLO'], [73, 75, 'MONO'], [75, 81.25, 'POLY'], [78, 93.75, '']];
  const keyEl = new Map();
  WHITE.forEach(n => { const b = document.createElement('button'); b.type = 'button'; b.className = 'white-key'; b.dataset.note = n; $('#white-keys').appendChild(b); keyEl.set(n, b); });
  BLACK.forEach(([n, pos, lab]) => {
    const b = document.createElement('button'); b.type = 'button'; b.className = 'black-key'; b.style.left = pos + '%'; b.dataset.note = n;
    b.innerHTML = `<span class="slot"></span><span class="sub">${lab}</span>`; $('#black-keys').appendChild(b); keyEl.set(n, b);
  });
  [25, 43.75, 68.75, 87.5].forEach(p => { const d = document.createElement('div'); d.className = 'key-dot'; d.style.left = p + '%'; $('#black-keys').appendChild(d); });

  function pressNote(id, phys, vel, routeMidi) {
    if (keyDown.has(id)) return;
    const note = phys + 12 * S.oct; if (note < 0 || note > 127) return;
    const linkCfg = FM1LINK.state.cfg;
    const outputId = routeMidi && S.midiOut && !S.patch.arp.on ? selectedFm1OutputId() : null;
    const e = { phys, note, direct: false, virtualKey: !!routeMidi, midiOut: false, midiOutChannel: linkCfg.noteChannel, midiOutPortId: outputId };
    keyDown.set(id, e);
    if (routeMidi && linkCfg.profile === 'stock' && linkCfg.keyLedMirror && phys >= 53 && phys <= 79 && linkCfg.outputId) { const index = phys - 53, channel = linkCfg.keyLedChannel, outputId = linkCfg.outputId; if (FM1LINK.sendKeyLed(index, true, channel, outputId)) e.keyLed = { index, channel, outputId }; }
    S.held.push({ id, note });
    const el = keyEl.get(phys); if (el) el.classList.add('active');
    if (S.rec && S.mode === 'SEQ' && S.patch.seq.kind === '960') {
      const c = S.patch.s960; c.rows[S.row][S.cursor % 8] = clamp(Math.round((note - c.root) / 12 * 12) / 12, 0, c.ranges[S.row]); S.cursor = (S.cursor + 1) % 8;
    } else if (S.rec && S.mode === 'SEQ') {
      const st = S.patch.seq.patterns[S.patch.seq.pat].steps[S.cursor]; st.n = clamp(note, 24, 96); st.g = 1; S.cursor = (S.cursor + 1) % Math.max(1, S.patch.seq.patterns[S.patch.seq.pat].len);
    }
    if (!S.patch.arp.on) {
      e.direct = true;
      A.noteOn(note, vel || 100, undefined, 'key:' + id);
      if (e.midiOutPortId) e.midiOut = FM1LINK.noteOn(e.midiOutChannel, note, vel || 100, true, e.midiOutPortId) > 0;
    }
  }
  function releaseNote(id) {
    const e = keyDown.get(id); if (!e) return; keyDown.delete(id);
    S.held = S.held.filter(h => h.id !== id);
    if (![...keyDown.values()].some(k => k.phys === e.phys)) { const el = keyEl.get(e.phys); if (el) el.classList.remove('active'); }
    if (e.keyLed) FM1LINK.sendKeyLed(e.keyLed.index, false, e.keyLed.channel, e.keyLed.outputId);
    if (e.direct) A.noteOff(e.note, undefined, 'key:' + id); if (e.midiOut) FM1LINK.noteOff(e.midiOutChannel, e.note, true, e.midiOutPortId);
  }
  function releaseAll() { for (const id of [...keyDown.keys()]) releaseNote(id); }
  function refreshHeldKeyLeds(outputId, channel, enabled) {
    for (const e of keyDown.values()) if (e.virtualKey && e.phys >= 53 && e.phys <= 79) {
      const index = e.phys - 53;
      if (enabled && FM1LINK.state.cfg.profile === 'stock' && outputId && FM1LINK.sendKeyLed(index, true, channel, outputId)) {
        e.keyLed = { index, channel, outputId };
      } else e.keyLed = null;
    }
  }
  const noteAt = (x, y) => { const el = document.elementFromPoint(x, y), k = el && el.closest && el.closest('[data-note]'); return k ? +k.dataset.note : null; };
  const kb = $('#keybed'), ptr = new Map();
  kb.addEventListener('pointerdown', (e) => { e.preventDefault(); kb.setPointerCapture(e.pointerId); const n = noteAt(e.clientX, e.clientY); if (n == null) return; ptr.set(e.pointerId, n); pressNote('p' + e.pointerId, n, 100, true); });
  kb.addEventListener('pointermove', (e) => {
    if (!ptr.has(e.pointerId)) return; const n = noteAt(e.clientX, e.clientY);
    if (n != null && n !== ptr.get(e.pointerId)) { releaseNote('p' + e.pointerId); ptr.set(e.pointerId, n); pressNote('p' + e.pointerId, n, 100, true); }
  });
  const up = (e) => { if (ptr.has(e.pointerId)) { releaseNote('p' + e.pointerId); ptr.delete(e.pointerId); } };
  kb.addEventListener('pointerup', up); kb.addEventListener('pointercancel', up); kb.addEventListener('lostpointercapture', up);
  kb.addEventListener('contextmenu', e => e.preventDefault());
  const KEYMAP = 'awsedftgyhujkolp;\''; const kbHeld = new Set();
  addEventListener('keydown', (e) => { if (e.repeat || e.metaKey || e.ctrlKey || e.altKey) return; const i = KEYMAP.indexOf(e.key); if (i < 0) return; kbHeld.add(e.key); pressNote('k' + e.key, clamp(60 + i, 53, 79), 100, true); });
  addEventListener('keyup', (e) => { if (kbHeld.delete(e.key)) releaseNote('k' + e.key); });

  /* ---------- pages / knob assignment ---------- */
  const editMods = () => Mo.activeModules(S.patch, S.ctl);
  function layout() {
    const P = S.patch, m = S.mode; let keys, focus = null, pages = 1, hl = new Set(), view = 'graph';
    const pg = (mod) => { const l = Mo.pagesFor(P, mod); pages = l.length; return l[Math.min(S.page, l.length - 1)]; };
    switch (m) {
      case 'HOME': keys = P.macros; view = 'diagram'; if (S.homeFocus) hl = new Set([S.homeFocus]); break;
      case 'EDIT': { const l = editMods(); focus = l[S.modIdx % l.length]; keys = pg(focus); break; }
      case 'ENV': focus = P.schema === 2 ? S.envFocus : 'EG'; keys = pg(focus); break;
      case 'LFO': focus = 'LFO'; keys = pg('LFO'); break;
      case 'FX': focus = 'FX'; keys = pg('FX'); break;
      case 'GLO': focus = 'KBD'; pages = 2; keys = S.page % 2 ? ['glo.ch', 'out.master'] : ['kbd.glide', 'kbd.mode', 'kbd.octave', 'glo.bend']; break;
      case 'ARP': focus = 'ARP'; keys = pg('ARP'); break;
      case 'SEQ': focus = P.seq.kind === '960' ? 'S960' : 'SEQ'; keys = pg(focus); break;
    }
    if (S.list) view = 'list';
    if (S.graphEdit) { view = 'patch'; focus = null; keys = []; pages = 1; }
    if (S.templateMode) { view = 'template'; focus = null; keys = []; pages = 1; }
    if (focus) hl.add(focus);
    return { keys: keys.slice(0, 4), focus, pages, hl, view };
  }
  const state = () => ({ patch: S.patch, step: S.patch.seq.kind === '960' && S.mode === 'SEQ' || S.mode === 'EDIT' && editMods()[S.modIdx % editMods().length] === 'S960' ? S.cursor % 8 : S.cursor, row: S.row, g: S.g });
  function knobDesc(i) { const L = layout(); const k = L.keys[i]; return k ? Mo.PARAMS[k] : null; }

  function turnK(i, delta) {
    if (S.templateMode) return;
    if (S.graphEdit) { if (i === 0) { S.graphAmount = clamp(S.graphAmount + delta * 2, -1, 1); S.touched = i; S.touchedAt = performance.now(); } return; }
    const d = knobDesc(i); if (!d) return; const s = state(), cur = d.get(s);
    if (S.acc[i].key !== d.key) S.acc[i] = { key: d.key, n: clamp(Mo.toNorm(d, cur), 0, 1) };
    S.acc[i].n = clamp(S.acc[i].n + delta, 0, 1);
    const nv = Mo.fromNorm(d, S.acc[i].n);
    S.touched = i; S.touchedAt = performance.now();
    if (nv !== cur) {
      d.set(s, nv);
      if (d.key === 'arp.on') setArp(!!nv);
      if (d.key === 'kbd.mode') A.panic();
      commit();
    }
  }
  function stepsFor(d) { return (d.kind === 'int' || d.kind === 'enum') ? 1 / Math.max(1, d.max - d.min) : 0.03; }

  function turnSelect(dir) {
    if (S.templateMode) { const a = window.M55_DESIGN_TEMPLATES || []; if (a.length) S.templateIdx = (S.templateIdx + dir + a.length) % a.length; return; }
    if (S.graphEdit) { const a = Mo.sourceEndpoints(S.patch); if (a.length) S.graphFrom = (S.graphFrom + dir + a.length) % a.length; return; }
    if (S.list) { moveCable(dir); return; }
    if (S.mode === 'EDIT') { const l = editMods(); S.modIdx = (S.modIdx + dir + l.length) % l.length; S.page = 0; }
    else if (S.mode === 'SEQ') { const nn = S.patch.seq.kind === '960' ? 8 : 16; S.cursor = (S.cursor % nn + dir + nn) % nn; }
    else if (S.mode === 'HOME') {
      const l = editMods(), i = l.indexOf(S.homeFocus);
      const n = i < 0 ? (dir > 0 ? 0 : l.length - 1) : i + dir;
      S.homeFocus = (n < 0 || n >= l.length) ? null : l[n];
    }
    else { const L = layout(); S.page = (S.page + dir + L.pages) % L.pages; }
  }
  function moveCable(dir) {
    const l = Mo.connections(S.patch, S.ctl); if (!l.length) return;
    S.cableIdx = (S.cableIdx + dir + l.length) % l.length; S.cableSel = l[S.cableIdx];
  }

  /* ---------- encoders (drag / wheel) ---------- */
  const rot = {};
  function setRot(name, deg) { rot[name] = deg; const el = $(`[data-enc="${name}"] .knob-rotor`); if (el) el.style.transform = `rotate(${deg}deg)`; }
  let scale = 1, portrait = false;
  $$('.knob-cap').forEach(cap => {
    const name = cap.dataset.enc; let last = null, accPx = 0;
    const dyStage = (ev) => portrait ? -(ev.clientX - last.x) / scale : (ev.clientY - last.y) / scale;
    cap.style.touchAction = 'none';
    cap.addEventListener('pointerdown', (e) => { e.preventDefault(); cap.setPointerCapture(e.pointerId); last = { x: e.clientX, y: e.clientY }; accPx = 0; });
    cap.addEventListener('pointermove', (e) => {
      if (!last) return; const dy = dyStage(e); last = { x: e.clientX, y: e.clientY };
      const ki = ['k1', 'k2', 'k3', 'k4'].indexOf(name);
      if (name === 'master') { A.setMaster(clamp(A.masterPot - dy * 0.006, 0, 1)); return; }
      if (ki >= 0) { const d = knobDesc(ki); if (d) turnK(ki, (d.kind === 'int' || d.kind === 'enum') ? (-dy / 18) / Math.max(1, d.max - d.min) : -dy * 0.006); return; }
      accPx += -dy; while (Math.abs(accPx) >= 14) { const dir = accPx > 0 ? 1 : -1; accPx -= dir * 14; encStep(name, dir); }
    });
    const end = () => { last = null; }; cap.addEventListener('pointerup', end); cap.addEventListener('pointercancel', end);
    cap.addEventListener('wheel', (e) => {
      e.preventDefault(); const dir = e.deltaY < 0 ? 1 : -1, ki = ['k1', 'k2', 'k3', 'k4'].indexOf(name);
      if (name === 'master') A.setMaster(clamp(A.masterPot + dir * 0.03, 0, 1));
      else if (ki >= 0) { const d = knobDesc(ki); if (d) turnK(ki, dir * stepsFor(d)); } else encStep(name, dir);
    }, { passive: false });
  });
  function encStep(name, dir) {
    setRot(name, (rot[name] || 0) + dir * 24);
    if (name === 'presets' && S.templateMode) { const a = window.M55_DESIGN_TEMPLATES || []; if (a.length) S.templateIdx = (S.templateIdx + dir + a.length) % a.length; }
    else if (name === 'presets') loadPatch(S.idx + dir);
    else if (name === 'select') turnSelect(dir);
    else if (name === 'algorithm' && S.templateMode) S.templateSlot = ((S.templateSlot - 1 + dir + 4) % 4) + 1;
    else if (name === 'algorithm' && S.graphEdit) { const a = Object.keys(Mo.DST_MAP); if (a.length) S.graphTo = (S.graphTo + dir + a.length) % a.length; }
    else if (name === 'algorithm' && S.mode === 'SEQ' && S.patch.seq.kind === '960') { S.row = (S.row + dir + 3) % 3; flash('ROW ' + (S.row + 1)); }
    else if (name === 'algorithm' && S.mode === 'SEQ') { const q = S.patch.seq; q.pat = (q.pat + dir + 16) % 16; flash('PATTERN ' + (q.pat + 1)); }
    else if (name === 'algorithm') { S.list = false; moveCable(dir); flash(S.cableSel ? S.cableSel.from + '>' + S.cableSel.to : '', 1800); }
  }

  /* ---------- buttons ---------- */
  const MODE_BTN = ['FX', 'ENV', 'LFO', 'EDIT', 'GLO', 'ARP', 'SEQ', 'HOME'];
  function pressFn(fn) {
    if (MODE_BTN.includes(fn)) {
      if (S.mode === fn && !S.list) { const L = layout(); if (fn === 'ENV' && S.patch.schema === 2) { S.envFocus = S.envFocus === 'EG-A' ? 'EG-B' : 'EG-A'; S.page = 0; } else if (fn === 'EDIT' && S.page + 1 >= L.pages) { S.modIdx++; S.page = 0; } else S.page = (S.page + 1) % L.pages; if (fn === 'HOME') { S.homeFocus = null; S.cableSel = null; } }
      else { S.mode = fn; S.page = 0; S.list = false; S.graphEdit = false; S.templateMode = false; }
      return;
    }
    switch (fn) {
      case 'SEL':
        if (!S.list) { S.list = true; S.graphEdit = false; S.templateMode = false; S.cableIdx = Math.min(S.cableIdx, Math.max(0, Mo.connections(S.patch, S.ctl).length - 1)); moveCable(0); }
        else if (S.templateMode) { S.templateMode = false; S.list = false; S.cableSel = null; }
        else if (S.graphEdit) { S.graphEdit = false; S.templateMode = true; S.templateIdx = 0; S.templateSlot = 1; flash('TEMPLATE IMPORT'); }
        else { S.graphEdit = true; const froms = Mo.sourceEndpoints(S.patch), tos = Object.keys(Mo.DST_MAP); S.graphFrom = Math.max(0, froms.indexOf('LFO.OUT')); S.graphTo = Math.max(0, tos.indexOf('VCF.CV')); S.graphAmount = 0.5; flash('PATCH EDIT'); }
        break;
      case 'SAVE': if (S.templateMode) flash('USE PLAY TO IMPORT'); else savePatch(); break;
      case 'PLAY':
        if (S.templateMode) {
          const templates = window.M55_DESIGN_TEMPLATES || [], template = templates[S.templateIdx];
          if (!template) { flash('NO DESIGN TEMPLATES'); break; }
          const targetIndex = 11 + S.templateSlot, entry = PATCH_BANK.getEntry(targetIndex);
          if (entry.corrupt) { flash('USER SLOT DATA ERROR'); break; }
          if (!entry.empty && !window.confirm('Replace USER ' + S.templateSlot + ' with ' + template.name + '?')) { flash('IMPORT CANCELLED'); break; }
          const imported = PATCH_BANK.importTemplate(targetIndex, template, { confirmOverwrite: !entry.empty });
          if (!imported.ok) { flash(imported.reason === 'confirm' ? 'CONFIRM OVERWRITE' : 'IMPORT FAILED'); break; }
          S.templateMode = false; S.graphEdit = false; S.list = false; loadPatch(imported.index); flash('IMPORTED USER ' + imported.slot);
        }
        else if (S.graphEdit) { const froms = Mo.sourceEndpoints(S.patch), tos = Object.keys(Mo.DST_MAP), result = Mo.addCable(S.patch, froms[S.graphFrom] || froms[0], tos[S.graphTo] || tos[0], S.graphAmount); flash(result.ok ? 'CABLE ADDED' : result.reason === 'full' ? 'CABLE LIMIT' : result.reason === 'exists' ? 'CABLE EXISTS' : 'INVALID ROUTE'); if (result.ok) { S.cableSel = { ...result.cable, kind: 'patch' }; commit(); } }
        else toggleSeq();
        break;
      case 'REC':
        if (S.templateMode) { S.templateMode = false; S.list = false; flash('IMPORT CANCELLED'); }
        else if (S.graphEdit) { const ok = Mo.removePatchCable(S.patch, S.cableSel); flash(ok ? 'CABLE REMOVED' : 'SELECT PATCH CABLE'); if (ok) { S.cableSel = null; commit(); } }
        else { S.rec = !S.rec; if (S.rec) { S.mode = 'SEQ'; S.page = 0; S.list = false; S.graphEdit = false; if (S.ctl.SEQ || S.ctl.S960) toggleSeq(); S.cursor = 0; } flash(S.rec ? 'STEP REC' : 'REC OFF'); }
        break;
    }
  }
  $$('[data-fn]').forEach(b => b.addEventListener('pointerdown', (e) => { e.preventDefault(); pressFn(b.dataset.fn); }));
  const setOct = (d) => { S.oct = clamp(S.oct + d, -3, 3); flash('OCT ' + (S.oct > 0 ? '+' : '') + S.oct); };
  $('#btn-oct-down').addEventListener('pointerdown', (e) => { e.preventDefault(); setOct(-1); });
  $('#btn-oct-up').addEventListener('pointerdown', (e) => { e.preventDefault(); setOct(1); });

  /* ---------- real FM-1 (USB-C / Bluetooth MIDI) as hardware panel + generic MIDI keyboard ---------- */
  const mon = $('#mon');
  const BTN_FN = { 'FX': 'FX', 'SEL': 'SEL', 'ENV': 'ENV', 'LFO': 'LFO', 'EDIT': 'EDIT', 'GLO': 'GLO', 'HOME': 'HOME', 'SAVE': 'SAVE', 'ARP': 'ARP', 'SEQ': 'SEQ', 'PLAY': 'PLAY', 'REC': 'REC' };
  let testNoteActive = null, testNoteTimer = null;
  function releaseTestNote() {
    if (!testNoteActive) return;
    if (testNoteTimer) clearTimeout(testNoteTimer);
    FM1LINK.noteOff(testNoteActive.channel, 60, true, testNoteActive.outputId);
    testNoteActive = null; testNoteTimer = null;
  }
  function drawMon() {
    const L = FM1LINK.state, c = L.cfg;
    const options = (ports, selected, emptyLabel) => '<option value="">' + emptyLabel + '</option>' +
      ports.map(p => '<option value="' + FM1LINK.escapeHTML(p.id) + '"' + (p.id === selected ? ' selected' : '') + '>' +
        (p.fm1 ? '★ ' : '· ') + p.hint + ' ' + p.name + ' (' + p.state + ')</option>').join('');
    const channelOptions = Array.from({ length: 16 }, (_, i) => '<option value="' + (i + 1) + '"' + (c.keyLedChannel === i + 1 ? ' selected' : '') + '>' + (i + 1) + '</option>').join('');
    const noteChannelOptions = Array.from({ length: 16 }, (_, i) => '<option value="' + (i + 1) + '"' + (c.noteChannel === i + 1 ? ' selected' : '') + '>' + (i + 1) + '</option>').join('');
    const selectedFm1 = !!selectedFm1OutputId();
    const stockLedTarget = c.profile === 'stock' && selectedFm1;
    const modeKey = c.profile === 'remotefm1' ? 'mode' : 'learnMode';
    const modeValue = c[modeKey];
    mon.innerHTML = '<b>FM-1 LINK</b> <button id="mon-x" type="button">×</button><br>' +
      '<label>IN (één bron): <select id="mon-in">' + options(L.ports, c.inputId || '', 'kies MIDI-ingang') + '</select></label><br>' +
      '<label>OUT (één doel): <select id="mon-out">' + options(L.outs || [], c.outputId || '', 'kies MIDI-uitgang') + '</select></label><br>' +
      '<label>NOTE CH <select id="mon-note-ch">' + noteChannelOptions + '</select></label><br>' +
      '<label>PROTOCOL: <select id="mon-profile"><option value="stock"' + (c.profile === 'stock' ? ' selected' : '') + '>STOCK MIDI</option><option value="remotefm1"' + (c.profile === 'remotefm1' ? ' selected' : '') + '>REMOTE FM1</option></select></label><br>' +
      '<label>KEY LED: <button id="mon-led" type="button"' + ((stockLedTarget || c.keyLedMirror) ? '' : ' disabled') + '>MIRROR ' + (c.keyLedMirror ? 'ON' : 'OFF') + '</button> EFFECT CH <select id="mon-led-ch">' + channelOptions + '</select></label><br>' +
      '<small>Stock V16: keyboard-LED notes 0–26 on Effect Ch; no SysEx. STOCK is default. REMOTE FM1 is a separate custom protocol. USB/BLE labels are hints only.</small>' +
      '<br>encoder-modus: <button id="mon-mode" type="button">' + (({ abs: 'ABSOLUUT', rel: 'RELATIEF (2-compl.)', rel64: 'RELATIEF 64+d' })[modeValue] || FM1LINK.escapeHTML(modeValue)) + '</button> volgorde: <button id="mon-order" type="button">' + FM1LINK.escapeHTML(c.encoders.join(',')) + '</button>' +
      '<br>uit: ' + ((L.outs || []).length ? (L.outs || []).map(o => (o.fm1 ? '★ ' : '· ') + o.name).join(', ') : 'geen MIDI-uitgang') +
      ' <button id="mon-test" type="button"' + (selectedFm1 ? '' : ' disabled') + '>TEST-NOOT</button> <button id="mon-midiout" type="button"' + (selectedFm1 ? '' : ' disabled') + '>MIDI OUT: ' + (S.midiOut ? 'AAN' : 'UIT') + '</button>' +
      '<br>leer: <button id="mon-learn" type="button">' + (L.learnTarget ? 'wacht op ' + FM1LINK.escapeHTML(L.learnTarget) + '… (tik om te stoppen)' : 'KNOP/TOETS LEREN') + '</button> <button id="mon-unlearn" type="button">WIS (' + ((c.learned || []).length) + ')</button>' +
      '<pre>' + L.log.slice(-8).join('\n') + '</pre>';
    $('#mon-x').onclick = () => { releaseTestNote(); mon.style.display = 'none'; };
    $('#mon-in').onchange = (e) => { FM1LINK.selectInput(e.target.value); drawMon(); };
    $('#mon-out').onchange = (e) => {
      releaseTestNote();
      const old = c.outputId;
      if (S.midiOut && old) FM1LINK.allNotesOff(c.noteChannel, old);
      midiOutSeqNotes.clear();
      if (c.keyLedMirror && old) for (let i = 0; i < 27; i++) FM1LINK.sendKeyLed(i, false, c.keyLedChannel, old);
      FM1LINK.selectOutput(e.target.value);
      const nextFm1 = !!selectedFm1OutputId();
      if (S.midiOut && !nextFm1) { S.midiOut = false; midiOutSeqNotes.clear(); flash('MIDI OUT UIT: GEEN FM-1-UITGANG'); }
      else if (S.midiOut) FM1LINK.allNotesOff(c.noteChannel, c.outputId);
      if (c.keyLedMirror && !nextFm1) { c.keyLedMirror = false; FM1LINK.save(); }
      if (c.keyLedMirror) {
        for (let i = 0; i < 27; i++) FM1LINK.sendKeyLed(i, false, c.keyLedChannel, c.outputId);
        refreshHeldKeyLeds(c.outputId, c.keyLedChannel, true);
      } else refreshHeldKeyLeds(null, c.keyLedChannel, false);
      drawMon();
    };
    $('#mon-note-ch').onchange = (e) => {
      const old = c.noteChannel, next = Math.max(1, Math.min(16, Number(e.target.value) || 1));
      releaseTestNote();
      if (S.midiOut) FM1LINK.allNotesOff(old, c.outputId);
      midiOutSeqNotes.clear();
      c.noteChannel = next; FM1LINK.save(); drawMon();
    };
    $('#mon-profile').onchange = (e) => {
      const next = e.target.value === 'remotefm1' ? 'remotefm1' : 'stock';
      if (next === 'remotefm1' && c.keyLedMirror) {
        for (let i = 0; i < 27; i++) FM1LINK.sendKeyLed(i, false, c.keyLedChannel, c.outputId);
        c.keyLedMirror = false;
        refreshHeldKeyLeds(null, c.keyLedChannel, false);
      }
      c.profile = next; FM1LINK.state.last = {}; FM1LINK.save(); drawMon();
    };
    $('#mon-led').onclick = () => {
      const outId = c.outputId, ch = c.keyLedChannel;
      for (let i = 0; i < 27; i++) FM1LINK.sendKeyLed(i, false, ch, outId);
      c.keyLedMirror = !c.keyLedMirror; FM1LINK.save();
      refreshHeldKeyLeds(outId, ch, c.keyLedMirror);
      drawMon();
    };
    $('#mon-led-ch').onchange = (e) => {
      const old = c.keyLedChannel, next = Math.max(1, Math.min(16, Number(e.target.value) || 1));
      if (c.keyLedMirror) for (let i = 0; i < 27; i++) FM1LINK.sendKeyLed(i, false, old, c.outputId);
      c.keyLedChannel = next;
      if (c.keyLedMirror) {
        for (let i = 0; i < 27; i++) FM1LINK.sendKeyLed(i, false, next, c.outputId);
        refreshHeldKeyLeds(c.outputId, next, true);
      }
      FM1LINK.save(); drawMon();
    };
    $('#mon-mode').onclick = () => { c[modeKey] = ({ rel64: 'abs', abs: 'rel', rel: 'rel64' })[modeValue] || 'rel64'; FM1LINK.state.last = {}; FM1LINK.save(); drawMon(); };
    $('#mon-test').onclick = () => { releaseTestNote(); const outId = c.outputId, channel = c.noteChannel; if (FM1LINK.noteOn(channel, 60, 100, true, outId)) { testNoteActive = { outputId: outId, channel }; testNoteTimer = setTimeout(releaseTestNote, 300); } };
    $('#mon-midiout').onclick = () => {
      const outputId = selectedFm1OutputId(); if (!outputId) return;
      releaseTestNote();
      FM1LINK.allNotesOff(c.noteChannel, outputId);
      midiOutSeqNotes.clear();
      S.midiOut = !S.midiOut;
      flash(S.midiOut ? 'MIDI OUT AAN' : 'MIDI OUT UIT'); drawMon();
    };
    $('#mon-learn').onclick = () => { if (L.learnTarget) { FM1LINK.learn(null); return; } const t = prompt('Welk bedieningselement leren? (' + FM1LINK.ENC_NAMES.concat(FM1LINK.BUTTONS).join(', ') + ')\nDraai/druk daarna op de FM-1.', 'k1'); if (t) { if (!FM1LINK.learn(t)) flash('ONGELDIGE LEERDOELNAAM', 2200); } };
    $('#mon-unlearn').onclick = () => { FM1LINK.clearLearned(); drawMon(); };
    $('#mon-order').onclick = () => { const r = prompt('Encoder-volgorde CC16..CC22 (komma-gescheiden uit: select,presets,algorithm,k1,k2,k3,k4)', c.encoders.join(',')); if (r) { const l = r.split(',').map(x => x.trim()); if (FM1LINK.validEncoderOrder(l)) { c.encoders = l; FM1LINK.save(); drawMon(); } else flash('ONGELDIGE ENCODER-VOLGORDE', 2200); } };
  }
  FM1LINK.state.onChange = () => { const active = document.activeElement; if (mon.style.display === 'block' && (!active || (active.id !== 'mon-in' && active.id !== 'mon-out' && active.id !== 'mon-led-ch' && active.id !== 'mon-note-ch'))) drawMon(); };
  FM1LINK.state.onDisconnect = () => {
    releaseTestNote();
    for (const [id, e] of keyDown) if (!e.virtualKey) releaseNote(id);
  };
  FM1LINK.state.onOutputDisconnect = () => {
    const outputId = FM1LINK.state.cfg.outputId;
    if (testNoteActive && testNoteActive.outputId === outputId) {
      if (testNoteTimer) clearTimeout(testNoteTimer);
      testNoteActive = null; testNoteTimer = null;
    }
    midiOutSeqNotes.clear();
    for (const e of keyDown.values()) {
      if (e.midiOutPortId === outputId) e.midiOut = false;
      if (e.keyLed && e.keyLed.outputId === outputId) e.keyLed = null;
    }
  };
  FM1LINK.state.onOutputReconnect = () => {
    releaseTestNote();
    const outputId = selectedFm1OutputId(), cfg = FM1LINK.state.cfg;
    if (cfg.keyLedMirror && (cfg.profile !== 'stock' || !outputId)) { cfg.keyLedMirror = false; FM1LINK.save(); }
    if (S.midiOut && outputId) { FM1LINK.allNotesOff(cfg.noteChannel, outputId); midiOutSeqNotes.clear(); }
    if (cfg.profile === 'stock' && cfg.keyLedMirror && outputId) {
      for (let i = 0; i < 27; i++) FM1LINK.sendKeyLed(i, false, cfg.keyLedChannel, outputId);
      refreshHeldKeyLeds(outputId, cfg.keyLedChannel, true);
    }
  };
  FM1LINK.state.onEvent = (ev) => {
    if (!ev) return;
    if (ev.type === 'key') { if (ev.on) pressNote('hw' + ev.note, ev.note, ev.vel); else releaseNote('hw' + ev.note); return; }
    if (ev.type === 'btn') { if (!ev.on) return; if (ev.name === 'OCT-') setOct(-1); else if (ev.name === 'OCT+') setOct(1); else if (BTN_FN[ev.name]) pressFn(BTN_FN[ev.name]); return; }
    if (ev.type === 'enc') {
      if (!ev.delta) return; const ki = ['k1', 'k2', 'k3', 'k4'].indexOf(ev.name);
      if (ki >= 0) { const d = knobDesc(ki); if (d) turnK(ki, (d.kind === 'int' || d.kind === 'enum') ? Math.sign(ev.delta) * stepsFor(d) : (ev.mode === 'abs' ? ev.delta / 127 : ev.delta / 64 * 0.1)); }
      else if (ev.name) { const n = Math.min(3, Math.abs(ev.delta)); for (let i = 0; i < n; i++) encStep(ev.name, Math.sign(ev.delta)); }
      return;
    }
    if (ev.type === 'master') { A.setMaster(ev.value); return; }
    if (ev.type === 'bend') { A.bend(ev.value * S.g.bend); return; }
    if (ev.type === 'modwheel') { S.patch.params.lfoPitch = ev.value; commit(); return; }
    if (ev.type === 'note' && (!S.g.ch || ev.ch === S.g.ch)) { const owner = FM1LINK.noteOwnerKey(ev.ch, ev.note); if (ev.on) pressNote(owner, ev.note, ev.vel); else releaseNote(owner); }
  };
  $('#btn-midi').addEventListener('click', async () => {
    const r = await FM1LINK.connect();
    if (!r.ok) {
      flash(r.reason === 'ios' ? 'iOS: GEEN WEBMIDI' : r.reason === 'denied' ? 'MIDI GEWEIGERD' : 'GEEN WEBMIDI', 3000);
      mon.style.display = 'block'; mon.innerHTML = '<b>FM-1 LINK</b> <button id="mon-x" type="button">×</button><br>' + (r.reason === 'ios'
        ? 'iOS WebKit biedt in deze browsercontext geen Web MIDI. De speler blijft werken met aanraking en WebAudio; directe USB-C/BLE-MIDI vanuit deze webpagina is hier niet beschikbaar.'
        : r.reason === 'denied' ? 'Toestemming voor MIDI is geweigerd. Sta het toe in de site-instellingen en probeer opnieuw.' : 'Deze browser heeft geen Web MIDI. Gebruik Chrome of Edge.');
      $('#mon-x').onclick = () => { mon.style.display = 'none'; }; return;
    }
    mon.style.display = 'block'; drawMon(); flash(r.ports.length + ' MIDI IN');
  });
  window.M55LINK = { handle: FM1LINK.handle };
  $('#btn-full').addEventListener('click', () => { const d = document.documentElement; (document.fullscreenElement ? document.exitFullscreen() : (d.requestFullscreen || d.webkitRequestFullscreen || (() => {})).call(d)); });

  /* ---------- fit stage (portrait is rotated 90 degrees) ---------- */
  const stage = $('#stage'), probe = $('#probe');
  function fit() {
    const cs = getComputedStyle(probe), pad = { t: parseFloat(cs.paddingTop) || 0, r: parseFloat(cs.paddingRight) || 0, b: parseFloat(cs.paddingBottom) || 0, l: parseFloat(cs.paddingLeft) || 0 };
    const w = innerWidth - pad.l - pad.r, h = innerHeight - pad.t - pad.b; portrait = h > w;
    const aw = portrait ? h : w, ah = portrait ? w : h; scale = Math.min(aw / 1200, ah / 675);
    const cx = pad.l + w / 2 - innerWidth / 2, cy = pad.t + h / 2 - innerHeight / 2;
    stage.style.transform = `translate(${cx}px,${cy}px) ${portrait ? 'rotate(90deg) ' : ''}scale(${scale})`;
  }
  addEventListener('resize', fit); addEventListener('orientationchange', () => setTimeout(fit, 120)); fit();

  /* ---------- LCD loop ---------- */
  const cv = $('#tft'), g2 = cv.getContext('2d');
  let lastDraw = 0;
  function frame(t) {
    requestAnimationFrame(frame); if (t - lastDraw < 33) return; lastDraw = t;
    const now = A.now(), mt = A.meter;
    while (S.stepQ.length && S.stepQ[0].when <= now) { const st = S.stepQ.shift(); S.live.stepIdx = st.index; S.live.stepKind = st.kind; S.lastStepAt = performance.now(); if (st.kind === 'SEQ' && S.mode === 'SEQ') S.cursor = st.index; }
    const L = S.live; let env = 0, envA = 0, envB = 0;
    for (const e of (mt.env || [])) env = Math.max(env, e);
    for (const e of (mt.envA || [])) envA = Math.max(envA, e);
    for (const e of (mt.envB || [])) envB = Math.max(envB, e);
    L.env = env; L.envA = Array.isArray(mt.envA) ? envA : env; L.envB = Array.isArray(mt.envB) ? envB : env; L.lfo = mt.lfo || 0; L.scope = mt.scope || L.scope;
    L.gate = S.held.length ? 1 : (S.ctl.SEQ || S.ctl.ARP) && env > 0.02 ? 1 : 0;
    L.step = Math.max(0, 1 - (performance.now() - S.lastStepAt) / 140);
    let sq = 0; for (let i = 0; i < 256; i += 4) sq += L.scope[i] * L.scope[i]; L.audio = Math.min(1, Math.sqrt(sq / 64) * 4);
    const lay = layout(), P = S.patch, s = state();
    const recentTouch = performance.now() - S.touchedAt < 900 && S.touched >= 0;
    if (recentTouch && lay.keys[S.touched]) lay.hl = new Set([Mo.PARAMS[lay.keys[S.touched]].mod]);   /* turning a knob lights the module it drives */
    const froms = Mo.sourceEndpoints(P), tos = Object.keys(Mo.DST_MAP), graphFrom = froms[S.graphFrom] || froms[0], graphTo = tos[S.graphTo] || tos[0], graphType = graphFrom && graphTo ? Mo.cableTypeFor(graphFrom, graphTo) : null;
    const designTemplates = window.M55_DESIGN_TEMPLATES || [], activeTemplate = designTemplates[S.templateIdx] || null;
    const knobs = S.templateMode ? [{mod:'TEMPLATE',label:'DESIGN',text:activeTemplate ? activeTemplate.name : 'NONE',norm:designTemplates.length>1?S.templateIdx/(designTemplates.length-1):0},{mod:'USER',label:'TARGET',text:'USER '+S.templateSlot,norm:(S.templateSlot-1)/3},{mod:'IMPORT',label:'PLAY',text:'IMPORT',norm:1},{mod:'CANCEL',label:'REC',text:'CANCEL',norm:0}] : S.graphEdit ? [{mod:'PATCH',label:'AMOUNT',text:Math.round(S.graphAmount*100)+'%',norm:(S.graphAmount+1)/2},{mod:'FROM',label:'SOURCE',text:graphFrom||'—',norm:froms.length>1?S.graphFrom/(froms.length-1):0},{mod:'TO',label:'DEST',text:graphTo||'—',norm:tos.length>1?S.graphTo/(tos.length-1):0},{mod:'TYPE',label:'TYPE',text:graphType||'INVALID',norm:graphType?1:0}] : lay.keys.map((k) => { const d = Mo.PARAMS[k]; const v = d.get(s); return { mod: d.mod, label: d.label, text: Mo.format(d, v), norm: Mo.toNorm(d, v) }; });
    while (knobs.length < 4) knobs.push(null);
    ['k1', 'k2', 'k3', 'k4'].forEach((n, i) => { if (knobs[i]) setRot(n, -135 + clamp(knobs[i].norm, 0, 1) * 270); });
    setRot('master', -135 + A.masterPot * 270);
    let caption = P.play;
    if (S.cableSel) caption = `${S.cableSel.from}>${S.cableSel.to} ${S.cableSel.type} ${S.cableSel.kind}${S.cableSel.kind === 'ctl' ? '' : ' ' + Math.round(S.cableSel.amount * 100) + '%'}`;
    else if (S.homeFocus) { const m = Mo.MODULES[S.homeFocus]; caption = `${S.homeFocus} · ${m.type} ${m.name}`; }
    const active = S.msgUntil > performance.now();
    const view = { no: S.no, patch: P, mode: S.mode, page: S.page % lay.pages, pages: lay.pages, view: lay.view, focus: lay.focus, hl: lay.hl, ctl: S.ctl,
      live: { env: L.env, envA: L.envA, envB: L.envB, lfo: L.lfo, gate: L.gate, step: L.step, audio: L.audio, stepIdx: L.stepIdx, stepKind: L.stepKind, scope: L.scope },
      knobs, touched: performance.now() - S.touchedAt < 900 ? S.touched : -1, msg: active ? S.msg : '', caption: caption.slice(0, 58),
      cursor: S.cursor, row: S.row, rec: S.rec, held: S.held.map(h => h.note), cableSel: S.cableSel, connsList: Mo.connections(P, S.ctl), cableIdx: S.cableIdx,
       graphEdit: S.graphEdit, graphFrom, graphTo, graphType, graphAmount: S.graphAmount, graphCableCount: P.cables.length, graphCableLimit: Mo.MAX_CABLES,
      templateMode: S.templateMode, templateName: activeTemplate ? activeTemplate.name : '', templatePlay: activeTemplate ? activeTemplate.play : '', templateSlot: S.templateSlot, templateIndex: S.templateIdx + 1, templateCount: designTemplates.length };
    view.live.gate = L.gate;
    LCD.draw(g2, view);
    $$('[data-fn]').forEach(b => { const f = b.dataset.fn; b.classList.toggle('active', f === S.mode); b.classList.toggle('lit', (f === 'PLAY' && (S.ctl.SEQ || S.ctl.S960)) || (f === 'REC' && S.rec) || (f === 'ARP' && S.ctl.ARP) || (f === 'SEL' && S.list)); });
  }

  /* ---------- start ---------- */
  loadPatch(PATCH_BANK.initIndex);
  const startLayer = $('#start'), startStatus = $('#start-status');
  const startAudio = async (ev) => {
    if (ev && ev.type === 'keydown' && ev.key !== 'Enter' && ev.key !== ' ') return;
    if (ev) ev.preventDefault();
    if (startLayer.dataset.busy === '1' || S.started) return;
    startLayer.dataset.busy = '1'; startLayer.setAttribute('aria-busy', 'true');
    if (startStatus) startStatus.textContent = 'Tik ontvangen \u2014 audio wordt gestart\u2026';
    const er = $('#err'); er.style.display = 'none';
    try {
      if (!window.AudioContext && !window.webkitAudioContext) throw new Error('Deze browser ondersteunt Web Audio niet. Open de webplayer in Safari of Chrome.');
      await A.start();
      if (A.ctx && A.ctx.state !== 'running') await A.ctx.resume();
      if (!A.ctx || A.ctx.state !== 'running') throw new Error('AudioContext is niet actief (' + (A.ctx ? A.ctx.state : 'ontbreekt') + ').');
      commit(); S.started = true;
      if (startStatus) startStatus.textContent = 'Audio actief';
      startLayer.style.display = 'none';
    } catch (e) {
      startLayer.dataset.busy = '0'; startLayer.removeAttribute('aria-busy');
      if (startStatus) startStatus.textContent = 'Audio start mislukt \u2014 tik om opnieuw te proberen';
      er.textContent = 'Audio start mislukt: ' + (e && e.message ? e.message : String(e)); er.style.display = 'block';
      console.error('[M55 start]', e);
    }
  };
  $('#start').addEventListener('click', startAudio);
  $('#start').addEventListener('keydown', startAudio);
  window.M55START = startAudio;
  window.addEventListener('error', (e) => { const el = $('#err'); el.textContent = e.message; el.style.display = 'block'; });
  document.addEventListener('visibilitychange', () => { if (document.hidden) { releaseTestNote(); releaseAll(); } });
  if ('serviceWorker' in navigator && location.protocol.startsWith('http')) navigator.serviceWorker.register('sw.js').catch(() => {});
  window.M55APP = { S, layout, pressFn, encStep, turnK, loadPatch, pressNote, releaseNote, commit, tr };   /* for tests */
  requestAnimationFrame(frame);
})();
