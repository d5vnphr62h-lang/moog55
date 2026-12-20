/* BLE-MIDI packet parser/encoder (MIDI over Bluetooth LE spec): pure functions, no I/O.
 * Packet = header (bit7=1, bits5..0 = timestamp high 6 bits) then repeated [timestamp-low (bit7=1, 7 bits)] [MIDI message with running status].
 * Parsing is verified in tests/blemidi.test.js against the FM-1 V16 capture of 2026-12-20 (docs/hardware/FM1_BLE_PLATFORM_FINDINGS_2026-12-20.md in PR #114).
 * connectWebBluetooth() is a thin Web Bluetooth wrapper: NOT tested on hardware (needs a browser with navigator.bluetooth: Chrome Android/desktop, not iOS Safari). */
(function (root) {
  'use strict';
  const SERVICE = '03b80e5a-ede8-4b33-a751-6ce34ec4c700', CHARACTERISTIC = '7772e5db-3868-4112-a1a9-f2669d106bf3';
  const dataLen = s => (s >= 0xC0 && s <= 0xDF) ? 1 : (s >= 0x80 && s <= 0xEF) ? 2 : 0;
  /* returns [{ts, bytes:[status,d1,(d2)]}]; ts in ms (13 bit, wraps at 8192). SysEx and system messages are returned as {ts, sysex:true, bytes} when complete, otherwise ignored. */
  function parse(packet) {
    const out = []; const p = Array.from(packet || []);
    if (p.length < 2 || !(p[0] & 0x80)) return out;
    const hi = p[0] & 0x3f; let ts = hi << 7, i = 1, running = 0, sysex = null;
    while (i < p.length) {
      let b = p[i];
      if (b & 0x80) { /* timestamp low */ ts = (hi << 7) | (b & 0x7f); i++; if (i >= p.length) break; b = p[i]; }
      if (sysex) {
        if (b === 0xF7) { sysex.push(0xF7); out.push({ ts, sysex: true, bytes: sysex }); sysex = null; i++; continue; }
        if (!(b & 0x80)) { sysex.push(b); i++; continue; }
        sysex = null;
      }
      if (b === 0xF0) { sysex = [0xF0]; i++; continue; }
      if (b & 0x80) { running = b; i++; } else if (!running) { i++; continue; }
      const n = dataLen(running); const msg = [running];
      for (let k = 0; k < n; k++) { if (i < p.length && !(p[i] & 0x80)) msg.push(p[i++]); }
      if (msg.length === n + 1) out.push({ ts, bytes: msg });
    }
    return out;
  }
  /* encode one or more channel messages into a single BLE-MIDI packet; tsMs = timestamp in ms (0..8191) */
  function encode(messages, tsMs) {
    const t = Math.max(0, Math.floor(tsMs || 0)) % 8192; const pkt = [0x80 | (t >> 7)];
    for (const m of messages) { pkt.push(0x80 | (t & 0x7f)); for (const x of m) pkt.push(x & 0xff); }
    return Uint8Array.from(pkt);
  }
  /* Optional: direct GATT connection, bypasses the browser's Web MIDI port list. onMessage(bytes, ts). Resolves {device, write(bytes), close()}. */
  async function connectWebBluetooth(onMessage, nav) {
    nav = nav || (typeof navigator !== 'undefined' ? navigator : null);
    if (!nav || !nav.bluetooth) throw new Error('no-web-bluetooth');
    const device = await nav.bluetooth.requestDevice({ filters: [{ services: [SERVICE] }] });
    const server = await device.gatt.connect(); const svc = await server.getPrimaryService(SERVICE); const ch = await svc.getCharacteristic(CHARACTERISTIC);
    const handler = e => { for (const m of parse(new Uint8Array(e.target.value.buffer, e.target.value.byteOffset, e.target.value.byteLength))) onMessage(m.bytes, m.ts); };
    ch.addEventListener('characteristicvaluechanged', handler); await ch.startNotifications();
    const t0 = Date.now();
    return { device, write: bytes => ch.writeValueWithoutResponse(encode([bytes], Date.now() - t0)), close: () => { ch.removeEventListener('characteristicvaluechanged', handler); device.gatt.disconnect(); } };
  }
  const API = { SERVICE, CHARACTERISTIC, parse, encode, connectWebBluetooth };
  if (typeof module !== 'undefined' && module.exports) module.exports = API; else root.BLEMIDI = API;
})(typeof self !== 'undefined' ? self : this);
