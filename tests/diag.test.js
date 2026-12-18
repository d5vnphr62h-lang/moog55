'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const vm = require('node:vm');

const source = fs.readFileSync(require('node:path').join(__dirname, '../web/m55-diag.js'), 'utf8');
let domReady;
const listeners = {};
const midiCalls = { request: 0, inputHandler: null, appEvent: 0, appChange: 0, output: 0 };
const originalAudioContext = function AudioContext() {};
const nav = {
  userAgent: 'Mozilla/5.0 (iPhone; CPU iPhone OS 27_3 like Mac OS X) AppleWebKit/605.1.15 CriOS/140.0 Mobile/15E148',
  platform: 'iPhone', maxTouchPoints: 5, onLine: true,
  requestMIDIAccess: async () => { midiCalls.request++; throw new Error('must not request separately'); },
};
const doc = {
  readyState: 'loading', visibilityState: 'visible', body: null,
  addEventListener(name, fn) { if (name === 'DOMContentLoaded') domReady = fn; },
};
const win = {
  navigator: nav, location: { href: 'https://example.test/' }, isSecureContext: true,
  AudioContext: originalAudioContext, AudioWorkletNode: function AudioWorkletNode() {},
  addEventListener(name, fn) { (listeners[name] ||= []).push(fn); },
  setInterval() { return 1; },
};
const fm1 = {
  state: {
    access: { inputs: new Map([['input-123456', { id: 'input-123456', name: 'Secret FM Device', manufacturer: 'Secret Maker', type: 'input', state: 'connected', connection: 'open' }]]), outputs: new Map([['output-123456', { id: 'output-123456', name: 'Secret FM Device Out', manufacturer: 'Secret Maker', type: 'output', state: 'connected', connection: 'open' }]]), sysexEnabled: false, onstatechange: null }, cfg: { profile: 'stock', inputId: '', outputId: '' },
    onEvent() { midiCalls.appEvent++; }, onChange() { midiCalls.appChange++; },
  },
  noteOn() { midiCalls.output++; return 1; },
  noteOff() { midiCalls.output++; return 1; },
  cc() { midiCalls.output++; return 1; },
  send() { midiCalls.output++; return 1; },
  connect: async () => ({ ok: false, reason: 'ios' }),
  refreshPorts() {},
};
win.FM1LINK = fm1;
win.A = { ctx: null, node: null, start: async () => 'started' };
const sandbox = {
  window: win, document: doc, performance: { now: () => 10 },
  Date, ArrayBuffer, Promise, String, Number, Boolean, Object, Array, Math, JSON, Error,
  console, setTimeout, clearTimeout,
};
vm.runInNewContext(source, sandbox, { filename: 'm55-diag.js' });
assert.ok(win.__M55_DIAG__, 'diagnostics API installed');
assert.equal(typeof domReady, 'function', 'boot waits for DOMContentLoaded');
domReady();
assert.equal(midiCalls.request, 0, 'diagnostics must not request Web MIDI permission');
assert.equal(win.AudioContext, originalAudioContext, 'diagnostics must not wrap AudioContext');
fm1.state.onEvent({ type: 'note', on: true, note: 60 }, [0x90, 60, 100]);
assert.equal(midiCalls.appEvent, 1, 'existing FM1LINK event callback is preserved');
fm1.state.onChange();
assert.equal(midiCalls.appChange, 1, 'existing FM1LINK change callback is preserved');
fm1.noteOn(1, 60, 100);
assert.equal(midiCalls.output, 1, 'MIDI output still reaches original FM1LINK function');
assert.equal(win.__M55_DIAG__.state.counts.midiIn, 1, 'MIDI input is observed');
assert.equal(win.__M55_DIAG__.state.counts.midiOut, 1, 'MIDI output is observed');
assert.equal(win.__M55_DIAG__.state.caps.isIOS, true, 'iOS is detected');
assert.equal(win.__M55_DIAG__.state.caps.isChromeOnIOS, true, 'Chrome branding is reported without inferring Web MIDI');
win.__M55_DIAG__.logEvent('midi-in', 'midi_statechange', { name: 'Secret FM Device', manufacturer: 'Secret Maker', idSuffix: 'abcdef' });
const report = JSON.parse(win.__M55_DIAG__.getReport('test'));
const shareable = JSON.parse(win.__M55_DIAG__.getShareableReport('test'));
assert.equal(shareable.caps.url, '[redacted]', 'copied report redacts full URL');
assert.equal(shareable.caps.userAgent, '[redacted]', 'copied report redacts raw user agent');
assert.equal(shareable.sharePrivacy.includes('MIDI port names/manufacturers/IDs'), true, 'device-label redaction is disclosed');
assert.ok(!JSON.stringify(shareable.midi).includes('Secret'), 'copied report redacts MIDI port names and manufacturers');
assert.ok(!JSON.stringify(shareable.midi).includes('idSuffix'), 'copied report omits MIDI port ID suffixes');
assert.ok(!JSON.stringify(shareable.recentEvents).includes('Secret'), 'copied report redacts device labels in event data');
assert.ok(!JSON.stringify(shareable.recentEvents).includes('abcdef'), 'copied report redacts event ID suffixes');
assert.equal(report.midi.state, 'access-granted', 'diagnostics observes the existing FM1LINK MIDI access');
assert.equal(report.midi.inputs[0].name, 'Secret FM Device', 'full local diagnostic report retains the port label');
assert.ok(report.limitations.some(x => x.includes('suspend')), 'iOS background limitation is explicit');
console.log('M55 diagnostics tests: PASS');
