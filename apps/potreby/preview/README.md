# Potreby preview tools

- `index.html` — Neo Arcade style showcase; a visual concept, not a gameplay build.
- `fighter-lab.html` — interactive preview of the fifteen source sprite atlases with all seven clips: idle / walk / punch / kick / guard / hit / special.

Serve the repository root locally:

```sh
python3 -m http.server 8000
```

Open `http://localhost:8000/apps/potreby/preview/fighter-lab.html`.

The lab reads the canonical roster and atlas manifest from `projects/potreby/`. It previews presentation frames only; collision and combat simulation remain in the game core.
