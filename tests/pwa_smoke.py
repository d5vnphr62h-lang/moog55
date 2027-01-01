#!/usr/bin/env python3
"""Chromium PWA install/activate/offline/reload smoke test for web/."""
import http.server
import json
import pathlib
import socketserver
import sys
import threading
from playwright.sync_api import sync_playwright

root = pathlib.Path(__file__).resolve().parents[1] / "web"
out = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else pathlib.Path("tests/build/shots-pwa")
out.mkdir(parents=True, exist_ok=True)

class Handler(http.server.SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=str(root), **kwargs)
    def log_message(self, *args):
        pass

server = socketserver.TCPServer(("127.0.0.1", 0), Handler)
threading.Thread(target=server.serve_forever, daemon=True).start()
url = f"http://127.0.0.1:{server.server_address[1]}/"
errors = []
result = {}
try:
    with sync_playwright() as p:
        browser = p.chromium.launch()
        context = browser.new_context(service_workers="allow")
        page = context.new_page()
        page.on("pageerror", lambda e: errors.append(str(e)))
        page.on("console", lambda m: errors.append(m.text) if m.type == "error" else None)
        page.goto(url, wait_until="networkidle")
        page.evaluate("""async () => {
          if (!("serviceWorker" in navigator)) throw new Error("Service Worker API unavailable");
          await navigator.serviceWorker.register("./sw.js");
          await navigator.serviceWorker.ready;
        }""")
        page.wait_for_function("navigator.serviceWorker.controller !== null", timeout=10000)
        result["controller_active"] = page.evaluate("!!navigator.serviceWorker.controller")
        result["cache_names"] = page.evaluate("caches.keys()")
        result["cached_assets"] = page.evaluate("""async () => {
          const names = await caches.keys();
          const name = names.find(n => n.startsWith("m55-pocket-"));
          if (!name) throw new Error("M55 PWA cache not created");
          const cache = await caches.open(name);
          const paths = ["index.html","style.css","m55-worklet.js","cabinet-layout.js","cabinet.js","manifest.webmanifest","icon-192.png"];
          return Promise.all(paths.map(async p => ({
            path:p, cached:!!(await cache.match(new URL(p, location.href).href))
          })));
        }""")
        missing = [x["path"] for x in result["cached_assets"] if not x["cached"]]
        if missing:
            raise RuntimeError("PWA precache missing: " + ", ".join(missing))
        page.screenshot(path=str(out / "pwa-online.png"))
        context.set_offline(True)
        page.reload(wait_until="domcontentloaded", timeout=15000)
        page.wait_for_function("navigator.serviceWorker.controller !== null", timeout=10000)
        result["offline_reload_title"] = page.title()
        result["offline_controller"] = page.evaluate("!!navigator.serviceWorker.controller")
        result["offline_reload_ok"] = result["offline_controller"] and bool(result["offline_reload_title"])
        page.screenshot(path=str(out / "pwa-offline-reload.png"))
        if not result["offline_reload_ok"]:
            raise RuntimeError("PWA offline reload failed: " + json.dumps(result))
        context.set_offline(False)
        browser.close()
finally:
    server.shutdown()
result["console_errors"] = errors
print(json.dumps(result, indent=2))
if errors:
    raise SystemExit("PWA console errors: " + "; ".join(errors))
