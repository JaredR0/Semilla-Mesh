const CACHE = 'semilla-app-v3.4.2';
const ASSETS = [
  './',
  './index.html',
  './styles.css',
  './app.js',
  './manifest.webmanifest',
  './icon.svg',
  './icon-192.png',
  './apple-touch-icon.png'
];

self.addEventListener('install', e => {
  e.waitUntil(caches.open(CACHE).then(c => c.addAll(ASSETS)).then(() => self.skipWaiting()));
});

self.addEventListener('activate', e => {
  e.waitUntil(caches.keys().then(ks => Promise.all(ks.filter(k => k !== CACHE).map(k => caches.delete(k)))));
  self.clients.claim();
});

self.addEventListener('fetch', e => {
  const url = new URL(e.request.url);
  if (url.pathname.startsWith('/api') || url.hostname.startsWith('192.168.') || url.hostname.startsWith('10.')) {
    return;
  }
  if (e.request.method !== 'GET') return;
  // Network-first con respaldo offline para que Bluefy/iPhone siempre tome la ultima version
  e.respondWith(
    fetch(e.request).then(net => {
      if (net.status === 200) {
        const clone = net.clone();
        caches.open(CACHE).then(c => c.put(e.request, clone));
      }
      return net;
    }).catch(() => caches.match(e.request).then(res => res || caches.match('./index.html')))
  );
});
