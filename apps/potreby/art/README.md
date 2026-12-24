# Potreby source artwork

## Authoritative vector masters

- `ivan-axis-7.svg` is the standalone master for **AXIS-7 / Obelisk Drift**. Its identity is five separate mineral/ceramic plates around an intentionally empty off-axis center.
- `mora-loom-3.svg` is the standalone master for **LOOM-3 / Tidal Lattice**. Its identity is one continuous horizontal ribbon-knot and exactly three orbiting prisms.
- `lineup.v1.svg` is a static overview, not a gameplay screenshot. It embeds the same artwork groups from both standalone masters; the test suite compares their XML to prevent the overview from silently diverging.

## Export and quality rules

- Keep the fighter masters transparent. Leave at least the profile's three logical pixels of clear edge on every side.
- Keep the fighter palette at or below 24 explicit colors. Use one coherent upper-left key light and material-specific facets; do not add random gradients, filters, animated SVG, noise, RGB splitting or decorative distortion.
- Preserve distinct nonhuman topology. Do not add faces, eyes, heads, limbs, torsos, skin, hair, clothing, photographic textures or real-person likeness.
- Keep all character marks inside the viewBox. The CI test rasterizes each source at the configured 3× scale and checks alpha bounds, dimensions, palette count, accessibility metadata and SVG safety.
- The lineup must show only public callsigns: `AXIS-7` and `LOOM-3`.

## Runtime boundary

These files are source artwork and concept previews. Raster QA does not create an animation atlas, assign frame durations, pivots or hitboxes, or prove in-game compositing. Do not mark the roster as atlas-ready until those separate assets and runtime checks exist.
