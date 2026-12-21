const CACHE = "dak-anthem-shell-v4-mora-2027";
const ASSETS = [
  "./", "./index.html", "./styles.css", "./app.js", "./manifest.webmanifest",
  "./assets/dak-mark.svg", "./blackline.html", "./bridge/anthem-host.js",
  "./shell-ux.js", "./shell-ux.css", "./mora-2027.css",
  "../design-system/dak-mora-2027.css"
];
const SCOPE_PATH = new URL("./", self.location.href).pathname;
const SHARED_ASSETS = new Set([
  new URL("../design-system/dak-mora-2027.css", self.location.href).pathname
]);

self.addEventListener("install", (event) => {
  event.waitUntil(caches.open(CACHE).then((cache) => cache.addAll(ASSETS)));
  self.skipWaiting();
});
self.addEventListener("activate", (event) => {
  event.waitUntil((async () => {
    const keys = await caches.keys();
    await Promise.all(keys
      .filter((key) => key.startsWith("dak-anthem-shell-") && key !== CACHE)
      .map((key) => caches.delete(key)));
    await self.clients.claim();
  })());
});
self.addEventListener("fetch", (event) => {
  const request = event.request;
  const url = new URL(request.url);
  if (request.method !== "GET" || url.origin !== self.location.origin ||
      (!url.pathname.startsWith(SCOPE_PATH) && !SHARED_ASSETS.has(url.pathname))) return;
  event.respondWith(caches.match(request).then((cached) => cached || fetch(request).then((response) => {
    if (response.ok && response.type === "basic") {
      const copy = response.clone();
      caches.open(CACHE).then((cache) => cache.put(request, copy));
    }
    return response;
  }).catch(() => caches.match(request).then((hit) =>
    hit || (request.destination === "document" ? caches.match("./index.html") : Response.error())))));
});
