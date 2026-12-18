'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const vm = require('node:vm');
const source = fs.readFileSync(require('node:path').join(__dirname, '../infra/diagnostics-relay/worker.js'), 'utf8')
  .replace('export default {', 'module.exports = {');
let githubCalls = 0, githubBody = null;
const sandbox = {
  module: { exports: {} }, Response, Request, Headers, TextEncoder, Uint8Array,
  crypto: require('node:crypto').webcrypto,
  btoa: value => Buffer.from(value, 'binary').toString('base64'),
  fetch: async (url, init) => { githubCalls++; githubBody = JSON.parse(init.body); return new Response(JSON.stringify({ content: {} }), { status: 201 }); },
};
vm.runInNewContext(source, sandbox, { filename: 'worker.js' });
const worker = sandbox.module.exports;
const env = { ALLOWED_ORIGIN: 'https://player.example', GITHUB_TOKEN: 'test-token', GITHUB_REPO: 'owner/repo' };
const request = (body, headers = {}, method = 'POST') => new Request('https://relay.example/ingest', {
  method, headers: { Origin: 'https://player.example', 'Content-Type': 'text/plain', ...headers }, body,
});
const payload = () => ({
  schema: 'm55-pocket-diagnostic-v1', sessionId: 'session-12345678', timestamp: '2026-12-18T10:00:00.000Z',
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
  assert.equal(r.status, 503, 'fails closed when relay credentials/configuration are absent');

  r = await worker.fetch(request('x'.repeat(60001)), env);
  assert.equal(r.status, 413, 'rejects oversized request bodies');

  r = await worker.fetch(request('{not-json'), env);
  assert.equal(r.status, 400, 'rejects malformed JSON');

  r = await worker.fetch(request(JSON.stringify({ ...payload(), sessionId: 'bad' })), env);
  assert.equal(r.status, 400, 'rejects invalid session identifiers');

  r = await worker.fetch(request(JSON.stringify(payload())), env);
  assert.equal(r.status, 201, 'stores a valid diagnostic report');
  assert.equal(githubCalls, 1, 'performs exactly one GitHub write for the valid report');
  const stored = JSON.parse(Buffer.from(githubBody.content, 'base64').toString('utf8'));
  assert.equal(stored.sessionId, 'session-12345678');
  assert.equal(Object.hasOwn(stored, 'secretExtraField'), false, 'drops unknown top-level fields');
  console.log('M55 relay runtime tests: PASS');
})().catch(error => { console.error(error); process.exitCode = 1; });
