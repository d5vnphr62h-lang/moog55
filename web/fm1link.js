/* FM1LINK: connects a REAL FM-1 (USB-C or Bluetooth MIDI) to this web player as a MIDI device.
 *
 * Profiles are deliberately separate: STOCK MIDI (generic/V16 + MIDI Learn), M55 firmware (channel-1 musical keys and channel-15 panel),
 * and RemoteFM1 custom firmware (channel-16 musical keys and its own panel map). Source-derived M55 mapping is not yet physically verified:
 *   M55 keys: channel 1, notes 29..103 (27 keys across firmware octave shifts -2..+2); RemoteFM1 keys: channel 16, notes 53..79 (protocol reference, not M55 firmware).
 *   buttons: channel 15, note IDs 0..13 = OCT-, OCT+, FX, SEL, ENV, LFO, EDIT, GLO, HOME, SAVE, ARP, SEQ, PLAY, REC.
 *   encoders: channel 15, CC16..22, relative-64 (64 + signed detent). Firmware role-to-encoder order still needs source/platform enum and raw hardware-log confirmation.
 *   MASTER: CC7 (MSB) / CC39 (LSB).
 * Output (send, noteOn, cc) and MIDI learn exist; LED/screen SysEx (RemoteFM1 LEDS 0x11 / TILES 0x12) is NOT implemented (see docs/FM1_MIDI_TWOWAY_BLE.md).
 * The RemoteFM1 panel map is opt-in only; stock V16 panel events must be learned from observed MIDI.
 * Browser support depends on runtime Web MIDI availability; iOS Safari does not expose Web MIDI. */
