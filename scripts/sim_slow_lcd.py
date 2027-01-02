#!/usr/bin/env python3
"""Patch the fetched fm1-base host simulator so that SLOW_LCD=1 models the device:
a frame that sends pixels keeps the main loop busy for 77 ms. Run after fetching
firmware/.deps, then rebuild with --host. Local diagnostic only."""
import pathlib
p = pathlib.Path(__file__).resolve().parent.parent / "firmware/.deps/fm1-base/host/plat_host.c"
s = p.read_text()
if "slow_lcd_until" not in s:
    old = """    else if (frame || sim_frame_pend) {
        sim_frame_pend = 0;
        app_frame();
"""
    assert old in s
    s = s.replace(old, """    else if (slow_lcd_until > now_ms)
        ;
    else if (frame || sim_frame_pend || slow_lcd_until) {
        uint32_t before = blits;
        sim_frame_pend = 0;
        app_frame();
        slow_lcd_until = getenv("SLOW_LCD") && blits != before ? now_ms + 77u : 0u;
""")
    s = s.replace("static void sim_ms_end(int frame)\n{", "static uint32_t slow_lcd_until;\nstatic void sim_ms_end(int frame)\n{", 1)
    p.write_text(s)
    print("patched", p)
