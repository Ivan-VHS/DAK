const CACHE = "mora-shell-v9-blade-hub";
const ASSETS = [
  "./",
  "./index.html",
  "./styles.css",
  "./runtime-manager.css",
  "./app.js",
  "./xbox-hub.js",
  "./commons-catalog.js",
  "./core.js",
  "./compatibility.js",
  "./compatibility.css",
  "./apps.json",
  "./commons-catalog.js",
  "./system-policy.json",
  "./theme.json",
  "./manifest.webmanifest",
  "./icon.svg",
  "./belle/index.html",
  "./belle/styles.css",
  "./belle/app.js",
  "./belle/theme.json"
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
        return (await caches.match(request)) || (await caches.match("./index.html")) ||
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
