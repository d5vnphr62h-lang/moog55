#!/usr/bin/env python3
"""Browser smoke test for the pinned fm1-base M55 WASM emulator page."""

import asyncio
import json

from playwright.async_api import TimeoutError as PlaywrightTimeoutError, async_playwright


async def press_and_release(page, selector: str) -> None:
    control = page.locator(selector)
    assert await control.count() == 1, f"expected one control: {selector}"
    box = await control.bounding_box()
    assert box, f"control has no visible bounds: {selector}"
    x = box["x"] + box["width"] / 2
    y = box["y"] + box["height"] / 2
    await page.mouse.move(x, y)
    await page.mouse.down()
    await page.wait_for_function(
        "(s) => document.querySelector(s)?.getAttribute('aria-pressed') === 'true'",
        arg=selector,
    )
    await page.mouse.up()
    await page.wait_for_function(
        "(s) => document.querySelector(s)?.getAttribute('aria-pressed') === 'false'",
        arg=selector,
    )


async def turn_encoder(page, label: str, key: str = "ArrowUp") -> None:
    control = page.locator(f"#controls [aria-label='{label}']")
    assert await control.count() == 1, f"expected one encoder: {label}"
    await control.focus()
    await control.press(key)
    await page.wait_for_timeout(120)


async def framebuffer_signature(page) -> int:
    return await page.evaluate(
        """() => {
          const fb = window.emuLast?.fb;
          if (!fb || fb.length !== 57600) return -1;
          let hash = 2166136261;
          for (let i = 0; i < fb.length; i++) {
            hash ^= Number(fb[i]) & 0xffff;
            hash = Math.imul(hash, 16777619);
          }
          return hash >>> 0;
        }"""
    )


async def framebuffer_changed(page, before: int, label: str) -> bool:
    try:
        await page.wait_for_function(
            """(previous) => {
              const fb = window.emuLast?.fb;
              if (!fb || fb.length !== 57600) return false;
              let hash = 2166136261;
              for (let i = 0; i < fb.length; i++) {
                hash ^= Number(fb[i]) & 0xffff;
                hash = Math.imul(hash, 16777619);
              }
              return (hash >>> 0) !== previous;
            }""",
            arg=before,
            timeout=1500,
        )
        return True
    except PlaywrightTimeoutError:
        print(f"LCD unchanged after {label}; continuing to independent scenarios")
        return False


async def main() -> None:
    async with async_playwright() as p:
        browser = await p.chromium.launch(headless=True)
        page = await browser.new_page(viewport={"width": 1280, "height": 900})
        page_errors: list[str] = []
        page.on("pageerror", lambda error: page_errors.append(str(error)))
        # Observe browser-to-worklet encoder messages without changing them or app state.
        await page.add_init_script("""(() => {
          window.__m55EncoderMessages = [];
          const original = MessagePort.prototype.postMessage;
          MessagePort.prototype.postMessage = function(message, ...rest) {
            if (message && message.type === \"enc\") {
              window.__m55EncoderMessages.push({role: Number(message.role), n: Number(message.n)});
            }
            return original.call(this, message, ...rest);
          };
        })()""")

        response = await page.goto("http://127.0.0.1:8765/", wait_until="networkidle")
        assert response and response.status == 200, "emulator page did not load"

        await page.locator("#go").click()
        await page.wait_for_function(
            "document.querySelector('#status')?.textContent.startsWith('On')",
            timeout=20_000,
        )
        await page.wait_for_function(
            "window.emuLast?.type === 'frame' && window.emuLast.fb?.length === 57600",
            timeout=10_000,
        )

        screen = await page.locator("#screen").evaluate(
            """canvas => {
              const pixels = canvas.getContext('2d').getImageData(0, 0, 240, 240).data;
              let nonblack = 0;
              for (let i = 0; i < pixels.length; i += 4) {
                if (pixels[i] || pixels[i + 1] || pixels[i + 2]) nonblack++;
              }
              return { width: canvas.width, height: canvas.height, nonblack };
            }"""
        )
        assert screen["nonblack"] > 0, "FM-1 LCD canvas is blank"

        await press_and_release(page, "#controls [aria-label='White key 1']")
        await press_and_release(page, "#controls [aria-label='OCT plus']")

        # Drive real panel encoders/buttons through the browser emulator's
        # documented accessible controls. No internal WASM state is injected.
        preset_before = await framebuffer_signature(page)
        preset_messages_before = await page.evaluate("window.__m55EncoderMessages.length")
        await turn_encoder(page, "PRESETS")
        preset_lcd_changed = await framebuffer_changed(page, preset_before, "PRESETS encoder")
        preset_messages = await page.evaluate("(start) => window.__m55EncoderMessages.slice(start)", preset_messages_before)

        await press_and_release(page, "#controls [aria-label='EDIT']")
        edit_before = await framebuffer_signature(page)
        edit_messages_before = await page.evaluate("window.__m55EncoderMessages.length")
        await turn_encoder(page, "KNOB 1")
        edit_lcd_changed = await framebuffer_changed(page, edit_before, "EDIT + KNOB1")
        edit_messages = await page.evaluate("(start) => window.__m55EncoderMessages.slice(start)", edit_messages_before)

        await press_and_release(page, "#controls [aria-label='SEQ']")
        seq_edit = await framebuffer_signature(page)
        await press_and_release(page, "#controls [aria-label='PLAY']")
        seq_lcd_changed = await framebuffer_changed(page, seq_edit, "SEQ + PLAY")

        status = await page.locator("#status").inner_text()
        alert = await page.locator("#alert").inner_text()
        assert not alert, f"emulator reported an alert: {alert}"
        assert not page_errors, f"browser runtime errors: {page_errors}"

        print(json.dumps({
            "status": status,
            "lcd": screen,
            "physical_key_input": "pressed and released",
            "panel_button_input": "pressed and released",
            "preset_encoder_messages": preset_messages,
            "preset_encoder_lcd_changed": preset_lcd_changed,
            "edit_knob_messages": edit_messages,
            "edit_knob_lcd_changed": edit_lcd_changed,
            "sequencer_play_lcd_changed": seq_lcd_changed,
            "page_errors": page_errors,
        }, indent=2))
        assert preset_lcd_changed, "PRESETS encoder did not change the app LCD"
        assert edit_lcd_changed, "EDIT + KNOB1 did not change the app LCD"
        assert seq_lcd_changed, "SEQ + PLAY did not change the app LCD"
        await browser.close()


if __name__ == "__main__":
    asyncio.run(main())
