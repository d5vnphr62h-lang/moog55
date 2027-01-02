// Decoder of the FM-1 hardware messages (map from RemoteFM1 notes; NOT verified on hardware)
const L = require('../web/fm1link.js'), assert = require('assert'); let pass = 0; const t = (n, f) => { f(); pass++; console.log('ok  -', n); };
const cfg = () => ({ profile: 'remotefm1', encoders: ['select', 'algorithm', 'presets', 'k1', 'k2', 'k3', 'k4'], mode: 'abs', keyBase: 53 });
t('stock profile is the default and does not misread MIDI channels 15/16 as RemoteFM1 controls', () => {
  const c = Object.assign({}, L.DEFAULT_CFG); assert.strictEqual(c.profile, 'stock');
  assert.deepStrictEqual(L.decode([0x9f, 53, 100], c, {}), { type: 'note', on: true, note: 53, vel: 100, ch: 16 });
  assert.deepStrictEqual(L.decode([0x9e, 0, 100], c, {}), { type: 'note', on: true, note: 0, vel: 100, ch: 15 });
  assert.strictEqual(L.decode([0xbf, 16, 65], c, {}).type, 'other', 'stock mode does not infer a RemoteFM1 encoder');
});
t('keys: channel 16, note 53 = key 0 (F3), 79 = key 26; 80 rejected', () => {
  assert.deepStrictEqual(L.decode([0x9f, 53, 100], cfg(), {}), { type: 'key', on: true, note: 53, vel: 100, k: 0 });
  assert.strictEqual(L.decode([0x8f, 79, 0], cfg(), {}).on, false); assert.strictEqual(L.decode([0x9f, 80, 100], cfg(), {}).type, 'unknown');
  assert.strictEqual(L.decode([0x9f, 60, 0], cfg(), {}).on, false, 'velocity 0 = off');
});
t('all 27 FM-1 notes decode Note On and Note Off on channel 16', () => {
  for (let note = 53; note <= 79; note++) {
    const key = note - 53;
    const on = L.decode([0x9f, note, 100], cfg(), {});
    assert.deepStrictEqual(on, { type: 'key', on: true, note, vel: 100, k: key });
    const off = L.decode([0x8f, note, 0], cfg(), {});
    assert.strictEqual(off.type, 'key', `Note Off ${note} was not decoded as a key`);
    assert.strictEqual(off.on, false, `Note Off ${note} remained on`);
    assert.strictEqual(off.k, key, `Note Off ${note} selected the wrong key`);
  }
});
t('M55 firmware profile: all 27 channel-1 keys decode at every firmware octave shift (-2..+2)', () => {
  const c = Object.assign({}, cfg(), { profile: 'm55' });
  for (let octave = -2; octave <= 2; octave++) {
    for (let key = 0; key < 27; key++) {
      const note = 53 + key + 12 * octave;
      assert.deepStrictEqual(L.decode([0x90, note, 100], c, {}), { type: 'key', on: true, note, vel: 100 });
      const off = L.decode([0x80, note, 0], c, {});
      assert.deepStrictEqual([off.type, off.on, off.note], ['key', false, note]);
      const zero = L.decode([0x90, note, 0], c, {});
      assert.deepStrictEqual([zero.type, zero.on, zero.note], ['key', false, note]);
    }
  }
});
t('M55 firmware profile: channel-1 notes outside the 27-key range remain ordinary MIDI notes', () => {
  const c = Object.assign({}, cfg(), { profile: 'm55' });
  assert.deepStrictEqual(L.decode([0x90, 28, 90], c, {}), { type: 'note', on: true, note: 28, vel: 90, ch: 1 });
  assert.deepStrictEqual(L.decode([0x90, 104, 90], c, {}), { type: 'note', on: true, note: 104, vel: 90, ch: 1 });
  assert.deepStrictEqual(L.decode([0x9f, 60, 90], c, {}), { type: 'note', on: true, note: 60, vel: 90, ch: 16 });
});
t('M55 firmware profile: panel buttons and relative-64 encoders use channel 15', () => {
  const c = Object.assign({}, cfg(), { profile: 'm55', mode: 'rel64' });
  assert.deepStrictEqual(L.decode([0x9e, 0, 127], c, {}), { type: 'btn', name: 'OCT-', on: true });
  assert.deepStrictEqual(L.decode([0x8e, 0, 0], c, {}), { type: 'btn', name: 'OCT-', on: false });
  const right = L.decode([0xbe, 19, 65], c, {});
  const left = L.decode([0xbe, 19, 63], c, {});
  assert.deepStrictEqual([right.type, right.name, right.delta, right.mode], ['enc', 'k1', 1, 'rel64']);
  assert.deepStrictEqual([left.type, left.name, left.delta, left.mode], ['enc', 'k1', -1, 'rel64']);
});
t('M55 firmware and RemoteFM1 key channels remain separate profiles', () => {
  const m55 = Object.assign({}, cfg(), { profile: 'm55' });
  const remote = Object.assign({}, cfg(), { profile: 'remotefm1' });
  assert.strictEqual(L.decode([0x90, 60, 100], m55, {}).type, 'key');
  assert.strictEqual(L.decode([0x9f, 60, 100], m55, {}).type, 'note');
  assert.strictEqual(L.decode([0x90, 60, 100], remote, {}).type, 'note');
  assert.strictEqual(L.decode([0x9f, 60, 100], remote, {}).type, 'key');
});
t('buttons: channel 15, all 14 ids', () => { L.BUTTONS.forEach((n, i) => assert.strictEqual(L.decode([0x9e, i, 127], cfg(), {}).name, n)); assert.strictEqual(L.decode([0x9e, 14, 127], cfg(), {}).type, 'unknown'); });
t('encoders absolute: first value = no delta, then differences; relative: two\'s complement', () => {
  const st = {}; assert.strictEqual(L.decode([0xbf, 19, 60], cfg(), st).delta, 0); assert.strictEqual(L.decode([0xbf, 19, 63], cfg(), st).delta, 3);
  assert.strictEqual(L.decode([0xbf, 19, 61], cfg(), st).delta, -2); assert.strictEqual(L.decode([0xbf, 19, 61], cfg(), st).name, 'k1');
  const c = cfg(); c.mode = 'rel'; assert.strictEqual(L.decode([0xbf, 16, 2], c, {}).delta, 2); assert.strictEqual(L.decode([0xbf, 16, 126], c, {}).delta, -2);
});
t('encoders RemoteFM1 rel64: value 64+d, e=0..6, default config', () => {
  const c = cfg(); c.mode = 'rel64';
  assert.strictEqual(L.decode([0xbe, 16, 65], c, {}).delta, 1); assert.strictEqual(L.decode([0xbe, 18, 60], c, {}).delta, -4);
  assert.strictEqual(L.decode([0xbe, 18, 60], c, {}).name, 'presets'); assert.strictEqual(L.decode([0xbe, 17, 64 + 63], c, {}).name, 'algorithm');
});
t('stock MIDI learn defaults to absolute CC; RemoteFM1 uses its configured relative mode', () => {
  const c = L.state.cfg, old = { profile: c.profile, mode: c.mode, learnMode: c.learnMode };
  c.profile = 'stock'; c.mode = 'rel64'; c.learnMode = 'abs';
  assert.strictEqual(L.learnFrom([0xb0, 75, 64], 'k1').mode, 'abs');
  c.learnMode = 'rel'; assert.strictEqual(L.learnFrom([0xb0, 75, 64], 'k1').mode, 'rel');
  c.profile = 'remotefm1'; c.mode = 'rel64'; assert.strictEqual(L.learnFrom([0xb0, 75, 64], 'k1').mode, 'rel64');
  Object.assign(c, old);
});
t('MIDI learn: cc -> encoder (abs), note -> button, learned entry wins over the RemoteFM1 map, relearn replaces', () => {
  L.state.cfg.learnMode = 'abs';
  const c = cfg(); assert.strictEqual(L.learnFrom([0xb0, 74, 10], 'k1').name, 'k1');
  assert.strictEqual(L.learnFrom([0xb0, 74, 10], 'k1').mode, 'abs', 'learn stores selected absolute mode'); assert.strictEqual(L.learnFrom([0x80, 60, 0], 'ARP'), null, 'note off is not learnable');
  assert.strictEqual(L.learnFrom([0xf8], 'k1'), null); assert.strictEqual(L.learnFrom([0xb0, 1, 5], 'nope'), null);
  L.addLearned(c, L.learnFrom([0xb0, 74, 10], 'k1')); L.addLearned(c, L.learnFrom([0x90, 36, 100], 'ARP'));
  const st = {}; assert.strictEqual(L.decode([0xb0, 74, 60], c, st).delta, 0); const e = L.decode([0xb0, 74, 63], c, st);
  assert.deepStrictEqual([e.type, e.name, e.delta, e.learned], ['enc', 'k1', 3, true]);
  assert.deepStrictEqual(L.decode([0x90, 36, 100], c, st), { type: 'btn', name: 'ARP', on: true, learned: true }); assert.strictEqual(L.decode([0x80, 36, 0], c, st).on, false);
  L.addLearned(c, L.learnFrom([0xb0, 71, 0], 'k1')); assert.strictEqual(c.learned.filter(m => m.name === 'k1').length, 1, 'one entry per control'); assert.strictEqual(L.decode([0xb0, 74, 5], c, {}).type, 'other', 'old number no longer mapped');
  assert.strictEqual(L.learn(' <img src=x onerror=alert(1)> '), false, 'learn target whitelist rejects markup'); assert.strictEqual(L.learn('k1'), true); L.learn(null);
  assert.strictEqual(L.learnFrom(new Uint8Array([0xb0, 74, 12]), 'k2').name, 'k2', 'Web MIDI Uint8Array messages are accepted');
  assert.strictEqual(L.validEncoderOrder(['select', 'algorithm', 'presets', 'k1', 'k2', 'k3', 'k4']), true);
  assert.strictEqual(L.validEncoderOrder(['select', '<img>', 'presets', 'k1', 'k2', 'k3', 'k4']), false, 'encoder-order prompt rejects markup');
  assert.strictEqual(L.validEncoderOrder(['select', 'select', 'presets', 'k1', 'k2', 'k3', 'k4']), false, 'encoder order must not contain duplicates');
  const k = cfg(); L.addLearned(k, { src: 'cc', ch: 16, num: 17, name: 'k2', mode: 'rel64' }); assert.strictEqual(L.decode([0xbf, 17, 66], k, {}).name, 'k2', 'learned wins on a channel that normally carries other messages');
  L.state.cfg.profile = 'remotefm1'; L.state.cfg.mode = 'rel64'; const learnedRel = L.learnFrom([0xb0, 75, 65], 'k3'); assert.strictEqual(learnedRel.mode, 'rel64', 'RemoteFM1 learn stores relative-64 mode'); L.state.cfg.profile = 'stock'; L.addLearned(k, learnedRel); assert.strictEqual(L.decode([0xb0, 75, 65], k, {}).delta, 1, 'learned relative-64 encoder preserves detent');
});
t('MIDI output: bytes, no crash without ports, fan-out to FM-1 ports only', () => {
  assert.deepStrictEqual(L.bytesFor('on', 1, 60, 100), [0x90, 60, 100]); assert.deepStrictEqual(L.bytesFor('cc', 16, 7, 127), [0xbf, 7, 127]); assert.deepStrictEqual(L.bytesFor('pc', 3, 5), [0xc2, 5]);
  L.state.outs = []; assert.strictEqual(L.send([0x90, 60, 100]), 0);
  const got = []; L.state.outs = [{ id: 'out-fm1', name: 'FM-1', fm1: true, state: 'connected', port: { send: (b) => got.push(['fm1', b]) } }, { id: 'out-iac', name: 'IAC', fm1: false, state: 'connected', port: { send: (b) => got.push(['iac', b]) } }];
  L.state.cfg.outputId = 'out-fm1';
  assert.strictEqual(L.send([0xb0, 7, 9], true), 1); assert.deepStrictEqual(got, [['fm1', [0xb0, 7, 9]]]); assert.strictEqual(L.send([0xb0, 7, 9]), 1, 'default send uses only the explicitly selected output');
  assert.strictEqual(L.send([0xb0, 7, 9], 'all'), 2, 'broadcast requires an explicit all-target argument');
  got.length = 0; assert.strictEqual(L.allNotesOff(1, 'out-fm1'), 1); assert.deepStrictEqual(got, [['fm1', [0xb0, 123, 0]]], 'all-notes-off targets only the selected FM-1 output');
  got.length = 0; assert.strictEqual(L.allNotesOff(1, 'out-iac'), 0); assert.deepStrictEqual(got, [], 'FM-1 All Notes Off must not target an unrelated MIDI output');
  got.length = 0;
  L.state.cfg.outputId = 'out-iac';
  assert.strictEqual(L.noteOn(2, 64, 88, true, 'out-fm1'), 1, 'captured FM-1 route can be addressed independently of current selection');
  L.state.cfg.outputId = 'out-fm1';
  assert.strictEqual(L.noteOff(2, 64, true, 'out-fm1'), 1, 'Note Off can use captured output and channel after selection changes');
  assert.deepStrictEqual(got, [['fm1', [0x91, 64, 88]], ['fm1', [0x81, 64, 0]]], 'captured route pairing never leaks to the newly selected non-FM-1 port');
  got.length = 0; assert.strictEqual(L.sendKeyLed(0, true, 16), 1); assert.deepStrictEqual(got, [['fm1', [0x9f, 0, 127]]], 'stock V16 key LED on uses note 0 on Effect Ch');
  got.length = 0; assert.strictEqual(L.sendKeyLed(26, false, 16), 1); assert.deepStrictEqual(got, [['fm1', [0x8f, 26, 0]]], 'stock V16 key LED off uses Note Off 26');
  assert.strictEqual(L.sendKeyLed(27, true, 16), 0, 'key LED index is bounded to 0..26');
  L.state.cfg.profile = 'remotefm1'; assert.strictEqual(L.sendKeyLed(0, true, 16), 0, 'stock V16 key LED messages are blocked in RemoteFM1 mode'); L.state.cfg.profile = 'stock';
  got.length = 0; assert.strictEqual(L.noteOn(1, 60, 100, true), 1); assert.deepStrictEqual(got, [['fm1', [0x90, 60, 100]]], 'test-note routing can be restricted to FM-1');
  got.length = 0; assert.strictEqual(L.noteOn(1, 65, 90, false, 'out-iac'), 1); assert.strictEqual(L.noteOff(1, 65, false, 'out-iac'), 1);
  assert.deepStrictEqual(got, [['iac', [0x90, 65, 90]], ['iac', [0x80, 65, 0]]], 'generic MIDI OUT can target a selected non-FM-1 port');
  assert.strictEqual(L.escapeHTML('<img src=x onerror=1> &\"'), '&lt;img src=x onerror=1&gt; &amp;&quot;'); L.state.outs = [];
});
t('MASTER 14-bit CC7/CC39, pitch bend, other channel notes', () => {
  const st = {}; L.decode([0xb0, 7, 127], cfg(), st); const m = L.decode([0xb0, 39, 127], cfg(), st); assert(Math.abs(m.value - 1) < 1e-9);
  assert.strictEqual(L.decode([0xe0, 0, 64], cfg(), {}).value, 0); assert.strictEqual(L.decode([0x90, 60, 90], cfg(), {}).type, 'note');
});

