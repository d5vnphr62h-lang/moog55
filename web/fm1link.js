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
  const L = { cfg: Object.assign({}, DEFAULT_CFG), last: {}, log: [], ports: [], onEvent: () => {}, onChange: () => {}, access: null, master: [0, 0], outs: [], outSel: null, learnTarget: null, dup: 0 };
  try { const s = localStorage.getItem('m55.fm1link'); if (s) Object.assign(L.cfg, JSON.parse(s)); } catch (e) { /* ignore */ }
  const save = () => { try { localStorage.setItem('m55.fm1link', JSON.stringify(L.cfg)); } catch (e) { /* ignore */ } };

  /* MIDI learn (for firmware whose controller messages are unknown, e.g. stock FM-1 v16): cfg.learned = [{ src:'cc'|'note', ch:1..16, num:0..127, name, mode:'abs'|'rel64'|'rel' }].
     name = an encoder name (select, algorithm, presets, k1..k4) or a button name (BUTTONS). A learned entry wins over the built-in RemoteFM1 map. */
  const ENC_NAMES = ['select', 'algorithm', 'presets', 'k1', 'k2', 'k3', 'k4'];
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
    const cmd = d[0] & 0xf0, ch = (d[0] & 15) + 1; if (!target) return null;
    const isEnc = ENC_NAMES.includes(target), isBtn = BUTTONS.includes(target);
    if (isEnc && cmd === 0xb0) return { src: 'cc', ch, num: d[1], name: target, mode: 'abs' };
    if (isBtn && cmd === 0x90 && d[2] > 0) return { src: 'note', ch, num: d[1], name: target };
    if (isBtn && cmd === 0xb0 && d[2] > 0) return { src: 'cc', ch, num: d[1], name: target, mode: 'abs' };
    return null;
  }
  function addLearned(cfg, m) { cfg.learned = (cfg.learned || []).filter(x => !(x.src === m.src && x.ch === m.ch && x.num === m.num) && x.name !== m.name).concat([m]); return cfg.learned; }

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
  /* the same physical event can arrive twice when USB and BLE are connected at once: drop an identical message from ANOTHER port within DEDUPE_MS */
  const DEDUPE_MS = 4; let lastMsg = null;
  const now = () => (typeof performance !== 'undefined' ? performance.now() : Date.now());
  function handle(d, portName, portId) {
    const key = Array.prototype.join.call(d, ','), t = now();
    if (lastMsg && lastMsg.key === key && portId != null && lastMsg.id !== portId && t - lastMsg.t < DEDUPE_MS) { L.dup = (L.dup || 0) + 1; return null; }
    lastMsg = { key, t, id: portId };
    if (L.learnTarget) { const m = learnFrom(d, L.learnTarget); if (m) { addLearned(L.cfg, m); L.log.push('LEARN ' + m.name + ' <= ' + m.src + ' ch' + m.ch + ' #' + m.num); L.learnTarget = null; save(); L.onChange(); return null; } }
    const ev = decode(d);
    L.log.push((portName ? portName.slice(0, 8) + ' ' : '') + describe(d, ev)); if (L.log.length > 14) L.log.shift();
    L.onChange(); L.onEvent(ev, d); return ev;
  }
  /* Platform facts from the user agent only (no capability is assumed): every iOS/iPadOS browser (Safari, Chrome = CriOS, Firefox = FxiOS, Edge = EdgiOS)
     runs on WebKit unless it is an EU-only alternative-engine build; none of them is known to offer Web MIDI. Android/desktop Chromium does. */
  function platformInfo(ua, touchPoints) {
    ua = ua || ''; const ios = /iPhone|iPad|iPod/.test(ua) || (/Macintosh/.test(ua) && (touchPoints || 0) > 1);
    const browser = /CriOS/.test(ua) ? 'chrome-ios' : /FxiOS/.test(ua) ? 'firefox-ios' : /EdgiOS/.test(ua) ? 'edge-ios' : ios ? 'safari-ios' : /Android/.test(ua) ? (/Firefox/.test(ua) ? 'firefox-android' : 'chrome-android') : /Edg\//.test(ua) ? 'edge' : /Chrome\//.test(ua) ? 'chrome' : /Firefox\//.test(ua) ? 'firefox' : /Safari\//.test(ua) ? 'safari' : 'other';
    return { os: ios ? 'ios' : /Android/.test(ua) ? 'android' : 'desktop', browser, webkitOnly: ios };
  }
  /* HTML-escape everything that goes into innerHTML (port names, log lines, learn targets are all untrusted text) */
  const esc = (v) => String(v == null ? '' : v).replace(/[&<>"'`]/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;', '`': '&#96;' })[c]);
  const isFm1Name = (n) => /fm-?1|m-?vave/i.test(n || '');
  function scanPorts() {
    const keep = L.outSel; L.ports = []; L.outs = [];
    L.access.inputs.forEach(inp => { L.ports.push({ id: inp.id, name: inp.name, state: inp.state, fm1: isFm1Name(inp.name) }); inp.onmidimessage = (m) => handle(m.data, inp.name, inp.id); });
    L.access.outputs.forEach(o => L.outs.push({ id: o.id, name: o.name, state: o.state, fm1: isFm1Name(o.name), port: o }));
    const live = L.outs.filter(o => o.state !== 'disconnected'), fm1 = live.filter(o => o.fm1);
    if (!(keep && L.outs.some(o => o.id === keep))) L.outSel = fm1.length === 1 ? fm1[0].id : null;   /* auto-select only when exactly one FM-1 output exists */
    L.onChange();
  }
  async function connect(nav) {
    nav = nav || (typeof navigator !== 'undefined' ? navigator : null);
    if (!nav || !nav.requestMIDIAccess) { const pi = platformInfo(nav && nav.userAgent, nav && nav.maxTouchPoints); return { ok: false, reason: pi.os === 'ios' ? 'ios' : 'nomidi', platform: pi }; }
    try { L.access = await nav.requestMIDIAccess({ sysex: false }); } catch (e) { return { ok: false, reason: 'denied', error: e && e.name }; }
    L.access.onstatechange = scanPorts; scanPorts();
    return { ok: true, ports: L.ports, outs: L.outs };
  }
  function selectOut(id) { if (id != null && !L.outs.some(o => o.id === id)) return false; L.outSel = id; L.onChange(); return true; }
  /* ---- output (web player -> FM-1 / any MIDI port). Whether the FM-1's firmware ACTS on it is firmware-specific (docs/FM1_MIDI_TWOWAY_BLE.md). ---- */
  function bytesFor(kind, ch, a, b) { const c = (ch - 1) & 15; return kind === 'on' ? [0x90 | c, a & 127, b & 127] : kind === 'off' ? [0x80 | c, a & 127, 0] : kind === 'cc' ? [0xb0 | c, a & 127, b & 127] : [0xc0 | c, a & 127]; }
  /* send(): ONLY to the selected output (or to explicit ids). Never a silent broadcast; sendAll() exists for a deliberate broadcast. Returns the number of ports written. */
  function sendTo(ids, bytes) {
    let n = 0; (L.outs || []).forEach(o => { if (!ids.includes(o.id) || o.state === 'disconnected') return; try { o.port.send(bytes); n++; } catch (e) { L.log.push('SEND ERR ' + String(e.message).slice(0, 40)); } });
    L.log.push('OUT ' + bytes.map(x => x.toString(16).padStart(2, '0')).join(' ') + ' -> ' + n + ' port(en)'); while (L.log.length > 14) L.log.shift(); L.onChange(); return n;
  }
  function send(bytes, ids) { const t = ids || (L.outSel != null ? [L.outSel] : []); if (!t.length) { L.log.push('GEEN UITGANG GEKOZEN'); while (L.log.length > 14) L.log.shift(); L.onChange(); return 0; } return sendTo(t, bytes); }
  const sendAll = (bytes) => sendTo((L.outs || []).map(o => o.id), bytes);
  const noteOn = (ch, note, vel) => send(bytesFor('on', ch, note, vel == null ? 100 : vel)), noteOff = (ch, note) => send(bytesFor('off', ch, note)), cc = (ch, num, val) => send(bytesFor('cc', ch, num, val));
  function learn(target) { if (!target) { L.learnTarget = null; L.onChange(); return true; } if (!ENC_NAMES.includes(target) && !BUTTONS.includes(target)) return false; L.learnTarget = target; L.onChange(); return true; }
  /* test note: FM-1 output only, and only the SELECTED one; returns 0 and says why in the log otherwise */
  function testNote() { const o = (L.outs || []).find(x => x.id === L.outSel); if (!o) { L.log.push('TEST: kies eerst een uitgang'); L.onChange(); return 0; } if (!o.fm1) { L.log.push('TEST: gekozen uitgang is geen FM-1 (' + o.name.slice(0, 12) + ')'); L.onChange(); return 0; } const n = noteOn(1, 60, 100); setTimeout(() => noteOff(1, 60), 300); return n; }
  function clearLearned() { L.cfg.learned = []; save(); L.onChange(); }
  return { decode, handle, connect, state: L, save, BUTTONS, ENC_NAMES, DEFAULT_CFG, learn, learnFrom, addLearned, clearLearned, send, sendAll, sendTo, selectOut, testNote, noteOn, noteOff, cc, bytesFor, platformInfo, esc, scanPorts, DEDUPE_MS };
})();
if (typeof module !== 'undefined' && module.exports) module.exports = FM1LINK;
