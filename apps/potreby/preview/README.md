# Potreby preview and playable host

Potreby is an offline-first 1-v-1 fighting game prototype. The browser host uses the canonical 15-fighter roster, 40-technique inheritance catalogue, 960 source animation frames and nine arena profiles.

## Run locally

From the repository root:

```sh
python3 -m http.server 8000
```

Open:

- `http://localhost:8000/apps/potreby/preview/playable-arena.html` — playable 1P-vs-CPU or local 2P match.
- `http://localhost:8000/apps/potreby/preview/fighter-lab.html` — inspect each fighter's idle, walk, punch, kick, guard, hit and special clips.

The first successful page load warms a root-scoped service-worker cache with the game page, roster, technique data, all nine arena profiles and all fifteen SVG atlases. After that cache is ready, the match can be relaunched offline from the same origin. The page can also be installed as a small PWA in browsers that support installation. A local server or HTTPS is required for service workers; opening the HTML as a `file://` URL does not enable offline installation.

## Gameplay

- Exactly 15 selectable fighters; no extra or duo slots.
- CPU opponent or local 2-player keyboard match.
- Nine distinct arena backdrops, shared Obelisk Drift / Tidal Lattice scenic motifs, and pixel-snapped 480×270 rendering.
- Fighter-specific startup, active and recovery data, hit/hurt geometry, guard, jump, hitstop, combo, meter and best-of-three rounds.
- Individual signature and desperation input sequences come from each fighter profile. Enter P=punch, K=kick, G=guard in order inside the 12-frame input window. Signature costs 60 meter; desperation requires 100 meter and 25% health or less.
- The forty-technique archive shows the individual mastery values inherited by each fighter.
- Touch buttons, pause/resume, round restart, synthesized local sound, reduced-motion preference, bounded screen shake and hitbox debug view.

## Host boundary

This is a playable browser-host prototype with a JavaScript combat loop. It is fully local: there is no game server, matchmaking or online multiplayer. A local HTTP server (or HTTPS host) is needed for the first load and service-worker installation; after the cache is warm, the game and its canonical data can be relaunched offline on the same origin. It does not yet call the C17 simulation through WebAssembly or the native DAK host. Native/browser simulation parity, native atlas playback, controller mapping, golden screenshots and target-hardware qualification remain release gates.
