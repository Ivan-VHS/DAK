const CACHE = "duck-anthem-shell-v6";
const ASSETS = [
  "./",
  "./index.html",
  "./downloads.html",
  "./downloads.js",
  "./styles.css",
  "./anthem-theme.css",
  "./app.js",
  "./manifest.webmanifest",
  "./assets/anthem-mark.svg",
  "./assets/dak-mark.svg",
  "./catalog/mobile-app-catalog.v1.json",
  "./shell-ux.js",
  "./shell-ux.css",
  "../mobile/anthem.tokens.css",
  "../design-system/ivhs-concept-2027.css"
];

self.addEventListener("install", event => {
  event.waitUntil(
    caches.open(CACHE)
      .then(cache => cache.addAll(ASSETS))
      .then(() => self.skipWaiting())
  );
});

self.addEventListener("activate", event => {
  event.waitUntil(
    caches.keys()
      .then(keys => Promise.all(keys.filter(key => key !== CACHE).map(key => caches.delete(key))))
      .then(() => self.clients.claim())
  );
});

self.addEventListener("fetch", event => {
  if (event.request.method !== "GET") return;
  event.respondWith(
    caches.match(event.request).then(cached => {
      if (cached) return cached;
      return fetch(event.request).then(response => {
        if (response.ok && new URL(event.request.url).origin === self.location.origin) {
          const copy = response.clone();
          caches.open(CACHE).then(cache => cache.put(event.request, copy));
        }
        return response;
      }).catch(() => caches.match("./index.html"));
    })
  );
});
