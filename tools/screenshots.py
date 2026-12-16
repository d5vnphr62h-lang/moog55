#!/usr/bin/env python3
"""Maakt de overdracht-screenshots: hele FM-1 (liggend) + alleen het 240x240-scherm (3x). usage: screenshots.py <web dir> <outdir>"""
import sys, threading, http.server, socketserver, pathlib
from playwright.sync_api import sync_playwright
root, out = sys.argv[1], pathlib.Path(sys.argv[2]); out.mkdir(parents=True, exist_ok=True)
class Q(http.server.SimpleHTTPRequestHandler):
    def __init__(self, *a, **k): super().__init__(*a, directory=root, **k)
    def log_message(self, *a): pass
httpd = socketserver.TCPServer(('127.0.0.1', 0), Q); threading.Thread(target=httpd.serve_forever, daemon=True).start()
url = f'http://127.0.0.1:{httpd.server_address[1]}/'
scenes = [
 ('01-home-lucky-man', "M55APP.loadPatch(0);M55APP.pressFn('HOME')", 300, None),
 ('02-home-tomita-choir', "M55APP.loadPatch(1);M55APP.pressFn('HOME')", 300, None),
 ('03-vco-editor', "M55APP.loadPatch(4);M55APP.S.mode='EDIT';M55APP.S.page=0;M55APP.S.modIdx=M55MODEL.activeModules(M55APP.S.patch,M55APP.S.ctl).indexOf('VCO1')", 300, None),
 ('04-filter-editor', "M55APP.loadPatch(0);M55APP.S.mode='EDIT';M55APP.S.page=0;M55APP.S.modIdx=M55MODEL.activeModules(M55APP.S.patch,M55APP.S.ctl).indexOf('VCF')", 300, None),
 ('05-env-page', "M55APP.pressFn('ENV')", 300, None),
 ('06-lfo-page', "M55APP.pressFn('LFO')", 300, None),
 ('07-fx-page', "M55APP.pressFn('FX')", 300, None),
 ('08-connection-list', "M55APP.pressFn('HOME');M55APP.pressFn('SEL')", 300, "M55APP.pressFn('SEL')"),
 ('09-pattern-seq-playing', "M55APP.loadPatch(3);M55APP.pressFn('SEQ');M55APP.pressFn('PLAY')", 1100, "M55APP.pressFn('PLAY')"),
 ('10-arp-playing', "M55APP.loadPatch(0);M55APP.pressFn('ARP');M55APP.S.patch.arp.on=false;M55APP.pressNote('a',60);M55APP.pressNote('b',64);M55APP.pressNote('c',67);M55APP.turnK(3,1)", 1100, "M55APP.releaseNote('a');M55APP.releaseNote('b');M55APP.releaseNote('c')"),
 ('11-moog960-karn-evil', "M55APP.loadPatch(10);M55APP.pressFn('SEQ');M55APP.pressFn('PLAY')", 1300, "M55APP.pressFn('PLAY')"),
 ('12-moog960-tangerine', "M55APP.loadPatch(11);M55APP.pressFn('SEQ');M55APP.pressFn('PLAY')", 1300, "M55APP.pressFn('PLAY')"),
 ('13-jarre-lead-seq', "M55APP.loadPatch(8);M55APP.pressFn('HOME')", 300, None),
]
with sync_playwright() as p:
    b = p.chromium.launch(args=['--autoplay-policy=no-user-gesture-required'])
    pg = b.new_page(viewport={'width': 844, 'height': 390}, device_scale_factor=2, has_touch=True)
    pg.goto(url); pg.wait_for_timeout(500); pg.screenshot(path=out / '00-startscherm.png')
    pg.click('#start'); pg.wait_for_timeout(1200)
    for name, js, wait, after in scenes:
        pg.evaluate(js + ';0'); pg.wait_for_timeout(wait)
        pg.screenshot(path=out / f'{name}-FM1.png')
        pg.locator('#tft').screenshot(path=out / f'{name}-scherm.png')
        if after: pg.evaluate(after + ';0')
    pg.set_viewport_size({'width': 390, 'height': 844}); pg.wait_for_timeout(500); pg.evaluate("M55APP.loadPatch(0);M55APP.pressFn('HOME');0"); pg.wait_for_timeout(300)
    pg.screenshot(path=out / '20-portret-gedraaid.png')
    b.close()
print('klaar', len(list(out.glob('*.png'))), 'bestanden')
