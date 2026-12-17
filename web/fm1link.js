/* FM1LINK: connects a REAL FM-1 (USB-C or Bluetooth MIDI) to this web player as a hardware front panel.
 *
 * Message map = RemoteFM1 (Quixotic7/RemoteFM1) as summarised in docs/REFERENCES.md. NOT yet verified on hardware:
 *   keys     channel 16  note-on/off 53+k (k = 0..26, F3..G5)
 *   buttons  channel 15  note-on b = 0 OCT-, 1 OCT+, 2 FX, 3 SEL, 4 ENV, 5 LFO, 6 EDIT, 7 GLO, 8 HOME, 9 SAVE, 10 ARP, 11 SEQ, 12 PLAY, 13 REC
 *   encoders CC 16+e (e = 0..6) on ch 15, RELATIVE: value 64+d (RemoteFM1 proto/rfm1.h + docs/PROTOCOL.md s.4). The order SELECT, ALGORITHM,
 *            PRESETS, KNOB1-4 follows RemoteFM1's role order (docs/BUTTON-LABELS.md); the matrix index itself is unverified on hardware.
 *            Modes: 'rel64' (default), 'abs', 'rel' (two's complement, legacy).
 *   MASTER   CC7 (MSB) / CC39 (LSB)
 * Output (send, noteOn, cc) and MIDI learn exist; LED/screen SysEx (RemoteFM1 LEDS 0x11 / TILES 0x12) is NOT implemented (see docs/FM1_MIDI_TWOWAY_BLE.md).
 * Browser support: Chrome/Edge on Android and desktop (USB + paired BLE-MIDI). iOS Safari: no Web MIDI. */
