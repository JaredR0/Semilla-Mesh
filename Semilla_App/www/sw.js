const CACHE = 'semilla-app-v2.2';
const ASSETS = ['./', './index.html', './styles.css', './simulator.js', './app.js', './manifest.webmanifest', './icon.svg'];

self.addEventListener('install', e => {
  e.waitUntil(caches.open(CACHE).then(c => c.addAll(ASSETS)).then(() => self.skipWaiting()));
});

self.addEventListener('activate', e => {
  e.waitUntil(caches.keys().then(ks => Promise.all(ks.filter(k => k !== CACHE).map(k => caches.delete(k)))));
  self.clients.claim();
});

self.addEventListener('fetch', e => {
  const url = new URL(e.request.url);
  // Nunca cachear llamadas a la API del ESP32
  if (url.pathname.startsWith('/api') || url.hostname.startsWith('192.168.') || url.hostname.startsWith('10.')) {
    return;
  }
  e.respondWith(
    caches.match(e.request).then(res => res || fetch(e.request).then(net => {
      if (e.request.method === 'GET' && net.status === 200) {
        const clone = net.clone();
        caches.open(CACHE).then(c => c.put(e.request, clone));
      }
      return net;
    }).catch(() => caches.match('./index.html')))
  );
});
