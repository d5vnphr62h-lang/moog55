import threading
from http.server import ThreadingHTTPServer, SimpleHTTPRequestHandler
from pathlib import Path
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parents[1]
class Handler(SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=str(ROOT / "web"), **kwargs)
    def log_message(self, *args):
        pass

server = ThreadingHTTPServer(("127.0.0.1", 0), Handler)
thread = threading.Thread(target=server.serve_forever, daemon=True)
thread.start()
try:
    with sync_playwright() as p:
        browser = p.chromium.launch()
        page = browser.new_page()
        page.add_init_script("""
        (() => {
          const input={id:'fm-in',name:'FM-1 Input',state:'connected',onmidimessage:null};
          const output={id:'fm-out',name:'FM-1 Output',state:'connected',send:()=>{}};
          window.__midiCalls=[];
          navigator.requestMIDIAccess=async options=>{
            window.__midiCalls.push(options);
            return {inputs:new Map([['fm-in',input]]),outputs:new Map([['fm-out',output]]),onstatechange:null};
          };
        })();
        """)
        page.goto(f"http://127.0.0.1:{server.server_port}/index.html")
        page.locator("#start").click()
        page.locator("#btn-midi").click()
        page.wait_for_function("window.__midiCalls.length === 1")
        assert page.evaluate("window.__midiCalls[0].sysex") is False
        page.locator("#btn-remotefm1").click()
        page.wait_for_function("window.__midiCalls.length === 2")
        assert page.evaluate("window.__midiCalls[1].sysex") is True
        assert page.locator("#btn-remotefm1").get_attribute("aria-pressed") == "true"
        browser.close()
finally:
    server.shutdown()
print("RemoteFM1 Chromium opt-in browser test passed")
