'use strict';

const CACHE_NAME = 'dak-potreby-offline-v3';
const SITE_ROOT = new URL('./', self.location.href);
const asset = path => new URL(path, SITE_ROOT).href;
const CORE_ASSETS = [
  asset('apps/potreby/preview/playable-arena.html'),
  asset('apps/potreby/preview/fighter-lab.html'),
  asset('apps/potreby/preview/manifest.webmanifest'),
  asset('apps/potreby/preview/icon.svg'),
  asset('projects/potreby/data/fighters.v1.json'),
  asset('projects/potreby/data/arenas.v1.json'),
  asset('projects/potreby/data/arsenal.v1.json'),
  asset('projects/potreby/assets/assets.v1.json'),
  asset('projects/potreby/assets/fighters/ivan.svg'),
  asset('projects/potreby/assets/fighters/mora.svg'),
  asset('projects/potreby/assets/fighters/kurt.svg'),
  asset('projects/potreby/assets/fighters/vita.svg'),
  asset('projects/potreby/assets/fighters/r01.svg'),
  asset('projects/potreby/assets/fighters/blop.svg'),
  asset('projects/potreby/assets/fighters/shadow.svg'),
  asset('projects/potreby/assets/fighters/skech.svg'),
  asset('projects/potreby/assets/fighters/vera.svg'),
  asset('projects/potreby/assets/fighters/leya.svg'),
  asset('projects/potreby/assets/fighters/marta.svg'),
  asset('projects/potreby/assets/fighters/nika.svg'),
  asset('projects/potreby/assets/fighters/boris.svg'),
  asset('projects/potreby/assets/fighters/max.svg'),
  asset('projects/potreby/assets/fighters/shcherbaty.svg')
];
const CORE_URLS = new Set(CORE_ASSETS);

self.addEventListener('install', event => {
  event.waitUntil(
    caches.open(CACHE_NAME)
      .then(cache => cache.addAll(CORE_ASSETS))
      .then(() => self.skipWaiting())
  );
});

self.addEventListener('activate', event => {
  event.waitUntil(
    caches.keys()
      .then(keys => Promise.all(keys.filter(key => key.startsWith('dak-potreby-') && key !== CACHE_NAME).map(key => caches.delete(key))))
      .then(() => self.clients.claim())
  );
});

self.addEventListener('fetch', event => {
  if (event.request.method !== 'GET' || !CORE_URLS.has(event.request.url)) return;
  event.respondWith((async () => {
    const cache = await caches.open(CACHE_NAME);
    const cached = await cache.match(event.request);
    if (cached) return cached;
    try {
      const response = await fetch(event.request);
      if (response.ok) await cache.put(event.request, response.clone());
      return response;
    } catch (error) {
      return cached || Response.error();
    }
  })());
});
