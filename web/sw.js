/* Offline cache. Bump CACHE on every release so installed PWAs pick up new files. */
const CACHE = 'm55-pocket-v0.8.2';
const FILES = ['./', 'index.html', 'style.css', 'm55-worklet.js', 'model.js', 'patches.js', 'transport.js', 'audio.js', 'lcd.js', 'fm1link.js', 'remote-fm1-session.js', 'remote-fm1-panel.js', 'remote-fm1-panel-sync.js', 'remote-fm1-runtime-adapter.js', 'remote-fm1-production.js', 'ui.js', 'manifest.webmanifest', 'icon-192.png', 'icon-512.png', 'icon-180.png'];
self.addEventListener('install', (e) => { e.waitUntil(caches.open(CACHE).then((c) => c.addAll(FILES)).then(() => self.skipWaiting())); });
self.addEventListener('activate', (e) => { e.waitUntil(caches.keys().then((ks) => Promise.all(ks.filter((k) => k !== CACHE).map((k) => caches.delete(k)))).then(() => self.clients.claim())); });
self.addEventListener('fetch', (e) => { if (e.request.method !== 'GET') return; e.respondWith(caches.match(e.request).then((r) => r || fetch(e.request))); });