t('MIDI port labels remain raw data and are escaped only at HTML rendering sinks', () => {
  const hostile = '<img src=x onerror=alert(1)> & "FM-1"';
  const input = { id: 'in-x', name: hostile, state: 'connected', onmidimessage: null };
  const output = { id: 'out-x', name: hostile, state: 'connected', send() {} };
  L.state.cfg.inputId = '';
  L.state.cfg.outputId = '';
  L.state.access = { inputs: new Map([[input.id, input]]), outputs: new Map([[output.id, output]]) };
  L.refreshPorts();
  assert.strictEqual(L.state.ports[0].name, hostile, 'input label is retained as raw data');
  assert.strictEqual(L.state.outs[0].name, hostile, 'output label is retained as raw data');
  const ui = require('fs').readFileSync(require.resolve('../web/ui.js'), 'utf8');
  assert(ui.includes('FM1LINK.escapeHTML(p.name)'), 'input option label is escaped at its HTML sink');
  assert(ui.includes("options(L.outs || [], c.outputId || '', 'kies MIDI-uitgang')") && ui.includes('FM1LINK.escapeHTML(p.name)'), 'output dropdown labels are escaped at their HTML sink');
  assert(ui.includes('FM1LINK.escapeHTML(p.hint)') && ui.includes('FM1LINK.escapeHTML(p.state)'), 'all dynamic option label fields are escaped');
  L.state.access = null; L.state.ports = []; L.state.outs = [];
  L.state.cfg.inputId = ''; L.state.cfg.outputId = '';
});


