'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const vm = require('node:vm');
const source = fs.readFileSync(require('node:path').join(__dirname, '../web/m55-telemetry.js'), 'utf8');
const CONSENT = 'm55.diag.telemetry.consent.v1', QUEUE = 'm55.diag.telemetry.queue.v1';
const values = new Map();
let blockedQueueStorage = false, blockedConsentRemoval = false, fetchMode = 'ok'; const pendingSignals = [];
const listeners = {};
const makeElement = () => ({
  listeners: {}, attrs: {}, disabled: false, textContent: '',
  addEventListener(name, fn) { this.listeners[name] = fn; },
  setAttribute(name, value) { this.attrs[name] = value; },
});
const header = { append(...els) { this.children = els; } };
const document = {
  readyState: 'loading', visibilityState: 'visible', documentElement: {},
  addEventListener(name, fn) { (listeners['doc:' + name] ||= []).push(fn); },
  querySelector(selector) { return selector === '#m55-diag-hdr' ? header : null; },
  createElement() { return makeElement(); },
};
const localStorage = {
  getItem(key) { if (blockedQueueStorage && key === QUEUE) throw Error('storage blocked'); return values.has(key) ? values.get(key) : null; },
  setItem(key, value) { if (blockedQueueStorage && key === QUEUE) throw Error('storage blocked'); values.set(key, String(value)); },
  removeItem(key) { if (blockedQueueStorage && key === QUEUE) throw Error('storage blocked'); if (blockedConsentRemoval && key === CONSENT) throw Error('consent storage blocked'); values.delete(key); },
};
const sessionValues = new Map();
const sessionStorage = { getItem(key) { return sessionValues.get(key) || null; }, setItem(key, value) { sessionValues.set(key, String(value)); }, removeItem(key) { sessionValues.delete(key); } };
const navigator = { userAgent: 'Test Browser', platform: 'Linux', maxTouchPoints: 0, onLine: true };
const win = {
  navigator, M55_DIAG_RELAY_URL: 'https://relay.example/ingest',
  __M55_DIAG__: { getReport: () => JSON.stringify({ caps: {}, midi: {}, audio: {}, counts: {}, recentEvents: [] }) },
  addEventListener(name, fn) { (listeners['win:' + name] ||= []).push(fn); },
  confirm: () => true,
};
const sandbox = {
  window: win, document, navigator, localStorage, sessionStorage,
  MutationObserver: class { observe() {} },
  AbortController, Blob, Date, JSON, Math, Number, String, Array, Object, Promise, Error,
  crypto: require('node:crypto').webcrypto,
  setInterval: () => 1, clearInterval() {},
  fetch: async (_url, init) => {
    pendingSignals.push(init.signal);
    if (fetchMode === 'network-error') throw Error('offline');
    if (fetchMode === 'pending') return new Promise((resolve, reject) => {
      init.signal.addEventListener('abort', () => reject(Object.assign(Error('aborted'), { name: 'AbortError' })), { once: true });
    });
    const status = fetchMode === 'bad-request' ? 400 : fetchMode === 'rate-limit' ? 429 : 201;
    return new Response(JSON.stringify({ ok: status < 400 }), { status, headers: { 'Content-Type': 'application/json' } });
  },
  Response,
};
vm.runInNewContext(source, sandbox, { filename: 'm55-telemetry.js' });
const boot = listeners['doc:DOMContentLoaded'] && listeners['doc:DOMContentLoaded'][0];
assert.equal(typeof boot, 'function', 'waits for DOMContentLoaded');
boot();
const [toggle] = header.children;
const api = win.__M55_TELEMETRY__;
(async () => {
  assert.equal(api.enabled(), false, 'consent defaults off');
  await toggle.listeners.click();
  assert.equal(api.enabled(), true, 'explicit confirmation enables consent');

  fetchMode = 'bad-request';
  await api.send('permanent-4xx');
  assert.equal(api.queueRead().length, 0, 'permanent 4xx is not queued');

  fetchMode = 'network-error';
  blockedQueueStorage = true;
  await api.send('offline-memory-fallback');
  assert.equal(api.queueRead().length, 1, 'failed upload is retained in memory when localStorage fails');
  blockedQueueStorage = false;
  fetchMode = 'ok';
  await api.flush();
  assert.equal(api.queueRead().length, 0, 'in-memory queue survives storage recovery and flushes');

  fetchMode = 'pending';
  pendingSignals.length = 0;
  const inFlights = [api.send('revoke-in-flight-a'), api.send('revoke-in-flight-b')];
  await Promise.resolve();
  assert.equal(pendingSignals.length, 2, 'two concurrent telemetry sends can be in flight');
  assert.ok(pendingSignals.every(signal => signal && typeof signal.aborted === 'boolean'), 'each upload has its own AbortSignal');
  blockedConsentRemoval = true;
  api.revoke();
  await Promise.all(inFlights);
  assert.equal(api.enabled(), false, 'revocation disables consent');
  assert.equal(sessionStorage.getItem(CONSENT), 'no', 'revocation persists a session-level deny marker if local storage removal fails');
  assert.ok(pendingSignals.every(signal => signal.aborted), 'revocation aborts every active request');
  assert.equal(api.queueRead().length, 0, 'revocation clears queued reports');
  console.log('M55 telemetry runtime tests: PASS');
})().catch(error => { console.error(error); process.exitCode = 1; });
