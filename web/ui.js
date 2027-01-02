/* M55 Pocket UI: FM-1 front panel -> state -> (engine, LCD). No key is used as a menu: the 27 keys always play notes.
 * Navigation uses the real FM-1 controls: mode buttons, SELECT / PRESETS / ALGORITHM encoders, KNOB1-4. */
'use strict';
(() => {
  const Mo = M55MODEL, PATCHES = window.M55_PATCHES, TR = M55TRANSPORT;
  // Keep single-element and collection selectors distinct in both PWA and standalone bundles.
  const $ = (s, r) => (r || document).querySelector(s), $$ = (s, r) => Array.from((r || document).querySelectorAll(s));
  const clamp = (x, a, b) => Math.min(b, Math.max(a, x));
  const clone = (o) => JSON.parse(JSON.stringify(o));
  const lsGet = (k) => { try { return localStorage.getItem(k); } catch (e) { return null; } };
  const lsSet = (k, v) => { try { localStorage.setItem(k, v); return localStorage.getItem(k) === String(v); } catch (e) { return false; } };

  /* GLO extras that are not part of a patch */
  Mo.PARAMS['glo.bend'] = { key: 'glo.bend', label: 'BEND', mod: 'KBD', kind: 'int', min: 1, max: 24, step: 1, get: s => s.g.bend, set: (s, v) => { s.g.bend = v; }, fmt: v => '±' + v + 'st' };
  Mo.PARAMS['glo.ch'] = { key: 'glo.ch', label: 'MIDI CH', mod: 'KBD', kind: 'int', min: 0, max: 16, step: 1, get: s => s.g.ch, set: (s, v) => { s.g.ch = v; }, fmt: v => v ? String(v) : 'OMNI' };

  const S = {
    idx: 0, no: 1, patch: null, g: { bend: 2, ch: 0 }, mode: 'HOME', page: 0, modIdx: 0, oct: 0, cursor: 0, step: 0, saveMode: 0, saveTargetSlot: 0, saveUntil: 0,
    ctl: { SEQ: false, ARP: false, S960: false }, seqKind: lsGet('m55.seq.kind') === '960' ? '960' : 'pattern', seqSelect: false, seqBpmFocus: false, s960: null, row: 0, held: [], rec: false, list: false, cableIdx: 0, cableSel: null, homeFocus: null,
    acc: [{}, {}, {}, {}], touched: -1, touchedAt: 0, msg: '', msgUntil: 0, started: false, midiOut: false,
    live: { env: 0, lfo: 0, gate: 0, step: 0, stepIdx: -1, stepKind: '', scope: new Float32Array(256) }, stepQ: [], lastStepAt: 0,
  };
  const keyDown = new Map();                      /* pointerId|'kb:x'|'midi:n' -> {sent, phys} */
  const flash = (m, ms) => { S.msg = m; S.msgUntil = performance.now() + (ms || 1400); };

  /* ---------- engine glue ---------- */
  function commit() {
    A.setPatch(Mo.toEngine(S.patch)); A.setFx(S.patch.fx);
  }
  const USER_SLOT_COUNT = Mo.PRESET_BANK.userSlotCount, PRESET_COUNT = PATCHES.length + USER_SLOT_COUNT;
  if (PATCHES.length !== Mo.PRESET_BANK.factoryCount + 1) throw new Error('M55 preset bank mismatch: expected 35 factory patches plus RAM-only INIT');
  const userSlotKey = slot => 'm55.user.slot.' + slot;
  function userSlotState(slot) {
    const raw = lsGet(userSlotKey(slot)); if (!raw) return { state: 'empty', patch: null };
    try { const patch = JSON.parse(raw); return Mo.validate(patch).length ? { state: 'corrupt', patch: null } : { state: 'valid', patch }; }
    catch (e) { return { state: 'corrupt', patch: null }; }
  }
  function loadPatch(i) {
    i = (i + PRESET_COUNT) % PRESET_COUNT; stopTransport(); S.ctl.ARP = false;
    let p, warning = '';
    if (i < PATCHES.length) p = clone(PATCHES[i]);
    else {
      const slot = i - PATCHES.length, saved = userSlotState(slot);
      p = saved.state === 'valid' ? clone(saved.patch) : clone(PATCHES[PATCHES.length - 1]);
      p.id = 'user-slot-' + (slot + 1);
      p.name = 'USER ' + (slot + 1);
      if (saved.state === 'corrupt') warning = 'USER SLOT CORRUPT';
    }
    S.patch = p; S.s960 = clone(p.s960); const s960Saved = lsGet('m55.s960.override'); if (s960Saved) { try { const q = JSON.parse(s960Saved); if (q && q.presetIndex === i && q.config && Array.isArray(q.config.rows) && q.config.rows.length === 3) S.s960 = q.config; else lsSet('m55.s960.override', ''); } catch (e) { lsSet('m55.s960.override', ''); } } S.idx = i; S.no = i + 1; lsSet('m55.preset', String(i)); S.cursor = 0; S.cableSel = null; S.cableIdx = 0; S.homeFocus = null; S.acc = [{}, {}, {}, {}];
    S.patch.arp.on = false; S.page = 0; S.modIdx = 0; S.seqSelect = false; S.seqBpmFocus = false; S.saveMode = 0;
    if (A.ready) { A.panic(); commit(); }
    flash(warning || p.origin.status);
    FM1LINK.state.logEvent('APP', 'PATCH geladen · ' + String(S.no).padStart(3, '0') + ' · ' + p.name);
  }
  function savePrompt() {
    const slot = userSlotState(S.saveTargetSlot);
    return slot.state === 'corrupt' ? 'SLOT CORRUPT - REFUSED' : slot.state === 'valid' ? 'SAVE AGAIN TO OVERWRITE' : 'SAVE TO USER SLOT?';
  }
  function saveCurrent() {
    if (S.saveMode === 0) {
      let slot = S.idx >= PATCHES.length ? S.idx - PATCHES.length : -1;
      if (slot < 0) { slot = 0; while (slot < USER_SLOT_COUNT && userSlotState(slot).state !== 'empty') slot++; }
      if (slot >= USER_SLOT_COUNT) { flash('NO EMPTY USER SLOT'); return; }
      S.saveTargetSlot = slot; S.saveMode = 1; S.saveUntil = performance.now() + 10000;
      if (userSlotState(slot).state === 'corrupt') { S.saveMode = 0; flash('SLOT CORRUPT - REFUSED'); }
      else flash(savePrompt());
      return;
    }
    const status = userSlotState(S.saveTargetSlot).state;
    if (status === 'corrupt') { S.saveMode = 0; flash('SLOT CORRUPT - REFUSED'); return; }
    if (S.saveMode === 1 && status === 'valid') { S.saveMode = 2; S.saveUntil = performance.now() + 10000; flash('SAVE AGAIN TO CONFIRM'); return; }
    S.patch.s960 = clone(S.s960); S.patch.id = 'user-slot-' + (S.saveTargetSlot + 1); S.patch.name = 'USER ' + (S.saveTargetSlot + 1);
    const serialized = JSON.stringify(S.patch);
    if (!lsSet(userSlotKey(S.saveTargetSlot), serialized)) {
      S.saveMode = 0;
      flash('SAVE FAILED · STORAGE UNAVAILABLE');
      FM1LINK.state.logEvent('ERROR', 'USER PATCH SAVE FAILED · USER ' + (S.saveTargetSlot + 1));
      return;
    }
    S.idx = PATCHES.length + S.saveTargetSlot; S.no = S.idx + 1;
    const selectionStored = lsSet('m55.preset', String(S.idx)); S.saveMode = 0;
    flash(selectionStored ? 'USER PATCH SAVED' : 'USER PATCH SAVED · SELECTION NOT STORED');
    FM1LINK.state.logEvent('APP', 'USER PATCH SAVED · USER ' + (S.saveTargetSlot + 1));
  }
  function selectedOutputId() {
    const c = FM1LINK.state.cfg;
    return c.outputId && FM1LINK.state.outs.some(o => o.id === c.outputId && o.state !== 'disconnected') ? c.outputId : null;
  }
  function selectedFm1OutputId() {
    const id = selectedOutputId();
    return id && FM1LINK.state.outs.some(o => o.id === id && o.fm1) ? id : null;
  }
  function sendOutputAllNotesOff(channel, outputId) {
    return outputId ? FM1LINK.cc(channel, 123, 0, false, outputId) : 0;
  }
  /* Pair every successful sequencer Note On with the exact output/channel that accepted it. */
  const midiOutSeqNotes = new Map();
  const tr = new TR.Transport({
    now: () => A.now(),
    noteOn: (n, v, w) => {
      A.noteOn(n, v, w);
      if (!S.midiOut) return;
      const outputId = selectedOutputId(), channel = FM1LINK.state.cfg.noteChannel;
      if (outputId && FM1LINK.noteOn(channel, n, v, false, outputId)) {
        const q = midiOutSeqNotes.get(n) || [];
        q.push({ channel, outputId });
        midiOutSeqNotes.set(n, q);
      }
    },
    noteOff: (n, w) => {
      A.noteOff(n, w);
      const q = midiOutSeqNotes.get(n);
      if (!q || !q.length) return;
      const route = q.shift();
      FM1LINK.noteOff(route.channel, n, false, route.outputId);
      if (!q.length) midiOutSeqNotes.delete(n);
    },
    getHeld: () => S.held.map(h => h.note), getCfg: () => ({ seq: S.patch.seq, arp: S.patch.arp, s960: S.s960, transpose: S.oct * 12 }),
    ext: (i, v, w) => A.ext(i, v, w), onHalt: () => { S.ctl.S960 = false; S.ctl.SEQ = false; flash('STOP (960)'); },
    onStep: (st) => S.stepQ.push(st), rand: Math.random,
  });
  function stopTransport() { tr.stop(); S.ctl.SEQ = false; S.ctl.S960 = false; S.ctl.ARP = false; if (S.patch) S.patch.arp.on = false; S.stepQ.length = 0; S.live.stepIdx = -1; }
  function setArp(on) {
    if (!A.ready) return;
    FM1LINK.state.logEvent('APP', 'ARPEGGIATOR ' + (on ? 'START' : 'STOP'));
    if (on) { if (S.ctl.SEQ || S.ctl.S960) { tr.stop(); S.ctl.SEQ = false; S.ctl.S960 = false; } S.patch.arp.on = true; S.ctl.ARP = true; tr.start('ARP'); A.panic(); commit(); }
    else { if (S.ctl.ARP) tr.stop(); S.ctl.ARP = false; S.patch.arp.on = false; }
  }
  function toggleSeq() {
    if (!A.ready) return;
    FM1LINK.state.logEvent('APP', 'TRANSPORT ' + (S.ctl.SEQ || S.ctl.S960 ? 'STOP' : (S.seqKind === '960' ? 'START 960' : 'START SEQ')));
    if (S.ctl.SEQ || S.ctl.S960) { tr.stop(); S.ctl.SEQ = false; S.ctl.S960 = false; flash('STOP'); return; }
    if (S.ctl.ARP) { tr.stop(); S.ctl.ARP = false; S.patch.arp.on = false; }
    if (S.seqKind === '960') { S.ctl.S960 = true; tr.start('S960'); flash('PLAY 960'); }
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

  function pressNote(id, phys, vel, routeMidi, exactPitch) {
    if (keyDown.has(id)) return;
    const note = exactPitch ? phys : phys + 12 * S.oct; if (note < 0 || note > 127) return;
    const linkCfg = FM1LINK.state.cfg;
    const outputId = routeMidi && S.midiOut && !S.patch.arp.on ? selectedOutputId() : null;
    const e = { phys, note, direct: false, virtualKey: !!routeMidi, midiOut: false, midiOutChannel: linkCfg.noteChannel, midiOutPortId: outputId };
    keyDown.set(id, e);
    if (routeMidi) FM1LINK.state.logEvent('APP', 'VIRTUAL NOTE ON · ' + note + ' · velocity ' + (vel || 100));
    if (routeMidi && linkCfg.profile === 'stock' && linkCfg.keyLedMirror && phys >= 53 && phys <= 79 && linkCfg.outputId) { const index = phys - 53, channel = linkCfg.keyLedChannel, outputId = linkCfg.outputId; if (FM1LINK.sendKeyLed(index, true, channel, outputId)) e.keyLed = { index, channel, outputId }; }
    S.held.push({ id, note });
    const el = keyEl.get(phys); if (el) el.classList.add('active');
    if (S.rec && S.mode === 'SEQ' && S.seqKind === '960') {
      const c = S.s960; c.rows[S.row][S.cursor % 8] = clamp(Math.round((note - c.root) / 12 * 12) / 12, 0, c.ranges[S.row]); S.cursor = (S.cursor + 1) % 8;
    } else if (S.rec && S.mode === 'SEQ') {
      const st = S.patch.seq.patterns[S.patch.seq.pat].steps[S.cursor]; st.n = clamp(note, 24, 96); st.g = 1; S.cursor = (S.cursor + 1) % Math.max(1, S.patch.seq.patterns[S.patch.seq.pat].len);
    }
    if (!S.patch.arp.on) {
      e.direct = true;
      A.noteOn(note, vel || 100);
      if (e.midiOutPortId) e.midiOut = FM1LINK.noteOn(e.midiOutChannel, note, vel || 100, false, e.midiOutPortId) > 0;
    }
  }
  function releaseNote(id) {
    const e = keyDown.get(id); if (!e) return; keyDown.delete(id);
    S.held = S.held.filter(h => h.id !== id);
    if (![...keyDown.values()].some(k => k.phys === e.phys)) { const el = keyEl.get(e.phys); if (el) el.classList.remove('active'); }
    if (e.virtualKey) FM1LINK.state.logEvent('APP', 'VIRTUAL NOTE OFF · ' + e.note);
    if (e.keyLed) FM1LINK.sendKeyLed(e.keyLed.index, false, e.keyLed.channel, e.keyLed.outputId);
    if (e.direct) A.noteOff(e.note); if (e.midiOut) FM1LINK.noteOff(e.midiOutChannel, e.note, false, e.midiOutPortId);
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
  addEventListener('keydown', (e) => { const t = e.target; if (e.repeat || e.metaKey || e.ctrlKey || e.altKey || (t && (t.isContentEditable || /^(INPUT|SELECT|TEXTAREA)$/.test(t.tagName)))) return; const i = KEYMAP.indexOf(e.key); if (i < 0) return; e.preventDefault(); kbHeld.add(e.key); pressNote('k' + e.key, clamp(60 + i, 53, 79), 100, true); });
  addEventListener('keyup', (e) => { if (kbHeld.delete(e.key)) releaseNote('k' + e.key); });

  /* ---------- pages / knob assignment ---------- */
  const editMods = () => Mo.activeModules(S.patch, { ...S.ctl, seqKind: S.seqKind });
  function layout() {
    const P = S.patch, m = S.mode; let keys, focus = null, pages = 1, hl = new Set(), view = 'graph';
    const pg = (mod) => { const l = Mo.pagesFor(P, mod); pages = l.length; return l[Math.min(S.page, l.length - 1)]; };
    switch (m) {
      case 'HOME': keys = P.macros; view = 'diagram'; if (S.homeFocus) hl = new Set([S.homeFocus]); break;
      case 'EDIT': { const l = editMods(); focus = l[S.modIdx % l.length]; keys = pg(focus); break; }
      case 'ENV': focus = 'EG'; keys = pg('EG'); break;
      case 'LFO': focus = 'LFO'; keys = pg('LFO'); break;
      case 'FX': focus = 'FX'; keys = pg('FX'); break;
      case 'GLO': focus = 'KBD'; pages = 2; keys = S.page % 2 ? ['glo.ch', 'out.master'] : ['kbd.glide', 'kbd.mode', 'kbd.octave', 'glo.bend']; break;
      case 'ARP': focus = 'ARP'; keys = pg('ARP'); break;
      case 'SEQ': focus = S.seqKind === '960' ? 'S960' : 'SEQ'; if (S.seqSelect) { keys = []; view = 'seq-select'; } else if (S.seqKind === 'pattern' && S.seqBpmFocus) keys = ['seq.bpm']; else keys = pg(focus); break;
    }
    if (S.list) view = 'list';
    if (focus) hl.add(focus);
    return { keys: keys.slice(0, 4), focus, pages, hl, view };
  }
  const state = () => ({ patch: S.patch, s960: S.s960, seqKind: S.seqKind, step: S.seqKind === '960' && S.mode === 'SEQ' || S.mode === 'EDIT' && editMods()[S.modIdx % editMods().length] === 'S960' ? S.cursor % 8 : S.cursor, row: S.row, g: S.g });
  function knobDesc(i) { const L = layout(); const k = L.keys[i]; return k ? Mo.PARAMS[k] : null; }

  function turnK(i, delta) {
    const d = knobDesc(i); if (!d) return; const s = state(), cur = d.get(s);
    if (S.acc[i].key !== d.key) S.acc[i] = { key: d.key, n: clamp(Mo.toNorm(d, cur), 0, 1) };
    S.acc[i].n = clamp(S.acc[i].n + delta, 0, 1);
    const nv = Mo.fromNorm(d, S.acc[i].n);
    S.touched = i; S.touchedAt = performance.now();
    if (nv !== cur) {
      FM1LINK.state.logEvent('APP', 'PARAM ' + d.label + ' · ' + Mo.format(d, nv));
      d.set(s, nv);
      if (d.key.startsWith('s960.')) { S.patch.s960 = clone(S.s960); lsSet('m55.s960.override', JSON.stringify({ presetIndex: S.idx, config: S.s960 })); }
      if (d.key === 'arp.on') setArp(!!nv);
      if (d.key === 'kbd.mode') A.panic();
      commit();
    }
  }
  function stepsFor(d) { return (d.kind === 'int' || d.kind === 'enum') ? 1 / Math.max(1, d.max - d.min) : 0.03; }

  function turnSelect(dir) {
    if (S.list) { moveCable(dir); return; }
    if (S.mode === 'EDIT') { const l = editMods(); S.modIdx = (S.modIdx + dir + l.length) % l.length; S.page = 0; }
    else if (S.mode === 'SEQ' && !S.seqSelect) { const nn = S.seqKind === '960' ? 8 : 16; S.cursor = (S.cursor % nn + dir + nn) % nn; }
    else if (S.mode === 'HOME') {
      const l = editMods(), i = l.indexOf(S.homeFocus);
      const n = i < 0 ? (dir > 0 ? 0 : l.length - 1) : i + dir;
      S.homeFocus = (n < 0 || n >= l.length) ? null : l[n];
    }
    else { const L = layout(); S.page = (S.page + dir + L.pages) % L.pages; }
  }
  function focusModule(moduleId) {
    const modules = editMods(), index = modules.indexOf(moduleId);
    if (index < 0 || !Mo.pagesFor(S.patch, moduleId).length) return false;
    S.mode = 'EDIT'; S.modIdx = index; S.page = 0; S.list = false;
    S.seqSelect = false; S.homeFocus = null; S.cableSel = null; S.saveMode = 0;
    FM1LINK.state.logEvent('APP', 'MODULE QUICK EDIT · ' + moduleId);
    return true;
  }
  function moveCable(dir) {
    const l = Mo.connections(S.patch, { ...S.ctl, seqKind: S.seqKind }); if (!l.length) return;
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
    const end = () => { if (last && name === 'master') logEvent('APP', 'MASTER ' + Math.round(A.masterPot * 100) + '%'); last = null; }; cap.addEventListener('pointerup', end); cap.addEventListener('pointercancel', end);
    cap.addEventListener('wheel', (e) => {
      e.preventDefault(); const dir = e.deltaY < 0 ? 1 : -1, ki = ['k1', 'k2', 'k3', 'k4'].indexOf(name);
      if (name === 'master') { A.setMaster(clamp(A.masterPot + dir * 0.03, 0, 1)); logEvent('APP', 'MASTER ' + Math.round(A.masterPot * 100) + '%'); }
      else if (ki >= 0) { const d = knobDesc(ki); if (d) turnK(ki, dir * stepsFor(d)); } else encStep(name, dir);
    }, { passive: false });
  });
  function encStep(name, dir) {
    FM1LINK.state.logEvent('APP', 'ENCODER ' + name.toUpperCase() + ' · ' + (dir > 0 ? '+1' : '-1'));
    setRot(name, (rot[name] || 0) + dir * 24);
    if (name === 'presets') { if (S.saveMode) { S.saveTargetSlot = (S.saveTargetSlot + dir + USER_SLOT_COUNT) % USER_SLOT_COUNT; S.saveMode = 1; S.saveUntil = performance.now() + 10000; flash(savePrompt()); } else loadPatch(S.idx + dir); }
    else if (name === 'select') turnSelect(dir);
    else if (name === 'algorithm' && S.mode === 'SEQ' && S.seqSelect) { S.seqKind = S.seqKind === '960' ? 'pattern' : '960'; lsSet('m55.seq.kind', S.seqKind); S.cursor = 0; S.row = 0; flash(S.seqKind === '960' ? 'MOOG 960 SELECTED' : 'PATTERN SELECTED'); }
    else if (name === 'algorithm' && S.mode === 'SEQ' && S.seqKind === '960') { S.row = (S.row + dir + 3) % 3; flash('ROW ' + (S.row + 1)); }
    else if (name === 'algorithm' && S.mode === 'SEQ') { const q = S.patch.seq; q.pat = (q.pat + dir + 16) % 16; flash('PATTERN ' + (q.pat + 1)); }
    else if (name === 'algorithm') { S.list = false; moveCable(dir); flash(S.cableSel ? S.cableSel.from + '>' + S.cableSel.to : '', 1800); }
  }

  /* ---------- buttons ---------- */
  const MODE_BTN = ['FX', 'ENV', 'LFO', 'EDIT', 'GLO', 'ARP', 'SEQ', 'HOME'];
  function pressFn(fn) {
    FM1LINK.state.logEvent('APP', 'BUTTON ' + fn + ' · mode ' + S.mode);
    if (MODE_BTN.includes(fn)) {
      if (fn === 'HOME' && S.saveMode) { S.saveMode = 0; flash('SAVE CANCELLED'); return; }
      if (fn === 'SEQ') { if (S.mode === 'SEQ') { S.mode = 'HOME'; S.seqSelect = false; S.seqBpmFocus = false; } else { S.mode = 'SEQ'; S.seqSelect = true; S.seqBpmFocus = false; S.page = 0; S.list = false; S.rec = false; } return; }
      if (fn === 'ENV' && S.mode === 'SEQ' && !S.seqSelect && S.seqKind === 'pattern' && S.page === 0) { S.seqBpmFocus = !S.seqBpmFocus; S.acc[0] = {}; flash(S.seqBpmFocus ? 'BPM ADJUST · K1 TEMPO' : 'STEP EDIT · K1 NOTE'); return; }
      if (S.mode === fn && !S.list) { const L = layout(); if (fn === 'EDIT' && S.page + 1 >= L.pages) { S.modIdx++; S.page = 0; } else S.page = (S.page + 1) % L.pages; if (fn === 'HOME') { S.homeFocus = null; S.cableSel = null; } }
      else { if (fn === 'HOME' && S.mode === 'SEQ') { S.seqBpmFocus = false; S.acc[0] = {}; } S.mode = fn; S.page = 0; S.list = false; S.seqSelect = false; }
      return;
    }
    switch (fn) {
      case 'SEL': if (S.saveMode) { flash('PRESS SAVE TO CONFIRM'); } else if (S.mode === 'SEQ' && S.seqBpmFocus) { S.seqBpmFocus = false; S.acc[0] = {}; flash('STEP EDIT · K1 NOTE'); } else if (S.mode === 'SEQ' && S.seqSelect) { S.seqSelect = false; S.cursor = 0; S.page = 0; S.list = false; } else if (S.mode === 'SEQ') { S.page = (S.page + 1) % layout().pages; S.list = false; } else { S.list = !S.list; if (S.list) { S.cableIdx = Math.min(S.cableIdx, Math.max(0, Mo.connections(S.patch, { ...S.ctl, seqKind: S.seqKind }).length - 1)); } } break;
      case 'SAVE': saveCurrent(); break;
      case 'PLAY': if (S.mode === 'SEQ') toggleSeq(); else { stopTransport(); S.ctl.SEQ = false; S.ctl.S960 = false; S.ctl.ARP = false; A.panic(); flash('PANIC / RELEASE'); } break;
      case 'REC': if (S.mode !== 'SEQ' || S.seqKind !== 'pattern' || S.seqSelect) { flash('REC: PATTERN EDITOR ONLY'); break; } S.rec = !S.rec; if (S.rec) { if (S.ctl.SEQ || S.ctl.S960) toggleSeq(); S.cursor = 0; } flash(S.rec ? 'STEP REC' : 'REC OFF'); break;
    }
  }
  $$('[data-fn]').forEach(b => b.addEventListener('pointerdown', (e) => { e.preventDefault(); pressFn(b.dataset.fn); }));
  const setOct = (d) => { S.oct = clamp(S.oct + d, -3, 3); flash('OCT ' + (S.oct > 0 ? '+' : '') + S.oct); FM1LINK.state.logEvent('APP', 'OCTAVE ' + S.oct); };
  $('#btn-oct-down').addEventListener('pointerdown', (e) => { e.preventDefault(); setOct(-1); });
  $('#btn-oct-up').addEventListener('pointerdown', (e) => { e.preventDefault(); setOct(1); });

  /* ---------- real FM-1 (USB-C / Bluetooth MIDI) as hardware panel + generic MIDI keyboard ---------- */
  const mon = $('#mon');
  const eventConsole = $('#event-console');
  let eventFilter = 'ALL';
  function drawEventConsole() {
    const events = FM1LINK.state.events || [];
    const shown = eventFilter === 'ALL' ? events : events.filter(e => e.category === eventFilter || (eventFilter === 'APP' && e.category === 'AUDIO'));
    $('#event-count').textContent = String(events.length);
    $('#event-button-count').textContent = String(events.length);
    $('#event-lines').textContent = shown.length ? shown.slice(-180).map(e => '[' + new Date(e.at).toLocaleTimeString() + '] [' + e.category + '] ' + e.detail).join('\n') : 'Geen events voor deze filter.';
    $('#event-note').textContent = (FM1LINK.state.droppedEvents ? FM1LINK.state.droppedEvents + ' oudere regels verwijderd · ' : '') + 'Maximaal 500 regels · kopiëren neemt alle categorieën mee.';
  }
  function logEvent(category, detail) { FM1LINK.state.logEvent(category, detail); drawEventConsole(); }
  const eventButton = $('#btn-eventlog');
  function setEventConsoleOpen(open) {
    eventConsole.hidden = !open;
    eventButton.setAttribute('aria-expanded', String(!!open));
    $('#event-toggle').textContent = 'SLUIT';
    $('#event-toggle').setAttribute('aria-expanded', String(!!open));
    if (open) drawEventConsole();
  }
  eventButton.addEventListener('click', () => setEventConsoleOpen(eventConsole.hidden));
  $('#event-toggle').addEventListener('click', () => setEventConsoleOpen(false));
  $('#event-filter').addEventListener('change', e => { eventFilter = e.target.value; drawEventConsole(); });
  $('#event-clear').addEventListener('click', () => { FM1LINK.state.clearEventLog(); drawEventConsole(); });
  $('#event-copy').addEventListener('click', async () => {
    const st = FM1LINK.state;
    const env = st.capability || FM1LINK.midiEnvironment(navigator, window.isSecureContext, document.permissionsPolicy || document.featurePolicy);
    const input = st.ports.find(p => p.id === st.cfg.inputId), output = st.outs.find(p => p.id === st.cfg.outputId);
    const header = [
      'M55 Pocket WebPlayer session log',
      'exportedAt=' + new Date().toISOString(),
      'platform=' + env.platform.os + '/' + env.platform.browser,
      'secureContext=' + env.secureContext + ' webMidi=' + env.hasWebMidi + ' midiPolicy=' + (env.policyAllowed == null ? 'unknown' : env.policyAllowed),
      'midiProfile=' + st.cfg.profile + ' ports=' + st.ports.length + ' IN/' + st.outs.length + ' OUT',
      'selectedInput=' + (input ? input.name : 'none'),
      'selectedOutput=' + (output ? output.name : 'none'),
      'audio=' + (A.ctx ? A.ctx.state + ' @ ' + A.ctx.sampleRate + ' Hz' : 'not-started'),
      'events=' + st.events.length + ' dropped=' + st.droppedEvents,
      '---'
    ].join('\n');
    const payload = header + '\n' + st.events.map(e => '[' + e.at + '] [' + e.category + '] ' + e.detail).join('\n');
    try { if (!navigator.clipboard || !navigator.clipboard.writeText) throw new Error('clipboard unavailable'); await navigator.clipboard.writeText(payload); $('#event-copy').textContent = 'GEKOPIEERD'; }
    catch (_) { const previous = $('#event-copy-fallback'); if (previous) previous.remove(); const area = document.createElement('textarea'); area.id = 'event-copy-fallback'; area.value = payload; area.readOnly = true; area.rows = 6; area.setAttribute('aria-label', 'Log om handmatig te kopiëren'); $('#event-console-body').appendChild(area); area.focus(); area.select(); let ok = false; try { ok = document.execCommand('copy'); } catch (e) {} if (ok) { area.remove(); $('#event-copy').textContent = 'GEKOPIEERD'; } else { $('#event-copy').textContent = 'SELECTEER LOG'; area.scrollIntoView({ block: 'nearest' }); } }
    setTimeout(() => { $('#event-copy').textContent = 'KOPIEER LOG'; }, 1800);
  });
  drawEventConsole();
  const audioStatus = $('#audio-status'), midiStatus = $('#midi-status'), midiButton = $('#btn-midi');
  let audioStatusContext = null, lastLoggedAudioState = null;
  function updateConnectionStatus() {
    if (A.ctx && A.ctx !== audioStatusContext) {
      audioStatusContext = A.ctx;
      if (typeof audioStatusContext.addEventListener === 'function') audioStatusContext.addEventListener('statechange', updateConnectionStatus);
    }
    if (audioStatusContext && audioStatusContext.state !== lastLoggedAudioState) { lastLoggedAudioState = audioStatusContext.state; FM1LINK.state.logEvent('AUDIO', 'AudioContext status · ' + lastLoggedAudioState); }
    const audioState = audioStatusContext ? audioStatusContext.state : 'idle';
    const audioRunning = !!(S.started && A.ctx && audioState === 'running');
    const audioPaused = audioState === 'suspended' || audioState === 'interrupted';
    audioStatus.textContent = audioRunning ? 'AUDIO: ACTIEF' : audioPaused ? 'AUDIO: GEPAUZEERD' : audioState === 'closed' ? 'AUDIO: GESLOTEN' : 'AUDIO: UIT';
    audioStatus.dataset.state = audioRunning ? 'active' : audioPaused ? 'paused' : 'idle';
    const resumeButton = $('#btn-audio-resume');
    if (resumeButton) resumeButton.hidden = !(S.started && A.ctx && audioPaused);
    const L = FM1LINK.state;
    const inputs = L.ports.filter(p => p.state !== 'disconnected').length;
    const outputs = (L.outs || []).filter(p => p.state !== 'disconnected').length;
    let midiLabel;
    if (L.access) midiLabel = inputs || outputs ? 'MIDI: ' + inputs + ' IN / ' + outputs + ' OUT' : 'MIDI: GEEN POORTEN';
    else {
      const reason = L.capability && L.capability.reason;
      const errorName = L.lastError && L.lastError.name;
      midiLabel = reason === 'ios' ? 'MIDI: NIET BESCHIKBAAR OP iOS'
        : reason === 'insecure' ? 'MIDI: HTTPS VEREIST'
        : reason === 'policy' ? 'MIDI: GEBLOKKEERD'
        : reason === 'nomidi' ? 'MIDI: API ONTBREEKT'
        : errorName === 'NotAllowedError' || errorName === 'SecurityError' ? 'MIDI: TOESTEMMING GEWEIGERD'
        : 'MIDI: NIET VERBONDEN';
    }
    midiStatus.textContent = midiLabel;
    midiStatus.dataset.state = L.access && (inputs || outputs) ? 'active' : 'idle';
    midiButton.textContent = L.access ? 'MIDI DIAGNOSE' : 'MIDI VERBINDEN';
  }
  const BTN_FN = { 'FX': 'FX', 'SEL': 'SEL', 'ENV': 'ENV', 'LFO': 'LFO', 'EDIT': 'EDIT', 'GLO': 'GLO', 'HOME': 'HOME', 'SAVE': 'SAVE', 'ARP': 'ARP', 'SEQ': 'SEQ', 'PLAY': 'PLAY', 'REC': 'REC' };
  let testNoteActive = null, testNoteTimer = null;
  function releaseTestNote() {
    if (!testNoteActive) return;
    if (testNoteTimer) clearTimeout(testNoteTimer);
    FM1LINK.noteOff(testNoteActive.channel, 60, false, testNoteActive.outputId);
    testNoteActive = null; testNoteTimer = null;
  }
  function drawMon() {
    const L = FM1LINK.state, c = L.cfg;
    const options = (ports, selected, emptyLabel) => '<option value="">' + emptyLabel + '</option>' +
      ports.map(p => '<option value="' + FM1LINK.escapeHTML(p.id) + '"' + (p.id === selected ? ' selected' : '') + '>' +
        (p.fm1 ? '★ ' : '· ') + FM1LINK.escapeHTML(p.hint) + ' ' + FM1LINK.escapeHTML(p.name) + ' (' + FM1LINK.escapeHTML(p.state) + ')</option>').join('');
    const channelOptions = Array.from({ length: 16 }, (_, i) => '<option value="' + (i + 1) + '"' + (c.keyLedChannel === i + 1 ? ' selected' : '') + '>' + (i + 1) + '</option>').join('');
    const noteChannelOptions = Array.from({ length: 16 }, (_, i) => '<option value="' + (i + 1) + '"' + (c.noteChannel === i + 1 ? ' selected' : '') + '>' + (i + 1) + '</option>').join('');
    const selectedOutput = !!selectedOutputId();
    const selectedFm1 = !!selectedFm1OutputId();
    const stockLedTarget = c.profile === 'stock' && selectedFm1;
    const modeKey = c.profile !== 'stock' ? 'mode' : 'learnMode';
    const modeValue = c[modeKey];
    const cap = L.capability || FM1LINK.midiEnvironment(navigator, window.isSecureContext === true, document.permissionsPolicy || document.featurePolicy);
    const browserName = ({ 'chrome-android': 'Chrome / Android', 'firefox-android': 'Firefox / Android', 'edge-android': 'Edge / Android', chrome: 'Chrome desktop', edge: 'Edge desktop', firefox: 'Firefox desktop', 'safari-ios': 'Safari / iOS', 'chrome-ios': 'Chrome / iOS', 'ios-other': 'iOS browser', other: 'Other browser' })[cap.platform.browser] || cap.platform.browser;
    const policyText = cap.policyAllowed === true ? 'allowed' : cap.policyAllowed === false ? 'blocked' : 'unknown';
    const capabilityText = browserName + ' · secure context: ' + (cap.secureContext ? 'yes' : 'no') + ' · Web MIDI: ' + (cap.hasWebMidi ? 'yes' : 'no') + ' · policy: ' + policyText;
    mon.innerHTML = '<div class="mon-head"><b>MIDI I/O · FM-1 LINK</b> <button id="mon-collapse" type="button" aria-expanded="true">MIN</button> <button id="mon-x" type="button">×</button></div>' +
      '<div id="mon-content"><small class="midi-capability">' + FM1LINK.escapeHTML(capabilityText) + '</small><br>' +
      '<label>IN: <select id="mon-in">' + options(L.ports, c.inputId || '', 'kies MIDI-ingang') + '</select></label><br>' +
      '<label>OUT: <select id="mon-out">' + options(L.outs || [], c.outputId || '', 'kies MIDI-uitgang') + '</select></label><br>' +
      '<label>NOTE CH <select id="mon-note-ch">' + noteChannelOptions + '</select></label><br>' +
      '<label>PROTOCOL: <select id="mon-profile"><option value="stock"' + (c.profile === 'stock' ? ' selected' : '') + '>STOCK MIDI</option><option value="m55"' + (c.profile === 'm55' ? ' selected' : '') + '>M55 FIRMWARE</option><option value="remotefm1"' + (c.profile === 'remotefm1' ? ' selected' : '') + '>REMOTE FM1</option></select></label><br>' +
      '<label>KEY LED: <button id="mon-led" type="button"' + ((stockLedTarget || c.keyLedMirror) ? '' : ' disabled') + '>MIRROR ' + (c.keyLedMirror ? 'ON' : 'OFF') + '</button> EFFECT CH <select id="mon-led-ch">' + channelOptions + '</select></label><br>' +
      '<small>STOCK MIDI = generic MIDI / stock V16 (use MIDI Learn). M55 FIRMWARE = channel-1 keys + channel-15 panel map; key pitch includes firmware octave shift. REMOTE FM1 = separate channel-16 key map. Custom profiles require matching firmware. LED mirroring is stock-profile only; USB/BLE labels are name hints.</small>' +
      '<br>encoder mode: <button id="mon-mode" type="button">' + (({ abs: 'ABSOLUUT', rel: 'RELATIEF (2-compl.)', rel64: 'RELATIEF 64+d' })[modeValue] || FM1LINK.escapeHTML(modeValue)) + '</button> order: <button id="mon-order" type="button">' + FM1LINK.escapeHTML(c.encoders.join(',')) + '</button>' +
      '<br>devices: ' + ((L.ports.length + (L.outs || []).length) ? (L.ports.length + ' IN / ' + (L.outs || []).length + ' OUT') : 'geen MIDI-apparaten') +
      '<br>traffic: RX ' + L.rxCount + ' / TX ' + L.txCount + ' <button id="mon-test" type="button"' + (selectedOutput ? '' : ' disabled') + '>TEST-NOOT</button> <button id="mon-midiout" type="button"' + (selectedOutput ? '' : ' disabled') + '>MIDI OUT: ' + (S.midiOut ? 'AAN' : 'UIT') + '</button>' +
      '<br>learn: <button id="mon-learn" type="button">' + (L.learnTarget ? 'wacht op ' + FM1LINK.escapeHTML(L.learnTarget) + '… (tik om te stoppen)' : 'KNOP/TOETS LEREN') + '</button> <button id="mon-unlearn" type="button">WIS (' + ((c.learned || []).length) + ')</button>' +
      '<pre>' + L.log.slice(-8).join('\n') + '</pre></div>';
    const collapseButton = $('#mon-collapse');
    collapseButton.textContent = mon.classList.contains('collapsed') ? 'OPEN' : 'MIN';
    collapseButton.setAttribute('aria-expanded', String(!mon.classList.contains('collapsed')));
    $('#mon-x').onclick = () => { releaseTestNote(); mon.style.display = 'none'; };
    $('#mon-collapse').onclick = () => { mon.classList.toggle('collapsed'); $('#mon-collapse').textContent = mon.classList.contains('collapsed') ? 'OPEN' : 'MIN'; $('#mon-collapse').setAttribute('aria-expanded', String(!mon.classList.contains('collapsed'))); };
    $('#mon-in').onchange = (e) => { FM1LINK.selectInput(e.target.value); drawMon(); };
    $('#mon-out').onchange = (e) => {
      releaseTestNote();
      const old = c.outputId;
      if (S.midiOut && old) sendOutputAllNotesOff(c.noteChannel, old);
      midiOutSeqNotes.clear();
      if (c.keyLedMirror && old) for (let i = 0; i < 27; i++) FM1LINK.sendKeyLed(i, false, c.keyLedChannel, old);
      FM1LINK.selectOutput(e.target.value);
      const nextFm1 = !!selectedFm1OutputId();
      if (S.midiOut && !selectedOutputId()) { S.midiOut = false; midiOutSeqNotes.clear(); flash('MIDI OUT UIT: GEEN UITGANG'); }
      else if (S.midiOut) sendOutputAllNotesOff(c.noteChannel, c.outputId);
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
      if (S.midiOut) sendOutputAllNotesOff(old, c.outputId);
      midiOutSeqNotes.clear();
      c.noteChannel = next; FM1LINK.save(); drawMon();
    };
    $('#mon-profile').onchange = (e) => {
      const next = e.target.value === 'm55' ? 'm55' : e.target.value === 'remotefm1' ? 'remotefm1' : 'stock';
      if (next !== 'stock' && c.keyLedMirror) {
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
    $('#mon-test').onclick = () => { releaseTestNote(); const outId = selectedOutputId(), channel = c.noteChannel; if (outId && FM1LINK.noteOn(channel, 60, 100, false, outId)) { testNoteActive = { outputId: outId, channel }; testNoteTimer = setTimeout(releaseTestNote, 300); } };
    $('#mon-midiout').onclick = () => {
      const outputId = selectedOutputId(); if (!outputId) return;
      releaseTestNote();
      sendOutputAllNotesOff(c.noteChannel, outputId);
      midiOutSeqNotes.clear();
      S.midiOut = !S.midiOut;
      flash(S.midiOut ? 'MIDI OUT AAN' : 'MIDI OUT UIT'); drawMon();
    };
    $('#mon-learn').onclick = () => { if (L.learnTarget) { FM1LINK.learn(null); return; } const t = prompt('Welk bedieningselement leren? (' + FM1LINK.ENC_NAMES.concat(FM1LINK.BUTTONS).join(', ') + ')\nDraai/druk daarna op de FM-1.', 'k1'); if (t) { if (!FM1LINK.learn(t)) flash('ONGELDIGE LEERDOELNAAM', 2200); } };
    $('#mon-unlearn').onclick = () => { FM1LINK.clearLearned(); drawMon(); };
    $('#mon-order').onclick = () => { const r = prompt('Encoder-volgorde CC16..CC22 (komma-gescheiden uit: select,presets,algorithm,k1,k2,k3,k4)', c.encoders.join(',')); if (r) { const l = r.split(',').map(x => x.trim()); if (FM1LINK.validEncoderOrder(l)) { c.encoders = l; FM1LINK.save(); drawMon(); } else flash('ONGELDIGE ENCODER-VOLGORDE', 2200); } };
  }
  FM1LINK.state.onChange = () => { updateConnectionStatus(); drawEventConsole(); const active = document.activeElement; if (mon.style.display === 'block' && (!active || (active.id !== 'mon-in' && active.id !== 'mon-out' && active.id !== 'mon-led-ch' && active.id !== 'mon-note-ch'))) drawMon(); };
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
    const outputId = selectedOutputId(), cfg = FM1LINK.state.cfg;
    const fm1OutputId = selectedFm1OutputId();
    if (cfg.keyLedMirror && (cfg.profile !== 'stock' || !fm1OutputId)) { cfg.keyLedMirror = false; FM1LINK.save(); }
    if (S.midiOut && outputId) { sendOutputAllNotesOff(cfg.noteChannel, outputId); midiOutSeqNotes.clear(); }
    if (cfg.profile === 'stock' && cfg.keyLedMirror && fm1OutputId) {
      for (let i = 0; i < 27; i++) FM1LINK.sendKeyLed(i, false, cfg.keyLedChannel, fm1OutputId);
      refreshHeldKeyLeds(fm1OutputId, cfg.keyLedChannel, true);
    }
  };
  FM1LINK.state.onEvent = (ev) => {
    if (!ev) return;
    if (ev.type === 'key') { if (ev.on) pressNote('hw' + ev.note, ev.note, ev.vel, false, FM1LINK.state.cfg.profile === 'm55'); else releaseNote('hw' + ev.note); return; }
    if (ev.type === 'btn') { if (!ev.on) return; if (ev.name === 'OCT-') setOct(-1); else if (ev.name === 'OCT+') setOct(1); else if (BTN_FN[ev.name]) pressFn(BTN_FN[ev.name]); return; }
    if (ev.type === 'enc') {
      if (!ev.delta) return; const ki = ['k1', 'k2', 'k3', 'k4'].indexOf(ev.name);
      if (ki >= 0) { const d = knobDesc(ki); if (d) turnK(ki, (d.kind === 'int' || d.kind === 'enum') ? Math.sign(ev.delta) * stepsFor(d) : (ev.mode === 'abs' ? ev.delta / 127 : ev.delta / 64 * 0.1)); }
      else if (ev.name) { const n = Math.min(3, Math.abs(ev.delta)); for (let i = 0; i < n; i++) encStep(ev.name, Math.sign(ev.delta)); }
      return;
    }
    if (ev.type === 'master') { A.setMaster(ev.value); logEvent('APP', 'MASTER ' + Math.round(ev.value * 100) + '%'); return; }
    if (ev.type === 'bend') { A.bend(ev.value * S.g.bend); return; }
    if (ev.type === 'modwheel') { S.patch.params.lfoPitch = ev.value; commit(); return; }
    if (ev.type === 'note' && (!S.g.ch || ev.ch === S.g.ch)) { if (ev.on) pressNote('m' + ev.note, ev.note, ev.vel); else releaseNote('m' + ev.note); }
  };
  updateConnectionStatus();
  $('#btn-audio-resume').addEventListener('click', async () => {
    const ctx = A.ctx; if (!ctx || ctx.state === 'closed') return;
    try { await ctx.resume(); if (ctx.state === 'running') logEvent('AUDIO', 'AudioContext hervat via gebruikersactie'); else logEvent('ERROR', 'AudioContext resume eindigde in status ' + ctx.state); }
    catch (e) { logEvent('ERROR', 'AudioContext hervatten mislukt · ' + (e && e.message ? e.message : String(e))); }
    updateConnectionStatus();
  });
  $('#btn-midi').addEventListener('click', async () => {
    const button = $('#btn-midi');
    button.disabled = true;
    try {
      const r = await FM1LINK.connect();
      FM1LINK.state.logEvent(r.ok ? 'LINK' : 'ERROR', r.ok ? 'MIDI-verbinding aangevraagd; poorten geïnventariseerd' : 'MIDI niet beschikbaar · ' + (r.reason || 'onbekend'));
      mon.style.display = 'block';
      updateConnectionStatus();
      mon.classList.remove('collapsed');
      if (!r.ok) {
        const message = r.reason === 'ios'
          ? 'iOS Safari en iOS Chrome bieden hier geen native Web MIDI. De virtuele toetsen en interne synthesizer blijven werken. Voor MIDI kun je MIDIWeb Browser proberen, mits die runtime Web MIDI aanbiedt.'
          : r.reason === 'insecure'
            ? 'Web MIDI vereist een veilige HTTPS-verbinding (of localhost). Open de gepubliceerde HTTPS-webplayer; een gewone HTTP- of file://-pagina kan geen MIDI-toegang krijgen.'
            : r.reason === 'policy'
              ? 'Web MIDI wordt door de beveiligingspolicy van deze pagina geblokkeerd. Controleer de host/iframe Permissions Policy.'
              : r.reason === 'denied'
                ? 'MIDI-toestemming is geweigerd. Sta MIDI-toegang toe in de browser/site-instellingen en probeer opnieuw.'
                : r.reason === 'busy'
                  ? 'De browser is al bezig MIDI-toegang te openen. Probeer het over enkele seconden opnieuw.'
                  : r.reason === 'unsupported'
                    ? 'Deze browser ondersteunt geen bruikbare Web MIDI-toegang.'
                    : r.reason === 'error'
                      ? 'MIDI kon niet worden geopend: ' + FM1LINK.escapeHTML(r.detail || r.errorName || 'onbekende fout')
                      : 'Deze browseromgeving biedt geen Web MIDI. Gebruik Chrome op Android of Chrome/Edge op desktop.';
        const cap = r.platform ? FM1LINK.escapeHTML(r.platform.browser + ' · secure context: ' + (r.secureContext ? 'yes' : 'no') + ' · Web MIDI API: ' + (r.hasWebMidi ? 'yes' : 'no')) : '';
        mon.innerHTML = '<div class="mon-head"><b>MIDI I/O · FM-1 LINK</b> <button id="mon-collapse" type="button">MIN</button> <button id="mon-x" type="button">×</button></div><div id="mon-content"><small class="midi-capability">' + cap + '</small><p>' + message + '</p>' +
          (r.reason === 'ios' ? '<p><a href="https://apps.apple.com/gb/app/midiweb-browser/id6757226617" target="_blank" rel="noopener noreferrer">MIDIWeb Browser in de App Store</a> · <a href="https://midiweb.app" target="_blank" rel="noopener noreferrer">projectinfo</a></p>' : '') + '</div>';
        $('#mon-x').onclick = () => { mon.style.display = 'none'; };
        $('#mon-collapse').onclick = () => { mon.classList.toggle('collapsed'); $('#mon-collapse').textContent = mon.classList.contains('collapsed') ? 'OPEN' : 'MIN'; };
        flash(r.reason === 'ios' ? 'iOS: GEEN WEBMIDI' : r.reason === 'denied' ? 'MIDI GEWEIGERD' : 'MIDI NIET BESCHIKBAAR', 3000);
        return;
      }
      if (r.ports.length && r.outputs.length) mon.classList.add('collapsed');
      else mon.classList.remove('collapsed');
      drawMon();
      flash(r.ports.length + ' MIDI IN · ' + r.outputs.length + ' MIDI OUT');
    } finally { button.disabled = false; }
  });
  window.M55LINK = { handle: FM1LINK.handle };
  const hud = $('#hud'), hudToggle = $('#hud-toggle');
  hudToggle.addEventListener('click', () => {
    const expanded = hud.classList.toggle('collapsed') === false;
    hudToggle.textContent = expanded ? 'SLUIT' : '•••';
    hudToggle.setAttribute('aria-label', expanded ? 'Sluit verbindingsmenu' : 'Open verbindingsmenu');
    hudToggle.setAttribute('aria-expanded', String(expanded));
  });
  const fullButton = $('#btn-full');
  function setImmersive(on) {
    document.body.classList.toggle('immersive', !!on);
    fullButton.textContent = on ? (document.fullscreenElement ? 'Volledig scherm: UIT' : 'Focusmodus: UIT') : 'Schermvullend';
    fullButton.setAttribute('aria-pressed', String(!!on));
    if (on) { hud.classList.add('collapsed'); hudToggle.textContent = '•••'; hudToggle.setAttribute('aria-label', 'Open verbindingsmenu'); hudToggle.setAttribute('aria-expanded', 'false'); }
    fit();
  }
  fullButton.addEventListener('click', async () => {
    const d = document.documentElement;
    if (document.fullscreenElement) {
      try { await document.exitFullscreen(); } catch (_) { setImmersive(false); }
      setImmersive(false);
      return;
    }
    const request = d.requestFullscreen || d.webkitRequestFullscreen;
    if (request) {
      try { await request.call(d); setImmersive(true); return; } catch (_) { /* iOS Safari fallback below */ }
    }
    setImmersive(!document.body.classList.contains('immersive'));
  });
  document.addEventListener('fullscreenchange', () => { if (!document.fullscreenElement && document.body.classList.contains('immersive')) setImmersive(false); });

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
    requestAnimationFrame(frame); if (S.saveMode && performance.now() >= S.saveUntil) { S.saveMode = 0; flash('SAVE TIMEOUT'); } if (t - lastDraw < 33) return; lastDraw = t;
    const now = A.now(), mt = A.meter;
    while (S.stepQ.length && S.stepQ[0].when <= now) { const st = S.stepQ.shift(); S.live.stepIdx = st.index; S.live.stepKind = st.kind; S.lastStepAt = performance.now(); if (st.kind === 'SEQ' && S.mode === 'SEQ') S.cursor = st.index; else if (st.kind === 'S960' && S.mode === 'SEQ') { S.cursor = st.col; S.row = st.row; } }
    const L = S.live; let env = 0; for (const e of (mt.env || [])) env = Math.max(env, e);
    L.env = env; L.lfo = mt.lfo || 0; L.scope = mt.scope || L.scope;
    L.gate = S.held.length ? 1 : (S.ctl.SEQ || S.ctl.S960 || S.ctl.ARP) && env > 0.02 ? 1 : 0;
    L.step = Math.max(0, 1 - (performance.now() - S.lastStepAt) / 140);
    let sq = 0; for (let i = 0; i < 256; i += 4) sq += L.scope[i] * L.scope[i]; L.audio = Math.min(1, Math.sqrt(sq / 64) * 4);
    const lay = layout(), P = S.patch, s = state();
    const recentTouch = performance.now() - S.touchedAt < 900 && S.touched >= 0;
    if (recentTouch && lay.keys[S.touched]) lay.hl = new Set([Mo.PARAMS[lay.keys[S.touched]].mod]);   /* turning a knob lights the module it drives */
    const knobs = lay.keys.map((k) => { const d = Mo.PARAMS[k]; const v = d.get(s); return { mod: d.mod, label: d.label, text: Mo.format(d, v), norm: Mo.toNorm(d, v) }; });
    while (knobs.length < 4) knobs.push(null);
    ['k1', 'k2', 'k3', 'k4'].forEach((n, i) => { if (knobs[i]) setRot(n, -135 + clamp(knobs[i].norm, 0, 1) * 270); });
    setRot('master', -135 + A.masterPot * 270);
    let caption = P.play;
    if (S.cableSel) caption = `${S.cableSel.from}>${S.cableSel.to} ${S.cableSel.type} ${S.cableSel.kind}${S.cableSel.kind === 'ctl' ? '' : ' ' + Math.round(S.cableSel.amount * 100) + '%'}`;
    else if (S.homeFocus) { const m = Mo.MODULES[S.homeFocus]; caption = `${S.homeFocus} · ${m.type} ${m.name}`; }
    const active = S.msgUntil > performance.now();
    const view = { no: S.no, patch: P, mode: S.mode, page: S.page % lay.pages, pages: lay.pages, view: lay.view, focus: lay.focus, hl: lay.hl, ctl: S.ctl, saveMode: S.saveMode, saveTarget: S.saveTargetSlot + 1, savePrompt: S.saveMode ? savePrompt() : '',
      live: { env: L.env, lfo: L.lfo, gate: L.gate, step: L.step, audio: L.audio, stepIdx: L.stepIdx, stepKind: L.stepKind, scope: L.scope },
      knobs, touched: performance.now() - S.touchedAt < 900 ? S.touched : -1, msg: active ? S.msg : '', caption: caption.slice(0, 58),
      cursor: S.cursor, row: S.row, rec: S.rec, held: S.held.map(h => h.note), cableSel: S.cableSel, connsList: Mo.connections(P, { ...S.ctl, seqKind: S.seqKind }), cableIdx: S.cableIdx, seqSelect: S.seqSelect, seqKind: S.seqKind };
    view.live.gate = L.gate;
    LCD.draw(g2, view);
    $$('[data-fn]').forEach(b => { const f = b.dataset.fn; b.classList.toggle('active', f === S.mode); b.classList.toggle('lit', (f === 'PLAY' && (S.ctl.SEQ || S.ctl.S960)) || (f === 'REC' && S.rec) || (f === 'ARP' && S.ctl.ARP) || (f === 'SEL' && S.list)); });
  }

  /* ---------- start ---------- */
  function storedPresetIndex() {
    let schema = Number(lsGet('m55.bank.schema') || 1);
    if (!Number.isInteger(schema) || schema < 1) schema = 1;
    let index = Number(lsGet('m55.preset') || 0);
    if (!Number.isInteger(index) || index < 0) index = 0;
    if (schema < Mo.PRESET_BANK.schema) {
      index = Mo.PRESET_BANK.migrateIndex(index, schema);
      const raw = lsGet('m55.s960.override');
      if (raw) {
        try {
          const saved = JSON.parse(raw);
          if (saved && Number.isInteger(saved.presetIndex))
            saved.presetIndex = Mo.PRESET_BANK.migrateIndex(saved.presetIndex, schema);
          lsSet('m55.s960.override', JSON.stringify(saved));
        } catch (e) { lsSet('m55.s960.override', ''); }
      }
      lsSet('m55.preset', String(index));
      lsSet('m55.bank.schema', String(Mo.PRESET_BANK.schema));
    }
    return clamp(index, 0, PRESET_COUNT - 1);
  }
  loadPatch(storedPresetIndex());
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
      updateConnectionStatus();
      if (A.node && typeof A.node.addEventListener === 'function' && !A.node.__m55ProcessorLog) { A.node.addEventListener('processorerror', () => { FM1LINK.state.logEvent('ERROR', 'AudioWorklet processorerror'); drawEventConsole(); }); A.node.__m55ProcessorLog = true; }
      startLayer.style.display = 'none';
    } catch (e) {
      startLayer.dataset.busy = '0'; startLayer.removeAttribute('aria-busy');
      if (startStatus) startStatus.textContent = 'Audio start mislukt \u2014 tik om opnieuw te proberen';
      er.textContent = 'Audio start mislukt: ' + (e && e.message ? e.message : String(e)); er.style.display = 'block';
      FM1LINK.state.logEvent('ERROR', 'Audio start mislukt · ' + (e && e.message ? e.message : String(e))); drawEventConsole();
      console.error('[M55 start]', e);
    }
  };
  $('#start').addEventListener('click', startAudio);
  $('#start').addEventListener('keydown', startAudio);
  window.M55START = startAudio;
  window.addEventListener('error', (e) => { const el = $('#err'); el.textContent = e.message; el.style.display = 'block'; FM1LINK.state.logEvent('ERROR', 'JavaScript · ' + e.message); drawEventConsole(); });
  document.addEventListener('visibilitychange', () => { FM1LINK.state.logEvent('APP', 'Pagina ' + (document.hidden ? 'naar achtergrond' : 'weer zichtbaar')); if (document.hidden) { releaseTestNote(); releaseAll(); } });
  if ('serviceWorker' in navigator && location.protocol.startsWith('http')) navigator.serviceWorker.register('sw.js').catch(() => {});
  window.M55APP = { S, layout, pressFn, encStep, turnK, loadPatch, focusModule, pressNote, releaseNote, commit, tr };   /* for tests */
  requestAnimationFrame(frame);
})();
