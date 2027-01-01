#!/usr/bin/env python3
"""Bundle web/ into ONE html file (dist/m55-pocket.html). The AudioWorklet source is loaded through a Blob URL
(data-URL fallback for file://). No service worker / manifest in this build; use web/ for the installable PWA."""
import base64, pathlib, re
root = pathlib.Path(__file__).resolve().parent.parent; w = root / 'web'
html = (w / 'index.html').read_text(); css = (w / 'style.css').read_text()
worklet = (w / 'm55-worklet.js').read_text()
icon = base64.b64encode((w / 'icon-180.png').read_bytes()).decode()
html = re.sub(r'<link rel="manifest"[^>]*>\n', '', html)
html = re.sub(r'<link rel="apple-touch-icon"[^>]*>', f'<link rel="apple-touch-icon" href="data:image/png;base64,{icon}">', html)
html = re.sub(r'<link rel="icon"[^>]*>', f'<link rel="icon" href="data:image/png;base64,{icon}">', html)
html = html.replace('<link rel="stylesheet" href="style.css">', f'<style>\n{css}\n</style>')
scripts = ['model.js', 'patches.js', 'transport.js', 'audio.js', 'lcd.js', 'fm1link.js', 'remote-fm1-session.js', 'remote-fm1-panel.js', 'remote-fm1-panel-sync.js', 'remote-fm1-runtime-adapter.js', 'remote-fm1-production.js', 'ui.js']
body = {s: (w / s).read_text().replace("navigator.serviceWorker.register('sw.js')", "Promise.resolve()") for s in scripts}
assert '</script' not in worklet and not any('</script' in b for b in body.values())
boot = "window.M55_WORKLET_SRC = document.getElementById('worklet-src').textContent; window.M55_WORKLET_URL = URL.createObjectURL(new Blob([window.M55_WORKLET_SRC], {type:'text/javascript'}));"
old = re.search(r'<script src="m55-worklet.js"></script>.*?<script src="ui.js"></script>', html, re.S).group(0)
new = f'<script id="worklet-src" type="text/plain">\n{worklet}\n</script>\n<script>\n{worklet}\n</script>\n<script>\n{boot}\n</script>\n' + '\n'.join(f'<script>\n{body[s]}\n</script>' for s in scripts)
html = html.replace(old, new)
out = root / 'dist' / 'm55-pocket.html'; out.parent.mkdir(exist_ok=True); out.write_text(html)
print(f'wrote {out} ({out.stat().st_size/1024:.1f} KiB)')
