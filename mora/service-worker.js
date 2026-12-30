const CACHE = "mora-shell-v11-reviewed-packs";
const ASSETS = [
  "./",
  "./index.html",
  "./styles.css",
  "./app.js",
  "./i18n/locale-runtime.v1.js",
  "./i18n/language-pack-runtime.v1.js",
  "./i18n/languages.v1.json",
  "./i18n/catalogs.v1.json",
  "./i18n/mora.v1.json",
  "./commons-catalog.js",
  "./core.js",
  "./local-store.js",
  "./apps.json",
  "./system-modules.v1.json",
  "./system-policy.json",
  "./theme.json",
  "./manifest.webmanifest",
  "./icon.svg"
];
const SCOPE_PATH = new URL("./", self.location.href).pathname;
const I18N_PATH = new URL("./i18n/", self.location.href).pathname;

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
  const isMoraAsset = url.pathname.startsWith(SCOPE_PATH);
  const isI18nAsset = url.pathname.startsWith(I18N_PATH);
  if (request.method !== "GET" || url.origin !== self.location.origin ||
      (!isMoraAsset && !isI18nAsset)) return;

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
