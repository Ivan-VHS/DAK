# Potreby — playable browser host

Run from the repository root:

```sh
python3 -m http.server 8000
```

Open:

`http://localhost:8000/apps/potreby/preview/playable-arena.html`

## Play modes

- One player versus adaptive CPU.
- Local two-player mode.
- 15 selectable fighters, nine arenas, round timer and match flow.
- Authored move startup/active/recovery frames and 2D hitbox/hurtbox collision.
- 40 shared techniques with fighter-specific mastery values.
- 15 individual 64-frame SVG atlases; seven clips per fighter.
- Touch controls, pause, restart, hitbox debug overlay and installable offline PWA.

## Controls

Keyboard controls are shown on the game screen. Touch controls appear on narrow screens. Use the match setup to choose fighters, arena and opponent mode.

The service worker caches the game page, roster, arena and technique data, manifest, icon and all 15 fighter atlases. The first visit requires the repository to be served over HTTP(S); after the cache is populated, the PWA can open offline.

This browser host has its own JavaScript 60 Hz match simulation. It is not yet a WebAssembly front-end for the native C17/Reaper core, and it does not share authoritative match state with the separate C++20/X11 host.

No audio APIs, audio assets or audio runtime are included. Online multiplayer is not implemented.