t('iOS fallback points to MIDIWeb Browser and requires runtime Web MIDI detection', () => {
  const ui = require('fs').readFileSync(require.resolve('../web/ui.js'), 'utf8');
  assert(ui.includes('MIDIWeb Browser'), 'iOS guidance names the Apple WebMIDI browser');
  assert(ui.includes('https://apps.apple.com/gb/app/midiweb-browser/id6757226617'), 'iOS guidance links the MIDIWeb Browser app');
  assert(ui.includes('https://midiweb.app'), 'iOS guidance links the MIDIWeb project');
  const link = require('fs').readFileSync(require.resolve('../web/fm1link.js'), 'utf8');
  assert(ui.includes('FM1LINK.midiEnvironment'), 'UI renders runtime capability diagnostics');
  assert(link.includes('navigator.requestMIDIAccess'), 'MIDI permission is requested only when the runtime exposes Web MIDI');
});
t('webplayer MIDI OUT targets the selected generic MIDI output, not only a named FM-1', () => {
  const ui = require('fs').readFileSync(require.resolve('../web/ui.js'), 'utf8');
  assert(ui.includes('function selectedOutputId()'), 'generic selected output resolver exists');
  assert(ui.includes('FM1LINK.noteOn(channel, n, v, false, outputId)'), 'sequencer MIDI OUT supports a selected generic MIDI destination');
  assert(ui.includes('FM1LINK.noteOn(e.midiOutChannel, note, vel || 100, false, e.midiOutPortId)'), 'virtual keyboard MIDI OUT supports a selected generic MIDI destination');
  assert(ui.includes('MIDI I/O · FM-1 LINK'), 'diagnostics expose MIDI I/O status');
  assert(ui.includes('mon-collapse'), 'diagnostics panel can be collapsed to keep the keyboard visible');
});
t('platform hints identify iOS/iPadOS and browser family without asserting the rendering engine', () => {
  assert.deepStrictEqual(L.platformInfo('Mozilla/5.0 (iPhone; CPU iPhone OS 17_0 like Mac OS X) AppleWebKit/605.1.15 CriOS/120.0 Mobile/15E148', 5),
    { os: 'ios', browser: 'chrome-ios', engine: 'unknown' });
  assert.deepStrictEqual(L.platformInfo('Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15) AppleWebKit/605.1.15 Version/17.0 Safari/605.1.15', 5),
    { os: 'ios', browser: 'safari-ios', engine: 'unknown' }, 'iPad desktop-class UA is identified through touch points');
  assert.deepStrictEqual(L.platformInfo('Mozilla/5.0 (Linux; Android 14) AppleWebKit/537.36 Chrome/120.0 Mobile Safari/537.36', 5),
    { os: 'android', browser: 'chrome-android', engine: 'unknown' });
});
t('MIDI environment distinguishes secure context, Web MIDI API and Permissions Policy', () => {
  const android = { userAgent: 'Mozilla/5.0 (Linux; Android 14) AppleWebKit/537.36 Chrome/120.0 Mobile Safari/537.36', maxTouchPoints: 5, isSecureContext: true, requestMIDIAccess() {} };
  const ok = L.midiEnvironment(android);
  assert.strictEqual(ok.reason, null); assert.strictEqual(ok.hasWebMidi, true); assert.strictEqual(ok.secureContext, true);
  assert.strictEqual(L.midiEnvironment(Object.assign({}, android, { isSecureContext: false })).reason, 'insecure');
  assert.strictEqual(L.midiEnvironment(Object.assign({}, android, { permissionsPolicy: { allowsFeature: () => false } })).reason, 'policy');
  const ios = L.midiEnvironment({ userAgent: 'Mozilla/5.0 (iPhone; CPU iPhone OS 17_0 like Mac OS X) AppleWebKit/605.1.15 CriOS/120.0 Mobile/15E148', isSecureContext: true });
  assert.strictEqual(ios.reason, 'ios');
});
t('default MIDI port selection prefers one FM-1 port and otherwise only auto-selects a single device', () => {
  assert.strictEqual(L.chooseDefaultPort([{ id: 'a', fm1: false, state: 'connected' }, { id: 'b', fm1: true, state: 'connected' }]), 'b');
  assert.strictEqual(L.chooseDefaultPort([{ id: 'a', fm1: false, state: 'connected' }]), 'a');
  assert.strictEqual(L.chooseDefaultPort([{ id: 'a', fm1: false, state: 'connected' }, { id: 'b', fm1: false, state: 'connected' }]), '');
  assert.strictEqual(L.chooseDefaultPort([{ id: 'a', fm1: true, state: 'disconnected' }]), '');
});
t('Android and desktop Chrome remain the primary browser-family targets', () => {
  assert.strictEqual(L.platformInfo('Mozilla/5.0 (Linux; Android 14) AppleWebKit/537.36 Chrome/130.0 Mobile Safari/537.36', 5).browser, 'chrome-android');
  assert.strictEqual(L.platformInfo('Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 Chrome/130.0 Safari/537.36', 0).browser, 'chrome');
});



