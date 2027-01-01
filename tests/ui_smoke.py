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
    pg.screenshot(path=out / '00-start.png')
    pg.mouse.click(400, 200); pg.wait_for_timeout(1200)
    res['audio_state'] = pg.evaluate("A.ctx && A.ctx.state")
    res['keys'] = pg.evaluate("[document.querySelectorAll('.white-key').length, document.querySelectorAll('.black-key').length]")
    res['patches'] = pg.evaluate("M55_PATCHES.length")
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
    pg.evaluate("M55APP.loadPatch(3);M55APP.pressFn('SEQ')"); pg.wait_for_timeout(200)
    pg.evaluate("window.__steps=[];const o=M55APP.tr.o.onStep;M55APP.tr.o.onStep=(s)=>{window.__steps.push(s.when);o(s)};0")
    pg.evaluate("M55APP.pressFn('PLAY')"); pg.wait_for_timeout(2500)
    st = pg.evaluate("window.__steps"); gaps = [round(b-a,4) for a,b in zip(st,st[1:])]
    res['seq_steps'] = len(st); res['seq_gap_min_max'] = [min(gaps), max(gaps)] if gaps else None
    res['seq_env_max'] = pg.evaluate("Math.max(0,...A.meter.env)")
    pg.screenshot(path=out / '20-seq-playing.png')
    pg.evaluate("M55APP.pressFn('PLAY')")
    # arp: hold C major, switch ARP on
    pg.evaluate("M55APP.pressFn('ARP')"); pg.evaluate("M55APP.S.patch.arp.on=false")
    pg.evaluate("M55APP.pressNote('a',60);M55APP.pressNote('b',64);M55APP.pressNote('c',67)")
    pg.evaluate("window.__steps=[];M55APP.S.page=0;M55APP.turnK(3,1)"); pg.wait_for_timeout(1500)
    res['arp_on'] = pg.evaluate("M55APP.S.patch.arp.on"); res['arp_steps'] = pg.evaluate("window.__steps.length")
    pg.screenshot(path=out / '21-arp-playing.png')
    pg.evaluate("M55APP.releaseNote('a');M55APP.releaseNote('b');M55APP.releaseNote('c')")
    # Moog 960 mode (Karn Evil 9)
    pg.evaluate("M55APP.loadPatch(10);M55APP.pressFn('SEQ')"); pg.wait_for_timeout(200)
    pg.evaluate("window.__steps=[];const o2=M55APP.tr.o.onStep;M55APP.tr.o.onStep=(s)=>{window.__steps.push(s.when);o2(s)};0")
    pg.evaluate("M55APP.pressFn('PLAY')"); pg.wait_for_timeout(2200)
    res['s960_kind'] = pg.evaluate("M55APP.S.patch.seq.kind"); res['s960_running'] = pg.evaluate("M55APP.S.ctl.S960")
    res['s960_steps'] = pg.evaluate("window.__steps.length"); pg.screenshot(path=out / '22-s960-playing.png')
    pg.evaluate("M55APP.pressFn('PLAY')")
    # FM-1 hardware messages through the same handler the Web MIDI port uses
    pg.evaluate("M55APP.loadPatch(0);M55APP.pressFn('HOME')")
    pg.evaluate("M55LINK.handle(new Uint8Array([0x9f, 60, 100]))"); pg.wait_for_timeout(300)
    res['hw_key_held'] = pg.evaluate("M55APP.S.held.length")
    pg.evaluate("M55LINK.handle(new Uint8Array([0x8f, 60, 0]))")
    pg.evaluate("M55LINK.handle(new Uint8Array([0x9e, 5, 127]))"); res['hw_button_mode'] = pg.evaluate("M55APP.S.mode")
    pg.evaluate("M55LINK.handle(new Uint8Array([0xbf, 19, 40]))"); before = pg.evaluate("M55APP.S.patch.params.lfoWave+':'+M55APP.S.patch.params.lfoHz")
    pg.evaluate("M55LINK.handle(new Uint8Array([0xbf, 20, 10]))"); pg.evaluate("M55LINK.handle(new Uint8Array([0xbf, 20, 40]))")
    res['hw_encoder_changed'] = before != pg.evaluate("M55APP.S.patch.params.lfoWave+':'+M55APP.S.patch.params.lfoHz")
    pg.evaluate("document.getElementById('btn-midi').click()"); pg.wait_for_timeout(400); res['midi_overlay'] = pg.evaluate("document.getElementById('mon').style.display")
    pg.screenshot(path=out / '23-midi-overlay.png')
    # dual 911: SAVE -> browser reload -> validate both envelopes and patchbay data
    pg.evaluate("localStorage.clear();M55APP.loadPatch(32)")
    res['dual_911_save'] = pg.evaluate("""(() => {
        const p = JSON.parse(JSON.stringify(M55APP.S.patch));
        p.params.envModel = 1;
        p.params.egA = { delay: 0.03, attack: 0.12, decay: 0.25, sustain: 0.25, release: 0.4 };
        p.params.egB = { delay: 0.01, attack: 0.005, decay: 0.02, sustain: 0.8, release: 0.05 };
        if (!p.modules.includes('EGA')) p.modules.push('EGA');
        if (!p.modules.includes('EGB')) p.modules.push('EGB');
        p.cables.push({ from: 'EGB.OUT', to: 'VCA.CV', type: 'CV', amount: 0.2 });
        const errors = M55MODEL.validate(p);
        if (errors.length) throw new Error('dual 911 fixture invalid: ' + JSON.stringify(errors));
        M55APP.S.patch = p;
        M55APP.commit();
        M55APP.pressFn('SAVE');
        M55APP.pressFn('SAVE');
        const raw = localStorage.getItem('m55.user.slot.0');
        if (!raw) throw new Error('SAVE did not write user slot 1');
        const saved = JSON.parse(raw);
        return {
            envModel: saved.params.envModel,
            egA: saved.params.egA,
            egB: saved.params.egB,
            dualCable: saved.cables.some(c => c.from === 'EGB.OUT' && c.to === 'VCA.CV' && c.amount === 0.2),
            presetIndex: localStorage.getItem('m55.preset')
        };
    })()""")
    pg.reload(); pg.wait_for_timeout(600)
    res['dual_911_reload'] = pg.evaluate("""(() => {
        const p = M55APP.S.patch;
        const cable = p.cables.some(c => c.from === 'EGB.OUT' && c.to === 'VCA.CV' && c.amount === 0.2);
        const ok = p.params.envModel === 1 &&
            p.params.egA.delay === 0.03 && p.params.egA.attack === 0.12 &&
            p.params.egB.delay === 0.01 && p.params.egB.attack === 0.005 &&
            p.params.egB.sustain === 0.8 && cable &&
            M55MODEL.validate(p).length === 0;
        return { ok, envModel: p.params.envModel, egA: p.params.egA, egB: p.params.egB, dualCable: cable, validationErrors: M55MODEL.validate(p) };
    })()""")
    if not res['dual_911_reload']['ok']:
        raise RuntimeError('dual 911 SAVE/reload round-trip failed: ' + json.dumps(res['dual_911_reload']))
    # every preset: load, commit, screenshot HOME
    for i in range(13):
        pg.evaluate(f"M55APP.loadPatch({i});M55APP.S.mode='HOME';M55APP.S.page=0;M55APP.pressFn('HOME')"); pg.wait_for_timeout(120)
        if i in (0, 1, 2, 6, 11): pg.screenshot(path=out / f'30-patch-{i+1:02d}.png')
    # portrait
    pg.set_viewport_size({'width': 390, 'height': 844}); pg.wait_for_timeout(400); pg.screenshot(path=out / '40-portrait.png')
    res['portrait_transform'] = pg.evaluate("document.getElementById('stage').style.transform")
    b.close()
res['console_errors'] = errs
print(json.dumps(res, indent=1))
