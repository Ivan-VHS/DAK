const CACHE = "mora-shell-v13-folder-mouse-settings";
const ASSETS = [
  "./",
  "./index.html",
  "./aether-win03.html",
  "./aether-win03.css",
  "./aether-win03.js",
  "./styles.css",
  "../../design-system/future-luminous-shell-v1.css",
  "./app.js",
  "./commons-catalog.js",
  "./jora.js",
  "./core.js",
  "./settings-center.js",
  "./continuity-panel.js",
  "./core.js",
  "./local-store.js",
  "./apps.json",
  "./system-policy.json",
  "./manifest.webmanifest",
  "./icon.svg",
  "./noo-lan.js",
  "./noo-lan-policy.js"
];
const SCOPE_PATH = new URL("./", self.location.href).pathname;
const MATERIAL_STYLESHEET = new URL("../../design-system/future-luminous-shell-v1.css", self.location.href).pathname;

function offlineMiss(message, status = 503) {
  return new Response(message, {
    status,
    headers: {
      "Content-Type": "text/plain; charset=utf-8",
      "Cache-Control": "no-store"
    }
  });
}

async function readNooLanProfile() {
  try {
    const cache = await caches.open(POLICY_CACHE);
    const response = await cache.match(POLICY_URL);
    return normalizeNooLanProfile(response ? await response.json() : null);
  } catch {
    return normalizeNooLanProfile(null);
  }
}

function offlineMiss(message, status = 503) {
  return new Response(message, {
    status,
    headers: {
      "Content-Type": "text/plain; charset=utf-8",
      "Cache-Control": "no-store"
    }
  });
}

async function readNooLanProfile() {
  try {
    const cache = await caches.open(POLICY_CACHE);
    const response = await cache.match(POLICY_URL);
    return normalizeNooLanProfile(response ? await response.json() : null);
  } catch {
    return normalizeNooLanProfile(null);
  }
}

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
      (!url.pathname.startsWith(SCOPE_PATH) && url.pathname !== MATERIAL_STYLESHEET)) return;

  event.waitUntil((async () => {
    const profile = normalizeNooLanProfile(event.data.profile);
    const cache = await caches.open(POLICY_CACHE);
    await cache.put(POLICY_URL, new Response(JSON.stringify(profile), {
      headers: { "Content-Type": "application/json; charset=utf-8" }
    }));
    const reply = {
      ok: true,
      enabled: profile.enabled,
      scope: "mora-pwa-only"
    };
    for (const port of event.ports || []) {
      port.postMessage(reply);
    }
  })());
});

async function handleOfflineRequest(request) {
  const cached = request.method === "GET" ? await caches.match(request) : null;
  const decision = decidePwaRequest(
    { enabled: true },
    request,
    self.location.origin,
    SCOPE_PATH,
    Boolean(cached)
  );

  switch (decision.action) {
    case "cache":
      return cached;
    case "fallback":
      return (await caches.match("./index.html")) ||
        offlineMiss("MORA offline shell is not present in the local cache.");
    case "block":
      return offlineMiss("Blocked by DAK NOO LAN PWA policy: " + decision.reason, 451);
    case "miss":
      return offlineMiss("Not available in the MORA offline cache: " + decision.reason);
    default:
      return offlineMiss("Unexpected NOO LAN policy result.");
  }
}

self.addEventListener("fetch", (event) => {
  event.respondWith((async () => {
    const request = event.request;
    const profile = await readNooLanProfile();

    if (profile.enabled) {
      try {
        return await handleOfflineRequest(request);
      } catch {
        return offlineMiss("NOO LAN could not read the local cache.");
      }
    }

    const url = new URL(request.url);
    if (request.method !== "GET" || url.origin !== self.location.origin ||
        !url.pathname.startsWith(SCOPE_PATH)) {
      return fetch(request);
    }

    if (request.mode === "navigate") {
      try {
        return await fetch(request);
      } catch {
        return (await caches.match("./index.html")) ||
          offlineMiss("MORA is not available offline.");
      }
    }

    const cached = await caches.match(request);
    if (cached) {
      void fetch(request).then(async (response) => {
        if (response.ok && response.type === "basic") {
          const cache = await caches.open(CACHE);
          await cache.put(request, response.clone());
        }
      }).catch(() => {});
      return cached;
    }

    try {
      const response = await fetch(request);
      if (response.ok && response.type === "basic") {
        const copy = response.clone();
        const cache = await caches.open(CACHE);
        await cache.put(request, copy);
      }
      return response;
    } catch {
      return offlineMiss("MORA asset is not available offline.");
    }
  })());
});
