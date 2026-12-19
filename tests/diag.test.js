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
function makeClassList() {
  const values = new Set();
  return {
    add(name) { values.add(name); },
    remove(name) { values.delete(name); },
    contains(name) { return values.has(name); },
    toggle(name, force) {
      const next = force === undefined ? !values.has(name) : Boolean(force);
      if (next) values.add(name); else values.delete(name);
      return next;
    },
  };
}
const uiNodes = {};
const panel = { classList: makeClassList() };
const header = { addEventListener(name, fn) { this.listener = fn; } };
const button = { attrs: {}, addEventListener(name, fn) { this.listener = fn; }, setAttribute(k,v) { this.attrs[k]=v; } };
const sum = { textContent: '' }, log = { textContent: '' };
const root = {
  classList: makeClassList(),
  querySelector(selector) {
    return ({ '#m55-diag-panel': panel, '#m55-diag-btn': button, '#m55-diag-hdr': header,
      '#m55-diag-sum': sum, '#m55-diag-log': log })[selector];
  },
};
const doc = {
  readyState: 'loading', visibilityState: 'visible', documentElement: { classList: makeClassList() },
  body: { appendChild(node) { uiNodes.root = node; } },
  createElement() { return root; },
  addEventListener(name, fn) { if (name === 'DOMContentLoaded') domReady = fn; },
};
let resizeEvents = 0;
const win = {
  navigator: nav, location: { href: 'https://example.test/' }, isSecureContext: true,
  AudioContext: originalAudioContext, AudioWorkletNode: function AudioWorkletNode() {},
  addEventListener(name, fn) { (listeners[name] ||= []).push(fn); },
  dispatchEvent(event) { if (event && event.type === 'resize') resizeEvents++; },
  setInterval() { return 1; },
};
const fm1 = {
  state: {
    access: null, cfg: { profile: 'stock', inputId: '', outputId: '' },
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
  console, setTimeout, clearTimeout, Event: class Event { constructor(type) { this.type = type; } },
};
vm.runInNewContext(source, sandbox, { filename: 'm55-diag.js' });
assert.ok(win.__M55_DIAG__, 'diagnostics API installed');
assert.equal(typeof domReady, 'function', 'boot waits for DOMContentLoaded');
domReady();
assert.ok(uiNodes.root, 'diagnostic UI is mounted');
button.listener();
assert.equal(panel.classList.contains('open'), true, 'diagnostic panel opens');
assert.equal(root.classList.contains('open'), true, 'diagnostic dock enters split layout');
assert.equal(doc.documentElement.classList.contains('m55-diag-open'), true, 'FM-1 layout receives reserved-rail state');
assert.equal(resizeEvents, 1, 'opening diagnostics recalculates the FM-1 viewport');
header.listener({ target: { dataset: { act: 'close' } } });
assert.equal(doc.documentElement.classList.contains('m55-diag-open'), false, 'closing diagnostics restores full FM-1 layout');
assert.equal(resizeEvents, 2, 'closing diagnostics restores the original viewport');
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
const report = JSON.parse(win.__M55_DIAG__.getReport('test'));
assert.equal(report.midi.state, 'available-not-connected', 'Web MIDI API exists but no FM1LINK access');
assert.ok(report.limitations.some(x => x.includes('suspend')), 'iOS background limitation is explicit');
const uiSource = fs.readFileSync(require('node:path').join(__dirname, '../web/ui.js'), 'utf8');
assert.ok(uiSource.includes("classList.contains('m55-diag-open')"), 'FM-1 viewport reserves space for the diagnostic dock');
console.log('M55 diagnostics tests: PASS');
