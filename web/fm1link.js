/* FM1LINK: connects a REAL FM-1 (USB-C or Bluetooth MIDI) to this web player as a hardware front panel.
 *
 * Message map = RemoteFM1 (Quixotic7/RemoteFM1) as summarised in docs/REFERENCES.md. NOT yet verified on hardware:
 *   keys     channel 16  note-on/off 53+k (k = 0..26, F3..G5)
 *   buttons  channel 15  note-on b = 0 OCT-, 1 OCT+, 2 FX, 3 SEL, 4 ENV, 5 LFO, 6 EDIT, 7 GLO, 8 HOME, 9 SAVE, 10 ARP, 11 SEQ, 12 PLAY, 13 REC
 *   encoders CC 16+e (e = 0..6) on ch 15, RELATIVE: value 64+d (RemoteFM1 proto/rfm1.h + docs/PROTOCOL.md s.4). The order SELECT, ALGORITHM,
 *            PRESETS, KNOB1-4 follows RemoteFM1's role order (docs/BUTTON-LABELS.md); the matrix index itself is unverified on hardware.
 *            Modes: 'rel64' (default), 'abs', 'rel' (two's complement, legacy).
 *   MASTER   CC7 (MSB) / CC39 (LSB)
 * The player does not send anything back to the FM-1 yet (LED/screen SysEx formats were not readable).
 * Browser support: Chrome/Edge on Android and desktop (USB + paired BLE-MIDI). iOS Safari: no Web MIDI. */
'use strict';
const FM1LINK = (() => {
  const BUTTONS = ['OCT-', 'OCT+', 'FX', 'SEL', 'ENV', 'LFO', 'EDIT', 'GLO', 'HOME', 'SAVE', 'ARP', 'SEQ', 'PLAY', 'REC'];
  const DEFAULT_CFG = { encoders: ['select', 'algorithm', 'presets', 'k1', 'k2', 'k3', 'k4'], mode: 'rel64', keyBase: 53 };
  const L = { cfg: Object.assign({}, DEFAULT_CFG), last: {}, log: [], ports: [], onEvent: () => {}, onChange: () => {}, access: null, master: [0, 0] };
  try { const s = localStorage.getItem('m55.fm1link'); if (s) Object.assign(L.cfg, JSON.parse(s)); } catch (e) { /* ignore */ }
  const save = () => { try { localStorage.setItem('m55.fm1link', JSON.stringify(L.cfg)); } catch (e) { /* ignore */ } };

  /* pure decoder: bytes -> event | null (testable in Node) */
  function decode(d, cfg, state) {
    cfg = cfg || L.cfg; state = state || L.last;
    const st = d[0], cmd = st & 0xf0, ch = (st & 15) + 1, a = d[1], b = d[2];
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
    const ev = decode(d);
    L.log.push((portName ? portName.slice(0, 8) + ' ' : '') + describe(d, ev)); if (L.log.length > 14) L.log.shift();
    L.onChange(); L.onEvent(ev, d); return ev;
  }
  async function connect() {
    if (!navigator.requestMIDIAccess) return { ok: false, reason: /iPhone|iPad|iPod/.test(navigator.userAgent) ? 'ios' : 'nomidi' };
    try { L.access = await navigator.requestMIDIAccess({ sysex: false }); } catch (e) { return { ok: false, reason: 'denied' }; }
    const scan = () => {
      L.ports = [];
      L.access.inputs.forEach(inp => { L.ports.push({ name: inp.name, state: inp.state, fm1: /fm-?1|m-?vave/i.test(inp.name || '') });
        inp.onmidimessage = (m) => handle(m.data, inp.name); });
      L.onChange();
    };
    L.access.onstatechange = scan; scan();
    return { ok: true, ports: L.ports };
  }
  return { decode, handle, connect, state: L, save, BUTTONS, DEFAULT_CFG };
})();
if (typeof module !== 'undefined' && module.exports) module.exports = FM1LINK;
