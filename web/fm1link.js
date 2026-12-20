/* FM1LINK: connects a REAL FM-1 (USB-C or Bluetooth MIDI) to this web player as a MIDI device.
 *
 * Default profile is stock MIDI. The optional RemoteFM1 (Quixotic7/RemoteFM1) as summarised in docs/REFERENCES.md. NOT yet verified on hardware:
 *   keys     channel 16  note-on/off 53+k (k = 0..26, F3..G5)
 *   buttons  channel 15  note-on b = 0 OCT-, 1 OCT+, 2 FX, 3 SEL, 4 ENV, 5 LFO, 6 EDIT, 7 GLO, 8 HOME, 9 SAVE, 10 ARP, 11 SEQ, 12 PLAY, 13 REC
 *   encoders CC 16+e (e = 0..6) on ch 15, RELATIVE: value 64+d (RemoteFM1 proto/rfm1.h + docs/PROTOCOL.md s.4). The order SELECT, ALGORITHM,
 *            PRESETS, KNOB1-4 follows RemoteFM1's role order (docs/BUTTON-LABELS.md); the matrix index itself is unverified on hardware.
 *            Modes: 'rel64' (default), 'abs', 'rel' (two's complement, legacy).
 *   MASTER   CC7 (MSB) / CC39 (LSB)
 * Output (send, noteOn, cc) and MIDI learn exist; LED/screen SysEx (RemoteFM1 LEDS 0x11 / TILES 0x12) is NOT implemented (see docs/FM1_MIDI_TWOWAY_BLE.md).
 * The RemoteFM1 panel map is opt-in only; stock V16 panel events must be learned from observed MIDI.
 * Browser support depends on runtime Web MIDI availability; iOS Safari does not expose Web MIDI. */
