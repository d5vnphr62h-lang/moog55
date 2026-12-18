'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const vm = require('node:vm');
const source = fs.readFileSync(require('node:path').join(__dirname, '../infra/diagnostics-relay/worker.js'), 'utf8')
  .replace('export default {', 'module.exports.default = {')
  .replace('export class M55RateLimiter', 'module.exports.M55RateLimiter = class M55RateLimiter');
let githubCalls = 0, githubBody = null, failNextStorage = false;
const sandbox = {
  module: { exports: {} }, Response, Request, Headers, TextEncoder, Uint8Array,
  crypto: require('node:crypto').webcrypto,
  btoa: value => Buffer.from(value, 'binary').toString('base64'),
  fetch: async (url, init) => {
    githubCalls++;
    if (failNextStorage) { failNextStorage = false; return new Response('storage unavailable', { status: 500 }); }
    githubBody = JSON.parse(init.body);
    return new Response(JSON.stringify({ content: {} }), { status: 201 });
  },
};
vm.runInNewContext(source, sandbox, { filename: 'worker.js' });
const RateLimiter = sandbox.module.exports.M55RateLimiter;
const values = new Map();
const storage = {
  async get(key) { return values.get(key); },
  async put(key, value) { values.set(key, value); },
  async delete(key) { return values.delete(key); },
  async transaction(fn) { return fn(this); },
};
const limiter = new RateLimiter({ storage });
const namespace = { idFromName: name => name, get: () => ({ fetch: (input, init) => limiter.fetch(input instanceof Request ? input : new Request(input, init)) }) };
const worker = sandbox.module.exports.default;
const env = { ALLOWED_ORIGIN: 'https://player.example', GITHUB_TOKEN: 'test-token', GITHUB_REPO: 'owner/repo', RATE_LIMITER: namespace };
const request = (body, headers = {}, method = 'POST') => new Request('https://relay.example/ingest', {
  method, headers: { Origin: 'https://player.example', 'Content-Type': 'text/plain', 'CF-Connecting-IP': '192.0.2.10', ...headers }, body,
});
const payload = (sessionId = 'session-12345678') => ({
  schema: 'm55-pocket-diagnostic-v1', sessionId, timestamp: '2026-12-18T10:00:00.000Z',
  reason: 'test', platformInfo: { os: 'iOS', browser: 'Chrome', engine: 'WebKit', mobile: true },
  runtime: { online: true }, fm1: { profile: 'stock' }, audio: { state: 'running' },
  counts: { total: 1 }, recentEvents: [], secretExtraField: 'must-not-be-stored',
});
(async () => {
  let r = await worker.fetch(request(JSON.stringify(payload()), { Origin: 'https://evil.example' }), env);
  assert.equal(r.status, 403, 'rejects a disallowed Origin before storage');
  assert.equal(githubCalls, 0, 'does not contact GitHub for a disallowed Origin');

  r = await worker.fetch(request(null, {}, 'OPTIONS'), env);
  assert.equal(r.status, 204, 'answers CORS preflight');

  r = await worker.fetch(request('{}'), { ALLOWED_ORIGIN: env.ALLOWED_ORIGIN });
  assert.equal(r.status, 503, 'fails closed when relay credentials or Durable Object binding are absent');

  r = await worker.fetch(request('x'.repeat(60001)), env);
  assert.equal(r.status, 413, 'rejects oversized request bodies');

  r = await worker.fetch(request('{not-json'), env);
  assert.equal(r.status, 400, 'rejects malformed JSON');

  r = await worker.fetch(request(JSON.stringify(payload('bad'))), env);
  assert.equal(r.status, 400, 'rejects invalid session identifiers');

  const valid = JSON.stringify(payload());
  r = await worker.fetch(request(valid), env);
  assert.equal(r.status, 201, 'stores a valid diagnostic report');
  assert.equal(githubCalls, 1, 'performs one GitHub write for the valid report');
  const stored = JSON.parse(Buffer.from(githubBody.content, 'base64').toString('utf8'));
  assert.equal(stored.sessionId, 'session-12345678');
  assert.equal(Object.hasOwn(stored, 'secretExtraField'), false, 'drops unknown top-level fields');

  r = await worker.fetch(request(valid), env);
  assert.equal(r.status, 200, 'acknowledges an identical replay without a second storage write');
  assert.equal((await r.json()).duplicate, true);
  assert.equal(githubCalls, 1, 'replay protection prevents duplicate GitHub writes');

  failNextStorage = true;
  const retryPayload = JSON.stringify(payload('session-87654321'));
  r = await worker.fetch(request(retryPayload), env);
  assert.equal(r.status, 502, 'reports a temporary GitHub storage failure');
  r = await worker.fetch(request(retryPayload), env);
  assert.equal(r.status, 201, 'releases the replay reservation after storage failure so retry can succeed');

  for (let i = 0; i < 20; i++) {
    const body = JSON.stringify(payload('session-' + String(10000000 + i)));
    r = await worker.fetch(request(body, { 'CF-Connecting-IP': '192.0.2.11' }), env);
    assert.equal(r.status, 201, 'allows request within per-client rate limit');
  }
  r = await worker.fetch(request(JSON.stringify(payload('session-99999999')), { 'CF-Connecting-IP': '192.0.2.11' }), env);
  assert.equal(r.status, 429, 'enforces the per-client Durable Object rate limit');
  console.log('M55 relay runtime tests: PASS');
})().catch(error => { console.error(error); process.exitCode = 1; });
