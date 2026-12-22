# Potreby preview tools

- `index.html` — Neo Arcade style showcase; a visual concept, not a gameplay build.
- `fighter-lab.html` — interactive preview of the fifteen source sprite atlases with all seven clips: idle / walk / punch / kick / guard / hit / special.

Serve the repository root locally:

```sh
python3 -m http.server 8000
```

Open `http://localhost:8000/apps/potreby/preview/fighter-lab.html`.

The lab reads the canonical roster and atlas manifest from `projects/potreby/`. It previews presentation frames only; collision and combat simulation remain in the game core.

## Playable arena

```sh
python3 -m http.server 8000
```

Open:

- `http://localhost:8000/apps/potreby/preview/playable-arena.html` — selectable 1P-vs-CPU or local 2P match, fifteen canonical atlas-backed fighters, nine arena themes, round timer, health/meter HUD, attacks, guard, hitstop, combo counter, best-of-three rounds, pause, touch controls and hitbox debug view.
- `http://localhost:8000/apps/potreby/preview/fighter-lab.html` — inspect the seven source animation clips fighter by fighter.

The arena uses the source roster, arena list and SVG atlas manifest from `projects/potreby/`. The two abstract concept studies (Obelisk Drift / Tidal Lattice) are used as distant arena geometry motifs; they do not create extra selectable fighters.

**Host boundary:** this is a playable browser-host prototype with its own JavaScript combat loop. It does not yet call the C17 simulation through WebAssembly or the native DAK host. Native C17 combat remains the authoritative simulation contract; browser/native frame-data parity and visual-regression captures are still release gates.