t('visible connection HUD separates audio from MIDI and exposes MIDI traffic counters', () => {
  const fs = require('fs');
  const html = fs.readFileSync(require.resolve('../web/index.html'), 'utf8');
  const css = fs.readFileSync(require.resolve('../web/style.css'), 'utf8');
  const ui = fs.readFileSync(require.resolve('../web/ui.js'), 'utf8');
  const link = fs.readFileSync(require.resolve('../web/fm1link.js'), 'utf8');
  assert(html.includes('id="audio-status"') && html.includes('id="midi-status"'), 'audio and MIDI have separate persistent status labels');
  assert(html.includes('MIDI VERBINDEN'), 'the connection action is clearly labelled');
  assert(html.includes('id="btn-audio-resume"') && ui.includes("$('#btn-audio-resume').addEventListener('click'") && ui.includes('resumeButton.hidden'), 'suspended iOS/Android audio has a user-gesture resume control');
  assert(css.includes('.hud-btn[hidden]'), 'the resume control remains hidden until audio is interrupted');
  assert(ui.includes('function updateConnectionStatus()'), 'connection status has one update path');
  assert(ui.includes('audioStatus.textContent') && ui.includes('midiStatus.textContent'), 'audio and MIDI status are updated independently');
  assert(ui.includes('RX ' + "' + L.rxCount") && ui.includes('TX ' + "' + L.txCount"), 'diagnostics render RX/TX counters');
  assert(link.includes('L.rxCount++') && link.includes('L.txCount += n'), 'MIDI input and successful output messages are counted');
  assert(css.includes('#midi-status') && css.includes('#audio-status') && css.includes('opacity: 1'), 'the connection HUD remains legible without hover');
});


