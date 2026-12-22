'use strict';

const CACHE_NAME = 'dak-potreby-offline-v2';
const CORE_ASSETS = [
  './playable-arena.html',
  './fighter-lab.html',
  './manifest.webmanifest',
  './icon.svg',
  '../../../projects/potreby/data/fighters.v1.json',
  '../../../projects/potreby/data/arenas.v1.json',
  '../../../projects/potreby/data/arsenal.v1.json',
  '../../../projects/potreby/assets/assets.v1.json',
  '../../../projects/potreby/assets/fighters/ivan.svg',
  '../../../projects/potreby/assets/fighters/mora.svg',
  '../../../projects/potreby/assets/fighters/kurt.svg',
  '../../../projects/potreby/assets/fighters/vita.svg',
  '../../../projects/potreby/assets/fighters/r01.svg',
  '../../../projects/potreby/assets/fighters/blop.svg',
  '../../../projects/potreby/assets/fighters/shadow.svg',
  '../../../projects/potreby/assets/fighters/skech.svg',
  '../../../projects/potreby/assets/fighters/vera.svg',
  '../../../projects/potreby/assets/fighters/leya.svg',
  '../../../projects/potreby/assets/fighters/marta.svg',
  '../../../projects/potreby/assets/fighters/nika.svg',
  '../../../projects/potreby/assets/fighters/boris.svg',
  '../../../projects/potreby/assets/fighters/max.svg',
  '../../../projects/potreby/assets/fighters/shcherbaty.svg'
];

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
  if (event.request.method !== 'GET') return;
  const url = new URL(event.request.url);
  if (url.origin !== self.location.origin) return;

  event.respondWith((async () => {
    const cache = await caches.open(CACHE_NAME);
    const cached = await cache.match(event.request);
    if (cached) return cached;
    try {
      const response = await fetch(event.request);
      if (response.ok && (url.pathname.includes('/projects/potreby/') || url.pathname.includes('/apps/potreby/preview/'))) {
        await cache.put(event.request, response.clone());
      }
      return response;
    } catch (error) {
      return cached || Response.error();
    }
  })());
});