'use strict';
const FM1LINK = (() => {
  const BUTTONS = ['OCT-', 'OCT+', 'FX', 'SEL', 'ENV', 'LFO', 'EDIT', 'GLO', 'HOME', 'SAVE', 'ARP', 'SEQ', 'PLAY', 'REC'];
  const DEFAULT_CFG = { inputChosen: false, profile: 'stock', encoders: ['select', 'algorithm', 'presets', 'k1', 'k2', 'k3', 'k4'], mode: 'rel64', learnMode: 'abs', keyBase: 53, noteChannel: 1, keyLedMirror: false, keyLedChannel: 1 };
  const L = { rxCount: 0, txCount: 0, events: [], droppedEvents: 0, cfg: Object.assign({}, DEFAULT_CFG), last: {}, log: [], ports: [], onEvent: () => {}, onChange: () => {}, access: null, capability: null, lastError: null, panelProfileHinted: false, master: [0, 0], outs: [], learnTarget: null, boundInput: null, boundHandler: null, onDisconnect: () => {}, onOutputDisconnect: () => {}, onOutputReconnect: () => {} };
  L.logEvent = (category, detail) => { const entry = { at: new Date().toISOString(), category: String(category || 'APP'), detail: String(detail == null ? '' : detail) }; L.events.push(entry); if (L.events.length > 500) { L.events.shift(); L.droppedEvents++; } return entry; };
  L.clearEventLog = () => { L.events.length = 0; L.droppedEvents = 0; };
  try {
    const s = localStorage.getItem('m55.fm1link');
    if (s) {
      const saved = JSON.parse(s);
      if (saved && typeof saved === 'object' && !Array.isArray(saved)) {
        Object.assign(L.cfg, saved);
        // Older builds represented an explicit "none" selection as inputId: ''.
        if (!Object.prototype.hasOwnProperty.call(saved, 'inputChosen') && Object.prototype.hasOwnProperty.call(saved, 'inputId') && saved.inputId === '') L.cfg.inputChosen = true;
      }
    }
  } catch (e) { /* ignore */ }
  const save = () => { try { localStorage.setItem('m55.fm1link', JSON.stringify(L.cfg)); } catch (e) { /* ignore */ } };

  /* MIDI learn (for firmware whose controller messages are unknown, e.g. stock FM-1 v16): cfg.learned = [{ src:'cc'|'note', ch:1..16, num:0..127, name, mode:'abs'|'rel64'|'rel' }].
     name = an encoder name (select, algorithm, presets, k1..k4) or a button name (BUTTONS). A learned entry wins over the built-in RemoteFM1 map. */
  const ENC_NAMES = ['select', 'algorithm', 'presets', 'k1', 'k2', 'k3', 'k4'];
  const escapeHTML = (v) => String(v == null ? '' : v).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;').replace(/\"/g, '&quot;').replace(/'/g, '&#39;');
  const canonicalTarget = (v) => { const s = String(v == null ? '' : v).trim().toLowerCase(); return ENC_NAMES.find(x => x === s) || BUTTONS.find(x => x.toLowerCase() === s) || null; };
  const validEncoderOrder = (order) => Array.isArray(order) && order.length === 7 && new Set(order).size === 7 && order.every(x => ENC_NAMES.includes(x));
  // Treat persisted browser config as untrusted input before it reaches the monitor or decoder.
  if (!['stock', 'm55', 'remotefm1'].includes(L.cfg.profile)) L.cfg.profile = DEFAULT_CFG.profile;
  if (typeof L.cfg.keyLedMirror !== 'boolean') L.cfg.keyLedMirror = DEFAULT_CFG.keyLedMirror;
  if (!Number.isInteger(L.cfg.keyLedChannel) || L.cfg.keyLedChannel < 1 || L.cfg.keyLedChannel > 16) L.cfg.keyLedChannel = DEFAULT_CFG.keyLedChannel;
  if (!['abs', 'rel', 'rel64'].includes(L.cfg.mode)) L.cfg.mode = DEFAULT_CFG.mode;
  if (!['abs', 'rel', 'rel64'].includes(L.cfg.learnMode)) L.cfg.learnMode = DEFAULT_CFG.learnMode;
  if (!validEncoderOrder(L.cfg.encoders)) L.cfg.encoders = DEFAULT_CFG.encoders.slice();
  if (L.cfg.keyBase !== 53) L.cfg.keyBase = DEFAULT_CFG.keyBase;
  if (!Number.isInteger(L.cfg.noteChannel) || L.cfg.noteChannel < 1 || L.cfg.noteChannel > 16) L.cfg.noteChannel = DEFAULT_CFG.noteChannel;
  if (typeof L.cfg.inputChosen !== 'boolean') L.cfg.inputChosen = DEFAULT_CFG.inputChosen;
  if (typeof L.cfg.inputId !== 'string') L.cfg.inputId = '';
  if (typeof L.cfg.outputId !== 'string') L.cfg.outputId = '';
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
    if (isEnc && cmd === 0xb0) return { src: 'cc', ch, num: d[1], name: target, mode: L.cfg.profile !== 'stock' ? L.cfg.mode : L.cfg.learnMode };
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
    const remote = cfg.profile === 'remotefm1';
    const m55 = cfg.profile === 'm55';
    const panelMap = remote || m55;
    if (cmd === 0x90 || cmd === 0x80) {
      const on = cmd === 0x90 && b > 0;
      const keyChannel = remote ? 16 : 1;
      if (remote && ch === keyChannel) { const k = a - cfg.keyBase; return (k >= 0 && k <= 26) ? { type: 'key', on, note: a, vel: b || 100, k } : { type: 'unknown', why: 'key out of 0..26' }; }
      /* M55 firmware applies its saved octave_shift (-2..+2) before MIDI OUT.
       * Decode the full possible physical-key pitch window; the UI must play these notes verbatim. */
      if (m55 && ch === 1 && a >= cfg.keyBase - 24 && a <= cfg.keyBase + 26 + 24) return { type: 'key', on, note: a, vel: b || 100 };
      if (panelMap && ch === 15) return (a < BUTTONS.length) ? { type: 'btn', name: BUTTONS[a], on } : { type: 'unknown', why: 'button id' };
      return { type: 'note', on, note: a, vel: b || 100, ch };
    }
    if (cmd === 0xb0) {
      if (panelMap && (ch === 15 || (remote && (ch === 16 || ch === 1))) && a >= 16 && a <= 22) {
        const e = a - 16, name = cfg.encoders[e]; let delta;
        if (cfg.mode === 'rel64') delta = b - 64;
        else if (cfg.mode === 'rel') delta = b < 64 ? b : b - 128;
        else { const prev = state['e' + e]; delta = prev == null ? 0 : b - prev; state['e' + e] = b; }
        return { type: 'enc', e, name, delta, raw: b, mode: cfg.mode };
      }
      if (panelMap && (a === 7 || a === 39)) {
        if (a === 7) state.m = [b, state.m ? state.m[1] : 0];
        else state.m = [state.m ? state.m[0] : 0, b];
        return { type: 'master', value: (state.m[0] * 128 + state.m[1]) / 16383 };
      }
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
    L.rxCount++;
    const rawBytes = Array.from(d).map(x => x.toString(16).padStart(2, '0')).join(' ');
    if (L.learnTarget) { const m = learnFrom(d, L.learnTarget); if (m) { addLearned(L.cfg, m); L.logEvent('IN', (portName || 'MIDI IN') + ' · ' + rawBytes + ' · LEARN ' + m.name); L.log.push('LEARN ' + m.name + ' <= ' + m.src + ' ch' + m.ch + ' #' + m.num); L.learnTarget = null; save(); L.onChange(); return null; } }
    const status = Number(d && d[0]) || 0, command = status & 0xf0, channel = (status & 15) + 1, number = Number(d && d[1]) || 0;
    if (!L.panelProfileHinted && L.cfg.profile === 'stock' && channel === 15 && ((command === 0x90 && number < BUTTONS.length) || (command === 0xb0 && number >= 16 && number <= 22))) {
      L.panelProfileHinted = true;
      L.logEvent('LINK', 'Panel-MIDI op kanaal 15 gedetecteerd. Kies M55 FIRMWARE voor M55 custom firmware, REMOTE FM1 voor RemoteFM1 custom firmware, of laat STOCK MIDI staan voor stock V16.');
    }
    const ev = decode(d);
    L.logEvent('IN', (portName || 'MIDI IN') + ' · ' + describe(d, ev));
    L.log.push(escapeHTML((portName ? String(portName).slice(0, 8) + ' ' : '') + describe(d, ev))); if (L.log.length > 14) L.log.shift();
    L.onChange(); L.onEvent(ev, d); return ev;
  }
  function portId(port) { return String(port && port.id || ''); }
  function isFm1(port) { return /fm-?1|m-?vave/i.test(port && port.name || ''); }
  function portHint(port) {
    const n = String(port && port.name || '');
    return /bluetooth|ble/i.test(n) ? 'BLE?' : /usb/i.test(n) ? 'USB?' : 'MIDI';
  }
  /* Platform/browser-family hints only. Runtime capabilities and secure-context checks are authoritative. */
  function platformInfo(ua, touchPoints) {
    ua = String(ua || '');
    const ios = /iPhone|iPad|iPod/.test(ua) || (/Macintosh/.test(ua) && (touchPoints || 0) > 1);
    const android = /Android/.test(ua);
    const browser = /CriOS/.test(ua) ? 'chrome-ios' : /FxiOS/.test(ua) ? 'firefox-ios' : /EdgiOS/.test(ua) ? 'edge-ios' : ios ? (/Safari\//.test(ua) ? 'safari-ios' : 'ios-other') : android ? (/Firefox/.test(ua) ? 'firefox-android' : /EdgA?\//.test(ua) ? 'edge-android' : 'chrome-android') : /Edg\//.test(ua) ? 'edge' : /Chrome\//.test(ua) ? 'chrome' : /Firefox\//.test(ua) ? 'firefox' : /Safari\//.test(ua) ? 'safari' : 'other';
    return { os: ios ? 'ios' : android ? 'android' : 'desktop', browser, engine: 'unknown' };
  }
  function midiEnvironment(nav, secureContextOverride, policyOverride) {
    nav = nav || {};
    const platform = platformInfo(nav.userAgent, nav.maxTouchPoints);
    const secureContext = secureContextOverride === undefined ? nav.isSecureContext === true : secureContextOverride === true;
    const hasWebMidi = typeof nav.requestMIDIAccess === 'function';
    let policyAllowed = null;
    const policy = policyOverride || nav.permissionsPolicy || nav.featurePolicy;
    if (policy && typeof policy.allowsFeature === 'function') {
      try { policyAllowed = !!policy.allowsFeature('midi'); } catch (e) { policyAllowed = null; }
    }
    const reason = !secureContext ? 'insecure' : policyAllowed === false ? 'policy' : !hasWebMidi ? (platform.os === 'ios' ? 'ios' : 'nomidi') : null;
    return { platform, secureContext, hasWebMidi, policyAllowed, reason };
  }
  function chooseDefaultPort(ports) {
    const connected = ports.filter(p => p.state !== 'disconnected');
    const fm1 = connected.filter(p => p.fm1);
    if (fm1.length === 1) return fm1[0].id;
    return connected.length === 1 ? connected[0].id : '';
  }
  function detachInput() {
    const hadInput = !!L.boundInput;
    if (L.boundInput && L.boundInput.onmidimessage === L.boundHandler) L.boundInput.onmidimessage = null;
    L.boundInput = null; L.boundHandler = null;
    if (hadInput) L.onDisconnect();
  }
  function refreshPorts() {
    if (!L.access) return;
    const previousSelectedOut = (L.outs || []).find(o => o.id === String(L.cfg.outputId || ''));
    const wasOutputConnected = !!previousSelectedOut && previousSelectedOut.state !== 'disconnected';
    const before = new Map([...(L.ports || []), ...(L.outs || [])].map(p => [p.id, p.state]));
    const inputs = []; L.access.inputs.forEach(inp => inputs.push(inp));
    const outputs = []; L.access.outputs.forEach(out => outputs.push(out));
    L.ports = inputs.map(inp => ({ id: portId(inp), name: String(inp.name || ''), state: inp.state, fm1: isFm1(inp), hint: portHint(inp) }));
    L.outs = outputs.map(out => ({ id: portId(out), name: String(out.name || ''), state: out.state, fm1: isFm1(out), hint: portHint(out), port: out }));
    const validInput = L.ports.some(p => p.id === String(L.cfg.inputId || '') && p.state !== 'disconnected');
    const validOutput = L.outs.some(p => p.id === String(L.cfg.outputId || '') && p.state !== 'disconnected');
    if (!validInput && !L.cfg.inputId && !L.cfg.inputChosen) {
      const chosen = chooseDefaultPort(L.ports);
      if (chosen) { L.cfg.inputId = chosen; L.cfg.inputChosen = true; save(); }
    }
    if (!validOutput && !L.cfg.outputId) L.cfg.outputId = chooseDefaultPort(L.outs);
    const currentIds = new Set([...L.ports, ...L.outs].map(p => p.id));
    for (const p of [...L.ports, ...L.outs]) { const prior = before.get(p.id); if (prior !== p.state) L.logEvent('LINK', (prior ? 'STATUS ' + prior + ' → ' : 'AANGEKOPPELD ') + p.hint + ' ' + (p.name || p.id) + ' · ' + p.state); }
    for (const [id, prior] of before) if (!currentIds.has(id)) L.logEvent('LINK', 'VERBINDING VERLOREN · ' + id + ' · was ' + prior);
    const selected = inputs.find(inp => portId(inp) === String(L.cfg.inputId || '') && inp.state !== 'disconnected') || null;
    if (L.boundInput !== selected) detachInput();
    if (selected && !L.boundInput) {
      L.boundHandler = (m) => handle(m.data, selected.name);
      selected.onmidimessage = L.boundHandler; L.boundInput = selected;
    }
    const selectedOut = (L.outs || []).find(o => o.id === String(L.cfg.outputId || '') && o.state !== 'disconnected');
    if (wasOutputConnected && !selectedOut) L.onOutputDisconnect();
    if (!wasOutputConnected && selectedOut) L.onOutputReconnect();
    save();
    L.onChange();
  }
  function selectInput(id) {
    id = id == null ? '' : String(id);
    if (id && !L.ports.some(p => p.id === id && p.state !== 'disconnected')) return false;
    L.cfg.inputId = id || ''; L.cfg.inputChosen = true; save(); refreshPorts(); return true;
  }
  function selectOutput(id) {
    id = id == null ? '' : String(id);
    if (id && !L.outs.some(p => p.id === id && p.state !== 'disconnected')) return false;
    L.cfg.outputId = id || ''; save(); L.onChange(); return true;
  }
  async function connect() {
    const secureContext = typeof window === 'undefined' ? true : window.isSecureContext === true;
    const policy = typeof document === 'undefined' ? null : document.permissionsPolicy || document.featurePolicy;
    const env = midiEnvironment(navigator, secureContext, policy);
    L.capability = env;
    if (env.reason) return { ok: false, reason: env.reason, platform: env.platform, secureContext: env.secureContext, hasWebMidi: env.hasWebMidi, policyAllowed: env.policyAllowed };
    if (!L.access) {
      try {
        L.access = await navigator.requestMIDIAccess({ sysex: false });
      } catch (e) {
        const name = String(e && e.name || '');
        const reason = name === 'NotAllowedError' || name === 'SecurityError' ? 'denied' : name === 'NotSupportedError' ? 'unsupported' : name === 'InvalidStateError' ? 'busy' : 'error';
        L.lastError = { name, message: String(e && e.message || 'MIDI access failed') };
        L.logEvent('ERROR', 'MIDI toegang mislukt · ' + name + ' · ' + L.lastError.message);
        return { ok: false, reason, detail: L.lastError.message, errorName: name, platform: env.platform, secureContext: env.secureContext, hasWebMidi: env.hasWebMidi, policyAllowed: env.policyAllowed };
      }
      L.access.onstatechange = () => refreshPorts();
    }
    L.lastError = null;
    L.logEvent('LINK', 'Web MIDI-toegang actief; poorten worden gescand');
    refreshPorts();
    return { ok: true, platform: env.platform, secureContext: env.secureContext, ports: L.ports, outputs: L.outs };
  }
  /* ---- output: a selected FM-1 port for device-directed notes, or explicit broadcast. ---- */
  function bytesFor(kind, ch, a, b) { const c = (ch - 1) & 15; return kind === 'on' ? [0x90 | c, a & 127, b & 127] : kind === 'off' ? [0x80 | c, a & 127, 0] : kind === 'cc' ? [0xb0 | c, a & 127, b & 127] : [0xc0 | c, a & 127]; }
  function send(bytes, onlyFm1, outputIdOverride, quiet) {
    const selectedId = String(outputIdOverride || L.cfg.outputId || '');
    const targets = onlyFm1 === 'all'
      ? (L.outs || []).filter(o => o.state !== 'disconnected')
      : (L.outs || []).filter(o => o.id === selectedId && o.state !== 'disconnected' && (!onlyFm1 || o.fm1));
    let n = 0; targets.forEach(o => { try { o.port.send(bytes); n++; L.logEvent('OUT', (o.name || o.id) + ' · ' + bytes.map(x => x.toString(16).padStart(2, '0')).join(' ')); } catch (e) { L.log.push(escapeHTML('SEND ERR ' + e.message)); L.logEvent('ERROR', 'MIDI OUT ' + (o.name || o.id) + ' · ' + String(e && e.message || e)); } });
    L.txCount += n;
    if (!quiet) { if (!n) L.logEvent('ERROR', 'MIDI OUT niet verzonden · geen bereikbare uitgang · ' + bytes.map(x => x.toString(16).padStart(2, '0')).join(' ')); L.log.push(escapeHTML('OUT ' + bytes.map(x => x.toString(16).padStart(2, '0')).join(' ') + ' -> ' + n + ' port(en)')); if (L.log.length > 14) L.log.shift(); }
    if (n || !quiet) L.onChange();
    return n;
  }
  const noteOn = (ch, note, vel, onlyFm1, outputId) => send(bytesFor('on', ch, note, vel == null ? 100 : vel), !!onlyFm1, outputId);
  const noteOff = (ch, note, onlyFm1, outputId) => send(bytesFor('off', ch, note), !!onlyFm1, outputId);
  const cc = (ch, num, val, onlyFm1, outputId) => send(bytesFor('cc', ch, num, val), !!onlyFm1, outputId);
  const allNotesOff = (ch, outputId) => cc(ch == null ? 1 : ch, 123, 0, true, outputId);
  function sendKeyLed(index, on, channel, outputId) {
    if (L.cfg.profile !== 'stock' || !Number.isInteger(index) || index < 0 || index > 26 || !Number.isInteger(channel) || channel < 1 || channel > 16) return 0;
    return send(bytesFor(on ? 'on' : 'off', channel, index, on ? 127 : 0), true, outputId, true);
  }
  function learn(target) { L.learnTarget = target == null ? null : canonicalTarget(target); L.onChange(); return target == null || !!L.learnTarget; }
  function clearLearned() { L.cfg.learned = []; save(); L.onChange(); }
  return { decode, handle, connect, refreshPorts, selectInput, selectOutput, state: L, save, BUTTONS, ENC_NAMES, DEFAULT_CFG, validEncoderOrder, learn, learnFrom, addLearned, clearLearned, send, noteOn, noteOff, cc, allNotesOff, sendKeyLed, bytesFor, escapeHTML, platformInfo, midiEnvironment, chooseDefaultPort };
})();
if (typeof module !== 'undefined' && module.exports) module.exports = FM1LINK;
