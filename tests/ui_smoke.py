#!/usr/bin/env python3
"""Headless Chromium test of web/: audio starts, keys sound, every mode renders, SEQ/ARP run, no console errors. usage: ui_smoke.py <web dir or html url> <outdir>"""
import sys, threading, http.server, socketserver, functools, pathlib, json
from playwright.sync_api import sync_playwright
src, out = sys.argv[1], pathlib.Path(sys.argv[2]); out.mkdir(parents=True, exist_ok=True)
httpd = None
if not src.startswith('http'):
    d = pathlib.Path(src); root = str(d if d.is_dir() else d.parent)
    class Q(http.server.SimpleHTTPRequestHandler):
        def __init__(self, *a, **k): super().__init__(*a, directory=root, **k)
        def log_message(self, *a): pass
    httpd = socketserver.TCPServer(('127.0.0.1', 0), Q); threading.Thread(target=httpd.serve_forever, daemon=True).start()
    url = f'http://127.0.0.1:{httpd.server_address[1]}/' + ('' if d.is_dir() else d.name)
else: url = src
res = {}; errs = []
with sync_playwright() as p:
    b = p.chromium.launch(args=['--autoplay-policy=no-user-gesture-required'])
    pg = b.new_page(viewport={'width': 844, 'height': 390}, device_scale_factor=2, has_touch=True)
    pg.on('console', lambda m: errs.append(m.text) if m.type == 'error' else None); pg.on('pageerror', lambda e: errs.append(str(e)))
    pg.goto(url); pg.wait_for_timeout(500)
    res['event_log_hidden_initially'] = pg.evaluate("document.getElementById('event-console').hidden")
    pg.evaluate("document.getElementById('btn-eventlog').click()")
    res['event_log_opens_on_request'] = pg.evaluate("!document.getElementById('event-console').hidden && document.getElementById('btn-eventlog').getAttribute('aria-expanded') === 'true'")
    pg.evaluate("document.getElementById('event-toggle').click()")
    res['event_log_closes_on_request'] = pg.evaluate("document.getElementById('event-console').hidden && document.getElementById('btn-eventlog').getAttribute('aria-expanded') === 'false'")
    pg.screenshot(path=out / '00-start.png')
    pg.mouse.click(400, 200); pg.wait_for_timeout(1200)
    res['audio_state'] = pg.evaluate("A.ctx && A.ctx.state")
    res['keys'] = pg.evaluate("[document.querySelectorAll('.white-key').length, document.querySelectorAll('.black-key').length]")
    res['patches'] = pg.evaluate("M55_PATCHES.length")
    res['factory_patch_count'] = res['patches'] - 1
    # play a chord through the real pointer path and read the engine meter
    box = pg.evaluate("(()=>{const r=document.querySelector('.white-key[data-note=\"60\"]').getBoundingClientRect();return [r.x+r.width/2,r.y+r.height*0.8]})()")
    pg.mouse.move(*box); pg.mouse.down(); pg.wait_for_timeout(700)
    res['env_while_held'] = pg.evaluate("Math.max(0,...A.meter.env)")
    res['scope_peak'] = pg.evaluate("Math.max(...Array.from(A.meter.scope).map(Math.abs))")
    pg.screenshot(path=out / '01-home-keyheld.png'); pg.mouse.up()
    def snap(name, js):
        pg.evaluate(js); pg.wait_for_timeout(250); pg.screenshot(path=out / f'{name}.png')
    for m in ['EDIT', 'ENV', 'LFO', 'FX', 'GLO', 'ARP', 'SEQ']:
        snap('10-' + m.lower(), f"M55APP.pressFn('{m}')")
    snap('11-edit-vcf', "M55APP.S.mode='EDIT';M55APP.S.page=0;M55APP.S.modIdx=M55MODEL.activeModules(M55APP.S.patch,M55APP.S.ctl).indexOf('VCF')")
    snap('12-list', "M55APP.S.mode='HOME';M55APP.pressFn('SEL')")
    pg.evaluate("M55APP.pressFn('SEL')")
    # sequencer: Pop Corn + PLAY; count scheduled steps and measure timing of real step events
    pg.evaluate("M55APP.loadPatch(3);M55APP.pressFn('SEQ');M55APP.S.seqKind='pattern';M55APP.S.seqSelect=false"); pg.wait_for_timeout(200)
    pg.evaluate("window.__steps=[];const o=M55APP.tr.o.onStep;M55APP.tr.o.onStep=(s)=>{window.__steps.push(s.when);o(s)};0")
    pg.evaluate("M55APP.pressFn('PLAY')"); pg.wait_for_timeout(2500)
    st = pg.evaluate("window.__steps"); gaps = [round(b-a,4) for a,b in zip(st,st[1:])]
    res['seq_steps'] = len(st); res['seq_gap_min_max'] = [min(gaps), max(gaps)] if gaps else None
    res['seq_env_max'] = pg.evaluate("Math.max(0,...A.meter.env)")
    pg.screenshot(path=out / '20-seq-playing.png')
    # Pattern BPM focus: ENV is scoped to the Pattern editor; K1 adjusts tempo,
    # SEL exits focus and restores step-note editing without stopping transport.
    res['seq_bpm_focus'] = pg.evaluate("""(() => {
      const before = M55APP.S.patch.seq.bpm;
      M55APP.pressFn('SEL');
      M55APP.pressFn('ENV');
      const focusFromSettings = M55APP.S.seqBpmFocus;
      // ENV is a mode button outside Pattern editor page 0; re-enter SEQ explicitly.
      M55APP.pressFn('SEQ');
      M55APP.pressFn('SEL');
      M55APP.pressFn('ENV');
      const focus = M55APP.S.seqBpmFocus;
      const focusKey = M55APP.layout().keys[0];
      M55APP.turnK(0, 1 / 270);
      const after = M55APP.S.patch.seq.bpm;
      const runningDuringFocus = M55APP.S.ctl.SEQ;
      M55APP.pressFn('SEL');
      const exited = !M55APP.S.seqBpmFocus;
      const editorKey = M55APP.layout().keys[0];
      M55APP.pressFn('PLAY');
      M55APP.pressFn('ENV');
      M55APP.loadPatch(3);
      const clearedOnLoad = !M55APP.S.seqBpmFocus;
      const editorKeyAfterLoad = M55APP.layout().keys[0];
      return {before, after, focusFromSettings, focus, focusKey, runningDuringFocus,
        exited, editorKey, loadedPatchClearsFocus: clearedOnLoad,
        editorKeyAfterLoad};
    })()""")
    # BPM focus lifecycle: HOME, preset changes, SEQ exit/re-entry and reachable Pattern/960 selection.
    res['seq_bpm_lifecycle'] = pg.evaluate("""(() => {
      M55APP.loadPatch(3);
      M55APP.S.seqKind = 'pattern';
      M55APP.pressFn('SEQ'); M55APP.pressFn('SEL'); M55APP.pressFn('ENV');
      const homeFocused = M55APP.S.seqBpmFocus;
      M55APP.pressFn('HOME');
      const home = {wasFocused:homeFocused, mode:M55APP.S.mode, focus:M55APP.S.seqBpmFocus};

      M55APP.loadPatch(3);
      M55APP.S.seqKind = 'pattern';
      M55APP.pressFn('SEQ'); M55APP.pressFn('SEL'); M55APP.pressFn('ENV');
      const presetBefore = M55APP.S.idx;
      M55APP.encStep('presets', 1);
      const preset = {before:presetBefore, after:M55APP.S.idx, mode:M55APP.S.mode,
        focus:M55APP.S.seqBpmFocus, key:M55APP.layout().keys[0]};

      M55APP.loadPatch(3);
      M55APP.S.seqKind = 'pattern';
      M55APP.pressFn('SEQ'); M55APP.pressFn('SEL'); M55APP.pressFn('ENV');
      const exitWasFocused = M55APP.S.seqBpmFocus;
      M55APP.pressFn('SEQ');
      const exit = {wasFocused:exitWasFocused, mode:M55APP.S.mode, focus:M55APP.S.seqBpmFocus};
      M55APP.pressFn('SEQ');
      const reentry = {mode:M55APP.S.mode, selector:M55APP.S.seqSelect, focus:M55APP.S.seqBpmFocus};
      M55APP.encStep('algorithm', 1);
      const s960 = {kind:M55APP.S.seqKind, focus:M55APP.S.seqBpmFocus};
      M55APP.encStep('algorithm', 1);
      const pattern = {kind:M55APP.S.seqKind, focus:M55APP.S.seqBpmFocus};
      return {home, preset, exit, reentry, s960, pattern};
    })()""")
    # arp: hold C major, switch ARP on
    pg.evaluate("M55APP.pressFn('ARP')"); pg.evaluate("M55APP.S.patch.arp.on=false")
    pg.evaluate("M55APP.pressNote('a',60);M55APP.pressNote('b',64);M55APP.pressNote('c',67)")
    pg.evaluate("window.__steps=[];M55APP.S.page=0;M55APP.turnK(3,1)"); pg.wait_for_timeout(1500)
    res['arp_on'] = pg.evaluate("M55APP.S.patch.arp.on"); res['arp_steps'] = pg.evaluate("window.__steps.length")
    pg.screenshot(path=out / '21-arp-playing.png')
    pg.evaluate("M55APP.releaseNote('a');M55APP.releaseNote('b');M55APP.releaseNote('c')")
    # Moog 960 mode (Karn Evil 9)
    pg.evaluate("M55APP.loadPatch(10);M55APP.pressFn('SEQ');M55APP.S.seqKind='960';M55APP.S.seqSelect=false"); pg.wait_for_timeout(200)
    pg.evaluate("window.__steps=[];const o2=M55APP.tr.o.onStep;M55APP.tr.o.onStep=(s)=>{window.__steps.push(s.when);o2(s)};0")
    pg.evaluate("M55APP.pressFn('PLAY')"); pg.wait_for_timeout(2200)
    res['s960_kind'] = pg.evaluate("M55APP.S.seqKind"); res['s960_running'] = pg.evaluate("M55APP.S.ctl.S960")
    res['s960_steps'] = pg.evaluate("window.__steps.length"); pg.screenshot(path=out / '22-s960-playing.png')
    pg.evaluate("M55APP.pressFn('PLAY')")
    # FM-1 hardware messages through the same handler the Web MIDI port uses
    pg.evaluate("M55APP.loadPatch(0);M55APP.pressFn('HOME')")
    pg.evaluate("M55LINK.handle(new Uint8Array([0x9f, 60, 100]))"); pg.wait_for_timeout(300)
    res['hw_key_held'] = pg.evaluate("M55APP.S.held.length")
    pg.evaluate("M55LINK.handle(new Uint8Array([0x8f, 60, 0]))")
    pg.evaluate("M55LINK.handle(new Uint8Array([0x9e, 5, 127]))"); res['hw_button_mode'] = pg.evaluate("M55APP.S.mode")
    # Encoder messages use the opt-in RemoteFM1 panel map; test them in the LFO page, where K1/K2 are LFO WAVE/RATE.
    pg.evaluate("localStorage.setItem('m55.fm1link', JSON.stringify({profile:'remotefm1'}))")
    pg.reload(); pg.wait_for_load_state('load'); pg.wait_for_timeout(500)
    pg.evaluate("M55APP.pressFn('LFO')")
    pg.evaluate("M55LINK.handle(new Uint8Array([0xbf, 19, 40]))"); before = pg.evaluate("M55APP.S.patch.params.lfoWave+':'+M55APP.S.patch.params.lfoHz")
    pg.evaluate("M55LINK.handle(new Uint8Array([0xbf, 20, 10]))"); pg.evaluate("M55LINK.handle(new Uint8Array([0xbf, 20, 40]))")
    res['hw_encoder_changed'] = before != pg.evaluate("M55APP.S.patch.params.lfoWave+':'+M55APP.S.patch.params.lfoHz")
    # Exercise the complete M55 panel protocol path: physical ENV -> K1 -> SEL.
    pg.evaluate("localStorage.setItem('m55.fm1link', JSON.stringify({profile:'m55', mode:'rel64', encoders:['select','algorithm','presets','k1','k2','k3','k4']}))")
    pg.reload(); pg.wait_for_load_state('load'); pg.wait_for_timeout(500)
    pg.evaluate("M55START()"); pg.wait_for_timeout(300)
    res['hw_bpm_focus'] = pg.evaluate("""(() => {
      M55APP.loadPatch(3);
      M55APP.pressFn('SEQ'); M55APP.pressFn('SEL');
      M55APP.pressFn('PLAY');
      const before = M55APP.S.patch.seq.bpm;
      M55LINK.handle(new Uint8Array([0x9e, 4, 127])); // M55 panel ENV, channel 15
      const focus = M55APP.S.seqBpmFocus;
      const focusKey = M55APP.layout().keys[0];
      M55LINK.handle(new Uint8Array([0xbe, 19, 65])); // M55 K1, CC19, relative +1
      const after = M55APP.S.patch.seq.bpm;
      const running = M55APP.S.ctl.SEQ;
      M55LINK.handle(new Uint8Array([0x9e, 3, 127])); // M55 panel SEL
      const exited = !M55APP.S.seqBpmFocus;
      const editorKey = M55APP.layout().keys[0];
      M55APP.pressFn('PLAY');
      return {before, after, focus, focusKey, running, exited, editorKey};
    })()""")
    pg.evaluate("document.getElementById('btn-midi').click()"); pg.wait_for_timeout(400); res['midi_overlay'] = pg.evaluate("document.getElementById('mon').style.display")
    pg.screenshot(path=out / '23-midi-overlay.png')
    # every preset: load, commit, screenshot HOME
    for i in range(36):
        pg.evaluate(f"M55APP.loadPatch({i});M55APP.S.mode='HOME';M55APP.S.page=0;M55APP.pressFn('HOME')"); pg.wait_for_timeout(120)
        if i in (0, 1, 2, 6, 11, 13, 14, 30, 31, 32, 33, 34, 35): pg.screenshot(path=out / f'30-patch-{i+1:02d}.png')
    # Browser-local user slots: save a distinct marker to all eight slots, reload each slot and verify persistence.
    res['user_slots'] = pg.evaluate("""(() => {
      const results = [];
      for (let slot = 0; slot < 8; slot++) {
        M55APP.loadPatch(slot % 35);
        const marker = 900 + slot * 137;
        M55APP.S.patch.params.cutoff = marker;
        M55APP.pressFn('SAVE');
        M55APP.pressFn('SAVE');
        const raw = localStorage.getItem('m55.user.slot.' + slot);
        const saved = raw ? JSON.parse(raw) : null;
        M55APP.loadPatch(36 + slot);
        results.push({slot, stored: !!saved, savedCutoff: saved && saved.params.cutoff, loadedCutoff: M55APP.S.patch.params.cutoff});
      }
      return results;
    })()""")
    res['stored_preset_index'] = pg.evaluate("localStorage.getItem('m55.preset')")
    assert res['factory_patch_count'] == 35, res
    assert len(res['user_slots']) == 8 and all(x['stored'] and x['savedCutoff'] == x['loadedCutoff'] for x in res['user_slots']), res
    assert res['stored_preset_index'] == '43', res
    # A true document reload must restore the last selected user slot and its saved patch data.
    pg.reload(); pg.wait_for_timeout(500)
    res['reload_persistence'] = pg.evaluate("({idx:M55APP.S.idx, cutoff:M55APP.S.patch.params.cutoff})")
    assert res['reload_persistence'] == {'idx': 43, 'cutoff': 1859}, res
    # Simulate quota/private-mode write failure: the UI must not claim that an overwrite succeeded.
    res['storage_failure'] = pg.evaluate("""(() => {
      M55APP.loadPatch(36);
      M55APP.S.patch.params.cutoff = 1234;
      const original = Storage.prototype.setItem;
      Storage.prototype.setItem = function(key, value) {
        if (key === 'm55.user.slot.0') throw new DOMException('quota exceeded', 'QuotaExceededError');
        return original.call(this, key, value);
      };
      try {
        M55APP.pressFn('SAVE'); M55APP.pressFn('SAVE'); M55APP.pressFn('SAVE');
        const saved = JSON.parse(localStorage.getItem('m55.user.slot.0'));
        return {idx:M55APP.S.idx, savedCutoff:saved.params.cutoff};
      } finally { Storage.prototype.setItem = original; }
    })()""")
    assert res['storage_failure'] == {'idx': 36, 'savedCutoff': 900}, res
    # portrait
    pg.set_viewport_size({'width': 390, 'height': 844}); pg.wait_for_timeout(400); pg.screenshot(path=out / '40-portrait.png')
    res['portrait_transform'] = pg.evaluate("document.getElementById('stage').style.transform")
    b.close()