t('M55 hardware keys bypass the WebPlayer octave transposer because firmware already shifts notes', () => {
  const ui = require('fs').readFileSync(require.resolve('../web/ui.js'), 'utf8');
  assert(ui.includes('function pressNote(id, phys, vel, routeMidi, exactPitch)'), 'pressNote supports verbatim external MIDI pitch');
  assert(ui.includes("FM1LINK.state.cfg.profile === 'm55'"), 'only the M55 hardware profile opts into exact-pitch input');
  assert(ui.includes('const note = exactPitch ? phys : phys + 12 * S.oct'), 'M55 key events are not transposed a second time');
});
t('WebPlayer exposes distinct STOCK, M55 firmware and RemoteFM1 protocol profiles', () => {
  const ui = require('fs').readFileSync(require.resolve('../web/ui.js'), 'utf8');
  assert(ui.includes('<option value="stock"'), 'generic STOCK MIDI profile remains available');
  assert(ui.includes('<option value="m55"') && ui.includes('>M55 FIRMWARE</option>'), 'native M55 firmware profile is explicit');
  assert(ui.includes('<option value="remotefm1"') && ui.includes('>REMOTE FM1</option>'), 'RemoteFM1 remains a separate profile');
  assert(ui.includes("e.target.value === 'm55' ? 'm55'"), 'profile selection persists the M55 profile');
  assert(ui.includes('channel-1 keys + channel-15 panel map'), 'the UI explains the M55 channel map');
  assert(ui.includes('separate channel-16 key map'), 'the UI distinguishes RemoteFM1 key channel');
});
t('event log stores timestamped categories and enforces a bounded buffer', () => {
  L.state.clearEventLog(); L.state.logEvent('IN', '90 3c 64');
  assert.strictEqual(L.state.events.length, 1); assert.strictEqual(L.state.events[0].category, 'IN');
  assert(!Number.isNaN(Date.parse(L.state.events[0].at)), 'timestamp is ISO-compatible');
  for (let i = 0; i < 510; i++) L.state.logEvent('APP', 'event ' + i);
  assert.strictEqual(L.state.events.length, 500); assert.strictEqual(L.state.droppedEvents, 11);
  L.state.clearEventLog(); assert.strictEqual(L.state.events.length, 0);
});
t('event console markup and UI expose filtering and full-session copy', () => {
  const fs = require('fs'); const html = fs.readFileSync(require.resolve('../web/index.html'), 'utf8');
  const css = fs.readFileSync(require.resolve('../web/style.css'), 'utf8'); const ui = fs.readFileSync(require.resolve('../web/ui.js'), 'utf8');
  assert(html.includes('id="event-console"') && html.includes('id="event-lines"'));
  assert(html.includes('id="event-copy"') && html.includes('id="event-filter"'));
  assert(html.includes('id="event-console"') && html.includes('id="btn-eventlog"'));
  assert(html.includes('id="event-console" class="event-console" aria-label="Eventconsole" hidden'), 'event log is fully hidden by default');
  assert(css.includes('.event-console[hidden]') && css.includes('bottom:max(10px'), 'event log opens as a safe-area-aware bottom drawer');
  assert(ui.includes('function setEventConsoleOpen(open)') && ui.includes("eventButton.setAttribute('aria-expanded'"), 'event log has one explicit accessible open/close control');
  assert(ui.includes('navigator.clipboard.writeText(payload)'));
  assert(ui.includes('event-copy-fallback') && ui.includes('SELECTEER LOG'), 'iOS fallback leaves a selectable textarea when programmatic copy is unavailable');
  assert(ui.includes('M55 Pocket WebPlayer session log') && ui.includes('selectedInput=') && ui.includes('audio='), 'copied session log includes browser, MIDI-port and audio context metadata');
  assert(ui.includes("header + '\\n' +") && ui.includes("].join('\\n')"), 'diagnostic export header and event rows are newline-delimited');
  assert(ui.includes('FM1LINK.state.events || []'), 'copy uses the full unfiltered event buffer');
  assert(ui.includes(".join('\\n')"), 'event display and copied log use actual newline separators');
  assert(ui.includes('VIRTUAL NOTE ON') && ui.includes('VIRTUAL NOTE OFF'), 'local keyboard events are recorded');
  assert(ui.includes('function logEvent(category, detail)') && ui.includes('drawEventConsole(); }'), 'application events refresh the visible console immediately');
  assert(ui.includes("$('#event-button-count').textContent = String(events.length)"), 'event count stays current while the panel is hidden');
  assert(ui.includes('AudioContext status') && ui.includes('processorerror'), 'audio lifecycle and worklet failures are recorded');
  assert(ui.includes("logEvent('APP', 'PATCH geladen") && ui.includes("logEvent('APP', 'TRANSPORT "), 'patch and transport actions are logged');
  assert(ui.includes(".join('\\n')"), 'event rows use real newline characters');
  assert(ui.includes("logEvent('APP', 'MASTER "), 'master control changes are logged');
});

t('stock profile warns once when RemoteFM1-compatible panel traffic appears on channel 15', () => {
  L.state.cfg.profile = 'stock'; L.state.panelProfileHinted = false; L.state.clearEventLog();
  L.handle([0x9E, 2, 127], 'M55 test');
  L.handle([0xBE, 16, 65], 'M55 test');
  const hints = L.state.events.filter(e => e.category === 'LINK' && e.detail.includes('Panel-MIDI'));
  assert.strictEqual(hints.length, 1, 'profile hint is emitted only once per session');
  assert(L.state.events.some(e => e.category === 'IN' && e.detail.includes('9e 02 7f')), 'raw panel input remains visible');
  L.state.cfg.profile = 'stock';
});

console.log(`\n${pass} tests passed`);
