#!/usr/bin/env python3
"""Browser regressions for the iPhone-first audio path.

These tests run in desktop Chromium with Web MIDI deliberately disabled or
AudioWorklet deliberately removed. They verify the browser contract; they do
not replace physical iPhone/Safari validation.
"""
import pathlib
import sys
import threading
import unittest
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer

from playwright.sync_api import sync_playwright

WEB_ROOT = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else "web").resolve()
sys.argv = [sys.argv[0]]


class QuietHandler(SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=str(WEB_ROOT), **kwargs)

    def log_message(self, *_args):
        pass


class AudioBrowserContractTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.server = ThreadingHTTPServer(("127.0.0.1", 0), QuietHandler)
        cls.server_thread = threading.Thread(target=cls.server.serve_forever, daemon=True)
        cls.server_thread.start()
        cls.base_url = f"http://127.0.0.1:{cls.server.server_address[1]}/"
        cls.playwright = sync_playwright().start()
        cls.browser = cls.playwright.chromium.launch(
            args=["--autoplay-policy=no-user-gesture-required"]
        )

    @classmethod
    def tearDownClass(cls):
        cls.browser.close()
        cls.playwright.stop()
        cls.server.shutdown()
        cls.server.server_close()
        cls.server_thread.join(timeout=2)

    def make_page(self, init_script=None):
        context = self.browser.new_context(
            viewport={"width": 844, "height": 390},
            device_scale_factor=2,
            has_touch=True,
        )
        page = context.new_page()
        if init_script:
            page.add_init_script(init_script)
        page.goto(self.base_url, wait_until="load")
        page.wait_for_function("window.M55APP && window.M55START")
        return context, page

    def test_audio_works_without_web_midi(self):
        context, page = self.make_page("""
          Object.defineProperty(navigator, 'requestMIDIAccess', {
            configurable: true, value: undefined
          });
        """)
        try:
            page.mouse.click(422, 195)
            page.wait_for_function("window.M55APP.S.started === true", timeout=10000)
            self.assertTrue(
                page.evaluate("typeof A.capabilities === 'function'"),
                "audio module must expose runtime capability detection",
            )
            result = page.evaluate("""() => ({
              caps: A.capabilities(),
              contextState: A.ctx && A.ctx.state,
              ready: A.ready,
              whiteKeys: document.querySelectorAll('.white-key').length,
              blackKeys: document.querySelectorAll('.black-key').length,
              startupMessage: M55APP.S.msg
            })""")
            self.assertTrue(result["caps"]["audioContext"])
            self.assertTrue(result["caps"]["audioWorklet"])
            self.assertFalse(result["caps"]["webMidi"])
            self.assertEqual(result["contextState"], "running")
            self.assertTrue(result["ready"])
            self.assertEqual(result["whiteKeys"] + result["blackKeys"], 27)
            self.assertIn("AUDIO ONLY", result["startupMessage"])
            page.evaluate("M55APP.pressNote('local-test-key', 60, 100, false)")
            self.assertTrue(
                page.evaluate("M55APP.S.held.some(k => k.id === 'local-test-key')"),
                "the local 27-key input must remain usable without Web MIDI",
            )
            page.evaluate("M55APP.releaseNote('local-test-key')")
        finally:
            context.close()

    def test_missing_audio_worklet_fails_cleanly(self):
        context, page = self.make_page("""
          const AC = window.AudioContext || window.webkitAudioContext;
          window.AudioWorkletNode = undefined;
          Object.defineProperty(AC.prototype, 'audioWorklet', {
            configurable: true, get() { return undefined; }
          });
        """)
        try:
            page.locator("#start").click()
            page.wait_for_function(
                "document.querySelector('#err').style.display !== 'none' && "
                "document.querySelector('#err').textContent.length > 0",
                timeout=10000,
            )
            result = page.evaluate("""() => ({
              caps: A.capabilities(),
              ready: A.ready,
              started: M55APP.S.started,
              context: A.ctx,
              error: document.querySelector('#err').textContent
            })""")
            self.assertFalse(result["caps"]["audioWorklet"])
            self.assertFalse(result["ready"])
            self.assertFalse(result["started"])
            self.assertIsNone(result["context"])
            self.assertIn("AudioWorklet", result["error"])
        finally:
            context.close()

    def test_suspended_audio_context_resumes_on_next_pointer_gesture(self):
        context, page = self.make_page()
        try:
            page.mouse.click(422, 195)
            page.wait_for_function("window.M55APP.S.started === true", timeout=10000)
            page.evaluate("A.ctx.suspend()")
            page.wait_for_function("A.ctx && A.ctx.state === 'suspended'", timeout=5000)
            x, y = page.evaluate("""() => {
              const key = document.querySelector('.white-key[data-note="60"]');
              const r = key.getBoundingClientRect();
              return [r.x + r.width / 2, r.y + r.height * 0.8];
            }""")
            page.mouse.click(x, y)
            page.wait_for_function("A.ctx && A.ctx.state === 'running'", timeout=5000)
            page.wait_for_function("M55APP.S.msg.includes('AUDIO RESUMED')", timeout=5000)
            self.assertTrue(page.evaluate("A.ready && M55APP.S.started"))
        finally:
            context.close()

    def test_worklet_module_failure_cleans_up_with_stable_error(self):
        context, page = self.make_page("""
          const AC = window.AudioContext || window.webkitAudioContext;
          Object.defineProperty(AC.prototype, 'audioWorklet', {
            configurable: true,
            get() {
              return { addModule: () => Promise.reject(new DOMException('module blocked', 'AbortError')) };
            }
          });
        """)
        try:
            page.mouse.click(422, 195)
            page.wait_for_function(
                "document.querySelector('#err').style.display !== 'none' && "
                "document.querySelector('#err').textContent.length > 0",
                timeout=10000,
            )
            result = page.evaluate("""() => ({
              caps: A.capabilities(),
              ready: A.ready,
              context: A.ctx,
              error: document.querySelector('#err').textContent
            })""")
            self.assertTrue(result["caps"]["audioWorklet"])
            self.assertFalse(result["ready"])
            self.assertIsNone(result["context"])
            self.assertIn("AudioWorklet kon niet worden gestart", result["error"])
        finally:
            context.close()


if __name__ == "__main__":
    unittest.main(verbosity=2)