'use strict';
const FM1LINK = (() => {
  const STATE_SYNC = typeof M55STATESYNC !== 'undefined' ? M55STATESYNC :
    (typeof require === 'function' ? require('./m55-state-sync.js') : null);
  const BUTTONS = ['OCT-', 'OCT+', 'FX', 'SEL', 'ENV', 'LFO', 'EDIT', 'GLO', 'HOME', 'SAVE', 'ARP', 'SEQ', 'PLAY', 'REC'];
  const DEFAULT_CFG = { profile: 'stock', encoders: ['select', 'algorithm', 'presets', 'k1', 'k2', 'k3', 'k4'], mode: 'rel64', learnMode: 'abs', keyBase: 53, noteChannel: 1, keyLedMirror: false, keyLedChannel: 1 };
  const L = { cfg: Object.assign({}, DEFAULT_CFG), last: {}, log: [], ports: [], onEvent: () => {}, onChange: () => {}, access: null, capability: null, lastError: null, master: [0, 0], outs: [], learnTarget: null, boundInput: null, boundHandler: null, onDisconnect: () => {}, onOutputDisconnect: () => {}, onOutputReconnect: () => {}, onStateSync: () => {}, syncAssembler: null, ackAssembler: null, stateSync: { generation: null, state: null, status: 'idle', inputId: '', outputId: '' } };
  try { const s = localStorage.getItem('m55.fm1link'); if (s) Object.assign(L.cfg, JSON.parse(s)); } catch (e) { /* ignore */ }
  const save = () => { try { localStorage.setItem('m55.fm1link', JSON.stringify(L.cfg)); } catch (e) { /* ignore */ } };

  /* MIDI learn (for firmware whose controller messages are unknown, e.g. stock FM-1 v16): cfg.learned = [{ src:'cc'|'note', ch:1..16, num:0..127, name, mode:'abs'|'rel64'|'rel' }].
     name = an encoder name (select, algorithm, presets, k1..k4) or a button name (BUTTONS). A learned entry wins over the built-in RemoteFM1 map. */
  const ENC_NAMES = ['select', 'algorithm', 'presets', 'k1', 'k2', 'k3', 'k4'];
  const escapeHTML = (v) => String(v == null ? '' : v).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;').replace(/\"/g, '&quot;').replace(/'/g, '&#39;');
  const canonicalTarget = (v) => { const s = String(v == null ? '' : v).trim().toLowerCase(); return ENC_NAMES.find(x => x === s) || BUTTONS.find(x => x.toLowerCase() === s) || null; };
  const validEncoderOrder = (order) => Array.isArray(order) && order.length === 7 && new Set(order).size === 7 && order.every(x => ENC_NAMES.includes(x));
  // Treat persisted browser config as untrusted input before it reaches the monitor or decoder.
  if (!['stock', 'remotefm1'].includes(L.cfg.profile)) L.cfg.profile = DEFAULT_CFG.profile;
  if (typeof L.cfg.keyLedMirror !== 'boolean') L.cfg.keyLedMirror = DEFAULT_CFG.keyLedMirror;
  if (!Number.isInteger(L.cfg.keyLedChannel) || L.cfg.keyLedChannel < 1 || L.cfg.keyLedChannel > 16) L.cfg.keyLedChannel = DEFAULT_CFG.keyLedChannel;
  if (!['abs', 'rel', 'rel64'].includes(L.cfg.mode)) L.cfg.mode = DEFAULT_CFG.mode;
  if (!['abs', 'rel', 'rel64'].includes(L.cfg.learnMode)) L.cfg.learnMode = DEFAULT_CFG.learnMode;
  if (!validEncoderOrder(L.cfg.encoders)) L.cfg.encoders = DEFAULT_CFG.encoders.slice();
  if (L.cfg.keyBase !== 53) L.cfg.keyBase = DEFAULT_CFG.keyBase;
  if (!Number.isInteger(L.cfg.noteChannel) || L.cfg.noteChannel < 1 || L.cfg.noteChannel > 16) L.cfg.noteChannel = DEFAULT_CFG.noteChannel;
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
    if (isEnc && cmd === 0xb0) return { src: 'cc', ch, num: d[1], name: target, mode: L.cfg.profile === 'remotefm1' ? L.cfg.mode : L.cfg.learnMode };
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
    if (cmd === 0x90 || cmd === 0x80) {
      const on = cmd === 0x90 && b > 0;
      if (remote && ch === 16) { const k = a - cfg.keyBase; return (k >= 0 && k <= 26) ? { type: 'key', on, note: a, vel: b || 100, k } : { type: 'unknown', why: 'key out of 0..26' }; }
      if (remote && ch === 15) return (a < BUTTONS.length) ? { type: 'btn', name: BUTTONS[a], on } : { type: 'unknown', why: 'button id' };
      return { type: 'note', on, note: a, vel: b || 100, ch };
    }
    if (cmd === 0xb0) {
      if (remote && (ch === 15 || ch === 16 || ch === 1) && a >= 16 && a <= 22) {
        const e = a - 16, name = cfg.encoders[e]; let delta;
        if (cfg.mode === 'rel64') delta = b - 64;
        else if (cfg.mode === 'rel') delta = b < 64 ? b : b - 128;
        else { const prev = state['e' + e]; delta = prev == null ? 0 : b - prev; state['e' + e] = b; }
        return { type: 'enc', e, name, delta, raw: b, mode: cfg.mode };
      }
      if (remote && (a === 7 || a === 39)) {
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
    if (STATE_SYNC && L.cfg.profile === 'remotefm1' && L.syncAssembler && d && d.length >= 3) {
      const status = d[0], command = status & 0xF0, channel = (status & 15) + 1;
      const ccNumber = d[1], value = d[2];
      if (command === 0xB0 && channel === 15 && ((ccNumber >= 55 && ccNumber <= 58) || (ccNumber >= 40 && ccNumber <= 54 && L.syncAssembler.startedAt !== null))) {
        const message = { status, cc: ccNumber, value };
        const snapshot = L.syncAssembler.push(message, Date.now());
        const ack = L.ackAssembler ? L.ackAssembler.push(message) : { status: 'ignored' };
        let ev = null;
        if (snapshot.status === 'accepted' || snapshot.status === 'duplicate') {
          L.stateSync = Object.assign({}, L.stateSync, {
            generation: snapshot.generation, state: snapshot.state, status: 'synced',
            inputId: L.cfg.inputId || '', outputId: L.cfg.outputId || ''
          });
          ev = { type: 'state-sync', generation: snapshot.generation, state: snapshot.state, duplicate: snapshot.status === 'duplicate' };
          L.log.push('STATE ' + snapshot.status.toUpperCase() + ' gen=' + snapshot.generation);
          L.onStateSync(ev);
        } else if (snapshot.status === 'stale') {
          ev = { type: 'state-stale', generation: snapshot.generation };
          L.log.push('STATE STALE gen=' + snapshot.generation);
        }
        if (ack.status === 'acknowledged') {
          const known = L.stateSync.generation;
          if (L.stateSync.status === 'sending' && ack.generation === known) {
            L.stateSync = Object.assign({}, L.stateSync, { status: 'acknowledged' });
            ev = { type: 'state-ack', generation: ack.generation };
            L.log.push('STATE ACK gen=' + ack.generation);
            L.onStateSync(ev);
          } else if (known == null || STATE_SYNC.isNewerGeneration(ack.generation, known)) {
            L.stateSync = Object.assign({}, L.stateSync, { generation: ack.generation, status: 'remote-change' });
            ev = { type: 'state-generation', generation: ack.generation };
            L.log.push('STATE CHANGED gen=' + ack.generation);
            requestState();
          }
        }
        if (L.log.length > 14) L.log.shift();
        L.onChange();
        if (ev) L.onEvent(ev, d);
        return ev;
      }
    }
    if (L.learnTarget) { const m = learnFrom(d, L.learnTarget); if (m) { addLearned(L.cfg, m); L.log.push('LEARN ' + m.name + ' <= ' + m.src + ' ch' + m.ch + ' #' + m.num); L.learnTarget = null; save(); L.onChange(); return null; } }
    const ev = decode(d);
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
    L.syncAssembler = null; L.ackAssembler = null;
    L.stateSync = Object.assign({}, L.stateSync, { generation: null, state: null, status: 'disconnected', inputId: '', outputId: '' });
    if (hadInput) L.onDisconnect();
  }
  function refreshPorts() {
    if (!L.access) return;
    const previousSelectedOut = (L.outs || []).find(o => o.id === String(L.cfg.outputId || ''));
    const wasOutputConnected = !!previousSelectedOut && previousSelectedOut.state !== 'disconnected';
    const inputs = []; L.access.inputs.forEach(inp => inputs.push(inp));
    const outputs = []; L.access.outputs.forEach(out => outputs.push(out));
    L.ports = inputs.map(inp => ({ id: portId(inp), name: String(inp.name || ''), state: inp.state, fm1: isFm1(inp), hint: portHint(inp) }));
    L.outs = outputs.map(out => ({ id: portId(out), name: String(out.name || ''), state: out.state, fm1: isFm1(out), hint: portHint(out), port: out }));
    const validInput = L.ports.some(p => p.id === String(L.cfg.inputId || '') && p.state !== 'disconnected');
    const validOutput = L.outs.some(p => p.id === String(L.cfg.outputId || '') && p.state !== 'disconnected');
    if (!validInput && !L.cfg.inputId) L.cfg.inputId = chooseDefaultPort(L.ports);
    if (!validOutput && !L.cfg.outputId) L.cfg.outputId = chooseDefaultPort(L.outs);
    const selected = inputs.find(inp => portId(inp) === String(L.cfg.inputId || '') && inp.state !== 'disconnected') || null;
    if (L.boundInput !== selected) detachInput();
    if (selected && !L.boundInput) {
      L.boundHandler = (m) => handle(m.data, selected.name);
      selected.onmidimessage = L.boundHandler; L.boundInput = selected;
      if (L.cfg.profile === 'remotefm1') requestState();
    }
    const selectedOut = (L.outs || []).find(o => o.id === String(L.cfg.outputId || '') && o.state !== 'disconnected');
    if (wasOutputConnected && !selectedOut) {
      L.onOutputDisconnect();
      if (L.cfg.profile === 'remotefm1') L.stateSync = Object.assign({}, L.stateSync, { generation: null, state: null, status: 'waiting-output' });
    }
    if (!wasOutputConnected && selectedOut) {
      L.onOutputReconnect();
      if (L.cfg.profile === 'remotefm1') requestState();
    }
    save();
    L.onChange();
  }
  function selectInput(id) {
    id = id == null ? '' : String(id);
    if (id && !L.ports.some(p => p.id === id && p.state !== 'disconnected')) return false;
    L.cfg.inputId = id || ''; save(); refreshPorts(); return true;
  }
  function selectOutput(id) {
    id = id == null ? '' : String(id);
    if (id && !L.outs.some(p => p.id === id && p.state !== 'disconnected')) return false;
    L.cfg.outputId = id || ''; save(); L.onChange();
    if (L.cfg.profile === 'remotefm1') requestState();
    return true;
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
        return { ok: false, reason, detail: L.lastError.message, errorName: name, platform: env.platform, secureContext: env.secureContext, hasWebMidi: env.hasWebMidi, policyAllowed: env.policyAllowed };
      }
      L.access.onstatechange = () => refreshPorts();
    }
    L.lastError = null;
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
    let n = 0; targets.forEach(o => { try { o.port.send(bytes); n++; } catch (e) { L.log.push(escapeHTML('SEND ERR ' + e.message)); } });
    if (!quiet) { L.log.push(escapeHTML('OUT ' + bytes.map(x => x.toString(16).padStart(2, '0')).join(' ') + ' -> ' + n + ' port(en)')); if (L.log.length > 14) L.log.shift(); L.onChange(); } return n;
  }
  const noteOn = (ch, note, vel, onlyFm1, outputId) => send(bytesFor('on', ch, note, vel == null ? 100 : vel), !!onlyFm1, outputId);
  const noteOff = (ch, note, onlyFm1, outputId) => send(bytesFor('off', ch, note), !!onlyFm1, outputId);
  const cc = (ch, num, val, onlyFm1, outputId) => send(bytesFor('cc', ch, num, val), !!onlyFm1, outputId);
  const allNotesOff = (ch, outputId) => cc(ch == null ? 1 : ch, 123, 0, true, outputId);

  function requestState(force) {
    if (!STATE_SYNC || L.cfg.profile !== 'remotefm1') return false;
    const inputId = String(L.cfg.inputId || ''), outputId = String(L.cfg.outputId || '');
    if (!L.boundInput) {
      L.stateSync = Object.assign({}, L.stateSync, { status: 'waiting-input' });
      L.onChange();
      return false;
    }
    if (!outputId || !(L.outs || []).some(o => o.id === outputId && o.state !== 'disconnected')) {
      L.stateSync = Object.assign({}, L.stateSync, { status: 'waiting-output' });
      L.onChange();
      return false;
    }
    if (L.stateSync.inputId !== inputId || L.stateSync.outputId !== outputId)
      L.stateSync = Object.assign({}, L.stateSync, { generation: null, state: null, inputId, outputId });
    if (!force && L.stateSync.status === 'requesting' && L.stateSync.inputId === inputId && L.stateSync.outputId === outputId)
      return false;
    L.syncAssembler = new STATE_SYNC.SnapshotAssembler({ channel: 15, generation: L.stateSync.generation });
    L.ackAssembler = new STATE_SYNC.GenerationAckAssembler({ channel: 15 });
    L.stateSync = Object.assign({}, L.stateSync, { status: 'requesting', inputId, outputId });
    const sent = send(bytesFor('cc', 16, STATE_SYNC.CC_REQUEST, 1), false, outputId, true);
    if (!sent) L.stateSync = Object.assign({}, L.stateSync, { status: 'send-failed' });
    else L.log.push('STATE REQUEST -> ' + outputId);
    if (L.log.length > 14) L.log.shift();
    L.onChange();
    return !!sent;
  }

  function sendStateSnapshot(state, generation) {
    if (!STATE_SYNC || L.cfg.profile !== 'remotefm1') return false;
    const current = L.stateSync.generation;
    if (current == null || !STATE_SYNC.isNewerGeneration(generation, current)) return false;
    const values = STATE_SYNC.encodeParameters(state);
    if (L.stateSync.state) {
      const previous = STATE_SYNC.encodeParameters(L.stateSync.state);
      if (values.every((value, index) => value === previous[index])) return true;
    }
    const outputId = String(L.cfg.outputId || '');
    if (!outputId || !(L.outs || []).some(o => o.id === outputId && o.state !== 'disconnected')) return false;
    const messages = STATE_SYNC.encodeSnapshot(state, generation, 16);
    L.stateSync = Object.assign({}, L.stateSync, { generation, state: STATE_SYNC.decodeParameters(values), status: 'sending', outputId });
    let sent = 0;
    for (const message of messages)
      sent += send(bytesFor('cc', 16, message.cc, message.value), false, outputId, true);
    if (sent !== messages.length) {
      L.stateSync = Object.assign({}, L.stateSync, { status: 'send-failed' });
      L.onChange();
      return false;
    }
    L.log.push('STATE SEND gen=' + generation);
    if (L.log.length > 14) L.log.shift();
    L.onChange();
    return true;
  }

  function nextStateGeneration() {
    return STATE_SYNC && L.stateSync.generation != null ? STATE_SYNC.nextGeneration(L.stateSync.generation) : null;
  }

  function setProfile(profile) {
    L.cfg.profile = profile === 'remotefm1' ? 'remotefm1' : 'stock';
    L.last = {};
    if (L.cfg.profile === 'remotefm1') requestState();
    else {
      L.syncAssembler = null; L.ackAssembler = null;
      L.stateSync = Object.assign({}, L.stateSync, { generation: null, state: null, status: 'disabled', inputId: '', outputId: '' });
    }
    save(); L.onChange();
    return L.cfg.profile;
  }

  function sendKeyLed(index, on, channel, outputId) {
    if (L.cfg.profile !== 'stock' || !Number.isInteger(index) || index < 0 || index > 26 || !Number.isInteger(channel) || channel < 1 || channel > 16) return 0;
    return send(bytesFor(on ? 'on' : 'off', channel, index, on ? 127 : 0), true, outputId, true);
  }
  function learn(target) { L.learnTarget = target == null ? null : canonicalTarget(target); L.onChange(); return target == null || !!L.learnTarget; }
  function clearLearned() { L.cfg.learned = []; save(); L.onChange(); }
  return { decode, handle, connect, refreshPorts, selectInput, selectOutput, state: L, save, BUTTONS, ENC_NAMES, DEFAULT_CFG, validEncoderOrder, learn, learnFrom, addLearned, clearLearned, send, noteOn, noteOff, cc, allNotesOff, sendKeyLed, bytesFor, escapeHTML, platformInfo, midiEnvironment, chooseDefaultPort, requestState, sendStateSnapshot, nextStateGeneration, setProfile };
})();
if (typeof module !== 'undefined' && module.exports) module.exports = FM1LINK;
