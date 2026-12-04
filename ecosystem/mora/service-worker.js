const CACHE = "mora-shell-v11-aether-win03";
const ASSETS = [
  "./",
  "./index.html",
  "./aether-win03.html",
  "./aether-win03.css",
  "./aether-win03.js",
  "./styles.css",
  "./news-feed.css",
  "./app.js",
  "./i18n.js",
  "./i18n.v1.json",
  "./commons-catalog.js",
  "./jora.js",
  "./core.js",
  "./local-store.js",
  "./apps.json",
  "./categories.v1.json",
  "./system-policy.json",
  "./theme.json",
  "./glass-noise.svg",
  "./manifest.webmanifest",
  "./icon.svg"
];
const SCOPE_PATH = new URL("./", self.location.href).pathname;

self.addEventListener("install", (event) => {
  event.waitUntil(caches.open(CACHE).then((cache) => cache.addAll(ASSETS)));
  self.skipWaiting();
});

self.addEventListener("activate", (event) => {
  event.waitUntil((async () => {
    const keys = await caches.keys();
    await Promise.all(
      keys
        .filter((key) => key.startsWith("mora-shell-") && key !== CACHE)
        .map((key) => caches.delete(key))
    );
    await self.clients.claim();
  })());
});

self.addEventListener("fetch", (event) => {
  const request = event.request;
  const url = new URL(request.url);
  if (request.method !== "GET" || url.origin !== self.location.origin ||
      !url.pathname.startsWith(SCOPE_PATH)) return;

  if (request.mode === "navigate") {
    event.respondWith((async () => {
      try {
        return await fetch(request);
      } catch {
        return (await caches.match("./index.html")) ||
          new Response("Mora is not available offline.", {
            status: 503,
            headers: { "Content-Type": "text/plain; charset=utf-8" }
          });
      }
    })());
    return;
  }

  event.respondWith((async () => {
    const cached = await caches.match(request);
    const update = fetch(request).then((response) => {
      if (response.ok && response.type === "basic") {
        const copy = response.clone();
        caches.open(CACHE).then((cache) => cache.put(request, copy));
      }
      return response;
    });
    return cached || update;
  })());
});
