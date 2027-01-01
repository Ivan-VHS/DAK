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

## Scope boundary

This is a **visual showcase**, not a playable match and not a replacement renderer. Its controls do not send game input, advance simulation, alter health, resolve hitboxes or write player data. The combat core and its public interfaces are unchanged.

Do not import the showcase SVG composition as a sprite atlas. Runtime integration still requires approved frame sequences, atlas packing, a renderer consuming DAK's render packets, golden screenshots and pixel-level regression evidence.