res['console_errors'] = errs
assert res['audio_state'] == 'running', res
assert res['event_log_hidden_initially'] is True, res
assert res['event_log_opens_on_request'] is True, res
assert res['event_log_closes_on_request'] is True, res
assert res['keys'] == [16, 11], res
assert res['env_while_held'] > 0 and res['scope_peak'] > 0, res
assert res['seq_steps'] > 0, res
assert res['seq_bpm_focus']['focusFromSettings'] is False, res
assert res['seq_bpm_focus']['focus'] is True and res['seq_bpm_focus']['focusKey'] == 'seq.bpm', res
assert res['seq_bpm_focus']['after'] == min(300, res['seq_bpm_focus']['before'] + 1), res
assert res['seq_bpm_focus']['runningDuringFocus'] is True and res['seq_bpm_focus']['exited'] is True, res
assert res['seq_bpm_focus']['editorKey'] == 'seq.note', res
assert res['seq_bpm_focus']['loadedPatchClearsFocus'] is True and res['seq_bpm_focus']['editorKeyAfterLoad'] == 'seq.note', res
assert res['seq_bpm_lifecycle']['home'] == {'wasFocused': True, 'mode': 'HOME', 'focus': False}, res
assert res['seq_bpm_lifecycle']['preset']['after'] == res['seq_bpm_lifecycle']['preset']['before'] + 1, res
assert res['seq_bpm_lifecycle']['preset']['mode'] == 'SEQ' and res['seq_bpm_lifecycle']['preset']['focus'] is False, res
assert res['seq_bpm_lifecycle']['preset']['key'] == 'seq.note', res
assert res['seq_bpm_lifecycle']['exit'] == {'wasFocused': True, 'mode': 'HOME', 'focus': False}, res
assert res['seq_bpm_lifecycle']['reentry'] == {'mode': 'SEQ', 'selector': True, 'focus': False}, res
assert res['seq_bpm_lifecycle']['s960'] == {'kind': '960', 'focus': False}, res
assert res['seq_bpm_lifecycle']['pattern'] == {'kind': 'pattern', 'focus': False}, res
assert res['arp_on'] is True and res['arp_steps'] > 0, res
assert res['s960_kind'] == '960' and res['s960_running'] is True and res['s960_steps'] > 0, res
assert res['hw_key_held'] == 1 and res['hw_encoder_changed'] is True, res
assert res['hw_bpm_focus']['focus'] is True and res['hw_bpm_focus']['focusKey'] == 'seq.bpm', res
assert res['hw_bpm_focus']['after'] == min(300, res['hw_bpm_focus']['before'] + 1), res
assert res['hw_bpm_focus']['running'] is True and res['hw_bpm_focus']['exited'] is True and res['hw_bpm_focus']['editorKey'] == 'seq.note', res
assert res['portrait_transform'], res
assert not errs, errs
(out / 'ui-smoke-results.json').write_text(json.dumps(res, indent=1) + '\n', encoding='utf-8')
print(json.dumps(res, indent=1))
