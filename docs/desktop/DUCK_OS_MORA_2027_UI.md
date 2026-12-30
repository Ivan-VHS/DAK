# Duck OS / Mora 2027 UI refresh

## Scope

This is a presentation-layer refresh of the existing browser reference shell in `desktop/index.html`. It preserves app IDs, the catalog, file workbench, command palette, local preferences, snapshots, undo journal, and accessibility helpers.

The visible product label is **Duck OS**. The repository name and historical internal service identifiers remain unchanged for compatibility.

## Visual direction

- Obsidian canvas `#050505`, carbon surface `#141414`, raised graphite `#1F1F1F`.
- Bright paper `#FCFBF7` for high-contrast file and dock surfaces.
- Solar Yellow `#FFE600` as the single brand accent.
- Local/system font stack only; no remote font dependency is added.
- Matte surfaces, fine borders, limited elevation, and restrained 120–180 ms feedback.
- Keyboard focus, 44 px control targets, responsive reflow, and reduced-motion support.

## Capability boundaries

This remains a browser reference preview. A desktop panel, metric card, or app tile does not imply a native process, kernel service, driver, or host telemetry source. File browsing remains limited to the folder explicitly selected by the user in the browser.

## Run

From the repository root:

```sh
python -m http.server 4173 --directory desktop
```

Open `http://127.0.0.1:4173`.
