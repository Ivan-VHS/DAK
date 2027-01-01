# Potreby — Neo Arcade visual showcase

This folder contains a self-contained browser preview for the current Potreby art direction.

## Open it

Open `index.html` directly in a modern browser, or serve the repository root locally:

```sh
python -m http.server 8000
```

Then visit `http://localhost:8000/apps/potreby/preview/`.

No package install, remote font, CDN, network asset or build step is required.

## What is shown

- A responsive arcade presentation shell with a compact navigation/header system.
- A cinematic dojo-stage study with readable, callsign-only HUD elements.
- The canonical nonhuman fighter identities: AXIS-7 (five offset mineral plates) and LOOM-3 (a folded ribbon-knot with three orbiting prisms).
- Small showcase-only controls for switching layout labels and previewing a short impact flash.
- The visual profile's 480×270 logical canvas, 3× integer scale, 60 Hz simulation target and 24-color fighter budget as design metadata.

The page intentionally uses an illustrative stage composition. Existing SVG sources are reused on the fighter cards; inline SVG in the arena is presentation artwork only.

- `http://localhost:8000/apps/potreby/preview/playable-arena.html` — selectable 1P-vs-CPU or local 2P match, fifteen canonical atlas-backed fighters, thirteen Final Ray arena themes, round timer, health/meter HUD, attacks, guard, hitstop, combo counter, best-of-three rounds, pause, touch controls and hitbox debug view.
- `http://localhost:8000/apps/potreby/preview/fighter-lab.html` — inspect the seven source animation clips fighter by fighter.

This is a **visual showcase**, not a playable match and not a replacement renderer. Its controls do not send game input, advance simulation, alter health, resolve hitboxes or write player data. The combat core and its public interfaces are unchanged.

**Host boundary:** this is a playable browser-host prototype with its own JavaScript combat loop. It does not yet call the C17 simulation through WebAssembly or the native DAK host. Native C17 combat remains the authoritative simulation contract; browser/native frame-data parity and visual-regression captures are still release gates.

The playable host now also loads `data/arsenal.v1.json` and validates that every selectable fighter inherits exactly the same forty unique technique IDs with a personal mastery value. The **40 Techniques** drawer exposes each fighter's mastery table. Mastery-driven event hooks cover attack startup, defense, block, confirmed hit, whiff and passive/idle windows; effects are bounded by per-technique cooldowns and conditional triggers.

Attack startup/active/recovery, damage, hitstun/blockstun, hitstop, chip percentage, pushback and source hitbox geometry are read from each selected fighter's `moves` entries in `fighters.v1.json`, instead of assuming the same move numbers for the whole cast.

The setup screen now includes a portrait-backed 15-slot character gallery with separate P1 and P2/CPU selection, and the arena selector previews the chosen venue behind the setup overlay. The match HUD uses the selected fighters' own atlas portraits and procedural, locally synthesized arcade cues (sound can be disabled).

Combat contact is resolved by 2D intersection of the move's authored hitbox and the opponent's authored hurtbox. Both guard intents are prepared before either fighter advances, so first-frame guard timing is deterministic. KO/trade adjudication runs after both fighter updates, allowing simultaneous trades to resolve as a draw. Round restart clears hitstop, camera shake, flash and the transient effect state.

CI also has a Playwright/Chromium browser smoke test. It opens the page from a repository-root local server, checks the fifteen-card roster and forty-technique archive, starts a local-versus match, verifies pause/sound controls and captures `build-artifacts/potreby-browser-match.png` as the `potreby-browser-match` workflow artifact.


## Final Ray zone

The playable 1×1 preview loads thirteen Final Ray arenas with distinct static pixel-art scenes. Both fighters share one combat plane; the world remains still while match simulation and HUD stay live. This is a browser JavaScript host, not the native DAK renderer. X11 stage integration and C17 parity remain pending. Audio playback and archive audio assets are excluded.
