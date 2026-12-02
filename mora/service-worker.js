const CACHE = "mora-shell-v3";
const ASSETS = [
  "./",
  "./index.html",
  "./styles.css",
  "./amber.css",
  "./wallpaper.svg",
  "./app.js",
  "./compatibility.js",
  "./compatibility-targets.v1.json",
  "./core.js",
  "./apps.json",
  "./system-policy.json",
  "./theme.json",
  "./manifest.webmanifest",
  "./hardware/index.html",
  "./hardware/hardware.css",
  "./hardware/hardware.js"
];

self.addEventListener("install", (event) => {
  event.waitUntil(caches.open(CACHE).then((cache) => cache.addAll(FILES)));
  self.skipWaiting();
});

self.addEventListener("activate", (event) => {
  event.waitUntil(
    caches.keys().then((keys) => Promise.all(
      keys.filter((key) => key !== CACHE).map((key) => caches.delete(key))
    ))
  );
  self.clients.claim();
});

self.addEventListener("fetch", (event) => {
  const request = event.request;
  if (request.method !== "GET" || new URL(request.url).origin !== self.location.origin) return;
  event.respondWith(
    caches.match(request).then((cached) => {
      if (cached) return cached;
      return fetch(request).then((response) => {
        if (response.ok) {
          const copy = response.clone();
          caches.open(CACHE).then((cache) => cache.put(request, copy));
        }
        return response;
      });
    })
  );
});
