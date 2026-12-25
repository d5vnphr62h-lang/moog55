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
    pg.evaluate("M55APP.loadPatch(0);M55APP.pressFn('HOME');FM1LINK.state.cfg.profile='remotefm1';FM1LINK.state.cfg.mode='rel64'")
    pg.evaluate("M55LINK.handle(new Uint8Array([0x9f, 60, 100]))"); pg.wait_for_timeout(300)
    res['hw_key_held'] = pg.evaluate("M55APP.S.held.length")
    pg.evaluate("M55LINK.handle(new Uint8Array([0x8f, 60, 0]))")
    pg.evaluate("M55LINK.handle(new Uint8Array([0x9e, 5, 127]))")
    res['hw_button_mode'] = pg.evaluate("M55APP.S.mode")
    before = pg.evaluate("M55APP.S.patch.params.lfoWave+':'+M55APP.S.patch.params.lfoHz")
    pg.evaluate("M55LINK.handle(new Uint8Array([0xbf, 19, 65]));M55LINK.handle(new Uint8Array([0xbf, 20, 65]))")
    res['hw_encoder_changed'] = before != pg.evaluate("M55APP.S.patch.params.lfoWave+':'+M55APP.S.patch.params.lfoHz")
    if res['hw_key_held'] != 1 or res['hw_button_mode'] != 'LFO' or not res['hw_encoder_changed']:
        raise RuntimeError('RemoteFM1 button/encoder smoke test failed: ' + json.dumps({k:v for k,v in res.items() if k.startswith('hw_')}))
    pg.evaluate("document.getElementById('btn-midi').click()"); pg.wait_for_timeout(400); res['midi_overlay'] = pg.evaluate("document.getElementById('mon').style.display")
    pg.screenshot(path=out / '23-midi-overlay.png')
    # System 55 cabinet: exercise real DOM rendering and patch add/remove path.
    pg.evaluate("document.getElementById('btn-cabinet').click()")
    pg.wait_for_timeout(200)
    res['cabinet_visible'] = pg.evaluate("!document.getElementById('cabinet-panel').hidden")
    res['cabinet_hides_midi_overlay'] = pg.evaluate("document.getElementById('mon').style.display === 'none'")
    res['cabinet_physical_modules'] = pg.locator('#cabinet-grid .cabinet-module').count()
    res['cabinet_software_modules'] = pg.locator('#cabinet-software .cabinet-software-module').count()
    pg.screenshot(path=out / '24-cabinet.png')
    pg.evaluate("M55APP.S.patch.cables=[];M55APP.commit()")
    pg.locator('[data-jack="EG.OUT"][data-direction="out"]').click()
    pg.locator('[data-jack="VCF.CV"][data-direction="in"]').click()
    res['cabinet_added_route'] = pg.evaluate("M55APP.S.patch.cables.some(c=>c.from==='EG.OUT'&&c.to==='VCF.CV')")
    pg.locator('[data-select-cable="0"]').click()
    res['cabinet_cable_inspected'] = 'Geselecteerde kabel' in pg.locator('#cabinet-status').inner_text()
    pg.locator('[data-adjust-cable="0"][data-delta="0.05"]').click()
    res['cabinet_amount_increased'] = pg.evaluate("Math.abs(M55APP.S.patch.cables[0].amount-0.55)<1e-9")
    pg.locator('[data-adjust-cable="0"][data-delta="-0.05"]').click()
    res['cabinet_amount_restored'] = pg.evaluate("Math.abs(M55APP.S.patch.cables[0].amount-0.5)<1e-9")
    pg.locator('[data-remove="0"]').click()
    res['cabinet_removed_route'] = pg.evaluate("M55APP.S.patch.cables.length===0")
    # Reject incompatible domains without mutating the active graph.
    pg.locator('[data-jack="NOISE.OUT"][data-direction="out"]').click()
    pg.locator('[data-jack="LFO.RATE"][data-direction="in"]').click()
    res['cabinet_rejects_incompatible_route'] = pg.evaluate("M55APP.S.patch.cables.length===0") and 'Niet compatibel' in pg.locator('#cabinet-status').inner_text()
    # Save and reload a modified patch graph, including cable amount.
    pg.locator('[data-jack="EG.OUT"][data-direction="out"]').click()
    pg.locator('[data-jack="VCF.CV"][data-direction="in"]').click()
    pg.locator('[data-adjust-cable="0"][data-delta="0.05"]').click()
    pg.evaluate("M55APP.pressFn('SAVE')")
    saved_patch_id = pg.evaluate("M55APP.S.patch.id")
    saved_index = pg.evaluate("M55APP.S.idx")
    pg.evaluate("M55APP.loadPatch(" + str(saved_index) + ")")
    res['cabinet_save_recall_roundtrip'] = pg.evaluate("""(id) => {
        const raw = localStorage.getItem('m55.user.' + id);
        if (!raw) return {ok:false,reason:'save missing'};
        let saved; try { saved = JSON.parse(raw); } catch (e) { return {ok:false,reason:'saved JSON invalid'}; }
        const validation = M55MODEL.validate(saved);
        const recalled = M55APP.S.patch;
        return {ok: recalled.id === id && validation.length === 0 && recalled.cables.length === 1 &&
          Math.abs(recalled.cables[0].amount-0.55)<1e-9,
          storedCableCount: saved.cables?.length, storedAmount: saved.cables?.[0]?.amount,
          validation, recalledId: recalled.id, recalledCableCount: recalled.cables.length,
          recalledAmount: recalled.cables[0]?.amount};
    }""", saved_patch_id)
    pg.locator('[data-remove="0"]').click()
    pg.evaluate("localStorage.removeItem('m55.user.' + M55APP.S.patch.id)")
    res['cabinet_horizontal_scroll'] = pg.evaluate("""() => {
        const el = document.querySelector('#cabinet-panel .cabinet-scroll');
        // Keep the cabinet's top row in view; focused remove buttons can leave scrollTop at the bottom.
        el.scrollTop = 0;
        el.scrollLeft = el.scrollWidth;
        const panels = Array.from(el.querySelectorAll('#cabinet-grid .cabinet-module'));
        const rightmost = panels.reduce((best, item) =>
            item.getBoundingClientRect().right > best.getBoundingClientRect().right ? item : best);
        const r = rightmost.getBoundingClientRect();
        const s = el.getBoundingClientRect();
        const visible = panels.filter(item => {
            const p = item.getBoundingClientRect();
            return p.right > s.left && p.left < s.right && p.bottom > s.top && p.top < s.bottom;
        }).length;
        return {
            max: el.scrollWidth - el.clientWidth,
            actual: el.scrollLeft,
            top: el.scrollTop,
            visiblePanelCount: visible,
            rightmostSlot: rightmost.querySelector('h3 span')?.textContent || '',
            rightmostPanelVisible: r.right <= s.right + 1 && r.left >= s.left - 1
        };
    }""")
    pg.wait_for_timeout(100)
    pg.screenshot(path=out / '25-cabinet-right.png')
    res['cabinet_rightmost_panel_visible'] = pg.evaluate("""() => {
        const el = document.querySelector('#cabinet-panel .cabinet-scroll');
        const panels = Array.from(el.querySelectorAll('#cabinet-grid .cabinet-module'));
        const rightmost = panels.reduce((best, item) =>
            item.getBoundingClientRect().right > best.getBoundingClientRect().right ? item : best);
        const r = rightmost.getBoundingClientRect();
        const s = el.getBoundingClientRect();
        return r.right <= s.right + 1 && r.left >= s.left - 1 &&
            r.bottom > s.top && r.top < s.bottom &&
            getComputedStyle(rightmost).visibility !== 'hidden' &&
            getComputedStyle(rightmost).display !== 'none';
    }""")
    pg.locator('#cabinet-close').click()
    res['cabinet_restores_midi_overlay'] = pg.evaluate("document.getElementById('mon').style.display === 'block'")
    if not res['cabinet_visible'] or not res['cabinet_hides_midi_overlay'] or not res['cabinet_restores_midi_overlay'] or res['cabinet_physical_modules'] != 37 or res['cabinet_software_modules'] != 6 or not res['cabinet_added_route'] or not res['cabinet_cable_inspected'] or not res['cabinet_amount_increased'] or not res['cabinet_amount_restored'] or not res['cabinet_removed_route'] or not res['cabinet_rejects_incompatible_route'] or not res['cabinet_save_recall_roundtrip']['ok'] or res['cabinet_horizontal_scroll']['max'] <= 0 or res['cabinet_horizontal_scroll']['actual'] <= 0 or res['cabinet_horizontal_scroll']['top'] != 0 or res['cabinet_horizontal_scroll']['visiblePanelCount'] <= 0 or not res['cabinet_horizontal_scroll']['rightmostPanelVisible'] or not res['cabinet_rightmost_panel_visible']:
        raise RuntimeError('System 55 cabinet browser interaction contract failed: ' + json.dumps({k:v for k,v in res.items() if k.startswith('cabinet_')}))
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
