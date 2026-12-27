#!/usr/bin/env node
// Smoke-test the actual fm1-base browser-emulator WASM app without a browser.
// This executes the same app.wasm built by `firmware/build.sh --web`, including
// the FM-1 host HAL, M55 app, canonical C DSP and generated factory patch tables.

import assert from "node:assert/strict";
import fs from "node:fs";

const wasmPath = process.argv[2] || "firmware/app/build/emu/app.wasm";
const bytes = fs.readFileSync(wasmPath);
const module = new WebAssembly.Module(bytes);
const declaredImports = WebAssembly.Module.imports(module);
let instance;
let nowNs = 0n;

const wasi = {
  clock_time_get(_id, _precision, out) {
    nowNs += 1_000_000n;
    new DataView(instance.exports.memory.buffer).setBigUint64(out, nowNs, true);
    return 0;
  },
  environ_sizes_get(argc, argvBufSize) {
    const view = new DataView(instance.exports.memory.buffer);
    view.setUint32(argc, 0, true);
    view.setUint32(argvBufSize, 0, true);
    return 0;
  },
  environ_get() {
    return 0;
  },
  fd_write(_fd, _iov, _iovcnt, nwritten) {
    new DataView(instance.exports.memory.buffer).setUint32(nwritten, 0, true);
    return 0;
  },
};
const wasiStub = new Proxy(wasi, {
  get(target, key) {
    return key in target ? target[key] : () => 0;
  },
});
const envStub = new Proxy({}, { get: () => () => 0 });

instance = await WebAssembly.instantiate(module, {
  wasi_snapshot_preview1: wasiStub,
  env: envStub,
});
const e = instance.exports;

for (const name of ["web_boot", "web_render", "web_keys", "web_out_l", "web_out_r", "web_fb"]) {
  assert.equal(typeof e[name], "function", `missing required WASM export: ${name}`);
}
if (e._initialize) e._initialize();

e.web_master(2800);
e.web_boot();

function renderBlocks(count) {
  let sumSquares = 0;
  let peak = 0;
  let samples = 0;
  let finite = true;

  for (let block = 0; block < count; block++) {
    e.web_render(128);
    const left = new Float32Array(e.memory.buffer, e.web_out_l(), 128);
    const right = new Float32Array(e.memory.buffer, e.web_out_r(), 128);
    for (let i = 0; i < 128; i++) {
      const value = (left[i] + right[i]) * 0.5;
      if (!Number.isFinite(value)) finite = false;
      sumSquares += value * value;
      peak = Math.max(peak, Math.abs(value));
      samples++;
    }
  }

  return { rms: Math.sqrt(sumSquares / samples), peak, samples, finite };
}

renderBlocks(4); // let the native app complete its first screen/audio frames
const framebuffer = new Uint16Array(e.memory.buffer, e.web_fb(), 240 * 240);
const litPixels = framebuffer.reduce((count, pixel) => count + (pixel !== 0 ? 1 : 0), 0);
assert.ok(litPixels > 0, "FM-1 app framebuffer stayed blank after boot");

e.web_keys(1); // first physical key
const held = renderBlocks(300);
e.web_keys(0); // release
const released = renderBlocks(100);

assert.ok(held.finite, "WASM audio contains NaN or Infinity");
assert.ok(held.rms > 0.00001 && held.peak > 0.0001,
  "physical key input produced no measurable audio");

const report = {
  wasm_bytes: bytes.byteLength,
  imports: declaredImports,
  framebuffer: { width: 240, height: 240, nonzero_pixels: litPixels },
  note_on_audio: held,
  note_off_audio_window: released,
  simulated_device_time_ms: e.web_now() >>> 0,
  storage_object_max_bytes: e.web_store_max(),
};
console.log(JSON.stringify(report, null, 2));
