#!/usr/bin/env python3
"""Browser smoke test for the pinned fm1-base M55 WASM emulator page."""

import asyncio
import json

from playwright.async_api import async_playwright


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


async def main() -> None:
    async with async_playwright() as p:
        browser = await p.chromium.launch(headless=True)
        page = await browser.new_page(viewport={"width": 1280, "height": 900})
        page_errors: list[str] = []
        page.on("pageerror", lambda error: page_errors.append(str(error)))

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

        status = await page.locator("#status").inner_text()
        alert = await page.locator("#alert").inner_text()
        assert not alert, f"emulator reported an alert: {alert}"
        assert not page_errors, f"browser runtime errors: {page_errors}"

        print(json.dumps({
            "status": status,
            "lcd": screen,
            "physical_key_input": "pressed and released",
            "panel_button_input": "pressed and released",
            "page_errors": page_errors,
        }, indent=2))
        await browser.close()


if __name__ == "__main__":
    asyncio.run(main())