'use strict';
const FM1LINK = (() => {
  const BUTTONS = ['OCT-', 'OCT+', 'FX', 'SEL', 'ENV', 'LFO', 'EDIT', 'GLO', 'HOME', 'SAVE', 'ARP', 'SEQ', 'PLAY', 'REC'];
  const DEFAULT_CFG = { encoders: ['select', 'algorithm', 'presets', 'k1', 'k2', 'k3', 'k4'], mode: 'rel64', keyBase: 53 };
  const L = { cfg: Object.assign({}, DEFAULT_CFG), last: {}, log: [], ports: [], onEvent: () => {}, onChange: () => {}, access: null, master: [0, 0], outs: [], learnTarget: null };
  try { const s = localStorage.getItem('m55.fm1link'); if (s) Object.assign(L.cfg, JSON.parse(s)); } catch (e) { /* ignore */ }
  const save = () => { try { localStorage.setItem('m55.fm1link', JSON.stringify(L.cfg)); } catch (e) { /* ignore */ } };

  /* MIDI learn (for firmware whose controller messages are unknown, e.g. stock FM-1 v16): cfg.learned = [{ src:'cc'|'note', ch:1..16, num:0..127, name, mode:'abs'|'rel64'|'rel' }].
     name = an encoder name (select, algorithm, presets, k1..k4) or a button name (BUTTONS). A learned entry wins over the built-in RemoteFM1 map. */
  const ENC_NAMES = ['select', 'algorithm', 'presets', 'k1', 'k2', 'k3', 'k4'];
  const escapeHTML = (v) => String(v == null ? '' : v).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;').replace(/\"/g, '&quot;').replace(/'/g, '&#39;');
  const canonicalTarget = (v) => { const s = String(v == null ? '' : v).trim().toLowerCase(); return ENC_NAMES.find(x => x === s) || BUTTONS.find(x => x.toLowerCase() === s) || null; };
  const validEncoderOrder = (order) => Array.isArray(order) && order.length === 7 && new Set(order).size === 7 && order.every(x => ENC_NAMES.includes(x));
  // Treat persisted browser config as untrusted input before it reaches the monitor or decoder.
  if (!['abs', 'rel', 'rel64'].includes(L.cfg.mode)) L.cfg.mode = DEFAULT_CFG.mode;
  if (L.cfg.keyBase !== 53) L.cfg.keyBase = DEFAULT_CFG.keyBase;
  if (!validEncoderOrder(L.cfg.encoders)) L.cfg.encoders = DEFAULT_CFG.encoders.slice();
  if (!Array.isArray(L.cfg.learned)) L.cfg.learned = [];
  L.cfg.learned = L.cfg.learned.filter(m => m && ['cc', 'note'].includes(m.src) && Number.isInteger(m.ch) && m.ch >= 1 && m.ch <= 16 && Number.isInteger(m.num) && m.num >= 0 && m.num <= 127 && canonicalTarget(m.name) && (m.mode == null || ['abs', 'rel', 'rel64'].includes(m.mode))).map(m => Object.assign({}, m, { name: canonicalTarget(m.name) }));
  function matchLearned(cfg, cmd, ch, num) {
    const l = cfg && cfg.learned; if (!l || !l.length) return null;
    const src = cmd === 0xb0 ? 'cc' : (cmd === 0x90 || cmd === 0x80) ? 'note' : null; if (!src) return null;
    return l.find(m => m.src === src && m.ch === ch && m.num === num) || null;
  }
  function applyLearned(m, cmd, b, state) {
    if (m.src === 'note') return { type: 'btn', name: m.name, on: cmd === 0x90 && b > 0, learned: true };
    if (BUTTONS.includes(m.name)) return { type: 'btn', name: m.name, on: b > 0, learned: true };
    let delta; const mode = m.mode || 'abs';
    if (mode === 'rel64') delta = b - 64; else if (mode === 'rel') delta = b < 64 ? b : b - 128;
    else { const k = 'L' + m.ch + ':' + m.num, prev = state[k]; delta = prev == null ? 0 : b - prev; state[k] = b; }
    return { type: 'enc', e: -1, name: m.name, delta, raw: b, mode, learned: true };
  }
  /* what to store for the next incoming message while learning `target`; null = not learnable (e.g. note off, system, clock) */
  function learnFrom(d, target) {
    const bytesLike = Array.isArray(d) || (typeof ArrayBuffer !== 'undefined' && ArrayBuffer.isView(d));
    if (!target || !bytesLike || d.length < 3 || !Number.isInteger(d[0]) || !Number.isInteger(d[1]) || !Number.isInteger(d[2]) || d[1] < 0 || d[1] > 127 || d[2] < 0 || d[2] > 127) return null;
    const cmd = d[0] & 0xf0, ch = (d[0] & 15) + 1;
    target = canonicalTarget(target); if (!target) return null;
    const isEnc = ENC_NAMES.includes(target), isBtn = BUTTONS.includes(target);
    if (isEnc && cmd === 0xb0) return { src: 'cc', ch, num: d[1], name: target, mode: L.cfg.mode };
    if (isBtn && cmd === 0x90 && d[2] > 0) return { src: 'note', ch, num: d[1], name: target };
    if (isBtn && cmd === 0xb0 && d[2] > 0) return { src: 'cc', ch, num: d[1], name: target, mode: 'abs' };
    return null;
  }
  function addLearned(cfg, m) {
    if (!m || !['cc', 'note'].includes(m.src) || !Number.isInteger(m.ch) || m.ch < 1 || m.ch > 16 || !Number.isInteger(m.num) || m.num < 0 || m.num > 127 || !canonicalTarget(m.name) || (m.mode != null && !['abs', 'rel', 'rel64'].includes(m.mode))) return cfg.learned || [];
    m = Object.assign({}, m, { name: canonicalTarget(m.name) });
    cfg.learned = (cfg.learned || []).filter(x => !(x.src === m.src && x.ch === m.ch && x.num === m.num) && x.name !== m.name).concat([m]); return cfg.learned;
  }

  /* pure decoder: bytes -> event | null (testable in Node) */
  function decode(d, cfg, state) {
    cfg = cfg || L.cfg; state = state || L.last;
    const st = d[0], cmd = st & 0xf0, ch = (st & 15) + 1, a = d[1], b = d[2];
    const lm = matchLearned(cfg, cmd, ch, a); if (lm) return applyLearned(lm, cmd, b, state);
    if (cmd === 0x90 || cmd === 0x80) {
      const on = cmd === 0x90 && b > 0;
      if (ch === 16) { const k = a - cfg.keyBase; return (k >= 0 && k <= 26) ? { type: 'key', on, note: a, vel: b || 100, k } : { type: 'unknown', why: 'key out of 0..26' }; }
      if (ch === 15) return (a < BUTTONS.length) ? { type: 'btn', name: BUTTONS[a], on } : { type: 'unknown', why: 'button id' };
      return { type: 'note', on, note: a, vel: b, ch };
    }
    if (cmd === 0xb0) {
      if (ch === 15 || ch === 16 || ch === 1) {
        if (a >= 16 && a <= 22) {
          const e = a - 16, name = cfg.encoders[e]; let delta;
          if (cfg.mode === 'rel64') delta = b - 64;                                    /* RemoteFM1 (proto/rfm1.h): value = 64 + detents */
          else if (cfg.mode === 'rel') delta = b < 64 ? b : b - 128;                     /* two's-complement style relative */
          else { const prev = state['e' + e]; delta = prev == null ? 0 : b - prev; state['e' + e] = b; }
          return { type: 'enc', e, name, delta, raw: b, mode: cfg.mode };
        }
      }
      if (a === 7) { state.m = [b, state.m ? state.m[1] : 0]; return { type: 'master', value: (b * 128 + (state.m[1] || 0)) / 16383 }; }
      if (a === 39) { state.m = [state.m ? state.m[0] : 0, b]; return { type: 'master', value: (state.m[0] * 128 + b) / 16383 }; }
      if (a === 1) return { type: 'modwheel', value: b / 127, ch };
    }
    if (cmd === 0xe0) return { type: 'bend', value: ((b << 7 | a) - 8192) / 8192, ch };
    return { type: 'other', status: st };
  }
  function describe(d, ev) {
    const hex = Array.from(d).map(x => x.toString(16).padStart(2, '0')).join(' ');
    return `${hex}  ${ev ? ev.type + (ev.name ? ':' + ev.name : '') + (ev.note != null ? ' ' + ev.note : '') + (ev.delta != null ? ' d=' + ev.delta : '') : ''}`;
  }
  function handle(d, portName) {
    if (L.learnTarget) { const m = learnFrom(d, L.learnTarget); if (m) { addLearned(L.cfg, m); L.log.push('LEARN ' + m.name + ' <= ' + m.src + ' ch' + m.ch + ' #' + m.num); L.learnTarget = null; save(); L.onChange(); return null; } }
    const ev = decode(d);
    L.log.push(escapeHTML((portName ? String(portName).slice(0, 8) + ' ' : '') + describe(d, ev))); if (L.log.length > 14) L.log.shift();
    L.onChange(); L.onEvent(ev, d); return ev;
  }
  async function connect() {
    if (!navigator.requestMIDIAccess) return { ok: false, reason: /iPhone|iPad|iPod/.test(navigator.userAgent) ? 'ios' : 'nomidi' };
    try { L.access = await navigator.requestMIDIAccess({ sysex: false }); } catch (e) { return { ok: false, reason: 'denied' }; }
    const scan = () => {
      L.ports = [];
      L.access.inputs.forEach(inp => { L.ports.push({ name: escapeHTML(inp.name || ''), state: inp.state, fm1: /fm-?1|m-?vave/i.test(inp.name || '') });
        inp.onmidimessage = (m) => handle(m.data, inp.name); });
      L.onChange();
    };
    const scanOut = () => { L.outs = []; L.access.outputs.forEach(o => L.outs.push({ name: escapeHTML(o.name || ''), state: o.state, fm1: /fm-?1|m-?vave/i.test(o.name || ''), port: o })); L.onChange(); };
    const prev = scan; L.access.onstatechange = () => { prev(); scanOut(); }; scan(); scanOut();
    return { ok: true, ports: L.ports };
  }
  /* ---- output (web player -> FM-1 / any MIDI port). Whether the FM-1's firmware ACTS on it is firmware-specific (docs/FM1_MIDI_TWOWAY_BLE.md). ---- */
  function bytesFor(kind, ch, a, b) { const c = (ch - 1) & 15; return kind === 'on' ? [0x90 | c, a & 127, b & 127] : kind === 'off' ? [0x80 | c, a & 127, 0] : kind === 'cc' ? [0xb0 | c, a & 127, b & 127] : [0xc0 | c, a & 127]; }
  function send(bytes, onlyFm1) {
    /* Safe default: never broadcast to unrelated MIDI instruments. Pass false explicitly only when broadcast is intended. */
    const fm1Only = onlyFm1 !== false;
    let n = 0; (L.outs || []).forEach(o => { if (o.state === 'disconnected' || (fm1Only && (!o.fm1 || n > 0))) return; try { o.port.send(bytes); n++; } catch (e) { L.log.push(escapeHTML('SEND ERR ' + e.message)); } });
    L.log.push(escapeHTML('OUT ' + bytes.map(x => x.toString(16).padStart(2, '0')).join(' ') + ' -> ' + n + ' port(en)')); if (L.log.length > 14) L.log.shift(); L.onChange(); return n;
  }
  const noteOn = (ch, note, vel, onlyFm1) => send(bytesFor('on', ch, note, vel == null ? 100 : vel), onlyFm1 !== false), noteOff = (ch, note, onlyFm1) => send(bytesFor('off', ch, note), onlyFm1 !== false), cc = (ch, num, val, onlyFm1) => send(bytesFor('cc', ch, num, val), onlyFm1 !== false);
  function learn(target) { L.learnTarget = target == null ? null : canonicalTarget(target); L.onChange(); return target == null || !!L.learnTarget; }
  function clearLearned() { L.cfg.learned = []; save(); L.onChange(); }
  const allNotesOff = (ch) => cc(ch == null ? 1 : ch, 123, 0);
  return { decode, handle, connect, state: L, save, BUTTONS, ENC_NAMES, DEFAULT_CFG, validEncoderOrder, learn, learnFrom, addLearned, clearLearned, send, noteOn, noteOff, cc, allNotesOff, bytesFor, escapeHTML };
})();
if (typeof module !== 'undefined' && module.exports) module.exports = FM1LINK;
