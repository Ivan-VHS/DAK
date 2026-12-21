const CACHE = "dak-anthem-blackline-v4";
const ASSETS = [
  "./",
  "./index.html",
  "./blackline.html",
  "./styles.css",
  "./app.js",
  "./shell-core.js",
  "./shell-ux.js",
  "./shell-ux.css",
  "./bridge/anthem-host.js",
  "./manifest.webmanifest",
  "./assets/dak-mark.svg"
];
self.addEventListener("install", (event) => {
  event.waitUntil(caches.open(CACHE).then((cache) => cache.addAll(ASSETS)).then(() => self.skipWaiting()));
});
self.addEventListener("activate", (event) => {
  event.waitUntil(caches.keys().then((keys) => Promise.all(keys.filter((key) => key !== CACHE).map((key) => caches.delete(key)))).then(() => self.clients.claim()));
});
self.addEventListener("fetch", (event) => {
  if (event.request.method !== "GET") return;
  const requestUrl = new URL(event.request.url);
  if (requestUrl.origin !== self.location.origin) return;
  event.respondWith(caches.match(event.request).then((cached) => {
    if (cached) return cached;
    return fetch(event.request).then((response) => {
      if (response.ok) {
        const copy = response.clone();
        caches.open(CACHE).then((cache) => cache.put(event.request, copy));
      }
      return response;
    }).catch(() => event.request.mode === "navigate"
      ? caches.match("./index.html")
      : Promise.reject(new Error("OFFLINE_ASSET_UNAVAILABLE")));
  }));
});
