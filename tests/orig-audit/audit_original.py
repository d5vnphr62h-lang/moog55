"""Audit of the user-supplied 'M-VAVE FM-1 System 55 Web Player' (reference/original/...). Prints measurements; no assertions."""
import asyncio, json, sys, hashlib, pathlib
from playwright.async_api import async_playwright
SRC = pathlib.Path(sys.argv[1]).resolve(); OUT = pathlib.Path(sys.argv[2]); OUT.mkdir(parents=True, exist_ok=True)
INIT = """
window.__rec={connects:0,disconnects:0,oscStarts:[],bq:0,lfoLinks:0};
const oc=AudioNode.prototype.connect;
AudioNode.prototype.connect=function(...a){__rec.connects++; 
  if(a[0] instanceof AudioDestinationNode && this instanceof GainNode && window.__an){ oc.call(this, window.__an); }
  return oc.apply(this,a)};
const od=AudioNode.prototype.disconnect; AudioNode.prototype.disconnect=function(...a){__rec.disconnects++; return od.apply(this,a)};
const os=OscillatorNode.prototype.start; OscillatorNode.prototype.start=function(...a){__rec.oscStarts.push(performance.now()); return os.apply(this,a)};
const cb=BiquadFilterNode; const AC=window.AudioContext;
window.AudioContext=function(...a){const c=new AC(...a); window.__ctx=c; window.__an=c.createAnalyser(); window.__an.fftSize=2048; return c;};
window.AudioContext.prototype=AC.prototype;
window.__peak=async(ms)=>{const an=window.__an,buf=new Float32Array(an.fftSize);let mx=0,sq=0,n=0;const t0=performance.now();
  while(performance.now()-t0<ms){an.getFloatTimeDomainData(buf);for(const x of buf){mx=Math.max(mx,Math.abs(x));sq+=x*x;n++;} await new Promise(r=>setTimeout(r,15));}
  return {peak:mx,rms:Math.sqrt(sq/n)}};
"""
async def center(pg, sel):
    return await pg.evaluate("(s)=>{const r=document.querySelector(s).getBoundingClientRect();return [r.x+r.width/2,r.y+r.height/2]}", sel)
async def drag(pg, sel, dy):
    x,y = await center(pg, sel); await pg.mouse.move(x,y); await pg.mouse.down()
    steps=20
    for i in range(1,steps+1): await pg.mouse.move(x,y-dy*i/steps)
    await pg.mouse.up()
async def hold(pg, notes, ms):
    for n in notes:
        x,y = await center(pg, f'[data-note="{n}"]'); await pg.mouse.move(x,y); await pg.mouse.down()
        await pg.wait_for_timeout(5)
        # one mouse at a time -> pointer capture keeps key down; release later via keyboard-less trick: dispatch pointerup
    await pg.wait_for_timeout(ms)
async def canvas_hash(pg):
    d = await pg.evaluate("document.querySelector('#tft').toDataURL()"); return hashlib.md5(d.encode()).hexdigest()[:8]
async def main():
    async with async_playwright() as p:
        b = await p.chromium.launch(args=["--autoplay-policy=no-user-gesture-required"])
        ctx = await b.new_context(viewport={"width":844,"height":390}, device_scale_factor=2)
        await ctx.add_init_script(INIT)
        pg = await ctx.new_page(); errs=[]
        pg.on("pageerror", lambda e: errs.append(str(e))); pg.on("console", lambda m: errs.append(m.text) if m.type=="error" else None)
        await pg.goto(SRC.as_uri()); await pg.wait_for_timeout(400)
        await pg.screenshot(path=str(OUT/"orig_landscape.png"))
        await pg.click("#btn-audio"); await pg.wait_for_timeout(300)
        print("ctx state:", await pg.evaluate("window.__ctx && window.__ctx.state"), "| sampleRate:", await pg.evaluate("window.__ctx.sampleRate"))
        # 1) level of a single note, default preset
        x,y = await center(pg,'[data-note="60"]'); await pg.mouse.move(x,y); await pg.mouse.down()
        await pg.wait_for_timeout(400); m1 = await pg.evaluate("window.__peak(700)"); await pg.mouse.up()
        print("single C4 default preset  -> peak=%.3f rms=%.4f"%(m1["peak"],m1["rms"]))
        # 2) worst case: max resonance (HOME page K2) + master up + 3 notes via keyboard
        await pg.wait_for_timeout(1500)
        await drag(pg,'[data-enc="k2"]',400); await drag(pg,'[data-enc="master"]',400); await drag(pg,'[data-enc="k1"]',-150)
        await pg.keyboard.down("q"); await pg.keyboard.down("e"); await pg.keyboard.down("t")
        await pg.wait_for_timeout(500); m2 = await pg.evaluate("window.__peak(900)")
        await pg.keyboard.up("q"); await pg.keyboard.up("e"); await pg.keyboard.up("t")
        print("3 notes, res~max, master~max, low cutoff -> peak=%.3f rms=%.4f  %s"%(m2["peak"],m2["rms"],"CLIPS (>1.0)" if m2["peak"]>1.0 else "ok"))
        await pg.wait_for_timeout(1500)
        # 3) voice/graph leak: 120 notes, count connections vs disconnects
        before = await pg.evaluate("({c:__rec.connects,d:__rec.disconnects,o:__rec.oscStarts.length})")
        for i in range(120):
            await pg.keyboard.down("q"); await pg.keyboard.up("q"); await pg.wait_for_timeout(8)
        await pg.wait_for_timeout(600)
        after = await pg.evaluate("({c:__rec.connects,d:__rec.disconnects,o:__rec.oscStarts.length})")
        print("120 notes -> new connect() calls:", after["c"]-before["c"], "| disconnect() calls:", after["d"]-before["d"], "| oscillators started:", after["o"]-before["o"])
        # 4) sequencer timing: PLAY at default 124 bpm for ~6 s
        await pg.click('[data-fn="PLAY"]'); t0 = await pg.evaluate("__rec.oscStarts.length"); await pg.wait_for_timeout(6000)
        await pg.click('[data-fn="PLAY"]')
        ts = await pg.evaluate("__rec.oscStarts.slice(%d)"%t0); starts = ts[::3]  # 3 oscillators per note
        iv = [round(starts[i+1]-starts[i],1) for i in range(len(starts)-1)]
        if iv:
            import statistics as st
            print("sequencer 16th @124bpm: expected %.1f ms | mean %.1f | stdev %.2f | min %.1f max %.1f (n=%d)"%(60/124*250, st.mean(iv), st.pstdev(iv), min(iv), max(iv), len(iv)))
        # 5) screen content per page
        hashes={}
        for fn in ["HOME","ENV","LFO","GLO","EDIT","FX"]:
            await pg.click(f'[data-fn="{fn}"]'); await pg.wait_for_timeout(80); hashes[fn]=await canvas_hash(pg)
        print("canvas hash per page:", hashes, "-> distinct screens:", len(set(hashes.values())))
        await pg.click('[data-fn="EDIT"]'); await pg.wait_for_timeout(100); await pg.screenshot(path=str(OUT/"orig_patch_page.png"))
        # 6) portrait
        await pg.set_viewport_size({"width":390,"height":844}); await pg.wait_for_timeout(300); await pg.screenshot(path=str(OUT/"orig_portrait.png"))
        print("errors:", json.dumps(errs))
        await b.close()
asyncio.run(main())
