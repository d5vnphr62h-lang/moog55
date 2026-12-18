/* M55 Pocket diagnostics — iOS-safe passive observer.
 * Never requests MIDI permission, replaces MIDI handlers, wraps AudioContext, or changes signal flow.
 * iOS may suspend JavaScript in the background; lifecycle transitions are logged on resume.
 */
(() => {
  'use strict';
  if (window.__M55_DIAG__) return;
  const MAX_EVENTS = 250;
  const state = {
    startedAt: new Date().toISOString(), t0: performance.now(), panelOpen: false, events: [],
    counts: { total: 0, errors: 0, midiIn: 0, midiOut: 0, audio: 0, lifecycle: 0 },
    caps: {}, midi: { api: false, state: 'not-inspected', inputs: [], outputs: [], sysex: false },
    audio: { contexts: [], lastState: null, sampleRate: null, workletNode: false }, hooksAttached: [], lastSnapshot: null,
  };
  const nowMs = () => Math.round((performance.now() - state.t0) * 10) / 10;
  const isoNow = () => new Date().toISOString();
  const safe = (v) => { try { const s = typeof v === 'string' ? v : JSON.stringify(v); return s && s.length > 240 ? s.slice(0, 240) + '…' : String(s); } catch (_) { return String(v); } };
  const bytesHex = (v) => Array.from(v || []).map(b => Number(b).toString(16).padStart(2, '0')).join(' ');
  function pushEvent(cat, name, data = {}) {
    state.counts.total++;
    if (cat === 'error') state.counts.errors++;
    else if (cat === 'midi-in') state.counts.midiIn++;
    else if (cat === 'midi-out') state.counts.midiOut++;
    else if (cat === 'audio') state.counts.audio++;
    else if (cat === 'lifecycle') state.counts.lifecycle++;
    state.events.push({ t: nowMs(), ts: isoNow(), cat, name, data });
    if (state.events.length > MAX_EVENTS) state.events.shift();
    renderPanel();
  }
  function detectCapabilities() {
    const nav = window.navigator || {}, ua = nav.userAgent || '';
    const isIOS = /iPhone|iPad|iPod/i.test(ua) || (nav.platform === 'MacIntel' && Number(nav.maxTouchPoints) > 1);
    state.caps = {
      url: window.location ? window.location.href : '', userAgent: ua, platform: nav.platform || null,
      maxTouchPoints: nav.maxTouchPoints == null ? null : nav.maxTouchPoints, isIOS,
      isChromeOnIOS: isIOS && /CriOS/i.test(ua), secureContext: Boolean(window.isSecureContext),
      hasRequestMIDIAccess: typeof nav.requestMIDIAccess === 'function',
      hasWebUSB: Boolean(nav.usb && typeof nav.usb === 'object'),
      hasWebSerial: Boolean(nav.serial && typeof nav.serial === 'object'),
      hasWebBluetooth: Boolean(nav.bluetooth && typeof nav.bluetooth.requestDevice === 'function'),
      hasAudioContext: typeof (window.AudioContext || window.webkitAudioContext) === 'function',
      hasAudioWorklet: typeof window.AudioWorkletNode === 'function',
      visibility: document.visibilityState || 'unknown', online: nav.onLine !== false,
    };
    state.midi.api = state.caps.hasRequestMIDIAccess;
    return state.caps;
  }
  function maskedPort(p) {
    const id = String(p && p.id || '');
    return { name: String(p && p.name || 'Unnamed MIDI port'), manufacturer: String(p && p.manufacturer || ''),
      type: p && p.type || 'unknown', state: p && p.state || 'unknown',
      connection: p && p.connection || 'unknown', idSuffix: id.slice(-6) };
  }
  function attachAccessStateObserver() {
    const access = window.FM1LINK && window.FM1LINK.state && window.FM1LINK.state.access;
    if (!access || access.__m55DiagStateHook) return;
    access.__m55DiagStateHook = true;
    const original = access.onstatechange;
    access.onstatechange = function(e) {
      pushEvent('midi-in', 'midi_statechange', { type: e && e.port && e.port.type, name: e && e.port && e.port.name, state: e && e.port && e.port.state });
      if (typeof original === 'function') return original.apply(this, arguments);
    };
  }
  function inspectMIDI() {
    detectCapabilities();
    attachAccessStateObserver();
    const access = window.FM1LINK && window.FM1LINK.state && window.FM1LINK.state.access;
    if (!state.caps.hasRequestMIDIAccess) {
      state.midi = { api: false, state: state.caps.isIOS ? 'web-midi-api-unavailable-on-this-ios-runtime' : 'web-midi-api-unavailable', inputs: [], outputs: [], sysex: false };
    } else if (access) {
      state.midi = { api: true, state: 'access-granted', sysex: Boolean(access.sysexEnabled),
        inputs: Array.from(access.inputs.values()).map(maskedPort), outputs: Array.from(access.outputs.values()).map(maskedPort) };
      state.midi.connectedInputs = state.midi.inputs.filter(p => p.state === 'connected').length;
      state.midi.connectedOutputs = state.midi.outputs.filter(p => p.state === 'connected').length;
    } else state.midi = { api: true, state: 'available-not-connected', inputs: [], outputs: [], sysex: false };
    renderPanel();
    return state.midi;
  }
  function inspectAudio() {
    const a = window.A, ctx = a && a.ctx;
    state.audio.workletNode = Boolean(a && a.node);
    if (ctx) {
      state.audio.lastState = ctx.state; state.audio.sampleRate = ctx.sampleRate;
      if (!state.audio.contexts.some(c => c.ref === ctx)) {
        const entry = { id: state.audio.contexts.length + 1, ref: ctx, sampleRate: ctx.sampleRate, state: ctx.state };
        state.audio.contexts.push(entry);
        ctx.addEventListener('statechange', () => { entry.state = ctx.state; state.audio.lastState = ctx.state; pushEvent('audio', 'context_statechange', { id: entry.id, state: ctx.state }); });
        pushEvent('audio', 'context_observed', { id: entry.id, sampleRate: ctx.sampleRate, state: ctx.state });
      }
    }
    renderPanel();
  }
  function attachFM1Link() {
    const link = window.FM1LINK;
    if (!link || !link.state || link.__m55DiagAttached) return;
    link.__m55DiagAttached = true;
    const L = link.state, oldEvent = L.onEvent, oldChange = L.onChange;
    L.onEvent = function(ev, data) {
      pushEvent('midi-in', 'fm1link_message', { event: ev || null, bytes: Array.from(data || []), hex: bytesHex(data) });
      if (typeof oldEvent === 'function') return oldEvent.apply(this, arguments);
    };
    L.onChange = function() {
      inspectMIDI();
      if (typeof oldChange === 'function') return oldChange.apply(this, arguments);
    };
    ['connect', 'refreshPorts'].forEach(method => {
      if (typeof link[method] !== 'function') return;
      const original = link[method];
      link[method] = function() {
        const result = original.apply(this, arguments);
        if (result && typeof result.then === 'function') return result.then(value => {
          inspectMIDI(); pushEvent('diag', 'fm1link_' + method, { ok: value && value.ok, reason: value && value.reason, autoSelected: Boolean(value && value.autoSelected), inputCount: value && Array.isArray(value.ports) ? value.ports.length : undefined, outputCount: value && Array.isArray(value.outputs) ? value.outputs.length : undefined }); return value;
        }, error => { pushEvent('error', 'fm1link_' + method + '_failed', { error: safe(error) }); throw error; });
        inspectMIDI(); pushEvent('diag', 'fm1link_' + method, {}); return result;
      };
    });
    ['noteOn', 'noteOff', 'cc', 'send'].forEach(method => {
      if (typeof link[method] !== 'function') return;
      const original = link[method];
      link[method] = function() {
        const args = Array.from(arguments), result = original.apply(this, args);
        const bytes = method === 'noteOn' ? [0x90 | ((Number(args[0]) - 1) & 15), args[1], args[2] == null ? 100 : args[2]]
          : method === 'noteOff' ? [0x80 | ((Number(args[0]) - 1) & 15), args[1], 0]
          : method === 'cc' ? [0xb0 | ((Number(args[0]) - 1) & 15), args[1], args[2]] : args[0];
        pushEvent('midi-out', method, { args: args.slice(0, 4).map(safe),
          bytes: Array.isArray(bytes) || ArrayBuffer.isView(bytes) ? bytesHex(bytes) : null,
          sentPorts: typeof result === 'number' ? result : null });
        return result;
      };
    });
    state.hooksAttached.push('FM1LINK callbacks'); inspectMIDI();
    pushEvent('hook', 'fm1link_observer_attached', {});
  }
  function attachAudio() {
    const a = window.A;
    if (!a || a.__m55DiagAttached) return;
    a.__m55DiagAttached = true;
    if (typeof a.start === 'function') {
      const original = a.start;
      a.start = async function() { const result = await original.apply(this, arguments); inspectAudio(); return result; };
    }
    inspectAudio(); state.hooksAttached.push('audio observer');
  }
  function installGlobalListeners() {
    window.addEventListener('error', e => pushEvent('error', 'window_error', { message: e.message, source: e.filename, line: e.lineno, column: e.colno }));
    window.addEventListener('unhandledrejection', e => pushEvent('error', 'unhandled_rejection', { reason: safe(e.reason) }));
    window.addEventListener('online', () => pushEvent('lifecycle', 'online', {}));
    window.addEventListener('offline', () => pushEvent('lifecycle', 'offline', {}));
    window.addEventListener('pagehide', () => pushEvent('lifecycle', 'pagehide', { visibility: document.visibilityState }));
    window.addEventListener('pageshow', e => { pushEvent('lifecycle', 'pageshow', { persisted: Boolean(e.persisted), visibility: document.visibilityState }); inspectMIDI(); inspectAudio(); });
    document.addEventListener('visibilitychange', () => {
      pushEvent('lifecycle', 'visibilitychange', { visibility: document.visibilityState });
      if (document.visibilityState === 'visible') { inspectMIDI(); inspectAudio(); }
    });
  }
  function buildReport(note = '') {
    detectCapabilities(); inspectMIDI(); inspectAudio();
    const report = {
      note, generatedAt: isoNow(), uptimeSec: Math.round((performance.now() - state.t0) / 100) / 10,
      caps: state.caps, midi: state.midi,
      audio: Object.assign({}, state.audio, { contexts: state.audio.contexts.map(({ ref, ...c }) => c) }),
      hooksAttached: state.hooksAttached.slice(), counts: Object.assign({}, state.counts),
      recentEvents: state.events.slice(-100),
      limitations: [
        'iOS may suspend JavaScript timers and audio when the page is backgrounded; this is not continuous background telemetry.',
        'MIDI is observed through the existing FM1LINK owner; diagnostics does not request MIDI permission or replace input handlers.'
      ],
    };
    state.lastSnapshot = report;
    return JSON.stringify(report, null, 2);
  }
  let ui = null;
  function createUI() {
    if (ui || !document.body) return;
    const root = document.createElement('div'); root.id = 'm55-diag-root';
    root.innerHTML = [
      '<style>',
      '#m55-diag-root{position:fixed;right:max(10px,env(safe-area-inset-right));bottom:max(10px,env(safe-area-inset-bottom));z-index:2147483647;font:12px/1.4 ui-monospace,SFMono-Regular,Menlo,monospace;color:#e6edf3}',
      '#m55-diag-btn{background:#161b22;color:#e6edf3;border:1px solid #53606d;border-radius:999px;min-height:36px;padding:7px 12px;box-shadow:0 4px 14px rgba(0,0,0,.4);touch-action:manipulation}',
      '#m55-diag-panel{display:none;width:min(92vw,440px);max-height:min(66dvh,560px);margin-bottom:8px;background:#0d1117;border:1px solid #46515c;border-radius:12px;overflow:hidden;box-shadow:0 12px 30px rgba(0,0,0,.6)}',
      '#m55-diag-panel.open{display:flex;flex-direction:column}',
      '#m55-diag-hdr{display:flex;gap:6px;flex-wrap:wrap;align-items:center;padding:8px;background:#161b22;border-bottom:1px solid #30363d}',
      '#m55-diag-hdr button{background:#21262d;color:#e6edf3;border:1px solid #46515c;border-radius:7px;min-height:34px;padding:6px 9px;font-size:11px;touch-action:manipulation}',
      '#m55-diag-sum{padding:7px 9px;font-size:11px;color:#c3ccd5;border-bottom:1px solid #30363d}',
      '#m55-diag-log{padding:8px;overflow:auto;white-space:pre-wrap;overflow-wrap:anywhere;font-size:10px;flex:1;min-height:100px;max-height:42dvh}',
      '</style>',
      '<div id="m55-diag-panel" role="dialog" aria-label="M55 Pocket diagnostics" aria-modal="false">',
      '<div id="m55-diag-hdr"><button type="button" data-act="probe">Refresh</button><button type="button" data-act="midi">FM-1 / MIDI</button><button type="button" data-act="copy">Copy JSON</button><button type="button" data-act="clear">Clear log</button><button type="button" data-act="close">Hide</button></div>',
      '<div id="m55-diag-sum" aria-live="polite"></div><pre id="m55-diag-log"></pre></div>',
      '<button type="button" id="m55-diag-btn" aria-expanded="false">DIAG</button>'
    ].join('');
    document.body.appendChild(root);
    const panel = root.querySelector('#m55-diag-panel'), btn = root.querySelector('#m55-diag-btn');
    const sum = root.querySelector('#m55-diag-sum'), log = root.querySelector('#m55-diag-log');
    ui = { panel, btn, sum, log };
    btn.addEventListener('click', () => {
      state.panelOpen = !state.panelOpen; panel.classList.toggle('open', state.panelOpen);
      btn.setAttribute('aria-expanded', String(state.panelOpen)); renderPanel();
    });
    root.querySelector('#m55-diag-hdr').addEventListener('click', async e => {
      const act = e.target && e.target.dataset && e.target.dataset.act;
      if (!act) return;
      if (act === 'probe') { detectCapabilities(); attachFM1Link(); attachAudio(); inspectMIDI(); inspectAudio(); pushEvent('diag', 'manual_refresh', {}); }
      else if (act === 'midi') { const b = document.querySelector('#btn-midi'); if (b) b.click(); }
      else if (act === 'clear') { state.events = []; state.counts = { total: 0, errors: 0, midiIn: 0, midiOut: 0, audio: 0, lifecycle: 0 }; renderPanel(); }
      else if (act === 'close') { state.panelOpen = false; panel.classList.remove('open'); btn.setAttribute('aria-expanded', 'false'); }
      else if (act === 'copy') {
        const txt = buildShareableReport('M55 Pocket diagnostics');
        try {
          if (!navigator.clipboard || !navigator.clipboard.writeText) throw new Error('Clipboard API unavailable');
          await navigator.clipboard.writeText(txt); pushEvent('diag', 'report_copied', { chars: txt.length });
        } catch (_) { log.textContent = txt; pushEvent('diag', 'copy_fallback_displayed', { chars: txt.length }); }
      }
    });
    renderPanel();
  }
  function renderPanel() {
    if (!ui) return;
    ui.btn.textContent = 'DIAG ' + state.counts.total + (state.counts.errors ? ' !' + state.counts.errors : '');
    if (!state.panelOpen) return;
    const c = state.caps, m = state.midi;
    ui.sum.textContent = 'iOS:' + Boolean(c.isIOS) + ' · Chrome/iOS:' + Boolean(c.isChromeOnIOS) +
      ' · WebMIDI:' + (c.hasRequestMIDIAccess ? m.state : 'API absent') +
      ' · USB:' + Boolean(c.hasWebUSB) + ' · BLE API:' + Boolean(c.hasWebBluetooth) +
      ' · Audio:' + (state.audio.lastState || 'not started') +
      ' · IN:' + state.counts.midiIn + ' OUT:' + state.counts.midiOut + ' ERR:' + state.counts.errors;
    ui.log.textContent = state.events.slice(-45).reverse().map(ev => ev.t + 'ms [' + ev.cat + '] ' + ev.name + ' ' + safe(ev.data)).join('\n');
  }
  function boot() {
    installGlobalListeners(); detectCapabilities();
    pushEvent('diag', 'boot', { ios: state.caps.isIOS, chromeOnIOS: state.caps.isChromeOnIOS,
      webMidiApi: state.caps.hasRequestMIDIAccess, secureContext: state.caps.secureContext });
    attachFM1Link(); attachAudio(); createUI(); inspectMIDI(); inspectAudio();
    // Foreground-only polling. iOS can suspend this timer while the page is backgrounded.
    window.setInterval(() => { if (document.visibilityState === 'visible') { attachFM1Link(); attachAudio(); inspectMIDI(); inspectAudio(); } }, 2000);
  }
  function buildShareableReport(note = '') {
    const report = JSON.parse(buildReport(note));
    if (report.caps) {
      report.caps.url = '[redacted]';
      report.caps.userAgent = '[redacted]';
    }
    for (const ports of [report.midi && report.midi.inputs, report.midi && report.midi.outputs]) {
      if (Array.isArray(ports)) ports.forEach(port => {
        if (!port || typeof port !== 'object') return;
        delete port.idSuffix;
        if ('name' in port) port.name = '[redacted]';
        if ('manufacturer' in port) port.manufacturer = '[redacted]';
        delete port.id;
      });
    }
    for (const event of report.recentEvents || []) {
      const data = event && event.data;
      if (!data || typeof data !== 'object') continue;
      for (const key of ['name', 'manufacturer', 'id', 'idSuffix']) delete data[key];
      if (data.event && typeof data.event === 'object') {
        for (const key of ['name', 'manufacturer', 'id', 'idSuffix']) delete data.event[key];
      }
    }
    report.sharePrivacy = 'Copied report redacts the full page URL, raw user-agent string, MIDI port names/manufacturers/IDs and device-identifying event fields.';
    return JSON.stringify(report, null, 2);
  }
  window.__M55_DIAG__ = {
    state,
    refresh() { detectCapabilities(); attachFM1Link(); attachAudio(); inspectMIDI(); inspectAudio(); return state; },
    getReport: buildReport,
    getShareableReport: buildShareableReport,
    logEvent: pushEvent,
  };
  if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', boot, { once: true });
  else boot();
})();