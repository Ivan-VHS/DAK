# Mora Visual Refresh

This branch replaces text-glyph and thin-line launcher placeholders with an authored SVG icon family and a new Blackline / porcelain / amber desktop artwork.

- `artwork/app-icons.svg`: app-specific icon registry for launcher tiles, dynamic windows and favorites.
- `artwork/mora-wallpaper.svg`: self-contained desktop artwork.
- `visual-refresh.css`: dimensional launcher, window, widget and responsive presentation.
- `tools/test_visual_refresh.mjs`: asset coverage and integration checks.

Run `node ecosystem/mora/tools/test_visual_refresh.mjs` from the repository root.